// Module purpose: Keeps TTD function-snapshot RPC integration cases and their compiled generated-runner helpers in
// one focused test module. The cases still use the shared production BackendService fixture exported by the broader
// RPC integration module, so snapshot behavior is tested through the same backend lifecycle and temporary project.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.snapshot_tests;

import recode.runtime.rpc.backend_service.integration_tests;
import recode.runtime.rpc.tests.pdb_symbol_resolver;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.core.debugger;
import recode.core.pcode_opcode;
import recode.patch;
import recode.patch.snapshot_test_runtime;
import recode.service.debugger.win_ttd.analysis;
import analyzer_pdb_universal;
import std;

namespace recode::runtime::rpc::tests {
namespace {
/// Resolves the checked-in TTD trace shared by all RPC snapshot replay cases.
/// @return The trace path under the repository root configured for the RPC test target.
[[nodiscard]] std::filesystem::path snapshot_ttd_fixture_trace_path() {
    return std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} /
           "services/analyzers/tests/data/test_analyzers_integration.run";
}

/// Describes one function row from the checked-in native report inventory.
struct NativeReportTraceTarget {
    /// Demangled name displayed by the report.
    std::string name;
    /// Stable preferred-image entry address converted to a module-relative RVA.
    std::uint64_t relative_entry{};
};

/// Reads function identities from the checked-in report inventory without relying on compiler-specific symbol order.
/// @param report_directory Directory containing one Markdown report per function and a summary file.
/// @param preferred_image_base Preferred image base used by both the reports and the matching TTD module.
/// @return Report targets in ascending module-relative address order.
/// @throws std::runtime_error If a report header is malformed or names an address below the image base.
[[nodiscard]] std::vector<NativeReportTraceTarget>
native_report_trace_targets(const std::filesystem::path& report_directory, std::uint64_t preferred_image_base) {
    std::vector<NativeReportTraceTarget> targets;
    for (const auto& entry : std::filesystem::directory_iterator{report_directory}) {
        if (!entry.is_regular_file() || entry.path().extension() != ".md" || entry.path().filename() == "SUMMARY.md")
            continue;
        std::ifstream report_stream{entry.path(), std::ios::binary};
        std::string header;
        if (!report_stream || !std::getline(report_stream, header))
            throw std::runtime_error("Unable to read native function report header: " + entry.path().string());
        constexpr std::string_view function_prefix{"# Function `"};
        const auto name_start = header.find(function_prefix);
        const auto name_end = name_start == std::string::npos ? std::string::npos
                                                              : header.find('`', name_start + function_prefix.size());
        const auto address_marker = name_end == std::string::npos ? std::string::npos : header.find(" at `", name_end);
        const auto address_end = address_marker == std::string::npos ? std::string::npos : header.find('`', address_marker + 5U);
        if (name_start == std::string::npos || name_end == std::string::npos || address_marker == std::string::npos ||
            address_end == std::string::npos)
            throw std::runtime_error("Malformed native function report header: " + entry.path().string());
        const auto preferred_entry = std::stoull(header.substr(address_marker + 5U, address_end - address_marker - 5U),
                                                 nullptr, 0);
        if (preferred_entry < preferred_image_base)
            throw std::runtime_error("Native function report entry precedes its preferred image base: " +
                                     entry.path().string());
        targets.push_back(NativeReportTraceTarget{
            .name = header.substr(name_start + function_prefix.size(), name_end - name_start - function_prefix.size()),
            .relative_entry = preferred_entry - preferred_image_base,
        });
    }
    std::ranges::sort(targets, {}, &NativeReportTraceTarget::relative_entry);
    return targets;
}

/// Finds a stable type summary so snapshot tests can edit and restore the exact analyzed prototype.
/// @param summaries Type summary array returned by the project RPC.
/// @param id Stable type identity expected by the snapshot test.
/// @return The matching summary owned by the supplied JSON response.
/// @throws std::runtime_error If the analyzed project omitted the requested type.
[[nodiscard]] const JsonValue& find_type_summary(const JsonValue& summaries, std::string_view id) {
    for (const auto& summary : summaries.array())
        if (summary.at("id").string() == id)
            return summary;
    throw std::runtime_error("type summary is missing: " + std::string(id));
}

/// Quotes a filesystem path for Windows command lines without changing its native spelling.
/// @param path Filesystem path passed to a child process or build tool.
/// @return The path surrounded by command-interpreter quote characters.
[[nodiscard]] std::string shell_path(const std::filesystem::path& path) {
    return "\"" + path.string() + "\"";
}

/// Compares one serialized snapshot byte array with an expected little-endian byte sequence.
/// @param value JSON value expected to contain the byte array.
/// @param expected Ordered byte values expected in the snapshot schema.
/// @return True when the value is an array with exactly the expected bytes.
[[nodiscard]] bool snapshot_bytes_equal(const JsonValue& value, std::initializer_list<std::int64_t> expected) {
    if (!value.is_array() || value.array().size() != expected.size())
        return false;
    auto expected_byte = expected.begin();
    for (const auto& actual_byte : value.array()) {
        if (!actual_byte.is_number() || actual_byte.integer() != *expected_byte)
            return false;
        ++expected_byte;
    }
    return true;
}

/// Compares two snapshot byte arrays without assuming that a trace used one particular scalar input.
/// @param left First JSON byte array emitted by the snapshot serializer.
/// @param right Second JSON byte array emitted by the snapshot serializer.
/// @return True when both values contain the same ordered integer bytes.
[[nodiscard]] bool snapshot_byte_arrays_equal(const JsonValue& left, const JsonValue& right) {
    if (!left.is_array() || !right.is_array() || left.array().size() != right.array().size())
        return false;
    for (std::size_t index = 0U; index < left.array().size(); ++index)
        if (!left.array()[index].is_number() || !right.array()[index].is_number() ||
            left.array()[index].integer() != right.array()[index].integer())
            return false;
    return true;
}

/// Decodes a four-byte little-endian unsigned scalar from a snapshot value.
/// @param value JSON value expected to hold exactly four byte-sized integers.
/// @return The decoded scalar when the value is a valid four-byte array; otherwise an empty optional.
[[nodiscard]] std::optional<std::uint32_t> snapshot_u32(const JsonValue& value) {
    if (!value.is_array() || value.array().size() != 4U)
        return std::nullopt;
    std::uint32_t decoded{};
    for (std::size_t index = 0U; index < value.array().size(); ++index) {
        const auto& byte = value.array()[index];
        if (!byte.is_number() || byte.integer() < 0 || byte.integer() > 0xff)
            return std::nullopt;
        decoded |= static_cast<std::uint32_t>(byte.integer()) << (index * 8U);
    }
    return decoded;
}

/// Decodes an eight-byte little-endian scalar from a snapshot value.
/// @param value JSON value expected to hold exactly eight byte-sized integers.
/// @return The decoded scalar when every byte is valid; otherwise an empty optional.
[[nodiscard]] std::optional<std::uint64_t> snapshot_u64(const JsonValue& value) {
    if (!value.is_array() || value.array().size() != 8U)
        return std::nullopt;
    std::uint64_t decoded{};
    for (std::size_t index = 0U; index < value.array().size(); ++index) {
        const auto& byte = value.array()[index];
        if (!byte.is_number() || byte.integer() < 0 || byte.integer() > 0xff)
            return std::nullopt;
        decoded |= static_cast<std::uint64_t>(byte.integer()) << (index * 8U);
    }
    return decoded;
}

/// Finds one recorded input or output by its provenance root, offset, and exact bytes.
/// @param snapshot Snapshot JSON object containing the memory record collection.
/// @param collection Snapshot collection name, such as `inputs` or `expectedOutputs`.
/// @param root_kind Provenance root kind identifying an argument or module global.
/// @param argument_index Function argument index associated with the root, or zero for a module global.
/// @param module Module name carried by a module-global provenance root, or an empty string for function arguments.
/// @param relative_address Module-relative address carried by a module-global provenance root.
/// @param byte_offset Byte offset from the resolved provenance root.
/// @param expected_bytes Exact serialized bytes expected at the selected location.
/// @param call_ordinal Optional mock call ordinal that distinguishes separate returned objects.
/// @return True when a record with all requested identity, offset, and byte fields exists.
/// @throws std::exception When a malformed record omits a required root, path, or byte member.
[[nodiscard]] bool snapshot_has_memory_record(const JsonValue& snapshot, std::string_view collection,
                                              std::string_view root_kind, std::int64_t argument_index,
                                              std::string_view module, std::int64_t relative_address,
                                              std::int64_t byte_offset,
                                              std::initializer_list<std::int64_t> expected_bytes,
                                              std::optional<std::int64_t> call_ordinal = std::nullopt) {
    const auto* records_value = snapshot.find(collection);
    if (records_value == nullptr || !records_value->is_array())
        return false;
    for (const auto& record : records_value->array()) {
        const auto* path = record.find("path");
        if (path == nullptr || !path->is_object())
            continue;
        const auto* root = path->find("root");
        if (root == nullptr || !root->is_object())
            continue;
        const auto* steps = path->find("steps");
        if (steps == nullptr || !steps->is_array() || !steps->array().empty())
            continue;
        if (root->at("kind").string() != root_kind || root->at("argumentIndex").integer() != argument_index ||
            root->at("module").string() != module || root->at("relativeAddress").integer() != relative_address ||
            path->at("byteOffset").integer() != byte_offset)
            continue;
        // Mock-return roots are ordered by call ordinal independently of their callee argument index.
        if (call_ordinal && root->at("callOrdinal").integer() != *call_ordinal)
            continue;
        if (snapshot_bytes_equal(record.at("bytes"), expected_bytes))
            return true;
    }
    return false;
}

/// Finds one root-relative snapshot memory record without assuming its trace-observed bytes.
/// @param snapshot Snapshot JSON object containing the requested collection.
/// @param collection Snapshot memory collection such as `inputs` or `expectedOutputs`.
/// @param root_kind Stable root selector expected for the global or function argument.
/// @param module Module name carried by a module-global root, or empty for argument roots.
/// @param relative_address Module-relative root address, or zero for argument roots.
/// @param byte_offset Offset from the portable root to the recorded memory range.
/// @return The matching record owned by the snapshot, or null when the requested path is absent.
[[nodiscard]] const JsonValue* snapshot_memory_record(const JsonValue& snapshot, std::string_view collection,
                                                      std::string_view root_kind, std::string_view module,
                                                      std::int64_t relative_address, std::int64_t byte_offset) {
    const auto* records = snapshot.find(collection);
    if (records == nullptr || !records->is_array())
        return nullptr;
    for (const auto& record : records->array()) {
        const auto* path = record.find("path");
        if (path == nullptr || !path->is_object())
            continue;
        const auto* root = path->find("root");
        const auto* steps = path->find("steps");
        if (root == nullptr || !root->is_object() || steps == nullptr || !steps->is_array() || !steps->array().empty())
            continue;
        if (root->at("kind").string() == root_kind && root->at("module").string() == module &&
            root->at("relativeAddress").integer() == relative_address &&
            path->at("byteOffset").integer() == byte_offset)
            return std::addressof(record);
    }
    return nullptr;
}

/// Verifies that every captured input byte is preserved at its corresponding final path.
/// @param snapshot Snapshot JSON object containing entry inputs and final output records.
/// @return True when each input byte has an equal-valued output byte at the same portable address.
/// @throws std::exception When a snapshot record is malformed and required JSON members are absent or mistyped.
[[nodiscard]] bool snapshot_preserves_all_input_bytes(const JsonValue& snapshot) {
    const auto& inputs = snapshot.at("inputs").array();
    const auto& outputs = snapshot.at("expectedOutputs").array();
    if (inputs.empty())
        return false;
    for (const auto& input : inputs) {
        const auto& input_path = input.at("path");
        const auto& input_bytes = input.at("bytes").array();
        const auto input_start = static_cast<std::uint64_t>(input_path.at("byteOffset").integer());
        for (std::size_t index = 0U; index < input_bytes.size(); ++index) {
            // Guard the address addition because malformed offsets must not wrap into an apparent output match.
            if (index > (std::numeric_limits<std::uint64_t>::max)() - input_start)
                return false;
            const auto offset = input_start + index;
            bool matched_byte{};
            for (const auto& output : outputs) {
                const auto& output_path = output.at("path");
                // Provenance paths must match before values are compared; equal bytes at unrelated roots prove nothing.
                if (input_path.at("root").stringify() != output_path.at("root").stringify() ||
                    input_path.at("steps").stringify() != output_path.at("steps").stringify())
                    continue;
                const auto& output_bytes = output.at("bytes").array();
                const auto output_start = static_cast<std::uint64_t>(output_path.at("byteOffset").integer());
                if (offset < output_start || offset - output_start >= output_bytes.size())
                    continue;
                const auto output_index = static_cast<std::size_t>(offset - output_start);
                matched_byte = input_bytes[index].integer() == output_bytes[output_index].integer();
                if (matched_byte)
                    break;
            }
            if (!matched_byte)
                return false;
        }
    }
    return true;
}

/// Supplies the snapshot-selected helper identity to the compiled local reimplementation without a fixed fixture RVA.
thread_local std::uint64_t snapshot_eight_argument_callee_rva{};

/// Names the captured module-global slot selected by the current callback snapshot.
thread_local std::uint64_t snapshot_callback_slot_rva{};
/// Keeps the module name alive while lazy data references resolve callback slots in one snapshot run.
thread_local std::wstring snapshot_callback_module;

/// Keeps the target image identity alive while the update_entity reimplementation accesses engine_state.
thread_local std::wstring snapshot_update_entity_module;
/// Supplies the PDB-resolved engine_state RVA to the reimplementation without a fixture-layout constant.
thread_local std::uint64_t snapshot_engine_state_rva{};
/// Records the two slot addresses after snapshot materialization has replaced code pointers with thunks.
thread_local std::array<std::uintptr_t, 2> snapshot_update_entity_trampolines{};

/// Reimplements the eight-argument caller while replacing its direct helper with the ordered identity-checked mock.
/// @param first First positional scalar passed to the edited target.
/// @param second Second positional scalar passed to the edited target.
/// @param third Third positional scalar passed to the edited target.
/// @param fourth Fourth positional scalar passed to the edited target.
/// @param fifth Fifth positional scalar passed on the original stack.
/// @param sixth Sixth positional scalar passed on the original stack.
/// @param seventh Seventh positional scalar passed on the original stack.
/// @param eighth Eighth positional scalar passed on the original stack.
/// @return The mock result plus the edited target's post-call increment.
/// @throws std::runtime_error When the snapshot does not contain this normalized helper identity or argument list.
[[nodiscard]] unsigned int snapshot_eight_argument_reimplementation(unsigned int first, unsigned int second,
                                                                    unsigned int third, unsigned int fourth,
                                                                    unsigned int fifth, unsigned int sixth,
                                                                    unsigned int seventh, unsigned int eighth) {
    const auto helper = recode::patch::function_reference<decltype(&snapshot_eight_argument_reimplementation)>(
        recode::patch::TargetAddress::named_module(L"test_analyzers_integration.exe",
                                                   snapshot_eight_argument_callee_rva));
    return helper(first, second, third, fourth, fifth, sixth, seventh, eighth) + 1U;
}

/// Changes only the caller-owned post-mock addition to prove RPC-created stack-argument snapshots reject bad code.
/// @param first First positional scalar passed to the edited target.
/// @param second Second positional scalar passed to the edited target.
/// @param third Third positional scalar passed to the edited target.
/// @param fourth Fourth positional scalar passed to the edited target.
/// @param fifth Fifth positional scalar passed on the original stack.
/// @param sixth Sixth positional scalar passed on the original stack.
/// @param seventh Seventh positional scalar passed on the original stack.
/// @param eighth Eighth positional scalar passed on the original stack.
/// @return The mock result plus an intentionally incorrect increment of two.
/// @throws std::runtime_error When the snapshot does not contain this normalized helper identity or argument list.
[[nodiscard]] unsigned int snapshot_bad_eight_argument_reimplementation(unsigned int first, unsigned int second,
                                                                        unsigned int third, unsigned int fourth,
                                                                        unsigned int fifth, unsigned int sixth,
                                                                        unsigned int seventh, unsigned int eighth) {
    const auto helper = recode::patch::function_reference<decltype(&snapshot_eight_argument_reimplementation)>(
        recode::patch::TargetAddress::named_module(L"test_analyzers_integration.exe",
                                                   snapshot_eight_argument_callee_rva));
    return helper(first, second, third, fourth, fifth, sixth, seventh, eighth) + 2U;
}

/// Reimplements the indexed callback caller through the untouched C++ function-pointer call form.
/// @param index Original table selector retained in the target ABI; the snapshot already records its selected callee.
/// @param value Scalar argument forwarded to the recorded callback.
/// @return The callback result captured for this invocation.
/// @throws std::runtime_error If the relocated slot is absent or the dispatcher rejects its identity/arguments.
[[nodiscard]] unsigned int snapshot_indirect_callback_reimplementation(unsigned int index, unsigned int value) {
    static_cast<void>(index);
    using code = unsigned int(unsigned int);
    auto slot = recode::patch::data_reference<std::uintptr_t>(
        recode::patch::TargetAddress::named_module(snapshot_callback_module, snapshot_callback_slot_rva));
    return (**(code**)&slot)(value);
}

/// Deliberately changes the callback result so RPC-created snapshots reject an incorrect edited implementation.
/// @param index Original table selector, retained to keep the target function's ABI fingerprint.
/// @param value Scalar argument forwarded to the ordered indirect mock.
/// @return The recorded callback result with an intentional one-unit error.
/// @throws std::runtime_error If the isolated test unexpectedly evaluates the live callback body.
[[nodiscard]] unsigned int snapshot_bad_indirect_callback_reimplementation(unsigned int index, unsigned int value) {
    const auto callback_result = snapshot_indirect_callback_reimplementation(index, value);
    return callback_result + 1U;
}

/// Replays update_entity with its object pointer, tick value, virtual calls, and PDB-selected global reference intact.
/// @param param_1 Entity object whose first qword contains the captured virtual-function table pointer.
/// @param tick Integer forwarded unchanged to the first virtual update call.
/// @return The first mock's signed 32-bit result, matching the source function's `int` return ABI.
/// @throws std::runtime_error After returning when either trampoline dispatch rejects recorded identity or effects.
[[nodiscard]] std::int32_t snapshot_update_entity_reimplementation(std::int64_t* param_1, std::int32_t tick) {
    using UpdateFunction = std::int32_t (*)(std::int64_t*, std::int32_t);
    using KindFunction = const char* (*)(std::int64_t*);
    const auto table_address = static_cast<std::uintptr_t>(*param_1);
    const auto* table = reinterpret_cast<const std::uintptr_t*>(table_address);
    snapshot_update_entity_trampolines[0] = table[0];
    snapshot_update_entity_trampolines[1] = table[1];
    const auto update = reinterpret_cast<UpdateFunction>(table[0]);
    const auto kind = reinterpret_cast<KindFunction>(table[1]);
    const std::int32_t value = update(param_1, tick);
    const char* kind_name = kind(param_1);
    auto global = recode::patch::data_reference<std::int32_t>(
        recode::patch::TargetAddress::named_module(snapshot_update_entity_module, snapshot_engine_state_rva));
    global.get() = global.get() ^ static_cast<std::int32_t>(*kind_name);
    return value;
}

/// Resolves a function-pointer relocation back to its module-global RVA for direct-call test source.
/// @param snapshot Portable snapshot containing objects and function-pointer slot records.
/// @param function_pointer_index Zero-based relocation record selected for this invocation.
/// @return Module-relative RVA of the eight-byte code-pointer slot.
/// @throws std::runtime_error If the slot is not rooted directly in a module-global object.
[[nodiscard]] std::uint64_t snapshot_global_function_pointer_rva(const JsonValue& snapshot,
                                                                 std::size_t function_pointer_index) {
    const auto& relocation = snapshot.at("functionPointers").array().at(function_pointer_index);
    const auto source_object_id = relocation.at("sourceObjectId").integer();
    const auto source_offset = relocation.at("sourceOffset").integer();
    for (const auto& object : snapshot.at("objects").array()) {
        if (object.at("objectId").integer() != source_object_id)
            continue;
        for (const auto& alias : object.at("aliases").array()) {
            const auto& root = alias.at("root");
            if (root.at("kind").string() == "module_global" && alias.at("steps").array().empty())
                return static_cast<std::uint64_t>(root.at("relativeAddress").integer() +
                                                  alias.at("byteOffset").integer() + source_offset);
        }
    }
    throw std::runtime_error{"The callback function-pointer slot is not rooted at a module global."};
}

/// Copies the SDK source into an isolated generated project without following linked files outside the checkout.
/// @param source Repository-owned SDK source directory used by the native integration build.
/// @param destination SDK directory inside the temporary generated project.
/// @throws std::runtime_error When a source entry is a link or filesystem copying fails.
void copy_snapshot_test_sdk(const std::filesystem::path& source, const std::filesystem::path& destination) {
    std::error_code error;
    std::filesystem::create_directories(destination, error);
    if (error)
        throw std::runtime_error("Unable to create standalone SDK directory: " + error.message());
    for (std::filesystem::recursive_directory_iterator iterator{source, error}, end; !error && iterator != end;
         iterator.increment(error)) {
        const auto status = iterator->symlink_status(error);
        if (error)
            break;
        if (std::filesystem::is_symlink(status))
            throw std::runtime_error("Standalone SDK fixture refuses linked source entries.");
        const auto relative_path = iterator->path().lexically_relative(source);
        const auto destination_path = destination / relative_path;
        if (std::filesystem::is_directory(status)) {
            std::filesystem::create_directories(destination_path, error);
        } else if (std::filesystem::is_regular_file(status)) {
            std::filesystem::create_directories(destination_path.parent_path(), error);
            if (!error)
                static_cast<void>(std::filesystem::copy_file(iterator->path(), destination_path,
                                                             std::filesystem::copy_options::overwrite_existing, error));
        } else {
            throw std::runtime_error("Standalone SDK fixture contains an unsupported filesystem entry.");
        }
    }
    if (error)
        throw std::runtime_error("Unable to copy standalone SDK source: " + error.message());
}

/// Writes one complete generated-project file and turns partial output into an explicit test failure.
/// @param path Destination owned by the temporary RPC integration project.
/// @param contents Complete UTF-8 or ASCII file contents emitted by this test fixture.
/// @throws std::runtime_error When directory creation or file output fails.
void write_snapshot_test_file(const std::filesystem::path& path, std::string_view contents) {
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error)
        throw std::runtime_error("Unable to create generated snapshot fixture directory: " + error.message());
    std::ofstream output{path, std::ios::binary | std::ios::trunc};
    if (!output)
        throw std::runtime_error("Unable to open generated snapshot fixture file: " + path.string());
    output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    if (!output)
        throw std::runtime_error("Unable to finish generated snapshot fixture file: " + path.string());
}

/// Reads a bounded integration log so failed nested CMake runs include actionable tool output.
/// @param path Log file created by the standalone generated-project workflow.
/// @return Complete log text or a short explanation when the workflow could not create its log.
[[nodiscard]] std::string read_snapshot_test_log(const std::filesystem::path& path) {
    std::ifstream input{path, std::ios::binary};
    if (!input)
        return "The generated-project workflow did not create its diagnostic log.";
    return {std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
}

/// Parses every Content-Length framed JSON document and rejects truncated or extra bytes.
/// @param output Rendered output text to write or compare.
[[nodiscard]] std::vector<JsonValue> parse_framed_output(std::string_view output) {
    std::vector<JsonValue> messages;
    std::size_t cursor = 0;
    while (cursor < output.size()) {
        constexpr std::string_view prefix = "Content-Length: ";
        if (!output.substr(cursor).starts_with(prefix))
            throw std::runtime_error("RPC process emitted a non-framed stdout prefix");
        const auto header_end = output.find("\r\n\r\n", cursor);
        if (header_end == std::string_view::npos)
            throw std::runtime_error("RPC process emitted an incomplete frame header");
        const auto length_text = output.substr(cursor + prefix.size(), header_end - cursor - prefix.size());
        const auto length = std::stoull(std::string(length_text));
        const auto body_start = header_end + 4U;
        if (body_start + length > output.size())
            throw std::runtime_error("RPC process emitted a truncated frame body");
        messages.push_back(JsonValue::parse(output.substr(body_start, length)));
        cursor = body_start + length;
    }
    return messages;
}

/// Restores RPC-edited fixture state when an assertion exits an integration test early.
class SnapshotMutationRestore final {
public:
    /// Retains the cleanup action that restores the pre-test project state.
    /// @param action Callable that writes the saved type, prototype, or other source metadata back through RPC.
    explicit SnapshotMutationRestore(std::function<void()> action) : action_{std::move(action)} {}

    /// Restores the saved state and marks the GoogleTest case failed if cleanup cannot complete.
    ~SnapshotMutationRestore() noexcept {
        if (!action_)
            return;
        try {
            action_();
        } catch (const std::exception& error) {
            ADD_FAILURE() << "Unable to restore snapshot fixture state: " << error.what();
        } catch (...) {
            ADD_FAILURE() << "Unable to restore snapshot fixture state after an unknown error";
        }
    }

    /// Prohibits copying so fixture restoration runs exactly once at scope exit.
    SnapshotMutationRestore(const SnapshotMutationRestore&) = delete;

    /// Prohibits copying so fixture restoration runs exactly once at scope exit.
    SnapshotMutationRestore& operator=(const SnapshotMutationRestore&) = delete;

private:
    /// Callback that returns the shared RPC fixture to its pre-test state.
    std::function<void()> action_;
};

/// Builds an explicit eight-position Windows x64 prototype for stripped analyzer fixture exports.
/// @return RPC prototype metadata with eight unsigned 32-bit parameters and an unsigned 32-bit result.
[[nodiscard]] JsonValue make_eight_argument_snapshot_prototype() {
    JsonValue::Array parameters;
    parameters.reserve(8U);
    for (std::size_t ordinal = 0U; ordinal < 8U; ++ordinal) {
        const auto suffix = std::to_string(ordinal + 1U);
        parameters.push_back(object({{"id", "snapshot.parameter." + std::to_string(ordinal)},
                                     {"name", "argument_" + suffix},
                                     {"typeId", "type.uint4"},
                                     {"ordinal", static_cast<std::int64_t>(ordinal)}}));
    }
    return object({{"returnTypeId", "type.uint4"},
                   {"callingConvention", "unknown"},
                   {"compilerSpecId", "windows"},
                   {"varargs", false},
                   {"noReturn", false},
                   {"inline", false},
                   {"thisCall", false},
                   {"parameters", JsonValue{std::move(parameters)}}});
}

/// Verifies the reusable fixture resolver classifies procedure, global-data, and internal static-data names separately.
TEST(PdbSymbolResolver, ResolvesFixtureFunctionsAndGlobalsByPdbName) {
    const PdbSymbolResolver fixture_symbols{std::filesystem::path{RECODE_RUNTIME_RPC_SNAPSHOT_FIXTURE_PATH}};
    const std::array<std::string_view, 21> function_names{
        "demangle_fixture::Calculator::add", "engine::Entity::~Entity", "engine::Asset::size",
        "engine::ScriptAsset::size", "engine::Entity::update", "callback_mask", "abort_path_two",
        "mutual_alpha", "update_entity", "snapshot_kernel_api", "qsort", "snapshot_compare_ints", "snapshot_static_qsort",
        "snapshot_nested_leaf", "snapshot_nested_control_flow", "snapshot_pointer_retarget",
        "snapshot_kernel_filetime", "snapshot_kernel_api_tail", "snapshot_kernel_heap_graph_publish",
        "snapshot_global_write_helper",
        "snapshot_global_write_caller",
    };
    for (const auto function_name : function_names)
        EXPECT_GT(fixture_symbols.function_rva(function_name), 0U) << function_name;
    EXPECT_GT(fixture_symbols.function_rva("mutual_beta"), 0U);
    EXPECT_GT(fixture_symbols.global_rva("engine_selector"), 0U);
    EXPECT_GT(fixture_symbols.global_rva("engine_state"), 0U);
    EXPECT_GT(fixture_symbols.global_rva("snapshot_output_only_global"), 0U);
    EXPECT_GT(fixture_symbols.global_rva("snapshot_heap_graph_published"), 0U);
    EXPECT_GT(fixture_symbols.data_rva("engine_static_cache"), 0U);
    EXPECT_THROW(static_cast<void>(fixture_symbols.function_rva("engine_state")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(fixture_symbols.global_rva("update_entity")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(fixture_symbols.global_rva("engine_static_cache")), std::runtime_error);

    // Keep exact root-PDB recovery grounded in the completed aggregate definition, not its earlier forward record.
    auto fixture_pdb_path = std::filesystem::path{RECODE_RUNTIME_RPC_SNAPSHOT_FIXTURE_PATH};
    fixture_pdb_path.replace_extension(".pdb");
    const auto parsed = recode::pdb::universal::PdbReader::parse(fixture_pdb_path);
    ASSERT_TRUE(parsed) << parsed.error().message;
    const auto filetime = std::ranges::find_if(parsed->symbols, [](const auto& symbol) {
        return symbol.name == "snapshot_kernel_filetime" && symbol.function;
    });
    ASSERT_NE(filetime, parsed->symbols.end());
    const auto filetime_abi = parsed->procedure_abi_signature(filetime->type_index);
    ASSERT_TRUE(filetime_abi);
    ASSERT_EQ(filetime_abi->parameter_types.size(), 1U);
    EXPECT_EQ(filetime_abi->parameter_types.front(), "SnapshotFileTime *");
    EXPECT_NE(std::ranges::find_if(parsed->types, [](const auto& type) {
                  return type.name == "SnapshotFileTime" && type.kind == "struct" && type.size == 8U;
              }),
              parsed->types.end());
}

/// Verifies runtime RPC preserves the unknown eight-byte first argument even though its recovered prototype has no
/// explicit register-storage metadata for the Windows x64 snapshot proof to consume.
TEST_F(BackendServiceIntegrationTest, SnapshotTargetMetadataRetainsUndefinedEightAbiWidth) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_pdb_name("demangle_fixture::Calculator::add");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_EQ(function.at("name").string(), "add");
    const auto& parameters = function.at("prototype").at("parameters").array();
    ASSERT_EQ(parameters.size(), 3U);
    EXPECT_EQ(parameters[0].at("displayType").string(), "undefined8");
    EXPECT_EQ(parameters[0].at("typeId").string(), "type.undefined8");
    EXPECT_EQ(parameters[0].at("ordinal").integer(), 0);
    EXPECT_EQ(parameters[0].find("storage"), nullptr);
    EXPECT_EQ(parameters[1].at("displayType").string(), "int4");
    EXPECT_EQ(parameters[2].at("displayType").string(), "int4");
    EXPECT_EQ(parameters[1].find("storage"), nullptr);
    EXPECT_EQ(parameters[2].find("storage"), nullptr);

    const auto unknown_type = find_type_summary(service().handle("types/get", object({})), "type.undefined8");
    EXPECT_EQ(unknown_type.at("kind").string(), "unknown");
    EXPECT_EQ(unknown_type.at("size").integer(), 8);
}

/// Verifies the `snapshot_pointer_retarget` pointer local accepts the requested signed eight-byte type through RPC.
/// Closing the temporary project afterward drops the process-local override so neighboring integration cases start
/// from the fixture's original type state.
TEST_F(BackendServiceIntegrationTest, SnapshotLocalTypeAssignmentAcceptsInt8ForPointerLocal) {
    const std::array<std::string_view, 1> target_functions{"snapshot_pointer_retarget"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(target_functions)) << analysis_error_;
    const auto function_id = function_id_for_pdb_name("snapshot_pointer_retarget");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto function_entry = std::stoull(function.at("entry").string(), nullptr, 0);
    const auto source_name = std::format("FUN_{:X}", function_entry);
    const auto source_path =
        (project_root_ / "recode" / "functions" / source_name / (source_name + ".cpp")).string();
    const auto initial_source = service().handle("decompiler/get", object({{"functionId", function_id}}));
    ASSERT_NE(initial_source.at("source").string().find("piVar1"), std::string::npos)
        << initial_source.at("source").string();
    const auto initial_map = service().handle("source/map", object({{"documentPath", source_path}}));
    const auto local_type = std::ranges::find_if(initial_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "local" && entry.at("name").string() == "piVar1" &&
               entry.find("editTarget") != nullptr && entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(local_type, initial_map.at("entries").array().end()) << initial_map.stringify();
    const auto local_id = local_type->at("entityId").string();
    // This fixture regression must cover the mapped unique-space identity that the original RPC path rejected.
    ASSERT_NE(local_id.find(".mapped.unique."), std::string::npos) << local_id;
    SnapshotMutationRestore close_project{[] {
        const auto closed = BackendServiceIntegrationTest::service().handle("project/close", object({}));
        if (closed.at("state").string() != "closed")
            throw std::runtime_error("The isolated local-type fixture project did not close cleanly");
    }};

    // This mapped unique-space HighSymbol carries first-use scope, so signed `int8` must flow through native storage
    // recovery and source regeneration instead of being mistaken for a dynamic-only temporary.
    JsonValue retyped;
    try {
        retyped = service().handle("source/setSymbolType",
                                   object({{"symbolId", local_id},
                                           {"typeId", "type.int8"},
                                           {"ownerTypeId", function_id},
                                           {"targetKind", "local"}}));
    } catch (const std::exception& error) {
        FAIL() << "Assigning int8 to snapshot_pointer_retarget::piVar1 through RPC failed: " << error.what();
    }
    EXPECT_EQ(retyped.at("entityId").string(), local_id) << retyped.stringify();
    const auto typed_source = service().handle("decompiler/get", object({{"functionId", function_id}}));
    const auto typed_high_pcode = service().handle("highPcode/get", object({{"functionId", function_id}}));
    EXPECT_NE(typed_source.at("source").string().find("int8 piVar1;"), std::string::npos)
        << typed_source.at("source").string();
    EXPECT_EQ(typed_source.at("source").string().find("int4* piVar1;"), std::string::npos)
        << typed_source.at("source").string();
    // The native type lock must restore the LOAD's pointer type at the dereference, rather than leaving an invalid
    // integer dereference after the local itself has been selected as int8.
    EXPECT_NE(typed_source.at("source").string().find("*(int4 *)piVar1"), std::string::npos)
        << typed_source.at("source").string() << typed_high_pcode.stringify();
    EXPECT_EQ(typed_source.at("source").string().find("*piVar1"), std::string::npos)
        << typed_source.at("source").string() << typed_high_pcode.stringify();
}

/// Replays a real indirect function-pointer call through RPC and checks that each TTD destination becomes a stable
/// same-image mock identity rather than a serialized function-pointer value.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationResolvesIndirectCallbackDestinationPerInvocation) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    const std::array<std::string_view, 4> callback_functions{
        "invoke_callback", "callback_add", "callback_rotate", "callback_mask"};
    // Import only the callback ABI records; these snapshot cases do not need whole-image CRT analysis.
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(callback_functions)) << analysis_error_;
    const auto recorded_trace_value = snapshot_ttd_fixture_trace_path();
    ASSERT_TRUE(std::filesystem::is_regular_file(recorded_trace_value)) << recorded_trace_value.string();

    const auto function_id = function_id_for_export("invoke_callback");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto original_prototype = function.at("prototype");
    SnapshotMutationRestore restore_prototype{[function_id, original_prototype] {
        static_cast<void>(BackendServiceIntegrationTest::service().handle(
            "function/prototype/set", object({{"functionId", function_id}, {"prototype", original_prototype}})));
    }};
    // The optimized body ends in a terminal indirect JMP, so supply the original public RAX/register ABI explicitly.
    const JsonValue::Array callback_parameters{
        object({{"id", "snapshot.parameter.0"},
                {"name", "index"},
                {"typeId", "type.uint4"},
                {"ordinal", std::int64_t{0}}}),
        object({{"id", "snapshot.parameter.1"},
                {"name", "value"},
                {"typeId", "type.uint4"},
                {"ordinal", std::int64_t{1}}}),
    };
    const auto callback_prototype = object({{"returnTypeId", "type.uint4"},
                                            {"callingConvention", "unknown"},
                                            {"compilerSpecId", "windows"},
                                            {"varargs", false},
                                            {"noReturn", false},
                                            {"inline", false},
                                            {"thisCall", false},
                                            {"parameters", JsonValue{callback_parameters}}});
    static_cast<void>(service().handle("function/prototype/set",
                                       object({{"functionId", function_id}, {"prototype", callback_prototype}})));
    const auto configured_function = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_EQ(configured_function.at("prototype").at("returnTypeId").string(), "type.uint4")
        << configured_function.stringify();
    ASSERT_EQ(configured_function.at("prototype").at("parameters").array().size(), 2U)
        << configured_function.stringify();
    const auto preferred_image_base = std::stoull(
        service().handle("workspace/load", object({})).at("image").at("preferredImageBase").string(), nullptr, 0);
    const auto callback_relative_entry = [&](std::string_view export_name) {
        const auto callback_id = function_id_for_export(export_name);
        const auto callback_function = service().handle("function/get", object({{"functionId", callback_id}}));
        const auto callback_entry = std::stoull(callback_function.at("entry").string(), nullptr, 0);
        EXPECT_GE(callback_entry, preferred_image_base) << callback_function.stringify();
        return callback_entry - preferred_image_base;
    };
    const std::array<std::uint64_t, 4> callback_table_rvas{
        callback_relative_entry("callback_add"), callback_relative_entry("callback_rotate"),
        callback_relative_entry("callback_mask"), callback_relative_entry("callback_add")};

    // Snapshot RPC accepts only traces registered to this project, so use a copy owned by the fixture project.
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(recorded_trace_value, project_trace,
                               std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();

    const auto function_test_directory = test_directory_for_function(function_id);
    std::filesystem::create_directories(function_test_directory, error);
    ASSERT_FALSE(error) << error.message();
    JsonValue result;
    try {
        result = service().handle("traceTestSnapshot/create",
                                  object({{"tracePath", project_trace.string()}, {"functionId", function_id}}));
    } catch (const std::exception& error_exception) {
        FAIL() << "traceTestSnapshot/create for invoke_callback threw: " << error_exception.what();
    }
    ASSERT_EQ(result.at("targets").array().size(), 1U) << result.stringify();
    const auto& target = result.at("targets").array().front();
    ASSERT_EQ(target.at("status").string(), "created") << target.at("diagnostics").stringify();
    ASSERT_GT(target.at("invocationsScanned").integer(), 0) << target.stringify();
    ASSERT_EQ(target.at("snapshotsCreated").integer(), target.at("invocationsScanned").integer()) << target.stringify();

    /// Decodes a four-byte little-endian Windows x64 integer argument or return value.
    /// @param encoded_bytes Snapshot bytes to decode; the caller checks the required four-byte width.
    /// @return The unsigned 32-bit value represented by the little-endian byte sequence.
    const auto read_u32 = [](const JsonValue& encoded_bytes) {
        const auto& bytes = encoded_bytes.array();
        return static_cast<std::uint32_t>(bytes[0].integer()) | (static_cast<std::uint32_t>(bytes[1].integer()) << 8U) |
               (static_cast<std::uint32_t>(bytes[2].integer()) << 16U) |
               (static_cast<std::uint32_t>(bytes[3].integer()) << 24U);
    };
    // The fixture table contains add, rotate, mask, and add; verify every observed index selects its exact target.
    const std::array<std::uint32_t (*)(std::uint32_t), 4> callback_result_functions{
        [](std::uint32_t value) { return value + 0x11U; },
        [](std::uint32_t value) { return (value << 3U) | (value >> 29U); },
        [](std::uint32_t value) { return (value ^ 0xa5a5a5a5U) & 0x00ffffffU; },
        [](std::uint32_t value) { return value + 0x11U; },
    };
    std::set<std::uint64_t> observed_callees;
    std::array<bool, 4> observed_table_indices{};
    std::optional<recode::patch::SnapshotFunctionIdentity> snapshot_identity;
    std::string snapshot_prototype_fingerprint;
    std::vector<std::filesystem::path> callback_snapshot_files;
    for (const auto& snapshot_file : target.at("snapshotFiles").array()) {
        auto snapshot_path = std::filesystem::path{snapshot_file.string()};
        if (!snapshot_path.is_absolute())
            snapshot_path = function_test_directory / "snapshots" / snapshot_path;
        std::ifstream snapshot_stream{snapshot_path, std::ios::binary};
        ASSERT_TRUE(snapshot_stream.good()) << snapshot_path.string();
        const std::string snapshot_text{std::istreambuf_iterator<char>{snapshot_stream},
                                        std::istreambuf_iterator<char>{}};
        const auto snapshot = JsonValue::parse(snapshot_text);
        EXPECT_TRUE(snapshot.at("inputs").array().empty()) << snapshot.stringify();
        ASSERT_EQ(snapshot.at("functionPointers").array().size(), 1U) << snapshot.stringify();
        ASSERT_EQ(snapshot.at("mockCalls").array().size(), 1U) << snapshot.stringify();
        const auto& mock = snapshot.at("mockCalls").array().front();
        ASSERT_EQ(mock.at("callee").at("module").string(), fixture_path_.filename().string()) << snapshot.stringify();
        const auto& target_arguments = snapshot.at("arguments").array();
        ASSERT_EQ(target_arguments.size(), 2U) << snapshot.stringify();
        ASSERT_EQ(target_arguments[0].at("bytes").array().size(), 4U) << snapshot.stringify();
        ASSERT_EQ(target_arguments[1].at("bytes").array().size(), 4U) << snapshot.stringify();
        const auto index = read_u32(target_arguments[0].at("bytes"));
        const auto value = read_u32(target_arguments[1].at("bytes"));
        const auto table_index = static_cast<std::size_t>(index & 3U);
        observed_table_indices[table_index] = true;
        const auto observed_callee = static_cast<std::uint64_t>(mock.at("callee").at("relativeEntry").integer());
        EXPECT_EQ(observed_callee, callback_table_rvas[table_index]) << snapshot.stringify();
        observed_callees.insert(observed_callee);
        ASSERT_EQ(mock.at("arguments").array().size(), 1U) << snapshot.stringify();
        ASSERT_EQ(mock.at("arguments").array()[0].at("bytes").array().size(), 4U) << snapshot.stringify();
        EXPECT_EQ(read_u32(mock.at("arguments").array()[0].at("bytes")), value) << snapshot.stringify();
        ASSERT_EQ(mock.at("result").at("kind").string(), "scalar") << snapshot.stringify();
        ASSERT_EQ(mock.at("result").at("bytes").array().size(), 4U) << snapshot.stringify();
        ASSERT_EQ(snapshot.at("expectedReturn").at("bytes").array().size(), 4U) << snapshot.stringify();

        const auto expected_callback_result = callback_result_functions[table_index](value);
        EXPECT_EQ(read_u32(mock.at("result").at("bytes")), expected_callback_result) << snapshot.stringify();
        EXPECT_EQ(read_u32(snapshot.at("expectedReturn").at("bytes")), expected_callback_result)
            << snapshot.stringify();

        // Retain the generated runner's shared identity contract after checking every RPC-produced invocation file.
        if (!snapshot_identity) {
            snapshot_identity = recode::patch::SnapshotFunctionIdentity{
                .module = snapshot.at("targetFunction").at("module").string(),
                .relative_entry =
                    static_cast<std::uint64_t>(snapshot.at("targetFunction").at("relativeEntry").integer()),
            };
            snapshot_prototype_fingerprint = snapshot.at("abi").at("prototypeFingerprint").string();
        }
        callback_snapshot_files.push_back(snapshot_path);
    }
    EXPECT_TRUE(std::ranges::all_of(observed_table_indices, [](bool observed) { return observed; }));
    EXPECT_EQ(observed_callees.size(), 3U);

    ASSERT_TRUE(snapshot_identity);
    EXPECT_EQ(callback_snapshot_files.size(), static_cast<std::size_t>(target.at("snapshotsCreated").integer()));
    for (const auto& snapshot_path : callback_snapshot_files) {
        std::ifstream snapshot_stream{snapshot_path, std::ios::binary};
        ASSERT_TRUE(snapshot_stream.good()) << snapshot_path.string();
        const std::string snapshot_text{std::istreambuf_iterator<char>{snapshot_stream},
                                        std::istreambuf_iterator<char>{}};
        const auto snapshot = JsonValue::parse(snapshot_text);
        snapshot_callback_module = std::filesystem::path{snapshot.at("targetFunction").at("module").string()}.wstring();
        snapshot_callback_slot_rva = snapshot_global_function_pointer_rva(snapshot, 0U);
        const auto expected_return = read_u32(snapshot.at("expectedReturn").at("bytes"));
        auto runtime =
            recode::patch::SnapshotTestRuntime::open(snapshot_path, *snapshot_identity, snapshot_prototype_fingerprint);
        EXPECT_EQ(runtime->run(&snapshot_indirect_callback_reimplementation), expected_return) << snapshot.stringify();

        // The same relocated slot must reject edited callback behavior instead of repairing its result.
        auto wrong_runtime =
            recode::patch::SnapshotTestRuntime::open(snapshot_path, *snapshot_identity, snapshot_prototype_fingerprint);
        EXPECT_THROW(static_cast<void>(wrong_runtime->run(&snapshot_bad_indirect_callback_reimplementation)),
                     std::runtime_error)
            << snapshot.stringify();
    }
#endif
}

/// Mines the report inventory against the checked-in TTD trace so later batch snapshot coverage uses only executed entries.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationNativeReportCatalogContainsFiftyTraceExecutedFunctions) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    const auto report_directory = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} /
                                  "tests/integration/reports/native-function-report-generation";
    const auto targets = native_report_trace_targets(report_directory, preferred_image_base());
    ASSERT_EQ(targets.size(), 356U) << report_directory.string();
    std::vector<recode::core::TraceFunction> catalog;
    catalog.reserve(targets.size());
    const auto module = fixture_path_.filename().string();
    for (const auto& target : targets)
        catalog.push_back({module, target.relative_entry, target.name});

    // Reuse the production bulk TTD entry miner so the test proves execution from trace data, not report presence.
    const auto analyzer = recode::services::debugger::win_ttd::analysis::create_win_ttd_function_call_analyzer();
    ASSERT_TRUE(analyzer) << analyzer.error().message;
    const auto analysis = (*analyzer)->analyze(
        recode::core::TraceAnalysisRequest{snapshot_ttd_fixture_trace_path(), std::move(catalog)}, {})
                              .get();
    ASSERT_TRUE(analysis) << analysis.error().message;
    ASSERT_GE(analysis->functions.size(), 50U) << "The checked-in TTD trace must execute at least 50 report targets";

    // These checked-in report RVAs are known to have complete, hermetic trace invocations; qsort adds two ABI cases.
    constexpr std::array<std::uint64_t, 50> selected_report_entries{
        0x1000U, 0x1020U, 0x1040U, 0x1060U, 0x1070U, 0x1090U, 0x10B0U, 0x10E0U, 0x10F0U, 0x1100U,
        0x1120U, 0x1130U, 0x1180U, 0x11B0U, 0x1260U, 0x12B0U, 0x1320U, 0x1360U, 0x1390U, 0x13C0U,
        0x14B0U, 0x14D0U, 0x1500U, 0x1550U, 0x15C0U, 0x15D0U, 0x15F0U, 0x1610U, 0x1630U, 0x16D0U,
        0x1720U, 0x1840U, 0x1BD0U, 0x1BF0U, 0x1E90U, 0x1EB0U, 0x1FD0U, 0x1FE0U, 0x2070U, 0x2080U,
        0x20D0U, 0x20E0U, 0x20F0U, 0x2100U, 0x2120U, 0x2140U, 0x2160U, 0x2190U, 0x5040U, 0xB440U,
    };
    std::vector<NativeReportTraceTarget> selected_targets;
    selected_targets.reserve(50U);
    for (const auto relative_entry : selected_report_entries) {
        const auto target = std::ranges::find(targets, relative_entry, &NativeReportTraceTarget::relative_entry);
        ASSERT_NE(target, targets.end()) << "Missing native report RVA 0x" << std::hex << relative_entry;
        const auto call = std::ranges::find_if(analysis->functions, [&](const auto& value) {
            return value.function.relative_entry == relative_entry;
        });
        ASSERT_NE(call, analysis->functions.end()) << target->name << " has no entry in the TTD trace";
        selected_targets.push_back(*target);
    }
    ASSERT_EQ(selected_targets.size(), 50U);

    std::string function_rvas;
    for (const auto& target : selected_targets) {
        if (!function_rvas.empty())
            function_rvas.push_back(';');
        function_rvas += std::format("0x{:X}", target.relative_entry);
        const auto call = std::ranges::find_if(analysis->functions, [&](const auto& value) {
            return value.function.relative_entry == target.relative_entry;
        });
        ASSERT_NE(call, analysis->functions.end());
        std::cout << "snapshot_target=" << target.name << " rva=0x" << std::hex << target.relative_entry << std::dec
                  << " trace_calls=" << call->call_count << '\n';
    }

    // Analyze only the selected roots so nested CRT helpers retain opaque mock boundaries unless directly tested.
    auto pdb_path = fixture_path_;
    pdb_path.replace_extension(".pdb");
    const auto project_analysis = start_analysis_when_idle(
        object({{"analyzerIds", JsonValue{JsonValue::Array{JsonValue{"pdb-universal"}}}},
                {"settings", object({{"pdb-universal", object({{"pdbPath", pdb_path.string()},
                                                                 {"functionRvas", function_rvas}})}})}}));
    ASSERT_EQ(project_analysis.at("status").string(), "completed") << project_analysis.stringify();

    std::vector<std::pair<std::string, JsonValue>> original_prototypes;
    SnapshotMutationRestore restore_prototypes{[&original_prototypes] {
        for (const auto& [function_id, prototype] : original_prototypes)
            static_cast<void>(BackendServiceIntegrationTest::service().handle(
                "function/prototype/set", object({{"functionId", function_id}, {"prototype", prototype}})));
    }};
    // The report preserves PDB-derived storage, but these compiled functions need source widths to prove pointer roots.
    const auto remember_prototype = [&](std::string_view source_name, JsonValue prototype) {
        const auto function_id = function_id_for_pdb_name(source_name);
        const auto function = service().handle("function/get", object({{"functionId", function_id}}));
        auto restorable = function.at("prototype");
        auto parameters = restorable.at("parameters").array();
        for (std::size_t ordinal = 0U; ordinal < parameters.size(); ++ordinal)
            parameters[ordinal].object()["name"] = "snapshot_parameter_" + std::to_string(ordinal);
        restorable.object()["parameters"] = JsonValue{std::move(parameters)};
        original_prototypes.emplace_back(function_id, std::move(restorable));
        static_cast<void>(service().handle(
            "function/prototype/set", object({{"functionId", function_id}, {"prototype", std::move(prototype)}})));
    };
    const JsonValue::Array qsort_parameters{
        object({{"id", "snapshot.qsort.values"}, {"name", "values"},
                {"typeId", "type.integration.int_pointer"}, {"ordinal", std::int64_t{0}}}),
        object({{"id", "snapshot.qsort.count"}, {"name", "count"}, {"typeId", "type.uint4"},
                {"ordinal", std::int64_t{1}}}),
        object({{"id", "snapshot.qsort.selected_index"}, {"name", "selected_index"},
                {"typeId", "type.uint4"}, {"ordinal", std::int64_t{2}}}),
    };
    remember_prototype("snapshot_static_qsort",
                       object({{"returnTypeId", "type.int4"}, {"callingConvention", "unknown"},
                               {"compilerSpecId", "windows"}, {"varargs", false}, {"noReturn", false},
                               {"inline", false}, {"thisCall", false}, {"parameters", JsonValue{qsort_parameters}}}));
    const JsonValue::Array comparator_parameters{
        object({{"id", "snapshot.compare.left"}, {"name", "left"},
                {"typeId", "type.integration.int_pointer"}, {"ordinal", std::int64_t{0}}}),
        object({{"id", "snapshot.compare.right"}, {"name", "right"},
                {"typeId", "type.integration.int_pointer"}, {"ordinal", std::int64_t{1}}}),
    };
    remember_prototype("snapshot_compare_ints",
                       object({{"returnTypeId", "type.int4"}, {"callingConvention", "unknown"},
                               {"compilerSpecId", "windows"}, {"varargs", false}, {"noReturn", false},
                               {"inline", false}, {"thisCall", false},
                               {"parameters", JsonValue{comparator_parameters}}}));

    std::vector<std::filesystem::path> snapshot_directories_to_remove;
    SnapshotMutationRestore remove_snapshot_outputs{[&snapshot_directories_to_remove] {
        std::error_code cleanup_error;
        for (const auto& directory : snapshot_directories_to_remove) {
            std::filesystem::remove_all(directory, cleanup_error);
            if (cleanup_error)
                throw std::runtime_error("Unable to remove temporary snapshot outputs: " + cleanup_error.message());
        }
    }};

    const auto recorded_trace = snapshot_ttd_fixture_trace_path();
    ASSERT_TRUE(std::filesystem::is_regular_file(recorded_trace)) << recorded_trace.string();
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code filesystem_error;
    std::filesystem::create_directories(trace_directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    const auto project_trace = trace_directory / recorded_trace.filename();
    std::filesystem::copy_file(recorded_trace, project_trace, std::filesystem::copy_options::overwrite_existing,
                               filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    JsonValue::Array function_ids;
    std::map<std::string, NativeReportTraceTarget, std::less<>> targets_by_id;
    const auto image_base = preferred_image_base();
    for (const auto& target : selected_targets) {
        const auto function_id = function_id_at_entry(std::format("0x{:X}", image_base + target.relative_entry));
        const auto function = service().handle("function/get", object({{"functionId", function_id}}));
        ASSERT_EQ(std::stoull(function.at("entry").string(), nullptr, 0), image_base + target.relative_entry)
            << function.stringify();
        const auto test_directory = test_directory_for_function(function_id);
        std::filesystem::create_directories(test_directory, filesystem_error);
        ASSERT_FALSE(filesystem_error) << filesystem_error.message();
        const auto snapshot_directory = test_directory / "snapshots";
        snapshot_directories_to_remove.push_back(snapshot_directory);
        std::filesystem::remove_all(snapshot_directory, filesystem_error);
        ASSERT_FALSE(filesystem_error) << filesystem_error.message();
        function_ids.emplace_back(function_id);
        targets_by_id.emplace(function_id, target);
    }

    // The per-target limit bounds output size while checking every trace-executed report candidate in one replay.
    const auto result = service().handle(
        "traceTestSnapshot/create",
        object({{"tracePath", project_trace.string()}, {"functionIds", JsonValue{std::move(function_ids)}},
                {"limit", std::int64_t{1}}}));
    ASSERT_EQ(result.at("targets").array().size(), selected_targets.size()) << result.stringify();
    std::size_t validated_snapshot_count{};
    for (const auto& [function_id, target_identity] : targets_by_id) {
        const auto target_result = std::ranges::find_if(result.at("targets").array(), [&](const JsonValue& value) {
            return value.at("functionId").string() == function_id;
        });
        ASSERT_NE(target_result, result.at("targets").array().end()) << function_id << result.stringify();
        if (target_result->at("status").string() != "created") {
            // TTD may show an entry while proof still rejects that invocation; retain its bounded reason for review.
            std::cout << "snapshot_candidate_skipped=" << target_identity.name
                      << " status=" << target_result->at("status").string()
                      << " diagnostics=" << target_result->at("diagnostics").stringify() << '\n';
            continue;
        }
        ASSERT_EQ(target_result->at("invocationsScanned").integer(), 1) << target_result->stringify();
        ASSERT_EQ(target_result->at("snapshotsCreated").integer(), 1) << target_result->stringify();
        ASSERT_EQ(target_result->at("snapshotFiles").array().size(), 1U) << target_result->stringify();

        auto snapshot_path = std::filesystem::path{target_result->at("snapshotFiles").array().front().string()};
        if (!snapshot_path.is_absolute())
            snapshot_path = test_directory_for_function(function_id) / "snapshots" / snapshot_path;
        std::ifstream snapshot_stream{snapshot_path, std::ios::binary};
        ASSERT_TRUE(snapshot_stream.good()) << snapshot_path.string();
        const std::string snapshot_text{std::istreambuf_iterator<char>{snapshot_stream},
                                        std::istreambuf_iterator<char>{}};
        const auto snapshot = JsonValue::parse(snapshot_text);
        ASSERT_EQ(snapshot.at("schemaVersion").at("major").integer(), 1) << snapshot_path.string();
        ASSERT_EQ(snapshot.at("targetFunction").at("module").string(), module) << snapshot.stringify();
        ASSERT_EQ(static_cast<std::uint64_t>(snapshot.at("targetFunction").at("relativeEntry").integer()),
                  target_identity.relative_entry)
            << snapshot.stringify();
        ASSERT_EQ(snapshot.at("invocation").at("completion").string(), "normal_return") << snapshot.stringify();
        ASSERT_TRUE(snapshot.at("invocation").at("hermetic").boolean()) << snapshot.stringify();
        ASSERT_TRUE(snapshot.at("diagnostics").array().empty()) << snapshot.stringify();
        ASSERT_TRUE(snapshot.at("arguments").is_array()) << snapshot.stringify();
        ASSERT_TRUE(snapshot.at("inputs").is_array()) << snapshot.stringify();
        ASSERT_TRUE(snapshot.at("mockCalls").is_array()) << snapshot.stringify();
        ASSERT_TRUE(snapshot.at("expectedOutputs").is_array()) << snapshot.stringify();
        ++validated_snapshot_count;
        std::cout << "snapshot_validated=" << target_identity.name << " rva=0x" << std::hex
                  << target_identity.relative_entry << std::dec << " file_bytes=" << snapshot_text.size() << '\n';
    }
    EXPECT_GE(validated_snapshot_count, 50U)
        << "Fewer than 50 distinct native report targets produced complete snapshots; inspect skipped-candidate reasons above";
#endif
}

/// Replays a conditional early-return target whose other exit is an argument-transforming direct tail JMP.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationSupportsDirectTailJmpAfterAnEarlyReturn) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    const std::array<std::string_view, 2> tail_functions{"update_entity_pointer", "update_entity"};
    // The test needs only the caller and tail-callee ABIs, avoiding an unrelated full static-CRT analysis pass.
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(tail_functions)) << analysis_error_;
    const auto recorded_trace_value = snapshot_ttd_fixture_trace_path();
    ASSERT_TRUE(std::filesystem::is_regular_file(recorded_trace_value)) << recorded_trace_value.string();

    const PdbSymbolResolver fixture_symbols{fixture_path_};
    const auto target_function_id = function_id_for_export("update_entity_pointer");
    const auto target_function = service().handle("function/get", object({{"functionId", target_function_id}}));
    const auto callee_function_id = function_id_for_export("update_entity");
    const auto callee_function = service().handle("function/get", object({{"functionId", callee_function_id}}));
    const auto original_target_prototype = target_function.at("prototype");
    const auto original_callee_prototype = callee_function.at("prototype");
    // The analyzer may render an implicit reference as `*param_1`; keep its recovered ABI fields but restore valid names.
    auto restorable_callee_prototype = original_callee_prototype;
    auto restorable_callee_parameters = restorable_callee_prototype.at("parameters").array();
    for (std::size_t ordinal = 0U; ordinal < restorable_callee_parameters.size(); ++ordinal)
        restorable_callee_parameters[ordinal].object()["name"] = "snapshot_parameter_" + std::to_string(ordinal);
    restorable_callee_prototype.object()["parameters"] = JsonValue{std::move(restorable_callee_parameters)};
    const JsonValue::Array entity_tick_parameters{
        object({{"id", "snapshot.parameter.0"},
                {"name", "entity"},
                {"typeId", "type.integration.entity_pointer"},
                {"ordinal", std::int64_t{0}}}),
        object({{"id", "snapshot.parameter.1"},
                {"name", "tick"},
                {"typeId", "type.int4"},
                {"ordinal", std::int64_t{1}}}),
    };
    const auto entity_tick_prototype = object({{"returnTypeId", "type.int4"},
                                               {"callingConvention", "unknown"},
                                               {"compilerSpecId", "windows"},
                                               {"varargs", false},
                                               {"noReturn", false},
                                               {"inline", false},
                                               {"thisCall", false},
                                               {"parameters", JsonValue{entity_tick_parameters}}});
    // The PE fixture returns int from both functions; use that same explicit source ABI so the tail-JMP test does not
    // compare the callee's incomplete width-only prototype with the caller's unrelated eight-byte default.
    SnapshotMutationRestore restore_prototypes{
        [target_function_id, callee_function_id, original_target_prototype, restorable_callee_prototype] {
            static_cast<void>(BackendServiceIntegrationTest::service().handle(
                "function/prototype/set",
                object({{"functionId", target_function_id}, {"prototype", original_target_prototype}})));
            static_cast<void>(BackendServiceIntegrationTest::service().handle(
                "function/prototype/set",
                object({{"functionId", callee_function_id}, {"prototype", restorable_callee_prototype}})));
        }};
    static_cast<void>(service().handle(
        "function/prototype/set", object({{"functionId", target_function_id}, {"prototype", entity_tick_prototype}})));
    static_cast<void>(service().handle(
        "function/prototype/set", object({{"functionId", callee_function_id}, {"prototype", entity_tick_prototype}})));
    // Confirm the persisted source ABI before replay so a later snapshot mismatch can be attributed to extraction,
    // rather than a rejected or stale prototype mutation.
    const auto edited_target = service().handle("function/get", object({{"functionId", target_function_id}}));
    ASSERT_EQ(edited_target.at("prototype").at("returnTypeId").string(), "type.int4") << edited_target.stringify();
    ASSERT_EQ(edited_target.at("prototype").at("parameters").array().size(), 2U) << edited_target.stringify();
    EXPECT_EQ(edited_target.at("prototype").at("parameters").array()[0].at("typeId").string(),
              "type.integration.entity_pointer")
        << edited_target.stringify();
    EXPECT_EQ(edited_target.at("prototype").at("parameters").array()[1].at("typeId").string(), "type.int4")
        << edited_target.stringify();
    const auto callee_entry = std::stoull(callee_function.at("entry").string(), nullptr, 0);
    const auto preferred_image_base = std::stoull(
        service().handle("workspace/load", object({})).at("image").at("preferredImageBase").string(), nullptr, 0);
    ASSERT_GE(callee_entry, preferred_image_base);
    const auto update_entity_rva = fixture_symbols.function_rva("update_entity");
    ASSERT_EQ(callee_entry - preferred_image_base, update_entity_rva);

    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(recorded_trace_value, project_trace,
                               std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();

    const auto function_test_directory = test_directory_for_function(target_function_id);
    std::filesystem::create_directories(function_test_directory, error);
    ASSERT_FALSE(error) << error.message();
    std::filesystem::remove_all(function_test_directory / "snapshots", error);
    ASSERT_FALSE(error) << error.message();
    JsonValue result;
    try {
        result = service().handle("traceTestSnapshot/create",
                                  object({{"tracePath", project_trace.string()}, {"functionId", target_function_id}}));
    } catch (const std::exception& error_exception) {
        FAIL() << "traceTestSnapshot/create for update_entity_pointer threw: " << error_exception.what();
    }
    ASSERT_EQ(result.at("targets").array().size(), 1U) << result.stringify();
    const auto& target = result.at("targets").array().front();
    ASSERT_EQ(target.at("status").string(), "created")
        << target.at("diagnostics").stringify() << "\nCallee prototype: " << callee_function.stringify()
        << "\nTarget prototype: "
        << service().handle("function/get", object({{"functionId", target_function_id}})).stringify();
    ASSERT_GT(target.at("invocationsScanned").integer(), 0) << target.stringify();
    ASSERT_EQ(target.at("snapshotsCreated").integer(), target.at("invocationsScanned").integer()) << target.stringify();

    const auto snapshot_directory = function_test_directory / "snapshots";
    bool observed_tail_callee{};
    bool observed_documented_invocation{};
    bool observed_tail_return_provenance{};
    for (const auto& snapshot_file : target.at("snapshotFiles").array()) {
        auto snapshot_path = std::filesystem::path{snapshot_file.string()};
        if (!snapshot_path.is_absolute())
            snapshot_path = snapshot_directory / snapshot_path;
        std::ifstream snapshot_stream{snapshot_path, std::ios::binary};
        ASSERT_TRUE(snapshot_stream.good()) << snapshot_path.string();
        const std::string snapshot_text{std::istreambuf_iterator<char>{snapshot_stream},
                                        std::istreambuf_iterator<char>{}};
        const auto snapshot = JsonValue::parse(snapshot_text);
        ASSERT_EQ(snapshot.at("mockCalls").array().size(), 1U) << snapshot.stringify();
        const auto& mock = snapshot.at("mockCalls").array().front();
        EXPECT_EQ(mock.at("callee").at("module").string(), fixture_path_.filename().string());
        EXPECT_EQ(static_cast<std::uint64_t>(mock.at("callee").at("relativeEntry").integer()),
                  callee_entry - preferred_image_base)
            << snapshot.stringify();
        EXPECT_EQ(mock.at("completion").string(), "normal_return");
        ASSERT_EQ(mock.at("arguments").array().size(), 2U) << snapshot.stringify();
        EXPECT_EQ(mock.at("arguments").array()[0].at("kind").string(), "object_pointer") << snapshot.stringify();
        EXPECT_EQ(mock.at("arguments").array()[0].stringify(), snapshot.at("arguments").array()[0].stringify())
            << snapshot.stringify();
        EXPECT_EQ(mock.at("arguments").array()[1].at("typeFingerprint").string(), "type.int4")
            << snapshot.stringify();
        observed_tail_callee = true;

        // The trace also contains a specific invocation whose object, transformed tick, and scalar result are documented.
        const auto& target_arguments = snapshot.at("arguments").array();
        if (target_arguments.size() == 2U && target_arguments[0].at("kind").string() == "object_pointer" &&
            target_arguments[0].at("typeFingerprint").string() == "type.integration.entity_pointer" &&
            target_arguments[1].at("typeFingerprint").string() == "type.int4" &&
            snapshot_bytes_equal(target_arguments[1].at("bytes"), {3, 0, 0, 0}) &&
            mock.at("arguments").array()[1].at("typeFingerprint").string() == "type.int4" &&
            snapshot_bytes_equal(mock.at("arguments").array()[1].at("bytes"), {4, 0, 0, 0}) &&
            static_cast<std::uint64_t>(mock.at("callee").at("relativeEntry").integer()) == update_entity_rva &&
            mock.at("result").at("typeFingerprint").string() == "type.int4" &&
            snapshot_bytes_equal(mock.at("result").at("bytes"), {180, 0, 0, 0}) &&
            snapshot.at("expectedReturn").at("typeFingerprint").string() == "type.int4" &&
            snapshot_bytes_equal(snapshot.at("expectedReturn").at("bytes"), {180, 0, 0, 0}))
            observed_documented_invocation = true;
        if (target_arguments.size() == 2U && target_arguments[0].at("kind").string() == "object_pointer" &&
            target_arguments[0].at("typeFingerprint").string() == "type.integration.entity_pointer" &&
            target_arguments[1].at("typeFingerprint").string() == "type.int4" &&
            static_cast<std::uint64_t>(mock.at("callee").at("relativeEntry").integer()) == update_entity_rva &&
            mock.at("result").at("typeFingerprint").string() == "type.int4" &&
            snapshot.at("expectedReturn").at("typeFingerprint").string() == "type.int4" &&
            snapshot_byte_arrays_equal(mock.at("result").at("bytes"), snapshot.at("expectedReturn").at("bytes")))
            observed_tail_return_provenance = true;
    }
    EXPECT_TRUE(observed_tail_callee);
    EXPECT_TRUE(observed_documented_invocation || observed_tail_return_provenance)
        << "No update_entity_pointer snapshot preserved the documented sample or the executed tail-callee result";
#endif
}

/// Verifies a direct tail-JMP mock observes a transformed positional argument at the executed jump site.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationCapturesComputedDirectTailJmpArguments) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    const std::array<std::string_view, 2> tail_functions{"update_entity_pointer", "update_entity"};
    // Match the neighboring tail-JMP case's exact-RVA analysis scope for consistent and bounded setup cost.
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(tail_functions)) << analysis_error_;
    const auto recorded_trace_value = snapshot_ttd_fixture_trace_path();
    ASSERT_TRUE(std::filesystem::is_regular_file(recorded_trace_value)) << recorded_trace_value.string();

    const auto target_function_id = function_id_for_export("update_entity_pointer");
    const auto target_function = service().handle("function/get", object({{"functionId", target_function_id}}));
    const auto callee_function_id = function_id_for_export("update_entity");
    const auto callee_function = service().handle("function/get", object({{"functionId", callee_function_id}}));
    const auto original_target_prototype = target_function.at("prototype");
    const auto original_callee_prototype = callee_function.at("prototype");
    auto restorable_callee_prototype = original_callee_prototype;
    auto restorable_callee_parameters = restorable_callee_prototype.at("parameters").array();
    for (std::size_t ordinal = 0U; ordinal < restorable_callee_parameters.size(); ++ordinal)
        restorable_callee_parameters[ordinal].object()["name"] = "snapshot_parameter_" + std::to_string(ordinal);
    restorable_callee_prototype.object()["parameters"] = JsonValue{std::move(restorable_callee_parameters)};
    SnapshotMutationRestore restore_prototypes{
        [target_function_id, callee_function_id, original_target_prototype, restorable_callee_prototype] {
            static_cast<void>(BackendServiceIntegrationTest::service().handle(
                "function/prototype/set",
                object({{"functionId", target_function_id}, {"prototype", original_target_prototype}})));
            static_cast<void>(BackendServiceIntegrationTest::service().handle(
                "function/prototype/set",
                object({{"functionId", callee_function_id}, {"prototype", restorable_callee_prototype}})));
        }};
    const JsonValue::Array entity_tick_parameters{
        object({{"id", "snapshot.parameter.0"},
                {"name", "entity"},
                {"typeId", "type.integration.entity_pointer"},
                {"ordinal", std::int64_t{0}}}),
        object(
            {{"id", "snapshot.parameter.1"}, {"name", "tick"}, {"typeId", "type.int4"}, {"ordinal", std::int64_t{1}}}),
    };
    const auto entity_tick_prototype = object({{"returnTypeId", "type.int4"},
                                               {"callingConvention", "unknown"},
                                               {"compilerSpecId", "windows"},
                                               {"varargs", false},
                                               {"noReturn", false},
                                               {"inline", false},
                                               {"thisCall", false},
                                               {"parameters", JsonValue{entity_tick_parameters}}});
    static_cast<void>(service().handle(
        "function/prototype/set", object({{"functionId", target_function_id}, {"prototype", entity_tick_prototype}})));
    static_cast<void>(service().handle(
        "function/prototype/set", object({{"functionId", callee_function_id}, {"prototype", entity_tick_prototype}})));

    const auto function_test_directory = test_directory_for_function(target_function_id);
    std::error_code error;
    std::filesystem::create_directories(function_test_directory, error);
    ASSERT_FALSE(error) << error.message();
    std::filesystem::remove_all(function_test_directory / "snapshots", error);
    ASSERT_FALSE(error) << error.message();
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(recorded_trace_value, project_trace,
                               std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();
    JsonValue result;
    try {
        result = service().handle("traceTestSnapshot/create",
                                  object({{"tracePath", project_trace.string()}, {"functionId", target_function_id}}));
    } catch (const std::exception& error_exception) {
        FAIL() << "traceTestSnapshot/create for computed tail arguments threw: " << error_exception.what();
    }
    ASSERT_EQ(result.at("targets").array().size(), 1U) << result.stringify();
    const auto& target = result.at("targets").array().front();
    ASSERT_EQ(target.at("status").string(), "created") << target.at("diagnostics").stringify();

    const auto snapshot_directory = function_test_directory / "snapshots";
    bool observed_computed_tail_argument{};
    for (const auto& snapshot_file : target.at("snapshotFiles").array()) {
        auto snapshot_path = std::filesystem::path{snapshot_file.string()};
        if (!snapshot_path.is_absolute())
            snapshot_path = snapshot_directory / snapshot_path;
        std::ifstream snapshot_stream{snapshot_path, std::ios::binary};
        ASSERT_TRUE(snapshot_stream.good()) << snapshot_path.string();
        const std::string snapshot_text{std::istreambuf_iterator<char>{snapshot_stream},
                                        std::istreambuf_iterator<char>{}};
        const auto snapshot = JsonValue::parse(snapshot_text);
        if (snapshot.at("mockCalls").array().empty())
            continue;
        ASSERT_EQ(snapshot.at("mockCalls").array().size(), 1U) << snapshot.stringify();
        const auto& target_tick = snapshot.at("arguments").array()[1].at("bytes").array();
        const auto& mock_tick = snapshot.at("mockCalls").array().front().at("arguments").array()[1].at("bytes").array();
        ASSERT_EQ(target_tick.size(), 4U) << snapshot.stringify();
        ASSERT_EQ(mock_tick.size(), 4U) << snapshot.stringify();
        const auto decode_u32 = [](const JsonValue::Array& bytes) {
            return static_cast<std::uint32_t>(bytes[0].integer()) |
                   (static_cast<std::uint32_t>(bytes[1].integer()) << 8U) |
                   (static_cast<std::uint32_t>(bytes[2].integer()) << 16U) |
                   (static_cast<std::uint32_t>(bytes[3].integer()) << 24U);
        };
        EXPECT_EQ(decode_u32(mock_tick), decode_u32(target_tick) + 1U) << snapshot.stringify();
        observed_computed_tail_argument = true;
    }
    EXPECT_TRUE(observed_computed_tail_argument);
#endif
}

/// Replays a real TTD-to-RPC snapshot with eight target and mock positions through the SDK's generated-runner API.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationAndGeneratedRunnerSupportEightPositionalArguments) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    const std::array<std::string_view, 2> eight_argument_functions{
        "snapshot_eight_argument_caller", "snapshot_eight_argument_callee"};
    // The PDB already proves both eight-slot ABIs, so broad CRT analysis contributes no evidence to this test.
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(eight_argument_functions)) << analysis_error_;
    const auto recorded_trace_value = snapshot_ttd_fixture_trace_path();
    ASSERT_TRUE(std::filesystem::is_regular_file(recorded_trace_value)) << recorded_trace_value.string();

    const std::string export_function_name{"snapshot_eight_argument_caller"};
    const auto function_id = function_id_for_export(export_function_name);
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    // The standalone generated-project fixture follows the active analyzer's function-folder naming policy.
    const auto function_name = function.at("name").string();
    const auto callee_id = function_id_for_export("snapshot_eight_argument_callee");
    const auto callee = service().handle("function/get", object({{"functionId", callee_id}}));
    const auto original_function_prototype = function.at("prototype");
    const auto original_callee_prototype = callee.at("prototype");
    SnapshotMutationRestore restore_prototypes{[function_id, callee_id, original_function_prototype,
                                                 original_callee_prototype] {
        static_cast<void>(BackendServiceIntegrationTest::service().handle(
            "function/prototype/set",
            object({{"functionId", function_id}, {"prototype", original_function_prototype}})));
        static_cast<void>(BackendServiceIntegrationTest::service().handle(
            "function/prototype/set", object({{"functionId", callee_id}, {"prototype", original_callee_prototype}})));
    }};
    const auto eight_argument_prototype = make_eight_argument_snapshot_prototype();
    static_cast<void>(service().handle("function/prototype/set",
                                       object({{"functionId", function_id}, {"prototype", eight_argument_prototype}})));
    static_cast<void>(service().handle("function/prototype/set",
                                       object({{"functionId", callee_id}, {"prototype", eight_argument_prototype}})));
    const auto typed_function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto typed_callee = service().handle("function/get", object({{"functionId", callee_id}}));
    ASSERT_EQ(typed_function.at("prototype").at("parameters").array().size(), 8U) << typed_function.stringify();
    ASSERT_EQ(typed_callee.at("prototype").at("parameters").array().size(), 8U) << typed_callee.stringify();
    const auto preferred_image_base = std::stoull(
        service().handle("workspace/load", object({})).at("image").at("preferredImageBase").string(), nullptr, 0);

    const auto trace_source = recorded_trace_value;
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_source)) << trace_source.string();
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(trace_source, project_trace, std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();

    const auto function_test_directory = test_directory_for_function(function_id);
    std::filesystem::create_directories(function_test_directory, error);
    ASSERT_FALSE(error) << error.message();
    JsonValue result;
    try {
        result = service().handle("traceTestSnapshot/create",
                                  object({{"tracePath", project_trace.string()}, {"functionId", function_id}}));
    } catch (const std::exception& error_exception) {
        FAIL() << "traceTestSnapshot/create for the eight-argument fixture threw: " << error_exception.what();
    }
    ASSERT_EQ(result.at("targets").array().size(), 1U) << result.stringify();
    const auto& target = result.at("targets").array().front();
    ASSERT_EQ(target.at("status").string(), "created") << target.at("diagnostics").stringify();
    ASSERT_GT(target.at("snapshotsCreated").integer(), 0) << target.stringify();

    std::optional<recode::patch::SnapshotFunctionIdentity> snapshot_identity;
    std::string prototype_fingerprint;
    std::size_t runner_count{};
    for (const auto& snapshot_file : target.at("snapshotFiles").array()) {
        auto snapshot_path = std::filesystem::path{snapshot_file.string()};
        if (!snapshot_path.is_absolute())
            snapshot_path = function_test_directory / "snapshots" / snapshot_path;
        std::ifstream snapshot_stream{snapshot_path, std::ios::binary};
        ASSERT_TRUE(snapshot_stream.good()) << snapshot_path.string();
        const std::string snapshot_text{std::istreambuf_iterator<char>{snapshot_stream},
                                        std::istreambuf_iterator<char>{}};
        const auto snapshot = JsonValue::parse(snapshot_text);
        ASSERT_EQ(snapshot.at("arguments").array().size(), 8U) << snapshot.stringify();
        ASSERT_EQ(snapshot.at("mockCalls").array().size(), 1U) << snapshot.stringify();
        const auto& mock = snapshot.at("mockCalls").array().front();
        ASSERT_EQ(mock.at("callee").at("module").string(), fixture_path_.filename().string()) << snapshot.stringify();
        snapshot_eight_argument_callee_rva =
            static_cast<std::uint64_t>(mock.at("callee").at("relativeEntry").integer());
        const auto callee_entry = static_cast<std::uint64_t>(std::stoull(callee.at("entry").string(), nullptr, 16));
        ASSERT_EQ(snapshot_eight_argument_callee_rva, callee_entry - preferred_image_base) << snapshot.stringify();
        ASSERT_EQ(mock.at("arguments").array().size(), 8U) << snapshot.stringify();

        std::uint32_t sum{};
        for (std::size_t index = 0U; index < 8U; ++index) {
            const auto expected_value = static_cast<std::int64_t>(index + 1U);
            sum += static_cast<std::uint32_t>(expected_value);
            for (const auto* values : {std::addressof(snapshot.at("arguments").array()[index].at("bytes")),
                                       std::addressof(mock.at("arguments").array()[index].at("bytes"))}) {
                ASSERT_EQ(values->array().size(), 4U) << snapshot.stringify();
                EXPECT_EQ(values->array()[0].integer(), expected_value) << snapshot.stringify();
                EXPECT_EQ(values->array()[1].integer(), 0) << snapshot.stringify();
                EXPECT_EQ(values->array()[2].integer(), 0) << snapshot.stringify();
                EXPECT_EQ(values->array()[3].integer(), 0) << snapshot.stringify();
            }
        }
        EXPECT_EQ(mock.at("result").at("bytes").array().front().integer(), static_cast<std::int64_t>(sum));
        EXPECT_EQ(snapshot.at("expectedReturn").at("bytes").array().front().integer(),
                  static_cast<std::int64_t>(sum + 1U));

        if (!snapshot_identity) {
            snapshot_identity = recode::patch::SnapshotFunctionIdentity{
                .module = snapshot.at("targetFunction").at("module").string(),
                .relative_entry =
                    static_cast<std::uint64_t>(snapshot.at("targetFunction").at("relativeEntry").integer()),
            };
            prototype_fingerprint = snapshot.at("abi").at("prototypeFingerprint").string();
        }
        ++runner_count;
    }

    ASSERT_TRUE(snapshot_identity);
    const auto snapshot_directory = function_test_directory / "snapshots";
    const auto generated_runner_count =
        recode::patch::test::run_all_snapshots<&snapshot_eight_argument_reimplementation>(
            snapshot_directory, *snapshot_identity, prototype_fingerprint);
    EXPECT_EQ(generated_runner_count, runner_count);
    // A caller-owned return calculation error must remain visible after the helper mock supplies its oracle result.
    EXPECT_THROW(
        (static_cast<void>(recode::patch::test::run_all_snapshots<&snapshot_bad_eight_argument_reimplementation>(
            snapshot_directory, *snapshot_identity, prototype_fingerprint))),
        std::runtime_error);

    // Compile the RPC JSON and edited replacement as a separate generated-project GoogleTest executable, matching
    // the extension's CMake workflow instead of relying only on the integration binary's in-process function.
    const auto target_module = snapshot_identity->module;
    const auto target_rva = snapshot_identity->relative_entry;
    const auto callee_rva = snapshot_eight_argument_callee_rva;
    const auto standalone_root = project_root_ / "standalone-eight-argument";
    const auto recode_root = standalone_root / "recode";
    const auto build_root = recode_root / "build";
    const auto standalone_function_test_directory = recode_root / "functions" / function_name / "build" / "tests";
    const auto standalone_snapshot_directory = standalone_function_test_directory / "snapshots";
    const auto sdk_source = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "sdk" / "patch";
    const auto sdk_destination = recode_root / "sdk" / "patch";
    const auto header_path = standalone_function_test_directory / "standalone_snapshot_harness.h";
    const auto source_path = standalone_function_test_directory.parent_path() / (function_name + ".cpp");
    const auto adapter_path = standalone_function_test_directory / (function_name + "_snapshot_tests.cppm");
    const auto negative_adapter_path =
        standalone_function_test_directory / (function_name + "_incorrect_snapshot_tests.cppm");
    const auto header_include = std::filesystem::relative(header_path, recode_root).generic_string();
    const auto module_suffix = function_name;
    const auto fingerprint = prototype_fingerprint;
    ASSERT_TRUE(std::filesystem::is_directory(sdk_source)) << sdk_source.string();
    try {
        copy_snapshot_test_sdk(sdk_source, sdk_destination);
    } catch (const std::exception& error) {
        FAIL() << "Unable to stage the standalone Patch SDK: " << error.what();
    }
    // A dedicated root prevents other RPC cases' generated modules from leaking into this standalone target.
    {
        std::ifstream template_stream{sdk_source / "runtime_patch_project.cmake.in", std::ios::binary};
        ASSERT_TRUE(template_stream.good()) << "Missing SDK CMake project template.";
        const std::string template_text{std::istreambuf_iterator<char>{template_stream},
                                        std::istreambuf_iterator<char>{}};
        ASSERT_FALSE(template_text.empty());
        try {
            write_snapshot_test_file(build_root / "CMakeLists.txt", template_text);
            std::filesystem::create_directories(standalone_snapshot_directory, error);
            ASSERT_FALSE(error) << error.message();
            std::size_t copied_snapshot_count{};
            for (std::filesystem::directory_iterator iterator{snapshot_directory, error}, end;
                 !error && iterator != end; iterator.increment(error)) {
                if (!iterator->is_regular_file(error) || iterator->path().extension() != ".json")
                    continue;
                std::filesystem::copy_file(iterator->path(),
                                           standalone_snapshot_directory / iterator->path().filename(),
                                           std::filesystem::copy_options::overwrite_existing, error);
                if (error)
                    break;
                ++copied_snapshot_count;
            }
            ASSERT_FALSE(error) << error.message();
            ASSERT_GT(copied_snapshot_count, 0U);
        } catch (const std::exception& error) {
            FAIL() << "Unable to write standalone project CMakeLists.txt: " << error.what();
        }
    }
    try {
        write_snapshot_test_file(build_root / "vcpkg.json",
                                 R"json({
  "name": "recode-runtime-patch",
  "version": "1.0.0",
  "builtin-baseline": "7ff71c68261ecf3b60cdb8772f2e6759ee0a71b1",
  "dependencies": ["minhook"],
  "features": {
    "snapshot-tests": {
      "description": "Build isolated runtime-patch snapshot tests",
      "dependencies": ["gtest", "nlohmann-json"]
    }
  }
})json");
        write_snapshot_test_file(build_root / "CMakePresets.json",
                                 R"json({
  "version": 6,
  "configurePresets": [{
    "name": "recode-runtime-patch-tests",
    "generator": "Visual Studio 18 2026",
    "architecture": "x64",
    "binaryDir": "${sourceDir}/.cmake-tests",
    "toolchainFile": "$env{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake",
    "cacheVariables": {
      "VCPKG_MANIFEST_DIR": "${sourceDir}",
      "VCPKG_TARGET_TRIPLET": "x64-windows-static",
      "VCPKG_MANIFEST_FEATURES": "snapshot-tests",
      "RECODE_BUILD_RUNTIME_PATCH_TESTS": "ON",
      "BUILD_TESTING": "ON"
    }
  }],
  "buildPresets": [{
    "name": "recode-runtime-patch-tests",
    "configurePreset": "recode-runtime-patch-tests",
    "configuration": "Release",
    "targets": ["ReCodePatchSnapshotTests"]
  }],
  "testPresets": [{
    "name": "recode-runtime-patch-tests",
    "configurePreset": "recode-runtime-patch-tests",
    "configuration": "Release",
    "output": {"outputOnFailure": true}
  }],
  "workflowPresets": [{
    "name": "recode-runtime-patch-tests",
    "steps": [
      {"type": "configure", "name": "recode-runtime-patch-tests"},
      {"type": "build", "name": "recode-runtime-patch-tests"},
      {"type": "test", "name": "recode-runtime-patch-tests"}
    ]
  }]
})json");

        const auto header = std::format(
            "#pragma once\nextern \"C\" unsigned int {0}(unsigned int, unsigned int, unsigned int, unsigned int, "
            "unsigned int, unsigned int, unsigned int, unsigned int);\n"
            "extern \"C\" unsigned int snapshot_eight_argument_callee(unsigned int, unsigned int, unsigned int, "
            "unsigned int, unsigned int, unsigned int, unsigned int, unsigned int);\n"
            "extern \"C\" unsigned int {0}_incorrect(unsigned int, unsigned int, unsigned int, unsigned int, "
            "unsigned int, unsigned int, unsigned int, unsigned int);\n",
            function_name);
        write_snapshot_test_file(header_path, header);
        const auto edited_source = std::format(
            "#include \"{}\"\nimport recode.patch;\n"
            "extern \"C\" unsigned int {}(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, "
            "unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8) {{\n"
            "    const auto callee = recode::patch::function_reference<decltype(&snapshot_eight_argument_callee)>(\n"
            "        recode::patch::TargetAddress::named_module(L\"{}\", 0x{:X}ULL));\n"
            "    return callee(a1, a2, a3, a4, a5, a6, a7, a8) + 1U;\n"
            "}}\n"
            "extern \"C\" unsigned int {}(unsigned int a1, unsigned int a2, unsigned int a3, unsigned int a4, "
            "unsigned int a5, unsigned int a6, unsigned int a7, unsigned int a8) {{\n"
            "    const auto callee = recode::patch::function_reference<decltype(&snapshot_eight_argument_callee)>(\n"
            "        recode::patch::TargetAddress::named_module(L\"{}\", 0x{:X}ULL));\n"
            "    return callee(a1, a2, a3, a4, a5, a6, a7, a8) + 2U;\n"
            "}}\n",
            header_include, function_name, target_module, callee_rva, function_name + "_incorrect", target_module,
            callee_rva);
        write_snapshot_test_file(source_path, edited_source);

        const auto identity_expression =
            std::format("recode::patch::SnapshotFunctionIdentity{{\"{}\", 0x{:X}ULL}}, \"{}\"", target_module,
                        target_rva, fingerprint);
        const auto adapter =
            std::format("module;\n#include <gtest/gtest.h>\n#include \"{}\"\n"
                        "export module recode.generated.snapshot_tests.{};\n"
                        "import std;\nimport recode.patch;\nimport recode.patch.snapshot_test_runtime;\n"
                        "TEST({}, MatchesRecordedExecutions) {{\n"
                        "    const auto count = recode::patch::test::run_all_snapshots<&{}>(\n"
                        "        std::filesystem::path{{__FILE__}}.parent_path() / \"snapshots\", {});\n"
                        "    EXPECT_GT(count, 0U);\n"
                        "}}\n",
                        header_include, module_suffix, module_suffix, function_name, identity_expression);
        const auto negative_adapter = std::format(
            "module;\n#include <gtest/gtest.h>\n#include \"{}\"\n"
            "export module recode.generated.snapshot_tests.{}_incorrect;\n"
            "import std;\nimport recode.patch;\nimport recode.patch.snapshot_test_runtime;\n"
            "TEST({}_Incorrect, RejectsIncorrectEditedFunction) {{\n"
            "    EXPECT_THROW((static_cast<void>(recode::patch::test::run_all_snapshots<&{}>(\n"
            "        std::filesystem::path{{__FILE__}}.parent_path() / \"snapshots\", {}))), std::runtime_error);\n"
            "}}\n",
            header_include, module_suffix, module_suffix, function_name + "_incorrect", identity_expression);
        write_snapshot_test_file(adapter_path, adapter);
        write_snapshot_test_file(negative_adapter_path, negative_adapter);
    } catch (const std::exception& error) {
        FAIL() << "Unable to materialize generated standalone snapshot test inputs: " << error.what();
    }

    const auto workflow_log = standalone_root / "standalone-snapshot-workflow.log";
    const auto workflow = "cd /d " + shell_path(build_root) +
                          " && cmake --workflow --preset recode-runtime-patch-tests > " + shell_path(workflow_log) +
                          " 2>&1";
    const auto workflow_command = "cmd.exe /d /s /c " + shell_path(workflow);
    ASSERT_EQ(std::system(workflow_command.c_str()), 0)
        << "The RPC-produced snapshot did not compile and pass in the standalone generated project:\n"
        << read_snapshot_test_log(workflow_log);
    EXPECT_TRUE(
        std::filesystem::is_regular_file(recode_root / "build" / "bin" / "tests" / "ReCodePatchSnapshotTests.exe"));
#endif
}

/// Replays the opt-in analyzer trace through production RPC and a standalone generated GTest for both the null branch
/// and a field mutation, requiring intentionally wrong branch and output implementations to fail.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationAndGeneratedRunnerRejectWrongObjectMutationBranch) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    const std::array<std::string_view, 1> damage_functions{"snapshot_damage"};
    // The edited pointer prototype is supplied below; only the target's exact PDB entry is needed for setup.
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(damage_functions)) << analysis_error_;
    const auto recorded_trace_value = snapshot_ttd_fixture_trace_path();
    ASSERT_TRUE(std::filesystem::is_regular_file(recorded_trace_value)) << recorded_trace_value.string();

    const auto function_id = function_id_for_export("snapshot_damage");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    // Reuse the analyzed display name for declarations and the generated project folder.
    const auto function_name = function.at("name").string();
    ASSERT_FALSE(function_name.empty()) << function.stringify();
    const auto original_prototype = function.at("prototype");
    SnapshotMutationRestore restore_prototype{[function_id, original_prototype] {
        static_cast<void>(BackendServiceIntegrationTest::service().handle(
            "function/prototype/set", object({{"functionId", function_id}, {"prototype", original_prototype}})));
    }};
    // Preserve an unknown eight-byte ABI value so only the fixed-offset P-code route may promote it to a pointer.
    const JsonValue::Array damage_parameters{
        object({{"id", "snapshot.parameter.0"},
                {"name", "entity"},
                {"typeId", "type.undefined8"},
                {"ordinal", std::int64_t{0}}}),
        object({{"id", "snapshot.parameter.1"},
                {"name", "amount"},
                {"typeId", "type.int4"},
                {"ordinal", std::int64_t{1}}}),
    };
    const auto damage_prototype = object({{"returnTypeId", "type.int4"},
                                          {"callingConvention", "unknown"},
                                          {"compilerSpecId", "windows"},
                                          {"varargs", false},
                                          {"noReturn", false},
                                          {"inline", false},
                                          {"thisCall", false},
                                          {"parameters", JsonValue{damage_parameters}}});
    static_cast<void>(service().handle("function/prototype/set",
                                       object({{"functionId", function_id}, {"prototype", damage_prototype}})));
    const auto trace_source = recorded_trace_value;
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_source)) << trace_source.string();

    // Snapshot creation accepts only project-owned traces, so use a suite-owned copy of the supplied fresh recording.
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(trace_source, project_trace, std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();

    const auto function_test_directory = test_directory_for_function(function_id);
    std::filesystem::create_directories(function_test_directory, error);
    ASSERT_FALSE(error) << error.message();
    JsonValue result;
    try {
        result = service().handle("traceTestSnapshot/create",
                                  object({{"tracePath", project_trace.string()}, {"functionId", function_id}}));
    } catch (const std::exception& error_exception) {
        FAIL() << "traceTestSnapshot/create for snapshot_damage threw: " << error_exception.what();
    }
    ASSERT_EQ(result.at("targets").array().size(), 1U) << result.stringify();
    const auto& target = result.at("targets").array().front();
    ASSERT_EQ(target.at("status").string(), "created") << target.at("diagnostics").stringify();
    ASSERT_EQ(target.at("invocationsScanned").integer(), 2) << target.stringify();
    ASSERT_EQ(target.at("snapshotsCreated").integer(), 2) << target.stringify();

    /// Checks that one RPC-serialized four-byte signed scalar keeps its little-endian two's-complement encoding.
    /// @param bytes JSON byte array to validate.
    /// @param expected Signed integer represented by the byte array.
    /// @return Nothing; each byte is checked through the active GoogleTest result reporter.
    const auto expect_little_endian_i32 = [](const JsonValue& bytes, int expected) {
        EXPECT_EQ(bytes.array().size(), 4U);
        if (bytes.array().size() != 4U)
            return;
        const auto encoded = static_cast<std::uint32_t>(expected);
        for (std::size_t index = 0U; index < 4U; ++index)
            EXPECT_EQ(bytes.array()[index].integer(), static_cast<std::int64_t>((encoded >> (index * 8U)) & 0xffU));
    };

    std::optional<recode::patch::SnapshotFunctionIdentity> snapshot_identity;
    std::string prototype_fingerprint;
    bool saw_mutating_object{};
    bool saw_null_branch{};
    for (const auto& snapshot_file : target.at("snapshotFiles").array()) {
        auto snapshot_path = std::filesystem::path{snapshot_file.string()};
        if (!snapshot_path.is_absolute())
            snapshot_path = function_test_directory / "snapshots" / snapshot_path;
        std::ifstream snapshot_stream{snapshot_path, std::ios::binary};
        ASSERT_TRUE(snapshot_stream.good()) << snapshot_path.string();
        const std::string snapshot_text{std::istreambuf_iterator<char>{snapshot_stream},
                                        std::istreambuf_iterator<char>{}};
        const auto snapshot = JsonValue::parse(snapshot_text);
        ASSERT_EQ(snapshot.at("arguments").array().size(), 2U) << snapshot.stringify();
        ASSERT_EQ(snapshot.at("arguments").array()[1].at("bytes").array().size(), 4U) << snapshot.stringify();
        ASSERT_EQ(snapshot.at("expectedReturn").at("bytes").array().size(), 4U) << snapshot.stringify();

        if (snapshot.at("arguments").array()[0].at("kind").string() == "object_pointer") {
            // The non-null route must expose the old field bytes and the caller-owned post-call mutation.
            saw_mutating_object = true;
            ASSERT_EQ(snapshot.at("inputs").array().size(), 1U) << snapshot.stringify();
            EXPECT_EQ(snapshot.at("inputs").array().front().at("path").at("byteOffset").integer(), 24);
            expect_little_endian_i32(snapshot.at("inputs").array().front().at("bytes"), 50);
            ASSERT_EQ(snapshot.at("expectedOutputs").array().size(), 1U) << snapshot.stringify();
            EXPECT_EQ(snapshot.at("expectedOutputs").array().front().at("path").at("byteOffset").integer(), 24);
            expect_little_endian_i32(snapshot.at("expectedOutputs").array().front().at("bytes"), 43);
            expect_little_endian_i32(snapshot.at("expectedReturn").at("bytes"), 43);
        } else {
            // The null route verifies the early return without inventing an object root or memory effect.
            saw_null_branch = true;
            EXPECT_EQ(snapshot.at("arguments").array()[0].at("kind").string(), "null_pointer") << snapshot.stringify();
            EXPECT_TRUE(snapshot.at("expectedOutputs").array().empty()) << snapshot.stringify();
            expect_little_endian_i32(snapshot.at("expectedReturn").at("bytes"), -1);
        }
        expect_little_endian_i32(snapshot.at("arguments").array()[1].at("bytes"), 7);

        if (!snapshot_identity) {
            snapshot_identity = recode::patch::SnapshotFunctionIdentity{
                .module = snapshot.at("targetFunction").at("module").string(),
                .relative_entry =
                    static_cast<std::uint64_t>(snapshot.at("targetFunction").at("relativeEntry").integer()),
            };
            prototype_fingerprint = snapshot.at("abi").at("prototypeFingerprint").string();
        }
    }
    EXPECT_TRUE(saw_mutating_object) << "the trace must include the non-null field mutation";
    EXPECT_TRUE(saw_null_branch) << "the trace must include the null-guard return";
    ASSERT_TRUE(snapshot_identity);

    // The standalone project consumes only RPC-written JSON and a local C++ replacement, never the original PE.
    const auto standalone_root = project_root_ / "standalone-snapshot-damage";
    const auto recode_root = standalone_root / "recode";
    const auto build_root = recode_root / "build";
    const auto standalone_test_directory = recode_root / "functions" / function_name / "build" / "tests";
    const auto standalone_snapshot_directory = standalone_test_directory / "snapshots";
    const auto sdk_source = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "sdk" / "patch";
    const auto sdk_destination = recode_root / "sdk" / "patch";
    const auto header_path = standalone_test_directory / "snapshot_damage_harness.h";
    const auto source_path = standalone_test_directory.parent_path() / (function_name + ".cpp");
    const auto adapter_path = standalone_test_directory / (function_name + "_snapshot_tests.cppm");
    const auto header_include = std::filesystem::relative(header_path, recode_root).generic_string();
    ASSERT_TRUE(std::filesystem::is_directory(sdk_source)) << sdk_source.string();
    try {
        copy_snapshot_test_sdk(sdk_source, sdk_destination);
        std::ifstream template_stream{sdk_source / "runtime_patch_project.cmake.in", std::ios::binary};
        ASSERT_TRUE(template_stream.good()) << "Missing SDK CMake project template.";
        const std::string template_text{std::istreambuf_iterator<char>{template_stream},
                                        std::istreambuf_iterator<char>{}};
        ASSERT_FALSE(template_text.empty());
        write_snapshot_test_file(build_root / "CMakeLists.txt", template_text);
        write_snapshot_test_file(build_root / "vcpkg.json",
                                 R"json({
  "name": "recode-runtime-patch",
  "version": "1.0.0",
  "builtin-baseline": "7ff71c68261ecf3b60cdb8772f2e6759ee0a71b1",
  "dependencies": ["minhook"],
  "features": {"snapshot-tests": {"description": "Build isolated runtime-patch snapshot tests", "dependencies": ["gtest", "nlohmann-json"]}}
})json");
        write_snapshot_test_file(build_root / "CMakePresets.json",
                                 R"json({
  "version": 6,
  "configurePresets": [{"name": "recode-runtime-patch-tests", "generator": "Visual Studio 18 2026", "architecture": "x64", "binaryDir": "${sourceDir}/.cmake-tests", "toolchainFile": "$env{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake", "cacheVariables": {"VCPKG_MANIFEST_DIR": "${sourceDir}", "VCPKG_TARGET_TRIPLET": "x64-windows-static", "VCPKG_MANIFEST_FEATURES": "snapshot-tests", "RECODE_BUILD_RUNTIME_PATCH_TESTS": "ON", "BUILD_TESTING": "ON"}}],
  "buildPresets": [{"name": "recode-runtime-patch-tests", "configurePreset": "recode-runtime-patch-tests", "configuration": "Release", "targets": ["ReCodePatchSnapshotTests"]}],
  "testPresets": [{"name": "recode-runtime-patch-tests", "configurePreset": "recode-runtime-patch-tests", "configuration": "Release", "output": {"outputOnFailure": true}}],
  "workflowPresets": [{"name": "recode-runtime-patch-tests", "steps": [{"type": "configure", "name": "recode-runtime-patch-tests"}, {"type": "build", "name": "recode-runtime-patch-tests"}, {"type": "test", "name": "recode-runtime-patch-tests"}]}]
})json");

        std::filesystem::create_directories(standalone_snapshot_directory, error);
        ASSERT_FALSE(error) << error.message();
        std::size_t copied_snapshot_count{};
        for (std::filesystem::directory_iterator iterator{function_test_directory / "snapshots", error}, end;
             !error && iterator != end; iterator.increment(error)) {
            if (!iterator->is_regular_file(error) || iterator->path().extension() != ".json")
                continue;
            std::filesystem::copy_file(iterator->path(), standalone_snapshot_directory / iterator->path().filename(),
                                       std::filesystem::copy_options::overwrite_existing, error);
            if (error)
                break;
            ++copied_snapshot_count;
        }
        ASSERT_FALSE(error) << error.message();
        ASSERT_EQ(copied_snapshot_count, 2U);

        const auto header = std::format(
            "#pragma once\n"
            "// Describes the observed Ped field at offset 0x18 without importing the original executable's class.\n"
            "struct SnapshotDamageObject {{\n"
            "    // Keeps the mutable health value at the target's recorded byte offset.\n"
            "    unsigned char prefix[24]{{}};\n"
            "    // Holds the field changed by snapshot_damage.\n"
            "    int health{{}};\n"
            "}};\n"
            "// Correct local replacement for the function identity stored in the RPC snapshots.\n"
            "// @param entity Pointer to the isolated object, or null to select the sentinel branch.\n"
            "// @param amount Signed health adjustment subtracted from the object.\n"
            "// @return -1 for null or the updated health value.\n"
            "extern \"C\" int snapshot_damage_reimplementation(SnapshotDamageObject* entity, int amount);\n"
            "// Deliberately returns the wrong null-branch result while preserving non-null mutation behavior.\n"
            "// @param entity Pointer to the isolated object, or null to select the tested branch.\n"
            "// @param amount Signed health adjustment subtracted from the object.\n"
            "// @return The intentionally incorrect null sentinel or the updated health value.\n"
            "extern \"C\" int snapshot_damage_wrong_branch(SnapshotDamageObject* entity, int amount);\n"
            "// Deliberately applies the wrong sign to the observed object mutation.\n"
            "// @param entity Pointer to the isolated object, or null to select the sentinel branch.\n"
            "// @param amount Signed health adjustment intentionally added by this incorrect implementation.\n"
            "// @return -1 for null or the incorrectly updated health value.\n"
            "extern \"C\" int snapshot_damage_wrong_output(SnapshotDamageObject* entity, int amount);\n");
        write_snapshot_test_file(header_path, header);
        const auto replacement_source = std::format(
            "#include \"{}\"\n"
            "// Replays the captured null guard and subtractive field update using isolated arena memory.\n"
            "// @param entity Pointer to the isolated object, or null for the observed sentinel path.\n"
            "// @param amount Signed health adjustment applied to the object.\n"
            "// @return -1 for null or the updated health value.\n"
            "extern \"C\" int snapshot_damage_reimplementation(SnapshotDamageObject* entity, int amount) {{\n"
            "    if (entity == nullptr) return -1;\n"
            "    entity->health -= amount;\n"
            "    return entity->health;\n"
            "}}\n"
            "// Changes only the branch result, so the null invocation must reject this implementation.\n"
            "// @param entity Pointer to the isolated object, or null to select the changed branch.\n"
            "// @param amount Signed health adjustment applied on the non-null path.\n"
            "// @return The deliberately incorrect null result or the updated health value.\n"
            "extern \"C\" int snapshot_damage_wrong_branch(SnapshotDamageObject* entity, int amount) {{\n"
            "    if (entity == nullptr) return 0;\n"
            "    entity->health -= amount;\n"
            "    return entity->health;\n"
            "}}\n"
            "// Keeps the null branch but reverses the state update, so object output comparison must reject it.\n"
            "// @param entity Pointer to the isolated object, or null for the observed sentinel path.\n"
            "// @param amount Signed health adjustment intentionally added on the non-null path.\n"
            "// @return -1 for null or the incorrectly updated health value.\n"
            "extern \"C\" int snapshot_damage_wrong_output(SnapshotDamageObject* entity, int amount) {{\n"
            "    if (entity == nullptr) return -1;\n"
            "    entity->health += amount;\n"
            "    return entity->health;\n"
            "}}\n",
            header_include);
        write_snapshot_test_file(source_path, replacement_source);

        const auto identity_expression =
            std::format("recode::patch::SnapshotFunctionIdentity{{\"{}\", 0x{:X}ULL}}, \"{}\"",
                        snapshot_identity->module, snapshot_identity->relative_entry, prototype_fingerprint);
        const auto adapter = std::format(
            "module;\n#include <gtest/gtest.h>\n#include \"{}\"\n"
            "export module recode.generated.snapshot_tests.snapshot_damage;\n"
            "import std;\nimport recode.patch;\nimport recode.patch.snapshot_test_runtime;\n"
            "// Confirms both recorded null and object-mutation invocations pass through the production SDK runner.\n"
            "TEST(SnapshotDamage, MatchesRpcSnapshots) {{\n"
            "    const auto count = recode::patch::test::run_all_snapshots<&snapshot_damage_reimplementation>(\n"
            "        std::filesystem::path{{__FILE__}}.parent_path() / \"snapshots\", {});\n"
            "    EXPECT_EQ(count, 2U);\n"
            "}}\n"
            "// Requires a wrong null branch to fail against the return captured by the production RPC.\n"
            "TEST(SnapshotDamage, RejectsWrongBranch) {{\n"
            "    "
            "EXPECT_THROW((static_cast<void>(recode::patch::test::run_all_snapshots<&snapshot_damage_wrong_branch>(\n"
            "        std::filesystem::path{{__FILE__}}.parent_path() / \"snapshots\", {}))), std::runtime_error);\n"
            "}}\n"
            "// Requires an incorrect health write to fail against the captured object output.\n"
            "TEST(SnapshotDamage, RejectsWrongOutput) {{\n"
            "    "
            "EXPECT_THROW((static_cast<void>(recode::patch::test::run_all_snapshots<&snapshot_damage_wrong_output>(\n"
            "        std::filesystem::path{{__FILE__}}.parent_path() / \"snapshots\", {}))), std::runtime_error);\n"
            "}}\n",
            header_include, identity_expression, identity_expression, identity_expression);
        write_snapshot_test_file(adapter_path, adapter);
    } catch (const std::exception& error_exception) {
        FAIL() << "Unable to materialize standalone snapshot-damage project: " << error_exception.what();
    }

    const auto workflow_log = standalone_root / "standalone-snapshot-workflow.log";
    const auto workflow = "cd /d " + shell_path(build_root) +
                          " && cmake --workflow --preset recode-runtime-patch-tests > " + shell_path(workflow_log) +
                          " 2>&1";
    const auto workflow_command = "cmd.exe /d /s /c " + shell_path(workflow);
    ASSERT_EQ(std::system(workflow_command.c_str()), 0)
        << "The RPC-produced object snapshots did not compile and pass in the standalone generated project:\n"
        << read_snapshot_test_log(workflow_log);
    EXPECT_TRUE(
        std::filesystem::is_regular_file(recode_root / "build" / "bin" / "tests" / "ReCodePatchSnapshotTests.exe"));
#endif
}

/// Verifies the analyzer trace records an entity destructor's vtable write as an object-relative snapshot output.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationCapturesEntityDestructorVtableWrite) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    const std::array<std::string_view, 1> destructor_functions{"engine::Entity::~Entity"};
    // Import the destructor record directly; the snapshot concerns its vtable write, not whole-program analysis.
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(destructor_functions)) << analysis_error_;
    const auto recorded_trace_value = snapshot_ttd_fixture_trace_path();
    ASSERT_TRUE(std::filesystem::is_regular_file(recorded_trace_value)) << recorded_trace_value.string();

    const auto trace_source = recorded_trace_value;
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_source)) << trace_source.string();
    const auto function_id = function_id_for_pdb_name("engine::Entity::~Entity");

    // The snapshot RPC only accepts traces inside the active project, so isolate a copy in the suite-owned tree.
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(trace_source, project_trace, std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();

    // A generated editable test folder makes this function eligible for the same RPC path used by the extension.
    const auto function_test_directory = test_directory_for_function(function_id);
    std::filesystem::create_directories(function_test_directory, error);
    ASSERT_FALSE(error) << error.message();

    JsonValue result;
    try {
        result = service().handle("traceTestSnapshot/create",
                                  object({{"tracePath", project_trace.string()}, {"functionId", function_id}}));
    } catch (const std::exception& error_exception) {
        // Turn backend exception paths into an operation-specific assertion instead of an unlocated test exception.
        FAIL() << "traceTestSnapshot/create for engine::Entity::~Entity threw: " << error_exception.what();
    }
    ASSERT_TRUE(result.is_object()) << result.stringify();
    ASSERT_NE(result.find("targets"), nullptr) << result.stringify();
    ASSERT_TRUE(result.at("targets").is_array()) << result.stringify();
    ASSERT_EQ(result.at("targets").array().size(), 1U);
    const auto& target = result.at("targets").array().front();
    ASSERT_TRUE(target.is_object()) << result.stringify();
    ASSERT_NE(target.find("status"), nullptr) << target.stringify();
    ASSERT_TRUE(target.at("status").is_string()) << target.stringify();
    ASSERT_NE(target.find("diagnostics"), nullptr) << target.stringify();
    ASSERT_TRUE(target.at("diagnostics").is_array()) << target.stringify();
    EXPECT_EQ(target.at("status").string(), "created") << target.at("diagnostics").stringify();
    ASSERT_TRUE(target.at("invocationsScanned").is_number()) << target.stringify();
    ASSERT_GT(target.at("invocationsScanned").integer(), 0);
    ASSERT_TRUE(target.at("snapshotsCreated").is_number()) << target.stringify();
    ASSERT_EQ(target.at("snapshotsCreated").integer(), target.at("invocationsScanned").integer());
    ASSERT_TRUE(target.at("snapshotFiles").is_array()) << target.stringify();
    ASSERT_EQ(target.at("snapshotFiles").array().size(),
              static_cast<std::size_t>(target.at("snapshotsCreated").integer()));

    bool matched_destructor_snapshot = false;
    for (const auto& snapshot_name : target.at("snapshotFiles").array()) {
        auto snapshot_path = std::filesystem::path{snapshot_name.string()};
        if (!snapshot_path.is_absolute())
            snapshot_path = function_test_directory / "snapshots" / snapshot_path;
        std::ifstream snapshot_stream{snapshot_path, std::ios::binary};
        ASSERT_TRUE(snapshot_stream.good()) << snapshot_path.string();
        const std::string snapshot_text{std::istreambuf_iterator<char>{snapshot_stream},
                                        std::istreambuf_iterator<char>{}};
        const auto snapshot = JsonValue::parse(snapshot_text);
        const auto& arguments = snapshot.at("arguments").array();
        if (arguments.size() != 1U || arguments.front().at("kind").string() != "object_pointer" ||
            !snapshot.at("expectedReturn").is_null() || !snapshot.at("mockCalls").array().empty())
            continue;
        const auto& entry_edges = snapshot.at("pointerEdges").array();
        const auto& final_edges = snapshot.at("expectedPointerEdges").array();
        if (entry_edges.empty() || final_edges.size() != entry_edges.size())
            continue;
        for (const auto& entry_edge : entry_edges) {
            if (entry_edge.at("sourceOffset").integer() != 0 || entry_edge.at("target").is_null())
                continue;
            const auto source_object_id = entry_edge.at("sourceObjectId").integer();
            const auto source_object = std::ranges::find_if(snapshot.at("objects").array(), [&](const JsonValue& item) {
                return item.at("objectId").integer() == source_object_id;
            });
            if (source_object == snapshot.at("objects").array().end() ||
                std::ranges::none_of(source_object->at("aliases").array(), [](const JsonValue& alias) {
                    const auto& root = alias.at("root");
                    return root.at("kind").string() == "function_argument" &&
                           root.at("argumentIndex").integer() == 0;
                }))
                continue;
            const auto final_edge = std::ranges::find_if(final_edges, [&](const JsonValue& item) {
                return item.at("sourceObjectId").integer() == source_object_id &&
                       item.at("sourceOffset").integer() == entry_edge.at("sourceOffset").integer();
            });
            if (final_edge == final_edges.end() || final_edge->at("target").is_null())
                continue;
            const auto final_target_id = final_edge->at("target").at("objectId").integer();
            const auto final_target = std::ranges::find_if(snapshot.at("objects").array(), [&](const JsonValue& item) {
                return item.at("objectId").integer() == final_target_id;
            });
            if (final_target == snapshot.at("objects").array().end() ||
                std::ranges::none_of(final_target->at("aliases").array(), [&](const JsonValue& alias) {
                    const auto& root = alias.at("root");
                    return root.at("kind").string() == "module_global" &&
                           root.at("module").string() == fixture_path_.filename().string();
                }))
                continue;
            // Vtable pointers are ASLR-sensitive edges, so verify their image-relative destination instead of raw bytes.
            matched_destructor_snapshot = true;
            break;
        }
        if (matched_destructor_snapshot)
            break;
    }
    EXPECT_TRUE(matched_destructor_snapshot)
        << "No engine::Entity::~Entity snapshot preserved its object-relative vptr edge to a module-global table";
#endif
}

/// Verifies the production snapshot RPC preserves mutual_beta(2)'s frame across a nested beta(0) return to one PC.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationPairsMutualRecursionReturnWithItsDynamicFrame) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    const std::array<std::string_view, 2> recursive_functions{"mutual_alpha", "mutual_beta"};
    // Import both PDB entries so the same-PC nested return test stays independent of unrelated CRT functions.
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(recursive_functions)) << analysis_error_;
    const auto recorded_trace_value = snapshot_ttd_fixture_trace_path();
    ASSERT_TRUE(std::filesystem::is_regular_file(recorded_trace_value)) << recorded_trace_value.string();

    const auto trace_source = recorded_trace_value;
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_source)) << trace_source.string();
    const auto function_id = function_id_for_pdb_name("mutual_alpha");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto workspace = service().handle("workspace/load", object({}));
    const auto preferred_image_base = std::stoull(workspace.at("image").at("preferredImageBase").string(), nullptr, 0);
    const PdbSymbolResolver fixture_symbols{fixture_path_};
    // Export lookup locates the function while the PDB independently supplies its expected layout for this build.
    ASSERT_EQ(std::stoull(function.at("entry").string(), nullptr, 0) - preferred_image_base,
              fixture_symbols.function_rva("mutual_alpha"))
        << function.stringify();

    // The production RPC restricts trace access to the active project, so it receives a suite-owned copy.
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(trace_source, project_trace, std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();

    const auto function_test_directory = test_directory_for_function(function_id);
    std::filesystem::create_directories(function_test_directory, error);
    ASSERT_FALSE(error) << error.message();
    JsonValue result;
    try {
        result = service().handle("traceTestSnapshot/create",
                                  object({{"tracePath", project_trace.string()}, {"functionId", function_id}}));
    } catch (const std::exception& error_exception) {
        FAIL() << "traceTestSnapshot/create threw: " << error_exception.what();
    }
    ASSERT_TRUE(result.is_object()) << result.stringify();
    ASSERT_EQ(result.at("targets").array().size(), 1U) << result.stringify();
    const auto& target = result.at("targets").array().front();
    ASSERT_EQ(target.at("status").string(), "created") << target.at("diagnostics").stringify();
    ASSERT_GT(target.at("invocationsScanned").integer(), 0) << target.stringify();
    ASSERT_EQ(target.at("snapshotsCreated").integer(), target.at("invocationsScanned").integer()) << target.stringify();
    ASSERT_FALSE(target.at("snapshotFiles").array().empty()) << target.stringify();

    auto snapshot_path = std::filesystem::path{target.at("snapshotFiles").array().front().string()};
    if (!snapshot_path.is_absolute())
        snapshot_path = function_test_directory / "snapshots" / snapshot_path;
    std::ifstream snapshot_stream{snapshot_path, std::ios::binary};
    ASSERT_TRUE(snapshot_stream.good()) << snapshot_path.string();
    const std::string snapshot_text{std::istreambuf_iterator<char>{snapshot_stream}, std::istreambuf_iterator<char>{}};
    const auto snapshot = JsonValue::parse(snapshot_text);
    ASSERT_TRUE(snapshot.is_object()) << snapshot.stringify();
    ASSERT_NE(snapshot.find("mockCalls"), nullptr) << snapshot.stringify();
    ASSERT_EQ(snapshot.at("arguments").array().size(), 1U) << snapshot.stringify();
    ASSERT_EQ(snapshot.at("arguments").array()[0].at("bytes").array().size(), 4U) << snapshot.stringify();
    EXPECT_EQ(snapshot.at("arguments").array()[0].at("bytes").array()[0].integer(), 3);
    ASSERT_EQ(snapshot.at("mockCalls").array().size(), 1U) << snapshot.stringify();
    const auto& recursive_callee_call = snapshot.at("mockCalls").array()[0];
    ASSERT_EQ(recursive_callee_call.at("arguments").array().size(), 1U) << snapshot.stringify();
    EXPECT_EQ(recursive_callee_call.at("arguments").array()[0].at("bytes").array()[0].integer(), 2);
    ASSERT_EQ(recursive_callee_call.at("result").at("bytes").array().size(), 4U) << snapshot.stringify();
    ASSERT_EQ(snapshot.at("expectedReturn").at("bytes").array().size(), 4U) << snapshot.stringify();
    // beta(0) also returns to this static callsite with value 3; beta(2) must remain pending until it returns 6.
    EXPECT_EQ(recursive_callee_call.at("result").at("bytes").array()[0].integer(), 6);
    EXPECT_EQ(snapshot.at("expectedReturn").at("bytes").array()[0].integer(), 7);

    const auto beta_function_id = function_id_for_pdb_name("mutual_beta");
    const auto beta_function = service().handle("function/get", object({{"functionId", beta_function_id}}));
    ASSERT_EQ(std::stoull(beta_function.at("entry").string(), nullptr, 0) - preferred_image_base,
              fixture_symbols.function_rva("mutual_beta"))
        << beta_function.stringify();
    const auto beta_test_directory = test_directory_for_function(beta_function_id);
    std::filesystem::create_directories(beta_test_directory, error);
    ASSERT_FALSE(error) << error.message();
    JsonValue beta_result;
    try {
        beta_result =
            service().handle("traceTestSnapshot/create",
                             object({{"tracePath", project_trace.string()}, {"functionId", beta_function_id}}));
    } catch (const std::exception& error_exception) {
        FAIL() << "traceTestSnapshot/create for mutual_beta threw: " << error_exception.what();
    }
    ASSERT_EQ(beta_result.at("targets").array().size(), 1U) << beta_result.stringify();
    const auto& beta_target = beta_result.at("targets").array().front();
    ASSERT_EQ(beta_target.at("status").string(), "created") << beta_target.at("diagnostics").stringify();
    bool observed_recursive_beta_return = false;
    for (const auto& beta_snapshot_name : beta_target.at("snapshotFiles").array()) {
        auto beta_snapshot_path = std::filesystem::path{beta_snapshot_name.string()};
        if (!beta_snapshot_path.is_absolute())
            beta_snapshot_path = beta_test_directory / "snapshots" / beta_snapshot_path;
        std::ifstream beta_snapshot_stream{beta_snapshot_path, std::ios::binary};
        ASSERT_TRUE(beta_snapshot_stream.good()) << beta_snapshot_path.string();
        const std::string beta_snapshot_text{std::istreambuf_iterator<char>{beta_snapshot_stream},
                                             std::istreambuf_iterator<char>{}};
        const auto beta_snapshot = JsonValue::parse(beta_snapshot_text);
        ASSERT_EQ(beta_snapshot.at("arguments").array().size(), 1U) << beta_snapshot.stringify();
        if (beta_snapshot.at("arguments").array()[0].at("bytes").array()[0].integer() != 2)
            continue;
        ASSERT_EQ(beta_snapshot.at("expectedReturn").at("bytes").array().size(), 4U) << beta_snapshot.stringify();
        // The inner beta(0) base frame returns 3 at this same PC; the selected beta(2) frame must finish at 6.
        EXPECT_EQ(beta_snapshot.at("expectedReturn").at("bytes").array()[0].integer(), 6);
        observed_recursive_beta_return = true;
        break;
    }
    EXPECT_TRUE(observed_recursive_beta_return) << beta_target.stringify();
#endif
}

/// Verifies a caller-owned pointer retains its entry bytes through a direct call while only its visible output and
/// callee result are captured, without importing the callee's unrelated memory writes.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationCapturesObjectAndCalleeResultWithRegisterSavePair) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    const std::array<std::string_view, 2> asset_functions{"engine::ScriptAsset::size", "engine::Asset::size"};
    // Resolve the virtual member and its direct base helper from their PDB records without analyzing CRT code.
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(asset_functions)) << analysis_error_;
    const auto recorded_trace_value = snapshot_ttd_fixture_trace_path();
    ASSERT_TRUE(std::filesystem::is_regular_file(recorded_trace_value)) << recorded_trace_value.string();

    const auto trace_source = recorded_trace_value;
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_source)) << trace_source.string();
    const PdbSymbolResolver fixture_symbols{fixture_path_};
    const auto function_id = function_id_for_pdb_name("engine::ScriptAsset::size");
    // The RPC validates that the trace belongs to the project, so replay a suite-owned copy of the analyzer trace.
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(trace_source, project_trace, std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();

    const auto function_test_directory = test_directory_for_function(function_id);
    std::filesystem::create_directories(function_test_directory, error);
    ASSERT_FALSE(error) << error.message();
    JsonValue result;
    try {
        result = service().handle("traceTestSnapshot/create",
                                  object({{"tracePath", project_trace.string()}, {"functionId", function_id}}));
    } catch (const std::exception& error_exception) {
        FAIL() << "traceTestSnapshot/create for engine::ScriptAsset::size threw: " << error_exception.what();
    }
    ASSERT_EQ(result.at("targets").array().size(), 1U) << result.stringify();
    const auto& target = result.at("targets").array().front();
    ASSERT_EQ(target.at("status").string(), "created") << target.at("diagnostics").stringify();
    ASSERT_GT(target.at("invocationsScanned").integer(), 0) << target.stringify();
    ASSERT_EQ(target.at("snapshotsCreated").integer(), target.at("invocationsScanned").integer()) << target.stringify();
    ASSERT_FALSE(target.at("snapshotFiles").array().empty()) << target.stringify();

    bool matched_script_asset_size = false;
    std::string object_call_snapshot_details;
    for (const auto& snapshot_name : target.at("snapshotFiles").array()) {
        auto snapshot_path = std::filesystem::path{snapshot_name.string()};
        if (!snapshot_path.is_absolute())
            snapshot_path = function_test_directory / "snapshots" / snapshot_path;
        std::ifstream snapshot_stream{snapshot_path, std::ios::binary};
        ASSERT_TRUE(snapshot_stream.good()) << snapshot_path.string();
        const std::string snapshot_text{std::istreambuf_iterator<char>{snapshot_stream},
                                        std::istreambuf_iterator<char>{}};
        const auto snapshot = JsonValue::parse(snapshot_text);
        const auto& arguments = snapshot.at("arguments").array();
        const auto& mock_calls = snapshot.at("mockCalls").array();
        if (arguments.size() != 1U || arguments.front().at("kind").string() != "object_pointer" ||
            mock_calls.size() != 1U)
            continue;
        // Retain one candidate so a future ABI mismatch reports concrete arguments and mock effects.
        if (object_call_snapshot_details.empty())
            object_call_snapshot_details = snapshot.stringify();
        const auto& mock = mock_calls.front();
        const auto& mock_arguments = mock.at("arguments").array();
        const auto& effects = mock.at("effects").array();
        if (mock.at("callee").at("relativeEntry").integer() !=
                static_cast<std::int64_t>(fixture_symbols.function_rva("engine::Asset::size")) ||
            mock_arguments.size() != 1U ||
            mock_arguments.front().at("kind").string() != "object_pointer" || effects.size() != 1U ||
            !snapshot_has_memory_record(snapshot, "inputs", "function_argument", 0, "", 0, 16,
                                        {0, 16, 0, 0}) ||
            effects.front().at("path").at("root").at("kind").string() != "mock_argument" ||
            effects.front().at("path").at("root").at("argumentIndex").integer() != 0 ||
            effects.front().at("path").at("root").at("callOrdinal").integer() != 0 ||
            effects.front().at("path").at("root").at("callArgumentIndex").integer() != 0 ||
            effects.front().at("path").at("byteOffset").integer() != 16 ||
            !snapshot_bytes_equal(effects.front().at("bytes"), {0, 16, 0, 0}) ||
            mock.at("result").at("typeFingerprint").string() != "type.uint4" ||
            !snapshot_bytes_equal(mock.at("result").at("bytes"), {2, 0, 0, 0}) ||
            snapshot.at("expectedReturn").at("typeFingerprint").string() != "type.uint4" ||
            !snapshot_bytes_equal(snapshot.at("expectedReturn").at("bytes"), {2, 16, 0, 0}))
            continue;
        matched_script_asset_size = true;
        break;
    }
    EXPECT_TRUE(matched_script_asset_size)
        << "No engine::ScriptAsset::size snapshot matched the engine::Asset::size result and its object-relative "
           "mock effect. First object-call snapshot: "
        << object_call_snapshot_details;
#endif
}

/// Verifies a zero-argument function captures its two observed module-global inputs and final global write.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationCapturesGlobalOnlyFunctionState) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    const std::array<std::string_view, 1> global_functions{"abort_path_two"};
    // The selected function's PDB signature plus exported global RVAs fully describe this zero-argument case.
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(global_functions)) << analysis_error_;
    const auto recorded_trace_value = snapshot_ttd_fixture_trace_path();
    ASSERT_TRUE(std::filesystem::is_regular_file(recorded_trace_value)) << recorded_trace_value.string();

    const auto trace_source = recorded_trace_value;
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_source)) << trace_source.string();
    const auto function_id = function_id_for_pdb_name("abort_path_two");
    const PdbSymbolResolver fixture_symbols{fixture_path_};
    // Snapshot creation accepts only traces registered to this project, so copy the recording into its trace folder.
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(trace_source, project_trace, std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();

    const auto function_test_directory = test_directory_for_function(function_id);
    std::filesystem::create_directories(function_test_directory, error);
    ASSERT_FALSE(error) << error.message();
    JsonValue result;
    try {
        result = service().handle("traceTestSnapshot/create",
                                  object({{"tracePath", project_trace.string()}, {"functionId", function_id}}));
    } catch (const std::exception& error_exception) {
        FAIL() << "traceTestSnapshot/create for abort_path_two threw: " << error_exception.what();
    }
    ASSERT_EQ(result.at("targets").array().size(), 1U) << result.stringify();
    const auto& target = result.at("targets").array().front();
    ASSERT_EQ(target.at("status").string(), "created") << target.at("diagnostics").stringify();
    ASSERT_GT(target.at("invocationsScanned").integer(), 0) << target.stringify();
    EXPECT_EQ(target.at("snapshotsCreated").integer(), target.at("invocationsScanned").integer()) << target.stringify();
    ASSERT_FALSE(target.at("snapshotFiles").array().empty()) << target.stringify();

    bool matched_global_only_snapshot = false;
    for (const auto& snapshot_name : target.at("snapshotFiles").array()) {
        auto snapshot_path = std::filesystem::path{snapshot_name.string()};
        if (!snapshot_path.is_absolute())
            snapshot_path = function_test_directory / "snapshots" / snapshot_path;
        std::ifstream snapshot_stream{snapshot_path, std::ios::binary};
        ASSERT_TRUE(snapshot_stream.good()) << snapshot_path.string();
        const std::string snapshot_text{std::istreambuf_iterator<char>{snapshot_stream},
                                        std::istreambuf_iterator<char>{}};
        const auto snapshot = JsonValue::parse(snapshot_text);
        if (snapshot.at("arguments").array().empty() && snapshot.at("expectedReturn").is_null() &&
            snapshot.at("mockCalls").array().empty() &&
            snapshot_has_memory_record(snapshot, "inputs", "module_global", 0, fixture_path_.filename().string(),
                                       static_cast<std::int64_t>(fixture_symbols.global_rva("engine_selector")),
                                       0, {3, 0, 0, 0}) &&
            snapshot_has_memory_record(snapshot, "inputs", "module_global", 0, fixture_path_.filename().string(),
                                       static_cast<std::int64_t>(fixture_symbols.global_rva("engine_state")),
                                       0, {54, 0, 0, 0}) &&
            snapshot_has_memory_record(snapshot, "expectedOutputs", "module_global", 0,
                                       fixture_path_.filename().string(),
                                       static_cast<std::int64_t>(fixture_symbols.global_rva("engine_state")), 0,
                                       {56, 0, 0, 0})) {
            matched_global_only_snapshot = true;
            break;
        }
    }
    EXPECT_TRUE(matched_global_only_snapshot)
        << "No abort_path_two snapshot matched its engine_selector and engine_state inputs and final global output";
#endif
}

/// Isolates a typed Windows output-buffer boundary so the API mock must preserve the target pointer root and writes.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationCapturesKernelFiletimeOutputPointer) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    constexpr std::array<std::string_view, 1U> filetime_targets{"snapshot_kernel_filetime"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(filetime_targets)) << analysis_error_;
    const auto recorded_trace = snapshot_ttd_fixture_trace_path();
    ASSERT_TRUE(std::filesystem::is_regular_file(recorded_trace)) << recorded_trace.string();

    std::error_code error;
    const auto project_trace = project_root_ / "recode" / "traces" / "test_analyzers_integration.run";
    std::filesystem::create_directories(project_trace.parent_path(), error);
    ASSERT_FALSE(error) << error.message();
    std::filesystem::copy_file(recorded_trace, project_trace, std::filesystem::copy_options::overwrite_existing,
                               error);
    ASSERT_FALSE(error) << error.message();

    const auto function_id = function_id_for_pdb_name("snapshot_kernel_filetime");
    const auto function_test_directory = test_directory_for_function(function_id);
    std::filesystem::create_directories(function_test_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto snapshot_directory = function_test_directory / "snapshots";
    std::filesystem::remove_all(snapshot_directory, error);
    ASSERT_FALSE(error) << error.message();

    const auto result = service().handle(
        "traceTestSnapshot/create",
        object({{"tracePath", project_trace.string()}, {"functionId", function_id}}));
    ASSERT_TRUE(result.is_object()) << result.stringify();
    ASSERT_TRUE(result.at("targets").is_array()) << result.stringify();
    ASSERT_EQ(result.at("targets").array().size(), 1U) << result.stringify();
    const auto& target = result.at("targets").array().front();
    ASSERT_EQ(target.at("status").string(), "created")
        << "The one-target FILETIME replay must capture its caller-owned output object: "
        << target.at("diagnostics").stringify();
    ASSERT_GT(target.at("snapshotsCreated").integer(), 0) << target.stringify();

    bool found_typed_pointer_effect{};
    for (const auto& file : target.at("snapshotFiles").array()) {
        auto path = std::filesystem::path{file.string()};
        if (!path.is_absolute())
            path = snapshot_directory / path;
        std::ifstream stream{path, std::ios::binary};
        ASSERT_TRUE(stream.good()) << path.string();
        const std::string contents{std::istreambuf_iterator<char>{stream}, std::istreambuf_iterator<char>{}};
        const auto snapshot = JsonValue::parse(contents);
        const auto& calls = snapshot.at("mockCalls").array();
        ASSERT_EQ(calls.size(), 1U) << snapshot.stringify();
        ASSERT_EQ(calls.front().at("arguments").array().size(), 1U) << snapshot.stringify();
        const auto& target_argument = snapshot.at("arguments").array().front();
        const auto& api_argument = calls.front().at("arguments").array().front();
        ASSERT_EQ(target_argument.at("kind").string(), "object_pointer") << snapshot.stringify();
        ASSERT_EQ(api_argument.at("kind").string(), "object_pointer") << snapshot.stringify();
        ASSERT_EQ(target_argument.at("object").at("objectId").integer(),
                  api_argument.at("object").at("objectId").integer())
            << snapshot.stringify();
        found_typed_pointer_effect = std::ranges::any_of(calls.front().at("effects").array(), [](const auto& effect) {
            const auto& root = effect.at("path").at("root");
            return root.at("kind").string() == "mock_argument" &&
                   root.at("argumentIndex").integer() == 0 && root.at("callArgumentIndex").integer() == 0 &&
                   effect.at("bytes").is_array() && !effect.at("bytes").array().empty();
        });
        if (found_typed_pointer_effect)
            break;
    }
    EXPECT_TRUE(found_typed_pointer_effect)
        << "No FILETIME call snapshot retained the shared pointer identity and its bounded output bytes.";
#endif
}

/// Shares one multi-target TTD replay across focused analyzer snapshot example tests.
class AdditionalAnalyzerSnapshotExamples : public BackendServiceIntegrationTest {
protected:
    /// Selects the snapshot fixture and captures each target once for all focused tests.
    void SetUp() override {
        BackendServiceIntegrationTest::SetUp();
        if (HasFatalFailure() || prepared_)
            return;
#if !defined(RECODE_HAS_TTD_REPLAY)
        GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
        std::string failure_phase{"analysis setup"};
        try {
            const auto recorded_trace_value = snapshot_ttd_fixture_trace_path();
            ASSERT_TRUE(std::filesystem::is_regular_file(recorded_trace_value)) << recorded_trace_value.string();

            const auto trace_source = recorded_trace_value;
            ASSERT_TRUE(std::filesystem::is_regular_file(trace_source)) << trace_source.string();
            const auto trace_directory = project_root_ / "recode" / "traces";
            std::error_code error;
            std::filesystem::create_directories(trace_directory, error);
            ASSERT_FALSE(error) << error.message();
            project_trace = trace_directory / "test_analyzers_integration.run";
            std::filesystem::copy_file(trace_source, project_trace, std::filesystem::copy_options::overwrite_existing, error);
            ASSERT_FALSE(error) << error.message();

            // Batch callers must receive a clear rejection before replay when their selected target identity is ambiguous.
            const auto rejects_snapshot_batch = [&](JsonValue::Object parameters) {
                try {
                    static_cast<void>(service().handle("traceTestSnapshot/create", JsonValue{std::move(parameters)}));
                } catch (const RpcError&) {
                    return true;
                }
                return false;
            };
            EXPECT_TRUE(rejects_snapshot_batch({{"tracePath", project_trace.string()},
                                                {"functionIds", JsonValue{JsonValue::Array{}}}}));
            EXPECT_TRUE(rejects_snapshot_batch({{"tracePath", project_trace.string()},
                                                {"functionIds", JsonValue{JsonValue::Array{JsonValue{"duplicate"},
                                                                                            JsonValue{"duplicate"}}}}}));
            EXPECT_TRUE(rejects_snapshot_batch({{"tracePath", project_trace.string()},
                                                {"functionId", "single"},
                                                {"functionIds", JsonValue{JsonValue::Array{JsonValue{"single"}}}}}));

            const PdbSymbolResolver fixture_symbols{fixture_path_};
            fixture_module = fixture_path_.filename().string();
            update_entity_rva = fixture_symbols.function_rva("update_entity");
            qsort_function_rva = fixture_symbols.function_rva("qsort");
            qsort_callback_rva = fixture_symbols.function_rva("snapshot_compare_ints");
            engine_asset_size_rva = fixture_symbols.function_rva("engine::Asset::size");
            mutual_beta_rva = fixture_symbols.function_rva("mutual_beta");
            nested_leaf_rva = fixture_symbols.function_rva("snapshot_nested_leaf");
            callback_add_rva = fixture_symbols.function_rva("callback_add");
            callback_rotate_rva = fixture_symbols.function_rva("callback_rotate");
            callback_mask_rva = fixture_symbols.function_rva("callback_mask");
            pointer_retarget_rva = fixture_symbols.function_rva("snapshot_pointer_retarget");
            global_write_helper_rva = fixture_symbols.function_rva("snapshot_global_write_helper");
            output_only_global_rva = fixture_symbols.global_rva("snapshot_output_only_global");
            heap_publish_global_rva = fixture_symbols.global_rva("snapshot_heap_published_object");
            heap_graph_global_rva = fixture_symbols.global_rva("snapshot_heap_graph_published");
            engine_selector_rva = static_cast<std::int64_t>(fixture_symbols.global_rva("engine_selector"));
            engine_state_rva = static_cast<std::int64_t>(fixture_symbols.global_rva("engine_state"));
            const std::array<std::string_view, 20> requested_targets{
                "snapshot_nested_control_flow", "snapshot_static_qsort", "snapshot_kernel_api",
                "engine::Entity::update", "engine::Asset::size", "callback_mask", "abort_path_two",
                "engine::ScriptAsset::size", "mutual_alpha", "update_entity", "snapshot_nested_leaf",
                "qsort", "snapshot_pointer_retarget", "snapshot_kernel_filetime", "snapshot_kernel_heap_publish",
                "snapshot_kernel_heap_graph_publish", "snapshot_kernel_api_tail", "snapshot_global_write_caller",
                "snapshot_global_write_helper", "snapshot_compare_ints",
            };
            ASSERT_TRUE(ensure_snapshot_functions_analyzed(requested_targets)) << analysis_error_;

            // Keep the analyzer-produced signatures as restoration state, then correct only source contracts the PDB omits.
            // The test uses user-provided source ABIs only to replace missing or width-only fixture signatures.
            std::vector<std::pair<std::string, JsonValue>> original_prototypes;
            SnapshotMutationRestore restore_snapshot_prototypes{[&original_prototypes] {
                for (const auto& [function_id, prototype] : original_prototypes)
                    static_cast<void>(BackendServiceIntegrationTest::service().handle(
                        "function/prototype/set", object({{"functionId", function_id}, {"prototype", prototype}})));
            }};
            const auto update_entity_function_id = function_id_for_pdb_name("update_entity");
            const auto update_entity_function =
                service().handle("function/get", object({{"functionId", update_entity_function_id}}));
            auto restorable_update_entity_prototype = update_entity_function.at("prototype");
            // Preserve the original ABI/storage while replacing a native `*param` rendering with valid RPC identifiers.
            auto restorable_update_entity_parameters = restorable_update_entity_prototype.at("parameters").array();
            for (std::size_t ordinal = 0U; ordinal < restorable_update_entity_parameters.size(); ++ordinal)
                restorable_update_entity_parameters[ordinal].object()["name"] = "snapshot_parameter_" + std::to_string(ordinal);
            restorable_update_entity_prototype.object()["parameters"] = JsonValue{std::move(restorable_update_entity_parameters)};
            original_prototypes.emplace_back(update_entity_function_id, restorable_update_entity_prototype);
            const JsonValue::Array update_entity_parameters{
                object({{"id", "snapshot.parameter.0"},
                        {"name", "entity"},
                        {"typeId", "type.integration.entity_pointer"},
                        {"ordinal", std::int64_t{0}}}),
                object({{"id", "snapshot.parameter.1"},
                        {"name", "tick"},
                        {"typeId", "type.int4"},
                        {"ordinal", std::int64_t{1}}}),
            };
            const auto update_entity_prototype = object({{"returnTypeId", "type.int4"},
                                                         {"callingConvention", "unknown"},
                                                         {"compilerSpecId", "windows"},
                                                         {"varargs", false},
                                                         {"noReturn", false},
                                                         {"inline", false},
                                                         {"thisCall", false},
                                                         {"parameters", JsonValue{update_entity_parameters}}});
            // The compiled fixture is `int update_entity(Entity&, int)`; supplying that source ABI keeps its nested virtual
            // calls, object graph, and return width in the test contract instead of inheriting incomplete decompiler guesses.
            static_cast<void>(service().handle(
                "function/prototype/set",
                object({{"functionId", update_entity_function_id}, {"prototype", update_entity_prototype}})));

            // Install complete source ABIs for roots whose prototype metadata is only width-based or omitted. A user
            // signature is authoritative, so setting only its return type would incorrectly discard PDB-proven parameters.
            const auto kernel_api_function_id = function_id_for_pdb_name("snapshot_kernel_api");
            const auto kernel_api_function =
                service().handle("function/get", object({{"functionId", kernel_api_function_id}}));
            auto restorable_kernel_api_prototype = kernel_api_function.at("prototype");
            auto restorable_kernel_api_parameters = restorable_kernel_api_prototype.at("parameters").array();
            for (std::size_t ordinal = 0U; ordinal < restorable_kernel_api_parameters.size(); ++ordinal)
                restorable_kernel_api_parameters[ordinal].object()["name"] =
                    "snapshot_parameter_" + std::to_string(ordinal);
            restorable_kernel_api_prototype.object()["parameters"] =
                JsonValue{std::move(restorable_kernel_api_parameters)};
            original_prototypes.emplace_back(kernel_api_function_id, restorable_kernel_api_prototype);
            const JsonValue::Array kernel_api_parameters{
                object({{"id", "snapshot.parameter.0"},
                        {"name", "seed"},
                        {"typeId", "type.uint4"},
                        {"ordinal", std::int64_t{0}}}),
            };
            const auto kernel_api_prototype = object({{"returnTypeId", "type.uint4"},
                                                      {"callingConvention", "unknown"},
                                                      {"compilerSpecId", "windows"},
                                                      {"varargs", false},
                                                      {"noReturn", false},
                                                      {"inline", false},
                                                      {"thisCall", false},
                                                      {"parameters", JsonValue{kernel_api_parameters}}});
            // An explicit complete source ABI preserves the seed argument when the import boundary clobbers volatile RCX.
            static_cast<void>(service().handle(
                "function/prototype/set",
                object({{"functionId", kernel_api_function_id}, {"prototype", kernel_api_prototype}})));
            const auto qsort_function_id = function_id_for_pdb_name("snapshot_static_qsort");
            const auto qsort_function = service().handle("function/get", object({{"functionId", qsort_function_id}}));
            auto restorable_qsort_prototype = qsort_function.at("prototype");
            auto restorable_qsort_parameters = restorable_qsort_prototype.at("parameters").array();
            for (std::size_t ordinal = 0U; ordinal < restorable_qsort_parameters.size(); ++ordinal)
                restorable_qsort_parameters[ordinal].object()["name"] = "snapshot_parameter_" + std::to_string(ordinal);
            restorable_qsort_prototype.object()["parameters"] = JsonValue{std::move(restorable_qsort_parameters)};
            original_prototypes.emplace_back(qsort_function_id, restorable_qsort_prototype);
            const JsonValue::Array qsort_parameters{
                object({{"id", "snapshot.parameter.0"},
                        {"name", "values"},
                        {"typeId", "type.integration.int_pointer"},
                        {"ordinal", std::int64_t{0}}}),
                object({{"id", "snapshot.parameter.1"},
                        {"name", "count"},
                        {"typeId", "type.uint4"},
                        {"ordinal", std::int64_t{1}}}),
                object({{"id", "snapshot.parameter.2"},
                        {"name", "selected_index"},
                        {"typeId", "type.uint4"},
                        {"ordinal", std::int64_t{2}}}),
            };
            const auto qsort_prototype = object({{"returnTypeId", "type.int4"},
                                                 {"callingConvention", "unknown"},
                                                 {"compilerSpecId", "windows"},
                                                 {"varargs", false},
                                                 {"noReturn", false},
                                                 {"inline", false},
                                                 {"thisCall", false},
                                                 {"parameters", JsonValue{qsort_parameters}}});
            // A complete user ABI keeps the PDB-proven array pointer available after the qsort call clobbers volatile GPRs.
            static_cast<void>(service().handle(
                "function/prototype/set",
                object({{"functionId", qsort_function_id}, {"prototype", qsort_prototype}})));
            const auto nested_leaf_function_id = function_id_for_pdb_name("snapshot_nested_leaf");
            const auto nested_leaf_function =
                service().handle("function/get", object({{"functionId", nested_leaf_function_id}}));
            auto restorable_nested_leaf_prototype = nested_leaf_function.at("prototype");
            auto restorable_nested_leaf_parameters = restorable_nested_leaf_prototype.at("parameters").array();
            for (std::size_t ordinal = 0U; ordinal < restorable_nested_leaf_parameters.size(); ++ordinal)
                restorable_nested_leaf_parameters[ordinal].object()["name"] =
                    "snapshot_parameter_" + std::to_string(ordinal);
            restorable_nested_leaf_prototype.object()["parameters"] =
                JsonValue{std::move(restorable_nested_leaf_parameters)};
            original_prototypes.emplace_back(nested_leaf_function_id, restorable_nested_leaf_prototype);
            const JsonValue::Array nested_leaf_parameters{
                object({{"id", "snapshot.parameter.0"},
                        {"name", "value"},
                        {"typeId", "type.uint4"},
                        {"ordinal", std::int64_t{0}}}),
                object({{"id", "snapshot.parameter.1"},
                        {"name", "depth"},
                        {"typeId", "type.uint4"},
                        {"ordinal", std::int64_t{1}}}),
            };
            const auto nested_leaf_prototype = object({{"returnTypeId", "type.uint4"},
                                                       {"callingConvention", "unknown"},
                                                       {"compilerSpecId", "windows"},
                                                       {"varargs", false},
                                                       {"noReturn", false},
                                                       {"inline", false},
                                                       {"thisCall", false},
                                                       {"parameters", JsonValue{nested_leaf_parameters}}});
            // The PDB proves two unsigned parameters; replace the stale third inferred register without changing the fixture.
            static_cast<void>(service().handle(
                "function/prototype/set",
                object({{"functionId", nested_leaf_function_id}, {"prototype", nested_leaf_prototype}})));
            JsonValue::Array function_id_values;
            function_id_values.reserve(requested_targets.size());

            // Prepare every isolated target directory before submitting one bounded multi-target trace replay.
            for (const auto function_name : requested_targets) {
                failure_phase = std::format("resolving requested target {}", function_name);
                const auto relative_entry = fixture_symbols.function_rva(function_name);
                const auto function_id = function_id_for_pdb_name(function_name);
                const auto function = service().handle("function/get", object({{"functionId", function_id}}));
                const auto preferred_entry = preferred_image_base() + relative_entry;
                ASSERT_EQ(std::stoull(function.at("entry").string(), nullptr, 0), preferred_entry) << function.stringify();

                // Use the projected symbol spelling because project folders follow the active analyzer's naming policy.
                const auto function_test_directory = test_directory_for_function(function_id);
                std::filesystem::create_directories(function_test_directory, error);
                ASSERT_FALSE(error) << error.message();
                const auto snapshot_directory = function_test_directory / "snapshots";
                std::filesystem::remove_all(snapshot_directory, error);
                ASSERT_FALSE(error) << error.message();
                const auto key = std::string{function_name};
                function_ids_by_name.emplace(key, function_id);
                relative_entries_by_name.emplace(key, relative_entry);
                function_id_values.emplace_back(function_id);
            }

            JsonValue result;
            failure_phase = "creating snapshots for the selected multi-target batch";
            try {
                result = service().handle("traceTestSnapshot/create",
                                          object({{"tracePath", project_trace.string()},
                                                  {"functionIds", JsonValue{std::move(function_id_values)}}}));
            } catch (const std::exception& error_exception) {
                FAIL() << "traceTestSnapshot/create batch threw: " << error_exception.what();
            }
            ASSERT_TRUE(result.is_object()) << result.stringify();
            ASSERT_TRUE(result.at("targets").is_array()) << result.stringify();
            ASSERT_EQ(result.at("targets").array().size(), requested_targets.size()) << result.stringify();
            for (const auto function_name : requested_targets) {
                failure_phase = std::format("matching generated snapshots for {}", function_name);
                const auto key = std::string{function_name};
                const auto& function_id = function_ids_by_name.at(key);
                const auto target_iterator = std::ranges::find_if(result.at("targets").array(), [&](const JsonValue& target) {
                    const auto* result_function_id = target.find("functionId");
                    return result_function_id != nullptr && result_function_id->is_string() &&
                           result_function_id->string() == function_id;
                });
                ASSERT_NE(target_iterator, result.at("targets").array().end())
                    << "Batch snapshot result omitted " << function_name << ": " << result.stringify();
                const auto& target = *target_iterator;
                ASSERT_EQ(target.at("status").string(), "created")
                    << "No invocation snapshots were created for " << function_name << ": "
                    << target.at("diagnostics").stringify() << "; result=" << target.stringify();
                ASSERT_GT(target.at("invocationsScanned").integer(), 0) << target.stringify();
                ASSERT_GT(target.at("snapshotsCreated").integer(), 0) << target.stringify();
                ASSERT_EQ(target.at("snapshotsCreated").integer(),
                          static_cast<std::int64_t>(target.at("snapshotFiles").array().size()))
                    << target.stringify();
                if (function_name == "update_entity")
                    ASSERT_EQ(target.at("snapshotsCreated").integer(), target.at("invocationsScanned").integer())
                        << "update_entity must produce one complete snapshot for every observed invocation: "
                        << target.stringify();

                // Load every output path because the trace may produce multiple snapshots for the same function.
                failure_phase = std::format("loading snapshot files for {}", function_name);
                const auto snapshot_directory = test_directory_for_function(function_id) / "snapshots";
                for (const auto& snapshot_file : target.at("snapshotFiles").array()) {
                    auto snapshot_path = std::filesystem::path{snapshot_file.string()};
                    if (!snapshot_path.is_absolute())
                        snapshot_path = snapshot_directory / snapshot_path;
                    std::ifstream snapshot_stream{snapshot_path, std::ios::binary};
                    ASSERT_TRUE(snapshot_stream.good()) << snapshot_path.string();
                    const std::string snapshot_text{std::istreambuf_iterator<char>{snapshot_stream},
                                                    std::istreambuf_iterator<char>{}};
                    auto snapshot = JsonValue::parse(snapshot_text);
                    ASSERT_EQ(static_cast<std::uint64_t>(snapshot.at("targetFunction").at("relativeEntry").integer()),
                              relative_entries_by_name.at(key))
                        << snapshot.stringify();
                    snapshot_files_by_name[key].push_back(snapshot_path);
                    snapshots_by_name[key].push_back(std::move(snapshot));
                }
            }

            prepared_ = true;
        } catch (const std::exception& exception) {
            ADD_FAILURE() << "Snapshot integration threw during " << failure_phase << ": " << exception.what();
        } catch (...) {
            ADD_FAILURE() << "Snapshot integration threw during " << failure_phase << " with an unknown exception.";
        }
#endif
    }

    /// Searches all invocation snapshots for one example-specific contract.
    /// @param function_name PDB name of the target function.
    /// @param predicate Contract that a matching invocation must satisfy.
    /// @return True when any invocation satisfies the contract.
    template <typename Predicate>
    static bool has_matching_snapshot(std::string_view function_name, Predicate&& predicate) {
        const auto found = snapshots_by_name.find(std::string{function_name});
        return found != snapshots_by_name.end() &&
               std::ranges::any_of(found->second, std::forward<Predicate>(predicate));
    }

    /// Serializes a bounded sample to make failed assertions useful without flooding test output.
    /// @param function_name PDB name of the target function.
    /// @return Up to four snapshots capped at 24 KiB, or a missing-snapshot marker.
    static std::string snapshot_debug_details(std::string_view function_name) {
        const auto found = snapshots_by_name.find(std::string{function_name});
        if (found == snapshots_by_name.end())
            return "<no snapshot files>";
        std::string details;
        constexpr std::size_t maximum_debug_snapshots = 4U;
        constexpr std::size_t maximum_debug_characters = 24U * 1024U;
        const auto count = found->second.size() < maximum_debug_snapshots ? found->second.size()
                                                                           : maximum_debug_snapshots;
        for (std::size_t index = 0U; index < count && details.size() < maximum_debug_characters; ++index) {
            const auto serialized = std::format("\n  snapshot {}: {}", index, found->second[index].stringify());
            const auto remaining = maximum_debug_characters - details.size();
            details.append(serialized, 0U, serialized.size() < remaining ? serialized.size() : remaining);
            if (serialized.size() > remaining) {
                details += "\n  <snapshot diagnostics truncated>";
                break;
            }
        }
        return details;
    }

    /// Guards the capture so the expensive trace replay occurs once.
    inline static bool prepared_{};
    /// Stores snapshots by target name for independent matching.
    inline static std::map<std::string, std::vector<JsonValue>> snapshots_by_name;
    /// Stores snapshot paths for runner execution checks.
    inline static std::map<std::string, std::vector<std::filesystem::path>> snapshot_files_by_name;
    /// Maps PDB names to analyzed function identities.
    inline static std::map<std::string, std::string, std::less<>> function_ids_by_name;
    /// Records expected fixture-relative function entries.
    inline static std::map<std::string, std::uint64_t, std::less<>> relative_entries_by_name;
    /// Path to the copied trace used for snapshot generation.
    inline static std::filesystem::path project_trace;
    /// Fixture module identity used by snapshot predicates.
    inline static std::string fixture_module;
    /// Stores update_entity's entry offset in the expanded fixture.
    inline static std::uint64_t update_entity_rva{};
    /// Stores the static CRT qsort entry covered by the direct snapshot assertion.
    inline static std::uint64_t qsort_function_rva{};
    /// Stores the analyzed comparator entry preserved as qsort's callback argument identity.
    inline static std::uint64_t qsort_callback_rva{};
    /// Stores Asset::size's entry offset in the expanded fixture.
    inline static std::uint64_t engine_asset_size_rva{};
    /// Stores mutual_beta's entry offset for recursion checks.
    inline static std::uint64_t mutual_beta_rva{};
    /// Stores the nested leaf entry offset for direct and indirect call checks.
    inline static std::uint64_t nested_leaf_rva{};
    /// Stores callback_add's entry offset for indirect destination checks.
    inline static std::uint64_t callback_add_rva{};
    /// Stores callback_rotate's entry offset for indirect destination checks.
    inline static std::uint64_t callback_rotate_rva{};
    /// Stores callback_mask's entry offset for indirect destination checks.
    inline static std::uint64_t callback_mask_rva{};
    /// Stores the pointer-retarget target offset in the fixture.
    inline static std::uint64_t pointer_retarget_rva{};
    /// Stores the global-write helper offset used by caller-effect validation.
    inline static std::uint64_t global_write_helper_rva{};
    /// Stores the output-only global offset inspected by snapshot predicates.
    inline static std::uint64_t output_only_global_rva{};
    /// Stores the published heap-object global offset.
    inline static std::uint64_t heap_publish_global_rva{};
    /// Stores the published heap-graph global offset.
    inline static std::uint64_t heap_graph_global_rva{};
    /// Stores the engine selector global offset used by fixture state assertions.
    inline static std::int64_t engine_selector_rva{};
    /// Stores the engine state global offset used by input/output assertions.
    inline static std::int64_t engine_state_rva{};
};

/// The Entity::update scenario checks an object receiver, scalar input, global transition, and return value.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleEntityUpdate) {
    EXPECT_TRUE(has_matching_snapshot("engine::Entity::update", [&](const JsonValue& snapshot) {
        const auto& arguments = snapshot.at("arguments").array();
        return arguments.size() == 2U && arguments[0].at("kind").string() == "object_pointer" &&
               arguments[0].at("object").at("offset").integer() == 0 &&
               arguments[1].at("typeFingerprint").string() == "type.int4" &&
               snapshot_bytes_equal(arguments[1].at("bytes"), {4, 0, 0, 0}) &&
               snapshot_has_memory_record(snapshot, "inputs", "function_argument", 0, "", 0, 8, {22, 0, 0, 0}) &&
               snapshot_has_memory_record(snapshot, "inputs", "module_global", 0, fixture_module, engine_state_rva, 0,
                                          {59, 0, 0, 0}) &&
               snapshot_has_memory_record(snapshot, "expectedOutputs", "module_global", 0, fixture_module,
                                          engine_state_rva, 0,
                                          {85, 0, 0, 0}) &&
               snapshot.at("mockCalls").array().empty() &&
               snapshot.at("expectedReturn").at("typeFingerprint").string() == "type.int4" &&
               snapshot_bytes_equal(snapshot.at("expectedReturn").at("bytes"), {26, 0, 0, 0});
    })) << "No engine::Entity::update snapshot matched the object/global input, global output, and return example"
        << snapshot_debug_details("engine::Entity::update");
}

/// The Asset::size scenario checks that its receiver object and PDB-proven unsigned result keep their source widths.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleAssetSize) {
    EXPECT_TRUE(has_matching_snapshot("engine::Asset::size", [](const JsonValue& snapshot) {
        const auto& arguments = snapshot.at("arguments").array();
        return arguments.size() == 1U && arguments.front().at("kind").string() == "object_pointer" &&
               arguments.front().at("object").at("offset").integer() == 0 &&
               snapshot_has_memory_record(snapshot, "inputs", "function_argument", 0, "", 0, 8, {1}) &&
               snapshot.at("mockCalls").array().empty() &&
                snapshot.at("expectedReturn").at("typeFingerprint").string() == "type.uint4" &&
                snapshot_bytes_equal(snapshot.at("expectedReturn").at("bytes"), {1, 0, 0, 0});
    })) << "No engine::Asset::size snapshot matched its object input and uint4 return";
}

/// The callback_mask scenario checks that callback invocations and their scalar effects survive snapshot capture.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleCallbackMask) {
    const auto has_documented_callback_sample = has_matching_snapshot("callback_mask", [](const JsonValue& snapshot) {
        const auto& arguments = snapshot.at("arguments").array();
        return arguments.size() == 1U && arguments.front().at("kind").string() == "scalar" &&
               arguments.front().at("typeFingerprint").string() == "type.uint4" &&
               snapshot_bytes_equal(arguments.front().at("bytes"), {153, 0, 0, 0}) &&
               snapshot.at("inputs").array().empty() && snapshot.at("mockCalls").array().empty() &&
               snapshot.at("expectedReturn").at("typeFingerprint").string() == "type.uint4" &&
               snapshot_bytes_equal(snapshot.at("expectedReturn").at("bytes"), {60, 165, 165, 0});
    });
    // A recording may capture a different callback argument; its output must still prove the function's mask rule.
    const auto has_semantically_matching_callback = has_matching_snapshot("callback_mask", [](const JsonValue& snapshot) {
        const auto& arguments = snapshot.at("arguments").array();
        if (arguments.size() != 1U || arguments.front().at("kind").string() != "scalar" ||
            arguments.front().at("typeFingerprint").string() != "type.uint4" ||
            !snapshot.at("inputs").array().empty() || !snapshot.at("mockCalls").array().empty() ||
            snapshot.at("expectedReturn").at("typeFingerprint").string() != "type.uint4")
            return false;
        const auto input = snapshot_u32(arguments.front().at("bytes"));
        const auto output = snapshot_u32(snapshot.at("expectedReturn").at("bytes"));
        return input.has_value() && output.has_value() && *output == ((*input ^ 0xffa5a5a5U) & 0x00ffffffU);
    });
    EXPECT_TRUE(has_documented_callback_sample || has_semantically_matching_callback)
        << "No callback_mask snapshot matched the supplied input/result example or the function's mask rule";
}

/// The abort_path_two scenario checks that an early-abort path records its completion and outputs.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleAbortPathTwo) {
    EXPECT_TRUE(has_matching_snapshot("abort_path_two", [&](const JsonValue& snapshot) {
        return snapshot.at("arguments").array().empty() && snapshot.at("expectedReturn").is_null() &&
               snapshot.at("mockCalls").array().empty() &&
               snapshot_has_memory_record(snapshot, "inputs", "module_global", 0, fixture_module,
                                          engine_selector_rva, 0,
                                          {3, 0, 0, 0}) &&
               snapshot_has_memory_record(snapshot, "inputs", "module_global", 0, fixture_module,
                                          engine_state_rva, 0,
                                          {54, 0, 0, 0}) &&
               snapshot_has_memory_record(snapshot, "expectedOutputs", "module_global", 0, fixture_module,
                                          engine_state_rva, 0,
                                          {56, 0, 0, 0});
    })) << "No abort_path_two snapshot matched its two global inputs and global output"
        << snapshot_debug_details("abort_path_two");
}

/// The ScriptAsset::size scenario checks entry bytes, a second method receiver, and its return contract independently.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleScriptAssetSize) {
    EXPECT_TRUE(has_matching_snapshot("engine::ScriptAsset::size", [&](const JsonValue& snapshot) {
        const auto& arguments = snapshot.at("arguments").array();
        const auto& mock_calls = snapshot.at("mockCalls").array();
        if (arguments.size() != 1U || arguments.front().at("kind").string() != "object_pointer" ||
            mock_calls.size() != 1U ||
            !snapshot_has_memory_record(snapshot, "inputs", "function_argument", 0, "", 0, 16,
                                        {0, 16, 0, 0}))
            return false;
        const auto& mock = mock_calls.front();
        const auto& effects = mock.at("effects").array();
        const auto& mock_arguments = mock.at("arguments").array();
        if (effects.size() != 1U || mock_arguments.size() != 1U ||
            mock_arguments.front().at("kind").string() != "object_pointer")
            return false;
        const auto& effect_path = effects.front().at("path");
        const auto& effect_root = effect_path.at("root");
        return mock.at("callee").at("module").string() == fixture_module &&
               mock.at("callee").at("relativeEntry").integer() ==
                   static_cast<std::int64_t>(engine_asset_size_rva) &&
               mock_arguments.front().at("object").at("offset").integer() == 0 &&
               effect_root.at("kind").string() == "mock_argument" && effect_root.at("argumentIndex").integer() == 0 &&
               effect_root.at("callOrdinal").integer() == 0 && effect_root.at("callArgumentIndex").integer() == 0 &&
               effect_root.at("module").string().empty() && effect_root.at("relativeAddress").integer() == 0 &&
               effect_path.at("steps").is_array() && effect_path.at("steps").array().empty() &&
               effects.front().at("path").at("byteOffset").integer() == 16 &&
               snapshot_bytes_equal(effects.front().at("bytes"), {0, 16, 0, 0}) &&
                mock.at("result").at("typeFingerprint").string() == "type.uint4" &&
                snapshot_bytes_equal(mock.at("result").at("bytes"), {2, 0, 0, 0}) &&
                snapshot.at("expectedReturn").at("typeFingerprint").string() == "type.uint4" &&
               snapshot_bytes_equal(snapshot.at("expectedReturn").at("bytes"), {2, 16, 0, 0});
    })) << "No engine::ScriptAsset::size snapshot matched its engine::Asset::size mock result and object effect";
}

/// The mutual_alpha scenario checks that a mutually recursive function retains its call and return state.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleMutualAlpha) {
    EXPECT_TRUE(has_matching_snapshot("mutual_alpha", [&](const JsonValue& snapshot) {
        const auto& arguments = snapshot.at("arguments").array();
        const auto& mock_calls = snapshot.at("mockCalls").array();
        if (arguments.size() != 1U || arguments.front().at("kind").string() != "scalar" ||
            arguments.front().at("typeFingerprint").string() != "type.int4" ||
            !snapshot_bytes_equal(arguments.front().at("bytes"), {3, 0, 0, 0}) || mock_calls.size() != 1U)
            return false;
        const auto& mock = mock_calls.front();
        const auto& mock_arguments = mock.at("arguments").array();
        return snapshot.at("abi").at("architecture").string() == "x86:LE:64:default" &&
               snapshot.at("abi").at("pointerWidth").integer() == 64 &&
               snapshot.at("abi").at("callingConvention").string() == "windows-x64" &&
               // The fingerprint preserves the source PDB's __cdecl prototype even though snapshots normalize its ABI.
               snapshot.at("abi").at("prototypeFingerprint").string() == "fnv1a64:c83b770cae148465" &&
               snapshot.at("invocation").at("completion").string() == "normal_return" &&
               snapshot.at("invocation").at("hermetic").boolean() &&
               snapshot.at("invocation").at("exceptionType").string().empty() &&
               snapshot.at("objects").array().empty() && snapshot.at("pointerEdges").array().empty() &&
               snapshot.at("inputs").array().empty() && snapshot.at("expectedOutputs").array().empty() &&
               mock.at("callee").at("module").string() == fixture_module &&
               mock.at("callee").at("relativeEntry").integer() == static_cast<std::int64_t>(mutual_beta_rva) &&
               mock.at("callOrdinal").integer() == 0 &&
               mock.at("calleeOccurrence").integer() == 0 && mock_arguments.size() == 1U &&
               mock_arguments.front().at("kind").string() == "scalar" &&
               mock_arguments.front().at("typeFingerprint").string() == "type.int4" &&
               snapshot_bytes_equal(mock_arguments.front().at("bytes"), {2, 0, 0, 0}) &&
               mock.at("result").at("typeFingerprint").string() == "type.int4" &&
               snapshot_bytes_equal(mock.at("result").at("bytes"), {6, 0, 0, 0}) &&
               mock.at("completion").string() == "normal_return" && mock.at("exceptionType").string().empty() &&
               mock.at("effects").array().empty() &&
               snapshot.at("expectedReturn").at("typeFingerprint").string() == "type.int4" &&
               snapshot_bytes_equal(snapshot.at("expectedReturn").at("bytes"), {7, 0, 0, 0});
    })) << "No mutual_alpha snapshot matched its recursive mutual_beta result and caller return"
         << snapshot_debug_details("mutual_alpha");

    // The recursive beta result must feed alpha's final addition while both return boundaries remain distinguishable.
}

/// The Windows API scenario checks that an imported kernel call is recorded with its arguments and result.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleKernelApi) {
    EXPECT_TRUE(has_matching_snapshot("snapshot_kernel_api", [&](const JsonValue& snapshot) {
        const auto& arguments = snapshot.at("arguments").array();
        const auto& calls = snapshot.at("mockCalls").array();
        if (arguments.size() != 1U || arguments.front().at("kind").string() != "scalar" || calls.size() != 1U)
            return false;
        const auto& call = calls.front();
        const auto& callee = call.at("callee");
        const auto* call_result = call.find("result");
        const auto* call_result_bytes = call_result != nullptr ? call_result->find("bytes") : nullptr;
        const auto* expected_return = snapshot.find("expectedReturn");
        const auto* expected_return_bytes = expected_return != nullptr ? expected_return->find("bytes") : nullptr;
        if (call_result_bytes == nullptr || expected_return_bytes == nullptr)
            return false;
        const auto seed = snapshot_u32(arguments.front().at("bytes"));
        const auto observed_ticks = snapshot_u32(*call_result_bytes);
        const auto expected_return_value = snapshot_u32(*expected_return_bytes);
        return !callee.at("module").string().empty() && callee.at("module").string() != fixture_module && seed &&
               observed_ticks && expected_return_value && call.at("verifyArguments").boolean() &&
               call.at("arguments").array().empty() &&
               *expected_return_value == ((*seed ^ *observed_ticks) + 0x51U);
    })) << "No snapshot captured the imported GetTickCount result as an external call boundary"
        << snapshot_debug_details("snapshot_kernel_api");

    // The external API's sole FILETIME pointer must retain its target-object identity and output-only byte changes.
}

/// The FILETIME scenario checks that pointer identity and bounded output bytes survive a kernel call.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleKernelFiletime) {
    EXPECT_TRUE(has_matching_snapshot("snapshot_kernel_filetime", [&](const JsonValue& snapshot) {
        const auto* arguments_value = snapshot.find("arguments");
        const auto* calls_value = snapshot.find("mockCalls");
        const auto* expected_return = snapshot.find("expectedReturn");
        if (arguments_value == nullptr || !arguments_value->is_array() ||
            arguments_value->array().size() != 1U || calls_value == nullptr || !calls_value->is_array() ||
            calls_value->array().size() != 1U || expected_return == nullptr || expected_return->is_null())
            return false;
        const auto& target_argument = arguments_value->array().front();
        const auto& call = calls_value->array().front();
        const auto* callee = call.find("callee");
        const auto* api_module = callee != nullptr ? callee->find("module") : nullptr;
        const auto* api_arguments = call.find("arguments");
        const auto* effects_value = call.find("effects");
        const auto* result_value = call.find("result");
        const auto* verify_arguments = call.find("verifyArguments");
        const auto* target_kind = target_argument.find("kind");
        const auto* target_type = target_argument.find("typeFingerprint");
        const auto* object_reference = target_argument.find("object");
        if (api_arguments == nullptr || !api_arguments->is_array() || api_arguments->array().size() != 1U)
            return false;
        const auto& api_argument = api_arguments->array().front();
        const auto* api_kind = api_argument.find("kind");
        const auto* api_type = api_argument.find("typeFingerprint");
        const auto* api_object = api_argument.find("object");
        const auto* target_object_id = object_reference != nullptr ? object_reference->find("objectId") : nullptr;
        const auto* api_object_id = api_object != nullptr ? api_object->find("objectId") : nullptr;
        const auto* return_bytes = expected_return->find("bytes");
        if (api_module == nullptr || !api_module->is_string() || api_module->string() == fixture_module ||
            verify_arguments == nullptr || !verify_arguments->is_boolean() || !verify_arguments->boolean() ||
            effects_value == nullptr || !effects_value->is_array() ||
            effects_value->array().empty() || (result_value != nullptr && !result_value->is_null()) ||
            target_kind == nullptr || !target_kind->is_string() || target_kind->string() != "object_pointer" ||
            target_type == nullptr || !target_type->is_string() || api_kind == nullptr || !api_kind->is_string() ||
            api_kind->string() != "object_pointer" || api_type == nullptr || !api_type->is_string() ||
            target_type->string() != api_type->string() || target_object_id == nullptr ||
            !target_object_id->is_number() || api_object_id == nullptr || !api_object_id->is_number() ||
            target_object_id->integer() != api_object_id->integer() || return_bytes == nullptr ||
            !return_bytes->is_array() || return_bytes->array().size() != 4U)
            return false;
        return std::ranges::any_of(effects_value->array(), [](const JsonValue& effect) {
            const auto* path = effect.find("path");
            const auto* root = path != nullptr ? path->find("root") : nullptr;
            const auto* kind = root != nullptr ? root->find("kind") : nullptr;
            const auto* argument_index = root != nullptr ? root->find("argumentIndex") : nullptr;
            const auto* call_argument_index = root != nullptr ? root->find("callArgumentIndex") : nullptr;
            const auto* bytes = effect.find("bytes");
            return kind != nullptr && kind->is_string() && kind->string() == "mock_argument" &&
                   argument_index != nullptr && argument_index->is_number() && argument_index->integer() == 0 &&
                   call_argument_index != nullptr && call_argument_index->is_number() &&
                   call_argument_index->integer() == 0 && bytes != nullptr && bytes->is_array() &&
                   !bytes->array().empty();
        });
    })) << "No snapshot captured GetSystemTimeAsFileTime's typed pointer input and output-only writes"
        << snapshot_debug_details("snapshot_kernel_filetime");

    // A bounded allocation return must become a mock-return root whose object can be published through a global edge.
}

/// The heap-publish scenario checks that a heap object published through a global is represented.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleKernelHeapPublish) {
    EXPECT_TRUE(has_matching_snapshot("snapshot_kernel_heap_publish", [&](const JsonValue& snapshot) {
        const auto* calls_value = snapshot.find("mockCalls");
        const auto* objects_value = snapshot.find("objects");
        const auto* entry_edges_value = snapshot.find("pointerEdges");
        const auto* final_edges_value = snapshot.find("expectedPointerEdges");
        const auto* expected_return = snapshot.find("expectedReturn");
        const auto* expected_return_bytes = expected_return != nullptr ? expected_return->find("bytes") : nullptr;
        if (calls_value == nullptr || !calls_value->is_array() || calls_value->array().size() != 1U ||
            objects_value == nullptr || !objects_value->is_array() || entry_edges_value == nullptr ||
            !entry_edges_value->is_array() || final_edges_value == nullptr || !final_edges_value->is_array() ||
            expected_return == nullptr || !expected_return->is_object() || expected_return_bytes == nullptr ||
            !snapshot_bytes_equal(*expected_return_bytes, {204, 4, 0, 0}))
            return false;
        const auto& call = calls_value->array().front();
        const auto* callee = call.find("callee");
        const auto* module = callee != nullptr ? callee->find("module") : nullptr;
        const auto* arguments = call.find("arguments");
        const auto* result = call.find("result");
        const auto* first_argument_kind =
            arguments != nullptr && arguments->is_array() && arguments->array().size() == 2U
                ? arguments->array()[0].find("kind")
                : nullptr;
        const auto* second_argument_kind =
            arguments != nullptr && arguments->is_array() && arguments->array().size() == 2U
                ? arguments->array()[1].find("kind")
                : nullptr;
        const auto* result_kind = result != nullptr ? result->find("kind") : nullptr;
        if (module == nullptr || !module->is_string() || module->string() == fixture_module ||
            arguments == nullptr || !arguments->is_array() || arguments->array().size() != 2U ||
            first_argument_kind == nullptr || !first_argument_kind->is_string() ||
            first_argument_kind->string() != "scalar" || second_argument_kind == nullptr ||
            !second_argument_kind->is_string() || second_argument_kind->string() != "scalar" ||
            result_kind == nullptr || !result_kind->is_string() || result_kind->string() != "object_pointer")
            return false;
        const auto* result_object = result->find("object");
        const auto* result_object_id = result_object != nullptr ? result_object->find("objectId") : nullptr;
        if (result_object_id == nullptr || !result_object_id->is_number())
            return false;
        const auto published_object = std::ranges::find_if(objects_value->array(), [&](const JsonValue& object) {
            const auto* identity = object.find("objectId");
            const auto* size = object.find("byteSize");
            return identity != nullptr && identity->is_number() &&
                   identity->integer() == result_object_id->integer() && size != nullptr && size->is_number() &&
                   size->integer() >= 8;
        });
        if (published_object == objects_value->array().end())
            return false;
        std::optional<std::int64_t> global_object_id;
        for (const auto& object : objects_value->array()) {
            const auto* identity = object.find("objectId");
            const auto* aliases = object.find("aliases");
            if (identity == nullptr || !identity->is_number() || aliases == nullptr || !aliases->is_array())
                continue;
            const bool owns_published_global = std::ranges::any_of(aliases->array(), [&](const JsonValue& alias) {
                const auto* root = alias.find("root");
                return root != nullptr && root->find("kind") != nullptr && root->at("kind").is_string() &&
                       root->at("kind").string() == "module_global" && root->find("module") != nullptr &&
                       root->at("module").is_string() && root->at("module").string() == fixture_module &&
                       root->find("relativeAddress") != nullptr && root->at("relativeAddress").is_number() &&
                       root->at("relativeAddress").integer() ==
                           static_cast<std::int64_t>(heap_publish_global_rva);
            });
            if (owns_published_global)
                global_object_id = identity->integer();
        }
        if (!global_object_id)
            return false;
        const auto edge_matches_global_slot = [&](const JsonValue& edge) {
            const auto* source_object_id = edge.find("sourceObjectId");
            const auto* source_offset = edge.find("sourceOffset");
            return source_object_id != nullptr && source_object_id->is_number() && source_offset != nullptr &&
                   source_offset->is_number() && source_object_id->integer() == *global_object_id &&
                   source_offset->integer() == 0;
        };
        const auto entry_edge = std::ranges::find_if(entry_edges_value->array(), edge_matches_global_slot);
        const auto final_edge = std::ranges::find_if(final_edges_value->array(), [&](const JsonValue& edge) {
            const auto* target = edge.find("target");
            const auto* target_object_id = target != nullptr ? target->find("objectId") : nullptr;
            const auto* target_offset = target != nullptr ? target->find("offset") : nullptr;
            return edge_matches_global_slot(edge) && target != nullptr && target->is_object() &&
                   target_object_id != nullptr && target_object_id->is_number() &&
                   target_object_id->integer() == result_object_id->integer() && target_offset != nullptr &&
                   target_offset->is_number() && target_offset->integer() == 0;
        });
        const auto* entry_target =
            entry_edge != entry_edges_value->array().end() ? entry_edge->find("target") : nullptr;
        return entry_edge != entry_edges_value->array().end() && entry_target != nullptr && entry_target->is_null() &&
               final_edge != final_edges_value->array().end() &&
               snapshot_has_memory_record(snapshot, "expectedOutputs", "mock_return", 0, "", 0, 0,
                                          {0x45, 0x03, 0, 0, 0x89, 0x07, 0, 0});
    })) << "No snapshot materialized LocalAlloc's bounded mock-return object and published its final global edge"
        << snapshot_debug_details("snapshot_kernel_heap_publish");

    // Separate LocalAlloc calls must become distinct graph nodes, and the caller's pointer store must survive as a
    // final edge between those nodes instead of raw process-address bytes.
}

/// The heap-graph scenario checks that connected published objects retain their relationships.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleKernelHeapGraphPublish) {
    std::string heap_graph_mismatch;
    EXPECT_TRUE(has_matching_snapshot("snapshot_kernel_heap_graph_publish", [&](const JsonValue& snapshot) {
        const auto reject = [&](std::string_view reason) {
            heap_graph_mismatch = reason;
            return false;
        };
        const auto* calls_value = snapshot.find("mockCalls");
        const auto* objects_value = snapshot.find("objects");
        const auto* final_edges_value = snapshot.find("expectedPointerEdges");
        if (calls_value == nullptr || !calls_value->is_array() || calls_value->array().size() != 2U ||
            objects_value == nullptr || !objects_value->is_array() || final_edges_value == nullptr ||
            !final_edges_value->is_array())
            return reject("expected exactly two mock calls, an object list, and final pointer edges");
        std::array<std::int64_t, 2U> allocated_object_ids{};
        for (std::size_t ordinal = 0U; ordinal < calls_value->array().size(); ++ordinal) {
            const auto& call = calls_value->array()[ordinal];
            const auto* result = call.find("result");
            if (call.at("callOrdinal").integer() != static_cast<std::int64_t>(ordinal) || result == nullptr ||
                !result->is_object() || result->at("kind").string() != "object_pointer" ||
                !result->at("object").is_object())
                return reject("a LocalAlloc result is missing or has an unexpected call ordinal");
            allocated_object_ids[ordinal] = result->at("object").at("objectId").integer();
        }
        if (allocated_object_ids[0] == allocated_object_ids[1])
            return reject("the two LocalAlloc calls resolved to the same snapshot object");
        const auto global_object = std::ranges::find_if(objects_value->array(), [&](const JsonValue& object) {
            const auto* aliases = object.find("aliases");
            return aliases != nullptr && aliases->is_array() &&
                   std::ranges::any_of(aliases->array(), [&](const JsonValue& alias) {
                       const auto& root = alias.at("root");
                       return root.at("kind").string() == "module_global" &&
                              root.at("module").string() == fixture_module &&
                              root.at("relativeAddress").integer() ==
                                  static_cast<std::int64_t>(heap_graph_global_rva);
                    });
        });
        if (global_object == objects_value->array().end())
            return reject("the published module global has no materialized snapshot object");
        const auto root_publish_edge = std::ranges::find_if(
            final_edges_value->array(), [&](const JsonValue& edge) {
                const auto& target = edge.at("target");
                return edge.at("sourceObjectId").integer() == global_object->at("objectId").integer() &&
                       edge.at("sourceOffset").integer() == 0 && target.is_object() &&
                       target.at("objectId").integer() == allocated_object_ids[0];
            });
        const auto linked_child_edge = std::ranges::find_if(
            final_edges_value->array(), [&](const JsonValue& edge) {
                const auto& target = edge.at("target");
                return edge.at("sourceObjectId").integer() == allocated_object_ids[0] &&
                       edge.at("sourceOffset").integer() == 8 && target.is_object() &&
                       target.at("objectId").integer() == allocated_object_ids[1];
            });
        if (root_publish_edge == final_edges_value->array().end())
            return reject("the module global's final pointer does not target the first allocation");
        if (linked_child_edge == final_edges_value->array().end())
            return reject("the first allocation's final next pointer does not target the second allocation");
        if (!snapshot_has_memory_record(snapshot, "expectedOutputs", "mock_return", 0, "", 0, 0,
                                        {0x35, 0x01, 0, 0}, 0))
            return reject("the first LocalAlloc object is missing its expected payload bytes");
        if (!snapshot_has_memory_record(snapshot, "expectedOutputs", "mock_return", 0, "", 0, 0,
                                        {0x46, 0x02, 0, 0}, 1))
            return reject("the second LocalAlloc object is missing its expected payload bytes");
        return true;
    })) << "No snapshot retained both allocated nodes, their portable link, and caller-written payloads; matcher: "
         << heap_graph_mismatch
         << snapshot_debug_details("snapshot_kernel_heap_graph_publish");

    // A terminal indirect transfer must retain its real external destination and delegated return value.
}

/// The tail-call scenario checks that a kernel API reached through a tail transfer is captured.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleKernelApiTail) {
    EXPECT_TRUE(has_matching_snapshot("snapshot_kernel_api_tail", [&](const JsonValue& snapshot) {
        const auto* calls_value = snapshot.find("mockCalls");
        const auto* expected_return = snapshot.find("expectedReturn");
        if (calls_value == nullptr || !calls_value->is_array() || calls_value->array().size() != 1U ||
            expected_return == nullptr || !expected_return->is_object())
            return false;
        const auto& call = calls_value->array().front();
        const auto* callee = call.find("callee");
        const auto* module = callee != nullptr ? callee->find("module") : nullptr;
        const auto* arguments = call.find("arguments");
        const auto* verified = call.find("verifyArguments");
        const auto* completion = call.find("completion");
        const auto* result = call.find("result");
        const auto* result_bytes = result != nullptr ? result->find("bytes") : nullptr;
        const auto* expected_bytes = expected_return->find("bytes");
        return module != nullptr && module->is_string() && module->string() != fixture_module &&
               arguments != nullptr && arguments->is_array() && arguments->array().empty() &&
               verified != nullptr && verified->is_boolean() && verified->boolean() &&
               completion != nullptr && completion->is_string() && completion->string() == "normal_return" &&
               result != nullptr && result->is_object() && result_bytes != nullptr && result_bytes->is_array() &&
               expected_bytes != nullptr && expected_bytes->is_array() &&
               snapshot_byte_arrays_equal(*result_bytes, *expected_bytes);
    })) << "No snapshot recorded the terminal indirect Kernel32 transfer and its delegated result"
        << snapshot_debug_details("snapshot_kernel_api_tail");

    // An opaque helper's global write must be applied and compared even when its caller never reloads that global.
}

/// The global-write caller scenario checks caller-visible state after a callee mutation.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleGlobalWriteCaller) {
    EXPECT_TRUE(has_matching_snapshot("snapshot_global_write_caller", [&](const JsonValue& snapshot) {
        const auto* calls_value = snapshot.find("mockCalls");
        const auto* expected_return = snapshot.find("expectedReturn");
        if (calls_value == nullptr || !calls_value->is_array() || calls_value->array().size() != 1U ||
            expected_return == nullptr || !expected_return->is_object())
            return false;
        const auto& call = calls_value->array().front();
        const auto* callee = call.find("callee");
        const auto* module = callee != nullptr ? callee->find("module") : nullptr;
        const auto* entry = callee != nullptr ? callee->find("relativeEntry") : nullptr;
        const auto* arguments = call.find("arguments");
        if (module == nullptr || !module->is_string() || module->string() != fixture_module || entry == nullptr ||
            !entry->is_number() || entry->integer() != static_cast<std::int64_t>(global_write_helper_rva) ||
            arguments == nullptr || !arguments->is_array() || arguments->array().size() != 1U ||
            arguments->array().front().at("kind").string() != "scalar" ||
            !snapshot_bytes_equal(arguments->array().front().at("bytes"), {36, 0, 0, 0}) ||
            !snapshot_has_memory_record(call, "effects", "module_global", 0, fixture_module,
                                        static_cast<std::int64_t>(output_only_global_rva), 0, {46, 92, 90, 90}) ||
            !snapshot_has_memory_record(snapshot, "expectedOutputs", "module_global", 0, fixture_module,
                                        static_cast<std::int64_t>(output_only_global_rva), 0, {46, 92, 90, 90}) ||
            !snapshot_bytes_equal(expected_return->at("bytes"), {99, 51, 34, 17}))
            return false;
        return std::ranges::any_of(snapshot.at("objects").array(), [&](const JsonValue& object) {
            const auto* aliases = object.find("aliases");
            if (aliases == nullptr || !aliases->is_array())
                return false;
            return std::ranges::any_of(aliases->array(), [&](const JsonValue& alias) {
                const auto* root = alias.find("root");
                return root != nullptr && root->find("kind") != nullptr &&
                       root->at("kind").string() == "module_global" &&
                       root->at("module").string() == fixture_module &&
                       root->at("relativeAddress").integer() ==
                           static_cast<std::int64_t>(output_only_global_rva);
            });
        });
    })) << "No snapshot preserved an output-only same-image callee global write"
        << snapshot_debug_details("snapshot_global_write_caller");
}

/// The global-write helper scenario checks the helper's global input and output records.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleGlobalWriteHelper) {
    EXPECT_TRUE(has_matching_snapshot("snapshot_global_write_helper", [&](const JsonValue& snapshot) {
        return snapshot.at("arguments").array().size() == 1U &&
               snapshot_bytes_equal(snapshot.at("arguments").array().front().at("bytes"), {36, 0, 0, 0}) &&
               snapshot_bytes_equal(snapshot.at("expectedReturn").at("bytes"), {96, 51, 34, 17}) &&
               snapshot_has_memory_record(snapshot, "expectedOutputs", "module_global", 0, fixture_module,
                                          static_cast<std::int64_t>(output_only_global_rva), 0,
                                          {46, 92, 90, 90});
    })) << "No direct helper snapshot retained its output-only module-global write"
         << snapshot_debug_details("snapshot_global_write_helper");

    // The CRT call must carry the sorted caller-owned bytes back through a mock pointer effect, and the caller's
    // modulo-indexed read must select the recorded element from that post-sort array.
}

/// The static qsort scenario checks the CRT boundary and callback behavior.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleStaticQsort) {
    EXPECT_TRUE(has_matching_snapshot("snapshot_static_qsort", [&](const JsonValue& snapshot) {
        const auto* calls_value = snapshot.find("mockCalls");
        if (calls_value == nullptr || !calls_value->is_array() || calls_value->array().size() != 1U)
            return false;
        const auto& call = calls_value->array().front();
        const auto* callee = call.find("callee");
        const auto* module = callee != nullptr ? callee->find("module") : nullptr;
        const auto* verified_arguments = call.find("verifyArguments");
        const auto* arguments = call.find("arguments");
        const auto* effects_value = call.find("effects");
        if (module == nullptr || !module->is_string() || module->string() != fixture_module ||
            verified_arguments == nullptr || !verified_arguments->is_boolean() || !verified_arguments->boolean() ||
            arguments == nullptr || !arguments->is_array() || arguments->array().size() < 4U ||
            effects_value == nullptr || !effects_value->is_array() || effects_value->array().empty())
            return false;
        const auto& effects = effects_value->array();
        // Malformed effect paths must make this candidate fail cleanly so the test can print its serialized evidence.
        const bool has_array_effect = std::ranges::any_of(effects, [](const JsonValue& effect) {
            const auto* path = effect.find("path");
            const auto* root = path != nullptr ? path->find("root") : nullptr;
            const auto* kind = root != nullptr ? root->find("kind") : nullptr;
            const auto* argument_index = root != nullptr ? root->find("argumentIndex") : nullptr;
            const auto* call_argument_index = root != nullptr ? root->find("callArgumentIndex") : nullptr;
            return kind != nullptr && kind->is_string() && kind->string() == "mock_argument" &&
                   argument_index != nullptr && argument_index->is_number() && argument_index->integer() == 0 &&
                   call_argument_index != nullptr && call_argument_index->is_number() &&
                   call_argument_index->integer() == 0;
        });
        // The array changes inside qsort's mock boundary, so its portable post-call bytes belong to call effects.
        const bool has_sorted_output = std::ranges::any_of(effects, [](const JsonValue& effect) {
            const auto* bytes = effect.find("bytes");
            return bytes != nullptr && snapshot_bytes_equal(*bytes,
                                                             {7, 0, 0, 0, 9, 0, 0, 0, 18, 0, 0, 0, 23, 0, 0, 0,
                                                              41, 0, 0, 0});
        });
        // Preserve both sides of the in-place CRT operation so a snapshot cannot pass with only its sorted result.
        const bool has_unsorted_input = snapshot_has_memory_record(
            snapshot, "inputs", "function_argument", 0, "", 0, 0,
            {41, 0, 0, 0, 7, 0, 0, 0, 23, 0, 0, 0, 9, 0, 0, 0, 18, 0, 0, 0});
        const auto* expected_return = snapshot.find("expectedReturn");
        const auto* result_type = expected_return != nullptr ? expected_return->find("typeFingerprint") : nullptr;
        const auto* result_bytes = expected_return != nullptr ? expected_return->find("bytes") : nullptr;
        const bool has_selected_result = result_type != nullptr && result_type->is_string() &&
                                         result_type->string() == "type.int4" && result_bytes != nullptr &&
                                         snapshot_bytes_equal(*result_bytes, {18, 0, 0, 0});
        return has_array_effect && has_sorted_output && has_unsorted_input && has_selected_result;
    })) << "No snapshot preserved qsort's unsorted entry array, sorted caller-array effect, and selected result"
        << snapshot_debug_details("snapshot_static_qsort");

    // This recorded seed reaches both add and rotate from one nested path; the other table entry is covered by the
    // per-invocation callback test, whose trace selects all four table positions.
}

/// The real static CRT qsort target preserves its callback identity and both array boundary states.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleQsortFunction) {
    EXPECT_TRUE(has_matching_snapshot("qsort", [&](const JsonValue& snapshot) {
        const auto& arguments = snapshot.at("arguments").array();
        if (arguments.size() != 4U || arguments[0].at("kind").string() != "object_pointer" ||
            arguments[1].at("bytes").array().size() != 8U || arguments[2].at("bytes").array().size() != 8U ||
            arguments[3].at("kind").string() != "function_pointer")
            return false;

        const auto& callback_identity = arguments[3].at("functionTarget");
        if (callback_identity.at("module").string() != fixture_module ||
            callback_identity.at("relativeEntry").integer() != static_cast<std::int64_t>(qsort_callback_rva) ||
            snapshot_u64(arguments[1].at("bytes")) != 5U || snapshot_u64(arguments[2].at("bytes")) != 4U)
            return false;

        const auto root_object_id = arguments[0].at("object").at("objectId").integer();
        const auto has_comparator_call = std::ranges::any_of(snapshot.at("mockCalls").array(), [&](const auto& call) {
            const auto& callee = call.at("callee");
            const auto& callback_arguments = call.at("arguments").array();
            if (callee.at("module").string() != fixture_module ||
                callee.at("relativeEntry").integer() != static_cast<std::int64_t>(qsort_callback_rva) ||
                callback_arguments.size() != 2U)
                return false;
            return std::ranges::all_of(callback_arguments, [&](const auto& callback_argument) {
                return callback_argument.at("kind").string() == "object_pointer" &&
                       callback_argument.at("object").at("objectId").integer() == root_object_id &&
                       callback_argument.at("object").at("offset").integer() >= 0 &&
                       callback_argument.at("object").at("offset").integer() < 20;
            });
        });

        // The function-level boundary must show the exact in-place transformation around the callback sequence.
        return has_comparator_call && snapshot.at("expectedReturn").is_null() &&
               snapshot_has_memory_record(snapshot, "inputs", "function_argument", 0, "", 0, 0,
                                          {41, 0, 0, 0, 7, 0, 0, 0, 23, 0, 0, 0, 9, 0, 0, 0, 18, 0, 0, 0}) &&
               snapshot_has_memory_record(snapshot, "expectedOutputs", "function_argument", 0, "", 0, 0,
                                          {7, 0, 0, 0, 9, 0, 0, 0, 18, 0, 0, 0, 23, 0, 0, 0, 41, 0, 0, 0});
    })) << "No qsort-function snapshot preserved callback identity and the unsorted-to-sorted array transition"
        << snapshot_debug_details("qsort");
}

/// The nested control-flow scenario checks deep branches, loops, direct calls, and indirect callbacks.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleNestedControlFlow) {
    EXPECT_TRUE(has_matching_snapshot("snapshot_nested_control_flow", [&](const JsonValue& snapshot) {
        const auto& calls = snapshot.at("mockCalls").array();
        if (calls.size() < 6U)
            return false;
        bool has_nested_helper = false;
        bool has_add_callback = false;
        bool has_rotate_callback = false;
        for (std::size_t ordinal = 0U; ordinal < calls.size(); ++ordinal) {
            const auto& call = calls[ordinal];
            if (call.at("callOrdinal").integer() != static_cast<std::int64_t>(ordinal) ||
                call.at("callee").at("module").string() != fixture_module ||
                !call.at("verifyArguments").boolean())
                return false;
            const auto callee_rva = call.at("callee").at("relativeEntry").integer();
            const auto& arguments = call.at("arguments").array();
            // Direct leaves and callback targets have different known signatures, so preserve their positional widths.
            if (callee_rva == static_cast<std::int64_t>(nested_leaf_rva)) {
                if (arguments.size() != 2U || arguments[0].at("kind").string() != "scalar" ||
                    arguments[1].at("kind").string() != "scalar")
                    return false;
            } else if (callee_rva == static_cast<std::int64_t>(callback_add_rva) ||
                       callee_rva == static_cast<std::int64_t>(callback_rotate_rva) ||
                       callee_rva == static_cast<std::int64_t>(callback_mask_rva)) {
                if (arguments.size() != 1U || arguments.front().at("kind").string() != "scalar")
                    return false;
            }
            has_nested_helper = has_nested_helper || callee_rva == static_cast<std::int64_t>(nested_leaf_rva);
            has_add_callback = has_add_callback || callee_rva == static_cast<std::int64_t>(callback_add_rva);
            has_rotate_callback =
                has_rotate_callback || callee_rva == static_cast<std::int64_t>(callback_rotate_rva);
        }
        return has_nested_helper && has_add_callback && has_rotate_callback &&
               snapshot.at("expectedReturn").at("bytes").array().size() == 4U;
    })) << "No nested snapshot preserved ordered direct helper and all indirect callback destinations"
        << snapshot_debug_details("snapshot_nested_control_flow");
}

/// The nested-leaf scenario checks standalone scalar arguments and its return value.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleNestedLeaf) {
    EXPECT_TRUE(has_matching_snapshot("snapshot_nested_leaf", [](const JsonValue& snapshot) {
        return snapshot.at("arguments").array().size() == 2U && snapshot.at("mockCalls").array().empty() &&
               snapshot.at("expectedReturn").at("bytes").array().size() == 4U;
    })) << "No standalone nested-leaf snapshot retained its two scalar inputs and result"
         << snapshot_debug_details("snapshot_nested_leaf");

    // The final edge must point to the replacement object while the entry edge still identifies the old node.
}

/// The pointer-retarget scenario checks entry and final edges to old and replacement objects.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExamplePointerRetarget) {
    EXPECT_TRUE(has_matching_snapshot("snapshot_pointer_retarget", [&](const JsonValue& snapshot) {
        const auto& entry_edges = snapshot.at("pointerEdges").array();
        const auto& final_edges = snapshot.at("expectedPointerEdges").array();
        if (snapshot.at("targetFunction").at("relativeEntry").integer() !=
                static_cast<std::int64_t>(pointer_retarget_rva) ||
            !snapshot.at("mockCalls").array().empty() || entry_edges.empty() ||
            final_edges.size() != entry_edges.size() ||
            snapshot.at("objects").array().size() < 3U ||
            !snapshot_preserves_all_input_bytes(snapshot) ||
            !snapshot_bytes_equal(snapshot.at("expectedReturn").at("bytes"), {60, 0, 0, 0}))
            return false;
        return std::ranges::any_of(entry_edges, [&](const JsonValue& entry_edge) {
            if (entry_edge.at("target").is_null())
                return false;
            const auto final_edge = std::ranges::find_if(final_edges, [&](const JsonValue& candidate) {
                return candidate.at("sourceObjectId").integer() == entry_edge.at("sourceObjectId").integer() &&
                       candidate.at("sourceOffset").integer() == entry_edge.at("sourceOffset").integer();
            });
            return final_edge != final_edges.end() && !final_edge->at("target").is_null() &&
                   final_edge->at("target").at("objectId").integer() !=
                       entry_edge.at("target").at("objectId").integer();
        });
    })) << "No snapshot normalized the entry-to-final pointer retarget between captured objects"
         << snapshot_debug_details("snapshot_pointer_retarget");

}

/// The update_entity scenario checks ordered indirect calls, pointer effects, global outputs, and runner execution.
TEST_F(AdditionalAnalyzerSnapshotExamples, SnapshotCreationExampleUpdateEntity) {
    const PdbSymbolResolver fixture_symbols{fixture_path_};
    // Select the documented update_entity invocation by exact injected values across every generated snapshot.
    const auto update_entity_snapshot_matches = [&](const JsonValue& snapshot) {
        const auto& arguments = snapshot.at("arguments").array();
        const auto& objects = snapshot.at("objects").array();
        const auto& mock_calls = snapshot.at("mockCalls").array();
        const auto& function_pointers = snapshot.at("functionPointers").array();
        if (snapshot.at("schemaVersion").at("major").integer() != 1 ||
            snapshot.at("targetFunction").at("module").string() != fixture_module ||
            snapshot.at("targetFunction").at("relativeEntry").integer() !=
                static_cast<std::int64_t>(update_entity_rva) ||
            arguments.size() != 2U || arguments[0].at("kind").string() != "object_pointer" ||
            arguments[0].at("typeFingerprint").string() != "type.integration.entity_pointer" ||
            arguments[0].at("object").at("offset").integer() != 0 ||
            arguments[1].at("kind").string() != "scalar" ||
            arguments[1].at("typeFingerprint").string() != "type.int4" || objects.size() < 3U ||
            mock_calls.size() != 2U || function_pointers.size() != 2U ||
            snapshot.at("abi").at("callingConvention").string() != "windows-x64" ||
                snapshot.at("invocation").at("completion").string() != "normal_return" ||
            !snapshot.at("invocation").at("hermetic").boolean() || !snapshot.at("diagnostics").array().empty())
            return false;
        for (std::size_t ordinal = 0U; ordinal < mock_calls.size(); ++ordinal) {
            const auto& mock = mock_calls[ordinal];
            const auto& function_pointer = function_pointers[ordinal];
            const auto& recorded_arguments = mock.at("arguments").array();
            const auto& argument_verification = mock.at("argumentVerification").array();
            if (argument_verification.size() != recorded_arguments.size() ||
                std::ranges::any_of(argument_verification,
                                    [](const JsonValue& verified) { return !verified.is_boolean() || !verified.boolean(); }))
                return false;
            if (mock.at("callOrdinal").integer() != static_cast<std::int64_t>(ordinal) ||
                mock.at("callee").at("module").string() != fixture_module ||
                function_pointer.at("target").at("module").string() != mock.at("callee").at("module").string() ||
                function_pointer.at("target").at("relativeEntry").integer() !=
                    mock.at("callee").at("relativeEntry").integer() ||
                function_pointer.at("sourceObjectId").integer() !=
                    function_pointers.front().at("sourceObjectId").integer())
                return false;
        }
        const auto& first_call = mock_calls[0];
        const auto& second_call = mock_calls[1];
        const auto& first_call_arguments = first_call.at("arguments").array();
        const auto& second_call_arguments = second_call.at("arguments").array();
        const auto& first_result = first_call.at("result");
        const auto& first_result_bytes = first_result.at("bytes");
        const auto& second_result = second_call.at("result");
        // Identity-matched PDB LF_MFUNCTION records prove the hidden receivers, allowing both virtual calls to retain
        // their actual positional arguments and verified mock boundary contracts.
        const auto returned_pointer_effect =
            std::ranges::find_if(second_call.at("effects").array(), [](const JsonValue& effect) {
                const auto& root = effect.at("path").at("root");
                return root.at("kind").string() == "mock_return" && root.at("callOrdinal").integer() == 1 &&
                       effect.at("path").at("byteOffset").integer() == 0 && effect.at("bytes").array().size() == 1U;
            });
        const auto global_output =
            snapshot_memory_record(snapshot, "expectedOutputs", "module_global", fixture_module, engine_state_rva, 0);
        if (global_output == nullptr || returned_pointer_effect == second_call.at("effects").array().end() ||
            global_output->at("bytes").array().size() != 4U || first_result_bytes.array().size() != 4U ||
            first_result.at("kind").string() != "scalar" || second_result.at("kind").string() != "object_pointer" ||
            !second_result.at("object").is_object() || returned_pointer_effect->at("bytes").array().size() != 1U ||
            first_call_arguments.size() != 2U || second_call_arguments.size() != 1U ||
            first_call_arguments[0].at("kind").string() != "object_pointer" ||
            first_call_arguments[0].at("typeFingerprint").string() != "type.implicit_this" ||
            first_call_arguments[1].at("kind").string() != "scalar" ||
            first_call_arguments[1].at("typeFingerprint").string() != "type.int4" ||
            first_call_arguments[1].at("bytes").array().size() != 4U ||
            second_call_arguments[0].at("kind").string() != "object_pointer" ||
            second_call_arguments[0].at("typeFingerprint").string() != "type.implicit_this" ||
            !snapshot_bytes_equal(first_call_arguments[1].at("bytes"), {4, 0, 0, 0}))
            return false;
        const auto returned_object_id = second_result.at("object").at("objectId").integer();
        const auto returned_object = std::ranges::find_if(objects, [&](const JsonValue& candidate) {
            return candidate.at("objectId").integer() == returned_object_id;
        });
        if (returned_object == objects.end() || second_result.at("object").at("offset").integer() < 0 ||
            static_cast<std::uint64_t>(second_result.at("object").at("offset").integer()) >=
                static_cast<std::uint64_t>(returned_object->at("byteSize").integer()))
            return false;
        const auto first_result_value = snapshot_u32(first_result_bytes);
        const auto& snapshot_return_bytes = snapshot.at("expectedReturn").at("bytes").array();
        bool return_matches_first_result = snapshot_return_bytes.size() == first_result_bytes.array().size();
        for (std::size_t index = 0U; return_matches_first_result && index < first_result_bytes.array().size(); ++index)
            return_matches_first_result =
                snapshot_return_bytes[index].integer() == first_result_bytes.array()[index].integer();
        const auto returned_character =
            static_cast<std::int8_t>(returned_pointer_effect->at("bytes").array().front().integer());
        const JsonValue* global_before_caller_write_bytes = nullptr;
        for (const auto& call : mock_calls)
            for (const auto& effect : call.at("effects").array()) {
                const auto& root = effect.at("path").at("root");
                if (root.at("kind").string() == "module_global" && root.at("module").string() == fixture_module &&
                    root.at("relativeAddress").integer() == engine_state_rva &&
                    effect.at("path").at("byteOffset").integer() == 0 && effect.at("bytes").array().size() == 4U)
                    global_before_caller_write_bytes = std::addressof(effect.at("bytes"));
            }
        // A callee's global effect is the state the caller reads after returning (85 in the documented sample).
        // If neither callee records a mutation, use the captured entry value as the caller's XOR input.
        if (global_before_caller_write_bytes == nullptr) {
            const auto* global_input =
                snapshot_memory_record(snapshot, "inputs", "module_global", fixture_module, engine_state_rva, 0);
            if (global_input != nullptr)
                global_before_caller_write_bytes = std::addressof(global_input->at("bytes"));
        }
        if (global_before_caller_write_bytes == nullptr || !first_result_value)
            return false;
        const auto global_before_caller_write = snapshot_u32(*global_before_caller_write_bytes);
        const auto expected_global_after =
            global_before_caller_write
                ? std::optional<std::uint32_t>{*global_before_caller_write ^
                                               static_cast<std::uint32_t>(
                                                   static_cast<std::int32_t>(returned_character))}
                : std::nullopt;
        // Identity-matched LF_MFUNCTION metadata proves the hidden receiver and its positional ABI, so this exact
        // virtual destination can now validate arguments instead of using the earlier unverified fallback.
        return function_pointers[0].at("sourceOffset").integer() == 0 &&
               function_pointers[1].at("sourceOffset").integer() == 8 &&
               function_pointers[0].at("sourceObjectId").integer() ==
                   function_pointers[1].at("sourceObjectId").integer() &&
                first_call.at("verifyArguments").boolean() && second_call.at("verifyArguments").boolean() &&
               first_result_bytes.is_array() && first_result_value.has_value() &&
               snapshot_bytes_equal(first_result_bytes, {180, 0, 0, 0}) &&
               snapshot_bytes_equal(returned_pointer_effect->at("bytes"), {80}) &&
               snapshot_bytes_equal(*global_before_caller_write_bytes, {85, 0, 0, 0}) &&
               snapshot_bytes_equal(global_output->at("bytes"), {5, 0, 0, 0}) &&
               second_result.at("object").at("objectId").integer() == returned_object_id &&
               returned_pointer_effect != second_call.at("effects").array().end() && expected_global_after &&
               snapshot_u32(global_output->at("bytes")) == expected_global_after &&
               snapshot.at("expectedReturn").at("kind").string() == "scalar" &&
               snapshot.at("expectedReturn").at("typeFingerprint").string() == "type.int4" &&
               snapshot_bytes_equal(snapshot.at("expectedReturn").at("bytes"), {180, 0, 0, 0}) &&
               return_matches_first_result;
    };
    EXPECT_TRUE(has_matching_snapshot("update_entity", update_entity_snapshot_matches))
        << "No update_entity snapshot contains both executable slot relocations, ordered mock calls, "
           "the returned-pointer byte effect, the engine_state input/output, and the expected return";

    const auto update_entity_snapshots = snapshots_by_name.find("update_entity");
    const auto update_entity_files = snapshot_files_by_name.find("update_entity");
    ASSERT_NE(update_entity_snapshots, snapshots_by_name.end());
    ASSERT_NE(update_entity_files, snapshot_files_by_name.end());
    ASSERT_EQ(update_entity_snapshots->second.size(), update_entity_files->second.size());
    const auto matching_update_entity =
        std::ranges::find_if(update_entity_snapshots->second, update_entity_snapshot_matches);
    ASSERT_NE(matching_update_entity, update_entity_snapshots->second.end())
        << snapshot_debug_details("update_entity");
    const auto sample_index = static_cast<std::size_t>(
        std::distance(update_entity_snapshots->second.begin(), matching_update_entity));
    const auto& sample_file = update_entity_files->second[sample_index];
    const auto& sample = *matching_update_entity;
    snapshot_update_entity_module =
        std::filesystem::path{sample.at("targetFunction").at("module").string()}.wstring();
    snapshot_engine_state_rva = fixture_symbols.global_rva("engine_state");
    snapshot_update_entity_trampolines = {};
    const recode::patch::SnapshotFunctionIdentity update_entity_identity{
        .module = sample.at("targetFunction").at("module").string(),
        .relative_entry = static_cast<std::uint64_t>(sample.at("targetFunction").at("relativeEntry").integer()),
    };
    auto runtime = recode::patch::SnapshotTestRuntime::open(sample_file, update_entity_identity,
                                                            sample.at("abi").at("prototypeFingerprint").string());
    const auto actual_return = runtime->run(&snapshot_update_entity_reimplementation);
    EXPECT_EQ(actual_return, [&] {
        std::uint64_t value{};
        const auto& bytes = sample.at("expectedReturn").at("bytes").array();
        for (std::size_t index = 0U; index < bytes.size(); ++index)
            value |= static_cast<std::uint64_t>(bytes[index].integer()) << (index * 8U);
        return value;
    }()) << sample.stringify();
    for (const auto address : snapshot_update_entity_trampolines) {
        ASSERT_NE(address, 0U) << sample.stringify();
#ifdef _WIN32
        MEMORY_BASIC_INFORMATION memory{};
        ASSERT_NE(VirtualQuery(reinterpret_cast<const void*>(address), &memory, sizeof(memory)), 0U);
        EXPECT_EQ(memory.Type, MEM_PRIVATE) << sample.stringify();
        EXPECT_EQ(memory.Protect & 0xffU, PAGE_EXECUTE_READ) << sample.stringify();
#endif
    }
}


} // namespace
} // namespace recode::runtime::rpc::tests
