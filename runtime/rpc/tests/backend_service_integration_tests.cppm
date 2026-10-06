// Module purpose: Exercises production backend RPC across project state, generated source, search, debugger sessions,
// and runtime-patch injection. Stable analyzer/debuggee fixtures and scoped cleanup keep shared project state, live
// processes, and generated files from making integration cases order-dependent.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.integration_tests;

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
import std;

namespace recode::runtime::rpc::tests {
namespace {

namespace debugger_model = recode::core::debugger;

/// Supplies the snapshot-selected helper identity to the compiled local reimplementation without a fixed fixture RVA.
thread_local std::uint64_t snapshot_eight_argument_callee_rva{};

/// Supplies the observed callback table identities to the local reimplementation for stable per-call validation.
thread_local std::array<std::uint64_t, 4> snapshot_callback_rvas{};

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

/// Reimplements the indexed callback caller and validates its selected table entry against the recorded destination.
/// @param index Original table selector retained in the target ABI; the snapshot already records its selected callee.
/// @param value Scalar argument forwarded to the recorded callback.
/// @return The callback result captured for this invocation.
/// @throws std::runtime_error If the selected identity/arguments differ from the snapshot or live callback runs.
[[nodiscard]] unsigned int snapshot_indirect_callback_reimplementation(unsigned int index, unsigned int value) {
    const auto selected_index = static_cast<std::size_t>(index & 3U);
    return recode::patch::invoke_indirect_call(
        recode::patch::TargetAddress::named_module(L"test_analyzers_integration.exe",
                                                   snapshot_callback_rvas[selected_index]),
        [](auto&&... arguments) -> unsigned int {
            static_cast<void>(sizeof...(arguments));
            throw std::runtime_error{"The live callback body must remain deferred during snapshot replay."};
        },
        value);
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

/// Builds a JSON array containing owned strings for RPC request parameters.
/// @param values Ordered values supplied to the encoder or query.
[[nodiscard]] JsonValue::Array strings(std::initializer_list<std::string_view> values) {
    JsonValue::Array result;
    result.reserve(values.size());
    for (const auto value : values)
        result.emplace_back(std::string(value));
    return result;
}

/// Verifies that an RPC callback fails with the documented code and message fragment.
/// @param callback Callback invoked when the matching event or result is available.
/// @param code Error or diagnostic code to include in the response.
/// @param message_fragment Expected message text used to verify the RPC error response.
template <typename Callback>
void expect_rpc_error(Callback&& callback, std::int64_t code, std::string_view message_fragment) {
    try {
        static_cast<void>(std::forward<Callback>(callback)());
        ADD_FAILURE() << "Expected RPC error " << code;
    } catch (const RpcError& error) {
        EXPECT_EQ(error.code(), code);
        EXPECT_NE(std::string(error.what()).find(message_fragment), std::string::npos) << error.what();
    } catch (const std::exception& error) {
        ADD_FAILURE() << "Expected RpcError " << code << ", received std::exception: " << error.what();
    } catch (...) {
        ADD_FAILURE() << "Expected RpcError " << code << ", received an unknown exception";
    }
}

/// Returns the first generated type summary with the requested stable ID.
/// @param summaries Type summary values searched for the requested identity.
/// @param id Stable identity of the item to look up or change.
[[nodiscard]] const JsonValue& find_type_summary(const JsonValue& summaries, std::string_view id) {
    for (const auto& summary : summaries.array())
        if (summary.at("id").string() == id)
            return summary;
    throw std::runtime_error("type summary is missing: " + std::string(id));
}

/// Returns the first instruction row from a bounded listing page.
/// @param listing_page Listing page whose first instruction is being inspected.
[[nodiscard]] const JsonValue& first_instruction(const JsonValue& listing_page) {
    for (const auto& entry : listing_page.at("entries").array())
        if (entry.at("kind").string() == "instruction")
            return entry;
    throw std::runtime_error("listing page contains no instruction row");
}

/// Extracts one backend-provided half-open source range from generated text.
/// @param source Source text to inspect or transform.
/// @param range Address range to inspect or update.
[[nodiscard]] std::string source_text_for_range(std::string_view source, const JsonValue& range) {
    std::vector<std::size_t> line_starts{0};
    for (std::size_t offset = 0; offset < source.size(); ++offset)
        if (source[offset] == '\n')
            line_starts.push_back(offset + 1U);
    const auto offset_for = [&](std::string_view line_key, std::string_view character_key) {
        const auto line = static_cast<std::size_t>(range.at(line_key).integer());
        const auto character = static_cast<std::size_t>(range.at(character_key).integer());
        if (line >= line_starts.size() || line_starts[line] + character > source.size())
            throw std::runtime_error("source-map range is outside generated source text");
        return line_starts[line] + character;
    };
    const auto start = offset_for("startLine", "startCharacter");
    const auto end = offset_for("endLine", "endCharacter");
    if (end < start)
        throw std::runtime_error("source-map range ends before it starts");
    return std::string(source.substr(start, end - start));
}

/// Makes a generated source tree writable before temporary test-project cleanup.
/// @param root Filesystem root whose permissions or generated files are being updated.
void make_tree_writable(const std::filesystem::path& root) {
    std::error_code error;
    if (!std::filesystem::exists(root))
        return;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(root, error)) {
        if (error)
            break;
        if (!entry.is_regular_file(error))
            continue;
        const auto status = std::filesystem::status(entry.path(), error);
        if (!error)
            std::filesystem::permissions(entry.path(), status.permissions() | std::filesystem::perms::owner_write,
                                         error);
        error.clear();
    }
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

/// Quotes a filesystem path for the Windows command interpreter used by the process test.
/// @param path Filesystem path of the selected artifact or resource.
[[nodiscard]] std::string shell_path(const std::filesystem::path& path) {
    return "\"" + path.string() + "\"";
}

/// Restores RPC-edited prototypes when an assertion exits a snapshot integration test early.
class SnapshotPrototypeRestore final {
public:
    /// Retains the cleanup action that restores the pre-test function metadata.
    /// @param action Callable that writes the saved prototypes back through RPC.
    explicit SnapshotPrototypeRestore(std::function<void()> action) : action_{std::move(action)} {}

    /// Restores the saved metadata and marks the GoogleTest case failed if cleanup cannot complete.
    ~SnapshotPrototypeRestore() noexcept {
        if (!action_)
            return;
        try {
            action_();
        } catch (const std::exception& error) {
            ADD_FAILURE() << "Unable to restore snapshot fixture prototypes: " << error.what();
        } catch (...) {
            ADD_FAILURE() << "Unable to restore snapshot fixture prototypes after an unknown error";
        }
    }

    /// Prohibits copying so prototype restoration runs exactly once at scope exit.
    SnapshotPrototypeRestore(const SnapshotPrototypeRestore&) = delete;

    /// Prohibits copying so prototype restoration runs exactly once at scope exit.
    SnapshotPrototypeRestore& operator=(const SnapshotPrototypeRestore&) = delete;

private:
    /// Callback that returns the shared RPC fixture to its pre-test signature state.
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

/// Owns live sessions created by an integration test and terminates any session left open on early exit.
class DebugSessionCleanup final {
public:
    /// Retains the shared backend service until the tracked sessions have been closed.
    /// @param service Service instance whose lifecycle or state is being observed.
    explicit DebugSessionCleanup(BackendService& service) : service_{service} {}

    /// Clears the event publisher and closes or terminates every tracked debugger session.
    ~DebugSessionCleanup() {
        service_.set_debug_event_publisher({});
        for (const auto& [session_id, action] : session_ids_) {
            try {
                static_cast<void>(
                    service_.handle("debug/session/close", object({{"sessionId", session_id}, {"action", action}})));
            } catch (...) {
            }
        }
    }

    /// Adds one session ID and its required lifecycle action after successful session creation.
    /// @param session_id Debugger session identity to look up or update.
    /// @param action Cleanup action to run when the debugger session closes.
    void track(std::string session_id, std::string action = "terminate") {
        session_ids_.emplace_back(std::move(session_id), std::move(action));
    }

private:
    /// Backend service used to close debugger sessions created by test cases.
    BackendService& service_;
    /// Backend and frontend session identity pairs to close during cleanup.
    std::vector<std::pair<std::string, std::string>> session_ids_;
};

#if defined(_WIN32)
/// Owns one Windows kernel handle used by the runtime-patch process synchronization tests.
class ScopedRuntimePatchHandle final {
public:
    /// Takes exclusive ownership of a valid or null Win32 handle.
    explicit ScopedRuntimePatchHandle(HANDLE handle = nullptr) noexcept : handle_{handle} {}

    /// Closes the owned handle once while leaving the underlying process or named event unchanged.
    ~ScopedRuntimePatchHandle() {
        if (handle_ != nullptr && handle_ != INVALID_HANDLE_VALUE)
            CloseHandle(handle_);
    }

    /// Prevents accidental duplication of one owned kernel handle.
    ScopedRuntimePatchHandle(const ScopedRuntimePatchHandle&) = delete;

    /// Prevents assigning over one owned kernel handle.
    ScopedRuntimePatchHandle& operator=(const ScopedRuntimePatchHandle&) = delete;

    /// Returns the non-owning handle value expected by Win32 wait and process APIs.
    [[nodiscard]] HANDLE get() const noexcept {
        return handle_;
    }

private:
    HANDLE handle_{};
};

/// Owns process and initial-thread handles returned by CreateProcessW during attach injection coverage.
class ScopedRuntimePatchProcess final {
public:
    /// Provides stable zero-initialized storage for CreateProcessW output.
    ScopedRuntimePatchProcess() = default;

    /// Closes the target process and initial-thread handles after assertions and backend cleanup complete.
    ~ScopedRuntimePatchProcess() {
        if (information_.hThread != nullptr)
            CloseHandle(information_.hThread);
        if (information_.hProcess != nullptr)
            CloseHandle(information_.hProcess);
    }

    /// Prevents copying native process ownership into another test helper.
    ScopedRuntimePatchProcess(const ScopedRuntimePatchProcess&) = delete;

    /// Prevents assigning over handles owned by this process helper.
    ScopedRuntimePatchProcess& operator=(const ScopedRuntimePatchProcess&) = delete;

    /// Returns writable PROCESS_INFORMATION storage for CreateProcessW.
    [[nodiscard]] PROCESS_INFORMATION* put() noexcept {
        return &information_;
    }

    /// Returns a read-only process snapshot for waits and exit-code assertions.
    [[nodiscard]] const PROCESS_INFORMATION& get() const noexcept {
        return information_;
    }

private:
    PROCESS_INFORMATION information_{};
};

/// Creates and removes a private target working directory for generated runtime-patch output.
class ScopedRuntimePatchDirectory final {
public:
    /// Creates the supplied directory or throws a diagnostic that identifies the failed fixture setup.
    /// @param path Unique target working directory owned by this helper until destruction.
    explicit ScopedRuntimePatchDirectory(std::filesystem::path path) : path_{std::move(path)} {
        std::error_code error;
        std::filesystem::create_directories(path_, error);
        if (error)
            throw std::runtime_error("Unable to create runtime-patch output directory: " + error.message());
    }

    /// Removes the private output tree after debugger cleanup while suppressing destructor-time errors.
    ~ScopedRuntimePatchDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    /// Prevents two fixture owners from deleting one another's target output directory.
    ScopedRuntimePatchDirectory(const ScopedRuntimePatchDirectory&) = delete;

    /// Prevents assigning over the directory owned by this fixture helper.
    ScopedRuntimePatchDirectory& operator=(const ScopedRuntimePatchDirectory&) = delete;

    /// Returns the created directory used as the target process working directory.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Retains the unique filesystem tree whose lifetime is scoped to one integration test.
    std::filesystem::path path_;
};

/// Polls retained debugger events until the target process reports its actual exit code or the deadline expires.
[[nodiscard]] std::optional<JsonValue> wait_for_runtime_patch_exit(BackendService& backend, std::string_view session_id,
                                                                   std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto events = backend.handle("debug/session/events", object({{"sessionId", std::string{session_id}}}));
        for (const auto& event : events.array())
            if (event.at("kind").string() == "processExited")
                return event;
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    return std::nullopt;
}

/// Polls the public RPC event queue until it contains the requested debuggee output marker.
/// @param backend Production backend service that owns the launched live session.
/// @param session_id Session identity returned by `debug/launch`.
/// @param stream Expected standard stream name serialized by the event DTO.
/// @param marker Text emitted by the debuggee that proves its inherited output handle was redirected.
/// @param timeout Maximum wait before the event is considered missing.
/// @return The matching process-output event, or empty when the marker did not arrive before the deadline.
[[nodiscard]] std::optional<JsonValue> wait_for_debuggee_output(BackendService& backend, std::string_view session_id,
                                                                std::string_view stream, std::string_view marker,
                                                                std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto events = backend.handle("debug/session/events", object({{"sessionId", std::string{session_id}}}));
        for (const auto& event : events.array()) {
            if (event.at("kind").string() == "processOutput" && event.at("stream").string() == stream &&
                event.at("text").string().find(marker) != std::string::npos)
                return event;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{20});
    }
    return std::nullopt;
}

/// Finds a stable fixture source line by a unique code fragment rather than hard-coding line numbers.
/// @param source_path Absolute fixture path embedded in the test target's PDB.
/// @param fragment Unique source text whose one-based line is needed for native breakpoint resolution.
/// @return One-based source line containing the requested fragment.
[[nodiscard]] std::uint32_t source_line_containing(const std::filesystem::path& source_path,
                                                   std::string_view fragment) {
    std::ifstream source{source_path};
    if (!source)
        throw std::runtime_error("Unable to open PDB fixture source: " + source_path.string());
    std::string line;
    std::uint32_t line_number{};
    while (std::getline(source, line)) {
        ++line_number;
        if (line.find(fragment) != std::string::npos)
            return line_number;
    }
    throw std::runtime_error("PDB fixture source does not contain the expected fragment: " + std::string{fragment});
}

/// Normalizes path separators before comparing PDB CodeView paths with CMake-generated fixture paths.
/// @param path UTF-8 filesystem path returned by DbgEng or supplied by the test fixture.
/// @return Path with preferred Windows separators for a stable integration-test comparison.
[[nodiscard]] std::string native_windows_path(std::string path) {
    std::ranges::replace(path, '/', '\\');
    return path;
}

/// Waits until one native source breakpoint has stopped the selected runtime-patch session.
/// @param backend Production backend service that owns the live debug session.
/// @param session_id Session identity returned by `debug/launch`.
/// @param instruction Runtime virtual address expected from PDB source resolution.
/// @param timeout Maximum duration before the fixture is considered stuck or misconfigured.
/// @return The stopped session snapshot when the instruction pointer matches; otherwise no value.
[[nodiscard]] std::optional<JsonValue> wait_for_debugger_instruction(BackendService& backend,
                                                                     std::string_view session_id,
                                                                     std::string_view instruction,
                                                                     std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        try {
            const auto state = backend.handle("debug/session/state", object({{"sessionId", std::string{session_id}}}));
            if (state.at("session").at("state").string() == "stopped" && state.find("instructionPointer") != nullptr &&
                state.at("instructionPointer").string() == instruction)
                return state;
        } catch (const RpcError&) {
            // The process may exit while the caller is waiting for a breakpoint that never bound.
            return std::nullopt;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds{15});
    }
    return std::nullopt;
}

/// Waits for the replacement's durable marker without assuming the launched target exits on its own.
/// @param marker_path The file the runtime-patch hook appends after it begins executing.
/// @param timeout The maximum time to wait for the hook to create the marker.
/// @return True once the marker exists as a regular file; false if the deadline expires first.
[[nodiscard]] bool wait_for_runtime_patch_marker(const std::filesystem::path& marker_path,
                                                 std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    std::error_code error;
    while (std::chrono::steady_clock::now() < deadline) {
        if (std::filesystem::is_regular_file(marker_path, error) && !error)
            return true;
        error.clear();
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
    }
    return std::filesystem::is_regular_file(marker_path, error) && !error;
}
#endif

/// Removes one persisted listing marker when a live mapping integration test exits early.
class ListingBreakpointCleanup final {
public:
    /// Retains the service and static breakpoint identity that must be disabled during cleanup.
    /// @param service Service instance whose lifecycle or state is being observed.
    /// @param entry_id Stable listing entry identity associated with the breakpoint.
    /// @param address Target address text used to create and later remove the breakpoint.
    ListingBreakpointCleanup(BackendService& service, std::string entry_id, std::string address)
        : service_{service}, entry_id_{std::move(entry_id)}, address_{std::move(address)} {}

    /// Disables the retained listing marker without masking the test's original failure.
    ~ListingBreakpointCleanup() {
        try {
            static_cast<void>(service_.handle(
                "listing/breakpoint/set", object({{"entryId", entry_id_}, {"address", address_}, {"enabled", false}})));
        } catch (...) {
        }
    }

private:
    /// Backend service used to disable the test breakpoint during cleanup.
    BackendService& service_;
    /// Text representing the entry ID in this listing breakpoint cleanup.
    std::string entry_id_;
    /// Program address associated with this value.
    std::string address_;
};

#ifdef _WIN32
/// Starts and owns an independent long-running process so the RPC attach path can be tested safely.
class AttachTarget final {
public:
    /// Creates the requested target without inheriting handles from the test runner.
    /// @param executable The executable input used by attach target.
    explicit AttachTarget(const std::filesystem::path& executable) {
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        const auto executable_text = executable.wstring();
        std::wstring command_line{L"\""};
        command_line.append(executable_text);
        command_line.push_back(L'\"');
        std::vector<wchar_t> mutable_command{command_line.begin(), command_line.end()};
        mutable_command.push_back(L'\0');
        if (!CreateProcessW(executable.c_str(), mutable_command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                            nullptr, executable.parent_path().c_str(), &startup, &process_))
            throw std::runtime_error("Unable to start attach fixture; Win32 error " + std::to_string(GetLastError()));
    }

    /// Terminates the fixture if needed and closes the process/thread handles.
    ~AttachTarget() {
        if (process_.hProcess != nullptr) {
            if (WaitForSingleObject(process_.hProcess, 0U) == WAIT_TIMEOUT) {
                static_cast<void>(TerminateProcess(process_.hProcess, 0U));
                static_cast<void>(WaitForSingleObject(process_.hProcess, 5'000U));
            }
            CloseHandle(process_.hProcess);
        }
        if (process_.hThread != nullptr)
            CloseHandle(process_.hThread);
    }

    /// Returns the process ID in the opaque decimal representation accepted by the debugger RPC API.
    [[nodiscard]] std::string process_id() const {
        return std::to_string(process_.dwProcessId);
    }

    /// Reports whether the independent attach fixture remains alive after a debugger detach.
    [[nodiscard]] bool is_running() const noexcept {
        return process_.hProcess != nullptr && WaitForSingleObject(process_.hProcess, 0U) == WAIT_TIMEOUT;
    }

private:
    /// Windows process and primary-thread handles retained for attach-target test cleanup.
    PROCESS_INFORMATION process_{};
};

/// Waits briefly for at least the requested number of asynchronous debugger events.
/// @param count Atomic count of debugger notifications observed so far.
/// @param expected Minimum number of notifications required before returning.
/// @param timeout Maximum time allowed for the operation.
[[nodiscard]] bool wait_for_debug_notifications(const std::atomic_size_t& count, std::size_t expected,
                                                std::chrono::milliseconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (count.load(std::memory_order_acquire) < expected && std::chrono::steady_clock::now() < deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds{10});
    return count.load(std::memory_order_acquire) >= expected;
}
#endif

/// Sends debugger integration calls through the JSON-RPC processor using its HTTP transport path.
class HttpRpcTestClient final {
public:
    /// Binds one test client to the shared stdio/HTTP request dispatcher.
    /// @param server RPC server instance being configured.
    explicit HttpRpcTestClient(Server& server) : server_{server} {}

    /// Dispatches one metadata-bearing JSON-RPC request with the production HTTP transport label.
    /// @param method RPC method name or HTTP verb selected for dispatch.
    /// @param params JSON-RPC parameter object supplied by the caller.
    [[nodiscard]] JsonValue handle(std::string_view method, const JsonValue& params) {
        auto request_params = params;
        const auto current_id = request_id_.fetch_add(1U, std::memory_order_relaxed) + 1U;
        request_params.object().insert_or_assign(
            "__recode", object({{"operation_id", "op_debugger_http_" + std::to_string(current_id)},
                                {"traceparent", "00-4bf92f3577b34da6a3ce929d0e0e4736-00f067aa0ba902b7-01"}}));
        const auto response = server_.process(object({{"jsonrpc", "2.0"},
                                                      {"id", static_cast<std::int64_t>(current_id)},
                                                      {"method", std::string{method}},
                                                      {"params", std::move(request_params)}}),
                                              "http");
        if (!response)
            throw RpcError{-32001, "HTTP-style debugger request returned no response"};
        if (const auto* error = response->find("error")) {
            const auto* code = error->find("code");
            const auto* message = error->find("message");
            const auto* data = error->find("data");
            if (code == nullptr || message == nullptr)
                throw RpcError{-32001, "HTTP-style debugger request returned a malformed JSON-RPC error"};
            throw RpcError{code->integer(), message->string(),
                           data == nullptr ? std::nullopt : std::optional<JsonValue>{*data}};
        }
        return response->at("result");
    }

private:
    /// HTTP test server that dispatches this client’s JSON-RPC requests.
    Server& server_;
    /// Gives concurrent test requests unique JSON-RPC IDs without coupling their dispatch order.
    std::atomic_uint64_t request_id_{};
};

/// Continues one session until the requested native breakpoint fires and its asynchronous operation completes.
/// The backend uses HTTP-mode RPC dispatch and consumes queued events rather than reading DbgEng state directly.
/// @param backend HTTP-style test client bound to the production RPC dispatcher.
/// @param session_id Owning debug session whose continuation and events are observed.
/// @param runtime_address Exact absolute address expected in the native breakpoint-hit event.
/// @param timeout Maximum total duration for all loader stops and continuation events.
/// @return True when the requested breakpoint hit is observed before the timeout; false otherwise.
/// @throws std::runtime_error If continuation fails or does not enter the running state.
[[nodiscard]] bool continue_until_breakpoint_hit(HttpRpcTestClient& backend, std::string_view session_id,
                                                 std::string_view runtime_address, std::chrono::seconds timeout) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
        const auto continued =
            backend.handle("debug/session/continue", object({{"sessionId", std::string{session_id}}}));
        if (!continued.at("running").boolean())
            throw std::runtime_error("debug/session/continue did not start the selected session");

        bool continuation_completed = false;
        bool requested_breakpoint_hit = false;
        while (!continuation_completed && std::chrono::steady_clock::now() < deadline) {
            const auto events =
                backend.handle("debug/session/events", object({{"sessionId", std::string{session_id}}}));
            for (const auto& event : events.array()) {
                if (event.at("kind").string() == "breakpointHit" && event.at("address").string() == runtime_address)
                    requested_breakpoint_hit = true;
                if (event.at("kind").string() != "operationCompleted")
                    continue;
                const auto& result = event.at("result");
                if (result.at("operation").string() != "continue")
                    continue;
                if (!result.at("success").boolean())
                    throw std::runtime_error("debug/session/continue failed before the listing breakpoint hit");
                continuation_completed = true;
            }
            if (!continuation_completed)
                std::this_thread::sleep_for(std::chrono::milliseconds{10});
        }
        if (requested_breakpoint_hit && continuation_completed)
            return true;
        if (!continuation_completed)
            return false;
    }
    return false;
}

/// Provides one real PE-backed BackendService to every RPC integration test.
class BackendServiceIntegrationTest : public ::testing::Test {
protected:
    /// Creates the native service and loads the real executable once per suite.
    static void SetUpTestSuite() {
        fixture_path_ = std::filesystem::path(RECODE_RUNTIME_RPC_FIXTURE_PATH);
        suite_token_ = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
        project_root_ = std::filesystem::temp_directory_path() / ("recode-runtime-rpc-real-project-" + suite_token_);
        std::error_code error;
        make_tree_writable(project_root_);
        std::filesystem::remove_all(project_root_, error);
        std::filesystem::create_directories(project_root_, error);
        if (error) {
            setup_error_ = "Unable to create integration project root: " + error.message();
            return;
        }
        project_roots_.push_back(project_root_);
        if (!std::filesystem::is_regular_file(fixture_path_)) {
            setup_error_ = "Real RPC fixture is missing: " + fixture_path_.string();
            return;
        }
        service_ = std::make_unique<BackendService>();
        try {
            const auto response =
                service_->handle("project/create", object({{"project", object({{"id", "rpc-real-project"},
                                                                               {"name", "RPC real integration project"},
                                                                               {"rootPath", project_root_.string()},
                                                                               {"binaryPath", fixture_path_.string()},
                                                                               {"architecture", "x86-64"},
                                                                               {"compiler", "windows-msvc"},
                                                                               {"analysisComplete", false}})}}));
            if (response.at("state").string() != "open")
                setup_error_ = "project/create did not return an open project";
        } catch (const std::exception& error_exception) {
            setup_error_ = "project/create failed: " + std::string(error_exception.what());
        } catch (...) {
            setup_error_ = "project/create failed with an unknown exception";
        }
    }

    /// Closes the service and removes generated readonly files after the suite.
    static void TearDownTestSuite() {
        service_.reset();
        std::error_code error;
        for (const auto& root : project_roots_) {
            make_tree_writable(root);
            std::filesystem::remove_all(root, error);
            if (error)
                break;
        }
        if (error)
            ADD_FAILURE() << "Unable to clean integration project root: " << error.message();
    }

    /// Fails each scenario clearly when the one-time fixture setup did not complete.
    void SetUp() override {
        if (setup_error_.empty())
            reopen_after_close();
        ASSERT_TRUE(setup_error_.empty()) << setup_error_;
    }

    /// Reopens the persisted real project only when a shuffled test follows the close scenario.
    static void reopen_after_close() {
        if (service().handle("project/status", object({})).at("state").string() == "open")
            return;
        try {
            std::error_code error;
            project_root_ =
                std::filesystem::temp_directory_path() /
                ("recode-runtime-rpc-real-project-reopened-" + suite_token_ + "-" + std::to_string(++reopen_count_));
            std::filesystem::create_directories(project_root_, error);
            if (error)
                throw std::runtime_error("Unable to create reopened project root: " + error.message());
            project_roots_.push_back(project_root_);
            static_cast<void>(
                service().handle("project/create", object({{"project", object({{"id", "rpc-real-project"},
                                                                               {"name", "RPC real integration project"},
                                                                               {"rootPath", project_root_.string()},
                                                                               {"binaryPath", fixture_path_.string()},
                                                                               {"architecture", "x86-64"},
                                                                               {"compiler", "windows-msvc"},
                                                                               {"analysisComplete", false}})}})));
            analyzed_ = false;
            analysis_error_.clear();
            analysis_result_ = JsonValue{};
        } catch (const std::exception& error) {
            setup_error_ = "Unable to reopen project after close: " + std::string(error.what());
        }
    }

    /// Returns the shared service after suite setup has loaded the fixture.
    [[nodiscard]] static BackendService& service() {
        if (!service_)
            throw std::runtime_error("shared RPC service is not initialized");
        return *service_;
    }

    /// Runs native analysis only once while allowing query tests to be independent of declaration order.
    [[nodiscard]] static bool ensure_analyzed() {
        if (analyzed_)
            return analysis_error_.empty();
        try {
            const auto catalog = service().handle("analysis/catalog", object({}));
            JsonValue::Array analyzer_ids;
            for (const auto& analyzer : catalog.array())
                analyzer_ids.emplace_back(analyzer.at("id").string());
            analysis_result_ =
                service().handle("analysis/start", object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}}}));
            analyzed_ = true;
        } catch (const std::exception& error) {
            analysis_error_ = error.what();
        } catch (...) {
            analysis_error_ = "unknown native analysis failure";
        }
        return analysis_error_.empty();
    }

    /// Returns the active image identifier used by listing and instruction requests.
    [[nodiscard]] static std::string image_id() {
        return service().handle("workspace/load", object({})).at("image").at("imageId").string();
    }

    /// Returns a stable function ID from the post-analysis workspace snapshot.
    [[nodiscard]] static std::string first_function_id() {
        const auto functions = service().handle("workspace/load", object({})).at("functions").array();
        if (functions.empty())
            throw std::runtime_error("real PE produced no projected functions");
        for (const auto& function : functions)
            if (function.at("blockCount").integer() > 0)
                return function.at("id").string();
        return functions.front().at("id").string();
    }

    /// Returns the stable projected function ID for an exact native entry address.
    /// @param entry Function entry address to decode.
    [[nodiscard]] static std::string function_id_at_entry(std::string_view entry) {
        const auto functions = service().handle("workspace/load", object({})).at("functions").array();
        for (const auto& function : functions)
            if (function.at("entry").string() == entry)
                return function.at("id").string();
        throw std::runtime_error("real PE is missing function entry: " + std::string(entry));
    }

    /// Resolves a fixture export to its RVA so tests remain stable when adding fixture functions changes code layout.
    /// @param name Exact case-sensitive function or data export name from the fixture PE.
    /// @return Image-relative address of the export.
    /// @throws std::runtime_error When the export cannot be mapped or is not a valid PE address.
    [[nodiscard]] static std::uint64_t export_relative_address(std::string_view name) {
#if defined(_WIN32)
        // Map the PE without running its entry point; the analyzer fixture is a standalone executable, not a test DLL.
        const auto module = LoadLibraryExW(fixture_path_.wstring().c_str(), nullptr, DONT_RESOLVE_DLL_REFERENCES);
        if (module == nullptr)
            throw std::runtime_error("Unable to map analyzer fixture exports; Win32 error " +
                                     std::to_string(GetLastError()));
        const auto symbol = reinterpret_cast<std::uintptr_t>(GetProcAddress(module, std::string{name}.c_str()));
        const auto image_base = reinterpret_cast<std::uintptr_t>(module);
        const auto export_rva = symbol == 0U || symbol < image_base ? 0U : symbol - image_base;
        FreeLibrary(module);
        if (export_rva == 0U)
            throw std::runtime_error("Analyzer fixture export is missing: " + std::string{name});

        return static_cast<std::uint64_t>(export_rva);
#else
        static_cast<void>(name);
        throw std::runtime_error("Export-based fixture lookup requires Windows PE support");
#endif
    }

    /// Converts an exported function's RVA to the stable function ID used by the loaded project.
    /// @param name Exact case-sensitive function name from the fixture PE export table.
    /// @return Stable analyzed function identity at the preferred image base plus the export RVA.
    /// @throws std::runtime_error When the export does not correspond to an analyzed function.
    [[nodiscard]] static std::string function_id_for_export(std::string_view name) {
        const auto image = service().handle("workspace/load", object({})).at("image");
        const auto preferred_base = std::stoull(image.at("preferredImageBase").string(), nullptr, 0);
        const auto relative_address = export_relative_address(name);
        if (relative_address > (std::numeric_limits<std::uint64_t>::max)() - preferred_base)
            throw std::runtime_error("Analyzer fixture export address overflows the preferred image base");
        const auto exported_entry = std::format("0x{:X}", preferred_base + relative_address);
        const auto functions = service().handle("workspace/load", object({})).at("functions").array();
        const auto named_export = std::ranges::find_if(
            functions, [name](const auto& function) { return function.at("name").string() == name; });
        if (named_export != functions.end())
            return named_export->at("id").string();
        try {
            return function_id_at_entry(exported_entry);
        } catch (const std::exception&) {
            throw std::runtime_error("Analyzer fixture export '" + std::string{name} + "' at " + exported_entry +
                                     " is not represented by a named or address-resolved function");
        }
    }

    /// Builds the project symbol identity for one exported global without hard-coding compiler-dependent RVAs.
    /// @param name Exact case-sensitive data name from the fixture PE export table.
    /// @return Module-qualified RAM symbol ID at the export's preferred image address.
    /// @throws std::runtime_error When the export address overflows the preferred image base.
    [[nodiscard]] static std::string global_id_for_export(std::string_view name) {
        const auto image = service().handle("workspace/load", object({})).at("image");
        const auto preferred_base = std::stoull(image.at("preferredImageBase").string(), nullptr, 0);
        const auto relative_address = export_relative_address(name);
        if (relative_address > (std::numeric_limits<std::uint64_t>::max)() - preferred_base)
            throw std::runtime_error("Analyzer fixture export address overflows the preferred image base");
        return std::format("global.ram.0x{:X}", preferred_base + relative_address);
    }

    /// Returns a valid instruction listing entry for marker and navigation tests.
    [[nodiscard]] static JsonValue first_instruction_entry() {
        const auto page = service().handle(
            "listing/range",
            object({{"imageId", image_id()}, {"startPosition", std::int64_t{0}}, {"count", std::int64_t{32}}}));
        return first_instruction(page);
    }

    /// Creates a complete structure descriptor used by type mutation tests.
    /// @param id Stable identity of the item to look up or change.
    /// @param name Name to resolve, look up, or assign.
    /// @param file_id Stable identity of the generated file to update or remove.
    [[nodiscard]] static JsonValue structure_descriptor(std::string id, std::string name, std::string file_id) {
        return object({{"id", std::move(id)},
                       {"name", std::move(name)},
                       {"kind", "struct"},
                       {"size", std::int64_t{8}},
                       {"alignment", std::int64_t{4}},
                       {"fileId", std::move(file_id)},
                       {"comment", "RPC integration structure"},
                       {"fields", JsonValue{JsonValue::Array{
                                      object({{"id", "field.rpc.first"},
                                              {"name", "first"},
                                              {"typeId", "type.uint32"},
                                              {"offset", std::int64_t{0}},
                                              {"length", std::int64_t{4}},
                                              {"ordinal", std::int64_t{0}},
                                              {"comment", "First value"}}),
                                      object({{"id", "field.rpc.second"},
                                              {"name", "second"},
                                              {"typeId", "type.uint32"},
                                              {"offset", std::int64_t{4}},
                                              {"length", std::int64_t{4}},
                                              {"ordinal", std::int64_t{1}},
                                              {"comment", "Second value"}}),
                                  }}}});
    }

    /// Creates an enum descriptor with signed values and duplicate-safe member IDs.
    /// @param id Stable identity of the item to look up or change.
    /// @param name Name to resolve, look up, or assign.
    /// @param file_id Stable identity of the generated file to update or remove.
    [[nodiscard]] static JsonValue enum_descriptor(std::string id, std::string name, std::string file_id) {
        return object(
            {{"id", std::move(id)},
             {"name", std::move(name)},
             {"kind", "enum"},
             {"size", std::int64_t{4}},
             {"alignment", std::int64_t{4}},
             {"signed", true},
             {"fileId", std::move(file_id)},
             {"enumValues",
              JsonValue{JsonValue::Array{
                  object({{"id", "enum.rpc.zero"}, {"name", "Zero"}, {"value", "-1"}, {"ordinal", std::int64_t{0}}}),
                  object({{"id", "enum.rpc.one"}, {"name", "One"}, {"value", "7"}, {"ordinal", std::int64_t{1}}}),
              }}}});
    }

    /// Creates a function-signature descriptor with a parameter and calling-convention metadata.
    /// @param id Stable identity of the item to look up or change.
    /// @param name Name to resolve, look up, or assign.
    /// @param file_id Stable identity of the generated file to update or remove.
    [[nodiscard]] static JsonValue signature_descriptor(std::string id, std::string name, std::string file_id) {
        const auto parameter = object({{"id", "parameter.rpc.value"},
                                       {"name", "value"},
                                       {"typeId", "type.uint32"},
                                       {"ordinal", std::int64_t{0}},
                                       {"storage", "rcx"},
                                       {"comment", "Input value"}});
        const auto signature = object({{"returnTypeId", "type.uint32"},
                                       {"callingConvention", "cdecl"},
                                       {"varargs", true},
                                       {"noReturn", false},
                                       {"inline", true},
                                       {"thisCall", false},
                                       {"parameters", JsonValue{JsonValue::Array{parameter}}}});
        return object({{"id", std::move(id)},
                       {"name", std::move(name)},
                       {"kind", "function-signature"},
                       {"size", std::int64_t{8}},
                       {"alignment", std::int64_t{8}},
                       {"fileId", std::move(file_id)},
                       {"functionSignature", signature}});
    }

    /// Backend service shared by integration-test cases in this fixture.
    inline static std::unique_ptr<BackendService> service_;
    /// Path to the binary fixture used by the integration-test suite.
    inline static std::filesystem::path fixture_path_;
    /// Temporary project directory currently used by the shared fixture.
    inline static std::filesystem::path project_root_;
    /// Temporary project directories that fixture cleanup must remove.
    inline static std::vector<std::filesystem::path> project_roots_;
    /// Authentication token supplied to RPC requests made by this test suite.
    inline static std::string suite_token_;
    /// Diagnostic captured when shared fixture setup fails.
    inline static std::string setup_error_;
    /// Diagnostic captured when shared fixture analysis fails.
    inline static std::string analysis_error_;
    /// Cached JSON result returned by the shared fixture analysis.
    inline static JsonValue analysis_result_;
    /// Indicates that shared fixture analysis completed successfully.
    inline static bool analyzed_{};
    /// Number of project reopen operations recorded by the fixture.
    inline static std::uint32_t reopen_count_{};
};

/// Verifies the pre-project readiness snapshot and lifecycle errors without loading a second fixture.
TEST_F(BackendServiceIntegrationTest, ReadinessAndInvalidLifecycleRequests) {
    BackendService empty_service;
    const auto ready = empty_service.handle("workspace/load", object({}));
    EXPECT_EQ(ready.at("image").at("imageId").string(), "no-image");
    EXPECT_TRUE(ready.at("functions").array().empty());
    EXPECT_EQ(empty_service.handle("project/status", object({})).at("state").string(), "closed");
    EXPECT_TRUE(empty_service.handle("types/get", object({})).array().empty());

    expect_rpc_error(
        [&] {
            return empty_service.handle("analysis/start",
                                        object({{"analyzerIds", JsonValue{strings({"ascii-strings"})}}}));
        },
        -32001, "No project");
    expect_rpc_error([&] { return empty_service.handle("missing/method", object({})); }, -32601, "Unknown method");
    expect_rpc_error([&] { return empty_service.handle("project/create", object({})); }, -32602, "project");
    expect_rpc_error([&] { return empty_service.handle("workspace/initialize", object({{"project", "invalid"}})); },
                     -32602, "project must be an object");
}

/// Verifies project status, workspace initialization, generated source, and persisted descriptor metadata.
TEST_F(BackendServiceIntegrationTest, ProjectLifecycleAndWorkspaceInitialization) {
    const auto status = service().handle("project/status", object({}));
    ASSERT_EQ(status.at("state").string(), "open");
    EXPECT_TRUE(status.at("analysisStatus").string() == "not-analyzed" ||
                status.at("analysisStatus").string() == "ready");
    EXPECT_EQ(status.at("project").at("id").string(), "rpc-real-project");
    EXPECT_TRUE(std::filesystem::path(status.at("project").at("rootPath").string()).is_absolute());
    EXPECT_TRUE(std::filesystem::path(status.at("project").at("binaryPath").string()).is_absolute());

    const auto initialized = service().handle("workspace/initialize", object({}));
    EXPECT_EQ(initialized.at("rootRelativePath").string(), "recode");
    EXPECT_GT(initialized.at("files").array().size(), 0U);
    EXPECT_TRUE(std::filesystem::is_regular_file(project_root_ / ".recode" / "project.json"));
    const auto generated_file =
        std::filesystem::path(initialized.at("files").array().front().at("absolutePath").string());
    ASSERT_TRUE(std::filesystem::is_regular_file(generated_file));
    const auto writable_bits = std::filesystem::perms::owner_write | std::filesystem::perms::group_write |
                               std::filesystem::perms::others_write;
    EXPECT_EQ(std::filesystem::status(generated_file).permissions() & writable_bits, std::filesystem::perms::none);
    EXPECT_TRUE(service().handle("type/file/list", object({})).array().size() >= 2U);

    const auto snapshot = service().handle("workspace/load", object({}));
    EXPECT_EQ(snapshot.at("backendVersion").string(), "recode-cpp23/1.0");
    EXPECT_FALSE(snapshot.at("backendBuildTimestamp").string().empty());
    EXPECT_EQ(snapshot.at("project").at("state").string(), "open");
    EXPECT_FALSE(snapshot.at("image").at("imageId").string().empty());
}

/// Verifies the real analyzer catalog, selection validation, lifecycle events, and projected revision.
TEST_F(BackendServiceIntegrationTest, NativeAnalysisCatalogAndExecution) {
    const auto catalog = service().handle("analysis/catalog", object({}));
    ASSERT_EQ(catalog.array().size(), 29U);
    EXPECT_TRUE(std::ranges::none_of(catalog.array(), [](const auto& analyzer) {
        return analyzer.at("id").string() == "pe-load" || analyzer.at("id").string() == "native-analysis";
    }));
    const auto ascii_strings = std::ranges::find_if(
        catalog.array(), [](const auto& analyzer) { return analyzer.at("id").string() == "ascii-strings"; });
    ASSERT_NE(ascii_strings, catalog.array().end());
    EXPECT_TRUE(std::ranges::any_of(ascii_strings->at("settings").array(), [](const auto& setting) {
        return setting.at("id").string() == "minimumLength" && setting.at("kind").string() == "number";
    }));

    expect_rpc_error([&] { return service().handle("analysis/start", object({})); }, -32602, "at least one");
    expect_rpc_error(
        [&] { return service().handle("analysis/start", object({{"analyzerIds", JsonValue{strings({"unknown"})}}})); },
        -32602, "Unsupported analyzer ID");
    expect_rpc_error(
        [&] {
            return service().handle("analysis/start",
                                    object({{"analyzerIds", JsonValue{strings({"ascii-strings"})}},
                                            {"settings", object({{"ascii-strings", object({{"missing", true}})}})}}));
        },
        -32602, "Unsupported setting");
    expect_rpc_error(
        [&] {
            return service().handle(
                "analysis/start",
                object({{"analyzerIds", JsonValue{strings({"pdb-msdia", "pdb-universal"})}},
                        {"settings", object({{"pdb-msdia", object({{"pdbPath", "msdia.pdb"}})},
                                             {"pdb-universal", object({{"pdbPath", "universal.pdb"}})}})}}));
        },
        -32602, "same PDB path");
    const auto selected_analysis = service().handle(
        "analysis/start",
        object({{"analyzerIds", JsonValue{strings({"ascii-strings"})}},
                {"settings", object({{"ascii-strings", object({{"minimumLength", std::int64_t{8}}})}})}}));
    ASSERT_EQ(selected_analysis.at("status").string(), "completed");
    ASSERT_EQ(selected_analysis.at("events").array().size(), 3U);
    EXPECT_EQ(selected_analysis.at("events").array().front().at("analyzerId").string(), "ascii-strings");
    EXPECT_EQ(service().handle("project/status", object({})).at("analysisStatus").string(), "ready");

    // Do not let this intentionally partial analyzer profile contaminate the shared full-analysis fixture.
    const auto closed = service().handle("project/close", object({}));
    EXPECT_EQ(closed.at("state").string(), "closed");
}

/// Verifies function summaries, address ownership, CFG edges, bounded instructions, dependencies, and decompilation.
TEST_F(BackendServiceIntegrationTest, FunctionAndDecompilerQueriesExposeNativeFacts) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = first_function_id();
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    EXPECT_EQ(function.at("id").string(), function_id);
    EXPECT_FALSE(function.at("entry").string().empty());
    EXPECT_TRUE(function.find("parameters") != nullptr);
    EXPECT_TRUE(function.find("locals") != nullptr);

    const auto image = image_id();
    const auto resolved =
        service().handle("function/resolveAddress", object({{"imageId", image}, {"address", function.at("entry")}}));
    EXPECT_EQ(resolved.at("id").string(), function_id);
    expect_rpc_error(
        [&] {
            return service().handle("function/resolveAddress",
                                    object({{"imageId", "wrong-image"}, {"address", "0x0"}}));
        },
        -32602, "Unknown image ID");
    expect_rpc_error([&] { return service().handle("function/get", object({{"functionId", "missing"}})); }, -32602,
                     "Unknown function");

    const auto cfg = service().handle("cfg/get", object({{"functionId", function_id}}));
    EXPECT_EQ(cfg.at("functionId").string(), function_id);
    EXPECT_EQ(cfg.at("blocks").array().size(), static_cast<std::size_t>(function.at("blockCount").integer()));
    EXPECT_TRUE(cfg.find("edges") != nullptr);

    const auto instructions = service().handle("instructions/get", object({{"imageId", image},
                                                                           {"startAddress", function.at("entry")},
                                                                           {"endAddress", function.at("end")},
                                                                           {"maxInstructions", std::int64_t{8}}}));
    EXPECT_FALSE(instructions.at("instructions").array().empty());
    EXPECT_LE(instructions.at("instructions").array().size(), 8U);
    EXPECT_FALSE(instructions.at("instructions").array().front().at("bytes").string().empty());
    EXPECT_FALSE(instructions.at("instructions").array().front().at("mnemonic").string().empty());
    EXPECT_TRUE(instructions.at("instructions").array().front().find("pcode") != nullptr);
    expect_rpc_error(
        [&] {
            return service().handle("instructions/get", object({{"imageId", image},
                                                                {"startAddress", function.at("end")},
                                                                {"endAddress", function.at("entry")}}));
        },
        -32602, "must not exceed");
    expect_rpc_error(
        [&] {
            return service().handle("instructions/get", object({{"imageId", image},
                                                                {"startAddress", function.at("entry")},
                                                                {"endAddress", function.at("end")},
                                                                {"maxInstructions", std::int64_t{0}}}));
        },
        -32602, "must be positive");

    const auto decompiler = service().handle("decompiler/get", object({{"functionId", function_id}}));
    EXPECT_EQ(decompiler.at("functionId").string(), function_id);
    EXPECT_FALSE(decompiler.at("source").string().empty());
    EXPECT_EQ(decompiler.at("language").string(), "c");
    EXPECT_FALSE(service().handle("function/dependencies", object({{"functionId", function_id}})).is_null());
    expect_rpc_error([&] { return service().handle("symbol/references", object({{"symbolId", "missing"}})); }, -32602,
                     "Unknown symbol");
    expect_rpc_error([&] { return service().handle("instruction/delete", object({})); }, -32001, "not yet supported");
}

/// Verifies runtime RPC preserves the unknown eight-byte first argument even though its recovered prototype has no
/// explicit register-storage metadata for the Windows x64 snapshot proof to consume.
TEST_F(BackendServiceIntegrationTest, SnapshotTargetMetadataRetainsUndefinedEightAbiWidth) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_at_entry("0x140001070");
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

/// Replays a real indirect function-pointer call through RPC and checks that each TTD destination becomes a stable
/// same-image mock identity rather than a serialized function-pointer value.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationResolvesIndirectCallbackDestinationPerInvocation) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto* recorded_trace_value = std::getenv("TTD_TEST_TRACE");
    if (recorded_trace_value == nullptr || *recorded_trace_value == '\0')
        GTEST_SKIP() << "Set TTD_TEST_TRACE to a recording that invokes the analyzer callback table";

    const auto function_id = function_id_for_export("invoke_callback");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto function_entry = std::stoull(function.at("entry").string(), nullptr, 0);
    const auto function_source_name = std::format("FUN_{:X}", function_entry);
    const auto original_prototype = function.at("prototype");
    SnapshotPrototypeRestore restore_prototype{[function_id, original_prototype] {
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
    snapshot_callback_rvas = callback_table_rvas;

    // Snapshot RPC accepts only traces registered to this project, so use a copy owned by the fixture project.
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(std::filesystem::path{recorded_trace_value}, project_trace,
                               std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();

    const auto function_test_directory =
        project_root_ / "recode" / "functions" / function_source_name / "build" / "tests";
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
        EXPECT_TRUE(snapshot.at("objects").array().empty()) << snapshot.stringify();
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
    }
    EXPECT_TRUE(std::ranges::all_of(observed_table_indices, [](bool observed) { return observed; }));
    EXPECT_EQ(observed_callees.size(), 3U);

    ASSERT_TRUE(snapshot_identity);
    const auto snapshot_directory = function_test_directory / "snapshots";
    const auto generated_runner_count =
        recode::patch::test::run_all_snapshots<&snapshot_indirect_callback_reimplementation>(
            snapshot_directory, *snapshot_identity, snapshot_prototype_fingerprint);
    EXPECT_EQ(generated_runner_count, static_cast<std::size_t>(target.at("snapshotsCreated").integer()));
    // The same generated runner must report a deliberately wrong edited implementation instead of repairing it.
    EXPECT_THROW(
        (static_cast<void>(recode::patch::test::run_all_snapshots<&snapshot_bad_indirect_callback_reimplementation>(
            snapshot_directory, *snapshot_identity, snapshot_prototype_fingerprint))),
        std::runtime_error);
#endif
}

/// Replays a conditional early-return target whose other exit is an argument-transforming direct tail JMP.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationSupportsDirectTailJmpAfterAnEarlyReturn) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto* recorded_trace_value = std::getenv("TTD_TEST_TRACE");
    if (recorded_trace_value == nullptr || *recorded_trace_value == '\0')
        GTEST_SKIP() << "Set TTD_TEST_TRACE to a recording that invokes update_entity_pointer";

    const auto target_function_id = function_id_for_export("update_entity_pointer");
    const auto target_function = service().handle("function/get", object({{"functionId", target_function_id}}));
    const auto target_entry = std::stoull(target_function.at("entry").string(), nullptr, 0);
    const auto target_source_name = std::format("FUN_{:X}", target_entry);
    const auto callee_function_id = function_id_for_export("update_entity");
    const auto callee_function = service().handle("function/get", object({{"functionId", callee_function_id}}));
    const auto callee_entry = std::stoull(callee_function.at("entry").string(), nullptr, 0);
    const auto preferred_image_base = std::stoull(
        service().handle("workspace/load", object({})).at("image").at("preferredImageBase").string(), nullptr, 0);
    ASSERT_GE(callee_entry, preferred_image_base);

    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(std::filesystem::path{recorded_trace_value}, project_trace,
                               std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();

    const auto function_test_directory =
        project_root_ / "recode" / "functions" / target_source_name / "build" / "tests";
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
    ASSERT_EQ(target.at("status").string(), "created") << target.at("diagnostics").stringify();
    ASSERT_GT(target.at("invocationsScanned").integer(), 0) << target.stringify();
    ASSERT_EQ(target.at("snapshotsCreated").integer(), target.at("invocationsScanned").integer()) << target.stringify();

    const auto snapshot_directory = function_test_directory / "snapshots";
    bool observed_tail_callee{};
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
        ASSERT_EQ(mock.at("arguments").array().size(), 1U) << snapshot.stringify();
        EXPECT_EQ(mock.at("arguments").array().front().at("kind").string(), "scalar") << snapshot.stringify();
        observed_tail_callee = true;
    }
    EXPECT_TRUE(observed_tail_callee);
#endif
}

/// Verifies a direct tail-JMP mock observes a transformed positional argument at the executed jump site.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationCapturesComputedDirectTailJmpArguments) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto* recorded_trace_value = std::getenv("TTD_TEST_TRACE");
    if (recorded_trace_value == nullptr || *recorded_trace_value == '\0')
        GTEST_SKIP() << "Set TTD_TEST_TRACE to a recording that invokes update_entity_pointer";

    const auto target_function_id = function_id_for_export("update_entity_pointer");
    const auto target_function = service().handle("function/get", object({{"functionId", target_function_id}}));
    const auto target_entry = std::stoull(target_function.at("entry").string(), nullptr, 0);
    const auto target_source_name = std::format("FUN_{:X}", target_entry);
    const auto callee_function_id = function_id_for_export("update_entity");
    const auto callee_function = service().handle("function/get", object({{"functionId", callee_function_id}}));
    const auto original_target_prototype = target_function.at("prototype");
    const auto original_callee_prototype = callee_function.at("prototype");
    auto restorable_callee_prototype = original_callee_prototype;
    auto restorable_callee_parameters = restorable_callee_prototype.at("parameters").array();
    for (std::size_t ordinal = 0U; ordinal < restorable_callee_parameters.size(); ++ordinal)
        restorable_callee_parameters[ordinal].object()["name"] = "snapshot_parameter_" + std::to_string(ordinal);
    restorable_callee_prototype.object()["parameters"] = JsonValue{std::move(restorable_callee_parameters)};
    SnapshotPrototypeRestore restore_prototypes{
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

    const auto function_test_directory =
        project_root_ / "recode" / "functions" / target_source_name / "build" / "tests";
    std::error_code error;
    std::filesystem::create_directories(function_test_directory, error);
    ASSERT_FALSE(error) << error.message();
    std::filesystem::remove_all(function_test_directory / "snapshots", error);
    ASSERT_FALSE(error) << error.message();
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(std::filesystem::path{recorded_trace_value}, project_trace,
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
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto* recorded_trace_value = std::getenv("TTD_TEST_TRACE");
    if (recorded_trace_value == nullptr || *recorded_trace_value == '\0')
        GTEST_SKIP() << "Set TTD_TEST_TRACE to a recording that invokes the eight-argument snapshot fixture";

    const auto function_id = function_id_for_export("snapshot_eight_argument_caller");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto callee_id = function_id_for_export("snapshot_eight_argument_callee");
    const auto callee = service().handle("function/get", object({{"functionId", callee_id}}));
    const auto original_function_prototype = function.at("prototype");
    const auto original_callee_prototype = callee.at("prototype");
    SnapshotPrototypeRestore restore_prototypes{[function_id, callee_id, original_function_prototype,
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

    const auto trace_source = std::filesystem::path{recorded_trace_value};
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_source)) << trace_source.string();
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(trace_source, project_trace, std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();

    const auto function_name = function.at("name").string();
    const auto function_test_directory = project_root_ / "recode" / "functions" / function_name / "build" / "tests";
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
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto* recorded_trace_value = std::getenv("TTD_TEST_TRACE");
    if (recorded_trace_value == nullptr || *recorded_trace_value == '\0')
        GTEST_SKIP() << "Set TTD_TEST_TRACE to a fresh recording of the analyzer fixture";

    const auto function_id = function_id_for_export("snapshot_damage");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    // Preserve the analyzed function display name for emitted C++ declarations; its directory is entry-based.
    const auto function_name = function.at("name").string();
    ASSERT_FALSE(function_name.empty()) << function.stringify();
    // Generated ReCode folders are keyed by entry address even when analysis displays the PE export name.
    const auto function_source_name = std::format("FUN_{:X}", std::stoull(function.at("entry").string(), nullptr, 0));
    const auto original_prototype = function.at("prototype");
    SnapshotPrototypeRestore restore_prototype{[function_id, original_prototype] {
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
    const auto trace_source = std::filesystem::path{recorded_trace_value};
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_source)) << trace_source.string();

    // Snapshot creation accepts only project-owned traces, so use a suite-owned copy of the supplied fresh recording.
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(trace_source, project_trace, std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();

    const auto function_test_directory =
        project_root_ / "recode" / "functions" / function_source_name / "build" / "tests";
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
    const auto standalone_test_directory = recode_root / "functions" / function_source_name / "build" / "tests";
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

/// Replays the opt-in analyzer trace through the production RPC so unresolved pointer-shaped fields still produce
/// portable snapshots when x64 p-code proves their object boundary and return alias.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationCapturesUnknownPointerObjectFields) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto* recorded_trace_value = std::getenv("TTD_TEST_TRACE");
    if (recorded_trace_value == nullptr || *recorded_trace_value == '\0')
        GTEST_SKIP() << "Set TTD_TEST_TRACE to a recording that invokes FUN_1400018B0";

    const auto trace_source = std::filesystem::path{recorded_trace_value};
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_source)) << trace_source.string();
    const auto function_id = function_id_at_entry("0x1400018B0");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_TRUE(function.is_object()) << function.stringify();
    ASSERT_NE(function.find("name"), nullptr) << function.stringify();
    ASSERT_TRUE(function.at("name").is_string()) << function.stringify();
    ASSERT_EQ(function.at("name").string(), "FUN_1400018B0");
    ASSERT_NE(function.find("prototype"), nullptr) << function.stringify();
    const auto& prototype = function.at("prototype");
    ASSERT_TRUE(prototype.is_object()) << function.stringify();
    ASSERT_NE(prototype.find("callingConvention"), nullptr) << function.stringify();
    ASSERT_TRUE(prototype.at("callingConvention").is_string()) << function.stringify();
    EXPECT_EQ(prototype.at("callingConvention").string(), "unknown");
    ASSERT_NE(prototype.find("parameters"), nullptr) << function.stringify();
    ASSERT_TRUE(prototype.at("parameters").is_array()) << function.stringify();
    ASSERT_EQ(prototype.at("parameters").array().size(), 3U);
    ASSERT_TRUE(prototype.at("parameters").array()[0].is_object()) << function.stringify();
    ASSERT_NE(prototype.at("parameters").array()[0].find("typeId"), nullptr) << function.stringify();
    ASSERT_TRUE(prototype.at("parameters").array()[0].at("typeId").is_string()) << function.stringify();
    EXPECT_EQ(prototype.at("parameters").array()[0].at("typeId").string(), "type.undefined8");

    // The snapshot RPC only accepts traces inside the active project, so isolate a copy in the suite-owned tree.
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(trace_source, project_trace, std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();

    // A generated editable test folder makes this function eligible for the same RPC path used by the extension.
    const auto function_test_directory = project_root_ / "recode" / "functions" / "FUN_1400018B0" / "build" / "tests";
    std::filesystem::create_directories(function_test_directory, error);
    ASSERT_FALSE(error) << error.message();

    JsonValue result;
    try {
        result = service().handle("traceTestSnapshot/create",
                                  object({{"tracePath", project_trace.string()}, {"functionId", function_id}}));
    } catch (const std::exception& error_exception) {
        // Turn backend exception paths into an operation-specific assertion instead of an unlocated test exception.
        FAIL() << "traceTestSnapshot/create threw: " << error_exception.what();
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

    const auto snapshot_directory = function_test_directory / "snapshots";
    auto snapshot_path = std::filesystem::path{target.at("snapshotFiles").array().front().string()};
    if (!snapshot_path.is_absolute())
        snapshot_path = snapshot_directory / snapshot_path;
    std::ifstream snapshot_stream{snapshot_path, std::ios::binary};
    ASSERT_TRUE(snapshot_stream.good()) << snapshot_path.string();
    const std::string snapshot_text{std::istreambuf_iterator<char>{snapshot_stream}, std::istreambuf_iterator<char>{}};
    const auto snapshot = JsonValue::parse(snapshot_text);
    ASSERT_TRUE(snapshot.is_object()) << snapshot.stringify();
    ASSERT_TRUE(snapshot.at("arguments").is_array()) << snapshot.stringify();
    ASSERT_EQ(snapshot.at("arguments").array().size(), 3U);
    ASSERT_TRUE(snapshot.at("arguments").array()[0].is_object()) << snapshot.stringify();
    ASSERT_TRUE(snapshot.at("arguments").array()[0].at("kind").is_string()) << snapshot.stringify();
    EXPECT_EQ(snapshot.at("arguments").array()[0].at("kind").string(), "object_pointer");
    ASSERT_TRUE(snapshot.at("expectedReturn").is_object());
    ASSERT_TRUE(snapshot.at("expectedReturn").at("kind").is_string()) << snapshot.stringify();
    EXPECT_EQ(snapshot.at("expectedReturn").at("kind").string(), "object_pointer");
    ASSERT_TRUE(snapshot.at("expectedReturn").at("object").is_object()) << snapshot.stringify();
    ASSERT_TRUE(snapshot.at("expectedReturn").at("object").at("objectId").is_number()) << snapshot.stringify();
    ASSERT_TRUE(snapshot.at("arguments").array()[0].at("object").is_object()) << snapshot.stringify();
    ASSERT_TRUE(snapshot.at("arguments").array()[0].at("object").at("objectId").is_number()) << snapshot.stringify();
    EXPECT_EQ(snapshot.at("expectedReturn").at("object").at("objectId").integer(),
              snapshot.at("arguments").array()[0].at("object").at("objectId").integer());
    ASSERT_TRUE(snapshot.at("expectedOutputs").is_array()) << snapshot.stringify();
    // The root pointer and adjacent 32-bit write coalesce at offset zero; the last qword stays at 0x10.
    ASSERT_EQ(snapshot.at("expectedOutputs").array().size(), 2U);
    EXPECT_EQ(snapshot.at("expectedOutputs").array()[0].at("path").at("byteOffset").integer(), 0);
    EXPECT_EQ(snapshot.at("expectedOutputs").array()[0].at("bytes").array().size(), 12U);
    EXPECT_EQ(snapshot.at("expectedOutputs").array()[1].at("path").at("byteOffset").integer(), 16);
    EXPECT_EQ(snapshot.at("expectedOutputs").array()[1].at("bytes").array().size(), 8U);
#endif
}

/// Verifies the production snapshot RPC preserves mutual_beta(2)'s frame across a nested beta(0) return to one PC.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationPairsMutualRecursionReturnWithItsDynamicFrame) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto* recorded_trace_value = std::getenv("TTD_TEST_TRACE");
    if (recorded_trace_value == nullptr || *recorded_trace_value == '\0')
        GTEST_SKIP() << "Set TTD_TEST_TRACE to a recording that invokes mutual_alpha and mutual_beta";

    const auto trace_source = std::filesystem::path{recorded_trace_value};
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_source)) << trace_source.string();
    const auto function_id = function_id_for_export("mutual_alpha");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_EQ(function.at("name").string(), "mutual_alpha") << function.stringify();

    // The production RPC restricts trace access to the active project, so it receives a suite-owned copy.
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(trace_source, project_trace, std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();

    const auto function_test_directory =
        project_root_ / "recode" / "functions" / function.at("name").string() / "build" / "tests";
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

    const auto beta_function_id = function_id_for_export("mutual_beta");
    const auto beta_function = service().handle("function/get", object({{"functionId", beta_function_id}}));
    ASSERT_EQ(beta_function.at("name").string(), "mutual_beta") << beta_function.stringify();
    const auto beta_test_directory =
        project_root_ / "recode" / "functions" / beta_function.at("name").string() / "build" / "tests";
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

/// Verifies a caller-owned pointer remains rooted through a direct call so only its visible output and callee result
/// are captured, without importing the callee's unrelated memory writes.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationCapturesObjectAndCalleeResultWithRegisterSavePair) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto* recorded_trace_value = std::getenv("TTD_TEST_TRACE");
    if (recorded_trace_value == nullptr || *recorded_trace_value == '\0')
        GTEST_SKIP() << "Set TTD_TEST_TRACE to a recording that invokes FUN_140001B60 and FUN_140001B40";

    const auto trace_source = std::filesystem::path{recorded_trace_value};
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_source)) << trace_source.string();
    const auto function_id = function_id_at_entry("0x140001B60");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_EQ(function.at("name").string(), "FUN_140001B60") << function.stringify();
    // The RPC validates that the trace belongs to the project, so replay a suite-owned copy of the analyzer trace.
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(trace_source, project_trace, std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();

    const auto function_test_directory = project_root_ / "recode" / "functions" / "FUN_140001B60" / "build" / "tests";
    std::filesystem::create_directories(function_test_directory, error);
    ASSERT_FALSE(error) << error.message();
    JsonValue result;
    try {
        result = service().handle("traceTestSnapshot/create",
                                  object({{"tracePath", project_trace.string()}, {"functionId", function_id}}));
    } catch (const std::exception& error_exception) {
        FAIL() << "traceTestSnapshot/create for FUN_140001B60 threw: " << error_exception.what();
    }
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
    ASSERT_EQ(snapshot.at("arguments").array().size(), 2U) << snapshot.stringify();
    EXPECT_EQ(snapshot.at("arguments").array()[0].at("kind").string(), "object_pointer") << snapshot.stringify();
    ASSERT_FALSE(snapshot.at("inputs").array().empty()) << snapshot.stringify();
    ASSERT_EQ(snapshot.at("expectedOutputs").array().size(), 1U) << snapshot.stringify();
    ASSERT_EQ(snapshot.at("mockCalls").array().size(), 1U) << snapshot.stringify();
    const auto& mock_call = snapshot.at("mockCalls").array().front();
    EXPECT_EQ(mock_call.at("callee").at("relativeEntry").integer(), 0x1B40) << snapshot.stringify();
    ASSERT_EQ(mock_call.at("result").at("bytes").array().size(), 4U) << snapshot.stringify();
    EXPECT_TRUE(mock_call.at("effects").array().empty()) << snapshot.stringify();
    ASSERT_EQ(snapshot.at("expectedReturn").at("bytes").array().size(), 4U) << snapshot.stringify();
    const auto expected_low_byte = (mock_call.at("result").at("bytes").array()[0].integer() +
                                    snapshot.at("expectedOutputs").array()[0].at("bytes").array()[0].integer()) &
                                   0xFF;
    // The caller returns the callee's scalar result plus the object field it updated before the call.
    EXPECT_EQ(snapshot.at("expectedReturn").at("bytes").array()[0].integer(), expected_low_byte)
        << snapshot.stringify();
#endif
}

/// Verifies an unknown but four-byte integer return is mocked from the RAX value proven by the immediate caller use.
TEST_F(BackendServiceIntegrationTest, SnapshotCreationCapturesUnknownScalarReturnFromZeroArgumentCallee) {
#if !defined(RECODE_HAS_TTD_REPLAY)
    GTEST_SKIP() << "Microsoft TTD Replay API is unavailable";
#else
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto* recorded_trace_value = std::getenv("TTD_TEST_TRACE");
    if (recorded_trace_value == nullptr || *recorded_trace_value == '\0')
        GTEST_SKIP() << "Set TTD_TEST_TRACE to a recording that invokes FUN_140001B00 and FUN_140001AF0";

    const auto trace_source = std::filesystem::path{recorded_trace_value};
    ASSERT_TRUE(std::filesystem::is_regular_file(trace_source)) << trace_source.string();
    const auto function_id = function_id_at_entry("0x140001B00");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_EQ(function.at("name").string(), "FUN_140001B00") << function.stringify();
    // Snapshot creation accepts only traces registered to this project, so copy the recording into its trace folder.
    const auto trace_directory = project_root_ / "recode" / "traces";
    std::error_code error;
    std::filesystem::create_directories(trace_directory, error);
    ASSERT_FALSE(error) << error.message();
    const auto project_trace = trace_directory / "test_analyzers_integration.run";
    std::filesystem::copy_file(trace_source, project_trace, std::filesystem::copy_options::overwrite_existing, error);
    ASSERT_FALSE(error) << error.message();

    const auto function_test_directory = project_root_ / "recode" / "functions" / "FUN_140001B00" / "build" / "tests";
    std::filesystem::create_directories(function_test_directory, error);
    ASSERT_FALSE(error) << error.message();
    JsonValue result;
    try {
        result = service().handle("traceTestSnapshot/create",
                                  object({{"tracePath", project_trace.string()}, {"functionId", function_id}}));
    } catch (const std::exception& error_exception) {
        FAIL() << "traceTestSnapshot/create for FUN_140001B00 threw: " << error_exception.what();
    }
    ASSERT_EQ(result.at("targets").array().size(), 1U) << result.stringify();
    const auto& target = result.at("targets").array().front();
    ASSERT_EQ(target.at("status").string(), "created") << target.at("diagnostics").stringify();
    ASSERT_GT(target.at("invocationsScanned").integer(), 0) << target.stringify();
    EXPECT_EQ(target.at("snapshotsCreated").integer(), target.at("invocationsScanned").integer()) << target.stringify();
    ASSERT_FALSE(target.at("snapshotFiles").array().empty()) << target.stringify();

    auto snapshot_path = std::filesystem::path{target.at("snapshotFiles").array().front().string()};
    if (!snapshot_path.is_absolute())
        snapshot_path = function_test_directory / "snapshots" / snapshot_path;
    std::ifstream snapshot_stream{snapshot_path, std::ios::binary};
    ASSERT_TRUE(snapshot_stream.good()) << snapshot_path.string();
    const std::string snapshot_text{std::istreambuf_iterator<char>{snapshot_stream}, std::istreambuf_iterator<char>{}};
    const auto snapshot = JsonValue::parse(snapshot_text);
    ASSERT_EQ(snapshot.at("arguments").array().size(), 1U) << snapshot.stringify();
    EXPECT_EQ(snapshot.at("arguments").array().front().at("kind").string(), "object_pointer") << snapshot.stringify();
    ASSERT_EQ(snapshot.at("mockCalls").array().size(), 1U) << snapshot.stringify();
    const auto& mock_call = snapshot.at("mockCalls").array().front();
    EXPECT_EQ(mock_call.at("callee").at("relativeEntry").integer(), 0x1AF0) << snapshot.stringify();
    ASSERT_EQ(mock_call.at("arguments").array().size(), 1U) << snapshot.stringify();
    const auto& hidden_argument = mock_call.at("arguments").array().front();
    EXPECT_EQ(hidden_argument.at("kind").string(), "object_pointer") << snapshot.stringify();
    ASSERT_TRUE(hidden_argument.at("object").is_object()) << snapshot.stringify();
    ASSERT_EQ(mock_call.at("effects").array().size(), 1U) << snapshot.stringify();
    const auto& mock_effect = mock_call.at("effects").array().front();
    EXPECT_EQ(mock_effect.at("path").at("root").at("kind").string(), "mock_argument") << snapshot.stringify();
    EXPECT_EQ(mock_effect.at("path").at("root").at("callArgumentIndex").integer(), 0) << snapshot.stringify();
    ASSERT_EQ(mock_effect.at("bytes").array().size(), 4U) << snapshot.stringify();
    ASSERT_EQ(mock_call.at("result").at("bytes").array().size(), 1U) << snapshot.stringify();
    EXPECT_TRUE(snapshot.at("inputs").array().empty()) << snapshot.stringify();
    ASSERT_EQ(snapshot.at("expectedReturn").at("bytes").array().size(), 4U) << snapshot.stringify();

    // The result belongs to B00's active frame; the field read after CALL is replayed as AF0's observed object effect.
    // Narrow unknown callee results are zero-extended by the caller's EAX use, so decode only serialized low bytes.
    const auto read_u32 = [](const JsonValue& value) {
        const auto& bytes = value.at("bytes").array();
        std::uint32_t decoded{};
        const auto decoded_size = bytes.size() < sizeof(decoded) ? bytes.size() : sizeof(decoded);
        for (std::size_t index = 0U; index < decoded_size; ++index)
            decoded |= static_cast<std::uint32_t>(bytes[index].integer()) << (index * 8U);
        return decoded;
    };
    const auto expected_sum = read_u32(mock_call.at("result")) + read_u32(mock_effect);
    EXPECT_EQ(read_u32(snapshot.at("expectedReturn")), expected_sum) << snapshot.stringify();
#endif
}

/// Verifies a conditional branch produces distinct CFG blocks, edges, and instruction ownership over RPC.
TEST_F(BackendServiceIntegrationTest, CfgQuerySplitsConditionalBranchAndMapsOwnedInstructions) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("abort_path_one");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto entry = function.at("entry").string();
    const auto end = function.at("end").string();
    const auto cfg = service().handle("cfg/get", object({{"functionId", function_id}}));
    const auto& blocks = cfg.at("blocks").array();
    ASSERT_EQ(blocks.size(), 3U);

    // Resolve server-owned block ids so the test stays independent of linker-chosen addresses.
    const auto find_block = [&](std::string_view id) -> const JsonValue* {
        for (const auto& block : blocks)
            if (block.at("id").string() == id)
                return &block;
        return nullptr;
    };
    const auto condition =
        std::ranges::find_if(blocks, [&](const JsonValue& block) { return block.at("start").string() == entry; });
    ASSERT_NE(condition, blocks.end()) << cfg.stringify();
    const auto condition_id = condition->at("id").string();
    std::string fallthrough_id;
    std::string taken_id;
    // Keep the two conditional outcomes distinct because the viewer relies on taken/fallthrough semantics.
    for (const auto& edge : cfg.at("edges").array()) {
        if (edge.at("from").string() != condition_id)
            continue;
        if (edge.at("kind").string() == "conditional-false")
            fallthrough_id = edge.at("to").string();
        else if (edge.at("kind").string() == "conditional-true")
            taken_id = edge.at("to").string();
    }
    ASSERT_FALSE(fallthrough_id.empty()) << cfg.stringify();
    ASSERT_FALSE(taken_id.empty()) << cfg.stringify();
    const auto* fallthrough = find_block(fallthrough_id);
    const auto* taken = find_block(taken_id);
    ASSERT_NE(fallthrough, nullptr);
    ASSERT_NE(taken, nullptr);

    // Branch-taken and fallthrough edges must remain distinguishable for highlighting and analysis.
    const auto instructions = service().handle(
        "instructions/get", object({{"imageId", image_id()}, {"startAddress", entry}, {"endAddress", end}}));
    const auto& rows = instructions.at("instructions").array();
    // Resolve each leader address through the listing RPC so its reported block ownership can be asserted.
    const auto find_instruction = [&](std::string_view address) -> const JsonValue* {
        for (const auto& instruction : rows)
            if (instruction.at("address").string() == address)
                return &instruction;
        return nullptr;
    };
    const auto* fallthrough_instruction = find_instruction(fallthrough->at("start").string());
    const auto* target_instruction = find_instruction(taken->at("start").string());
    ASSERT_NE(fallthrough_instruction, nullptr);
    ASSERT_NE(target_instruction, nullptr);
    EXPECT_EQ(fallthrough_instruction->at("blockId").string(), fallthrough_id);
    EXPECT_EQ(target_instruction->at("blockId").string(), taken_id);
    EXPECT_TRUE(fallthrough_instruction->at("isBlockEntry").boolean());
    EXPECT_TRUE(target_instruction->at("isBlockEntry").boolean());
}

/// Verifies that the real decompiler exposes semantic SSA operations and values
/// through highPcode/get for the recursive FUN_140001150 fixture function.
TEST_F(BackendServiceIntegrationTest, HighPcodeQueryExposesStructuredSsaForKnownFunction) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_at_entry("0x140001150");
    const auto response = service().handle("highPcode/get", object({{"functionId", function_id}}));

    ASSERT_EQ(response.at("functionId").string(), function_id);
    EXPECT_EQ(response.at("mode").string(), "full");
    EXPECT_GE(response.at("version").integer(), 0);
    EXPECT_FALSE(response.at("text").string().empty());
    const auto& operations = response.at("operations").array();
    const auto& values = response.at("values").array();
    const auto& instructions = response.at("instructions").array();
    ASSERT_FALSE(operations.empty());
    ASSERT_FALSE(values.empty());
    EXPECT_FALSE(instructions.empty());

    std::set<std::string> operation_ids;
    std::set<std::string> value_ids;
    for (const auto& value : values) {
        ASSERT_TRUE(value.find("id") != nullptr);
        ASSERT_TRUE(value.find("label") != nullptr);
        ASSERT_TRUE(value.find("kind") != nullptr);
        ASSERT_TRUE(value.find("space") != nullptr);
        ASSERT_TRUE(value.find("offset") != nullptr);
        ASSERT_TRUE(value.find("uses") != nullptr);
        EXPECT_TRUE(value_ids.insert(value.at("id").string()).second);
    }
    for (const auto& operation : operations) {
        ASSERT_TRUE(operation.find("id") != nullptr);
        ASSERT_TRUE(operation.find("opcode") != nullptr);
        ASSERT_TRUE(operation.find("category") != nullptr);
        ASSERT_TRUE(operation.find("address") != nullptr);
        ASSERT_TRUE(operation.find("inputs") != nullptr);
        ASSERT_TRUE(operation.find("output") != nullptr);
        ASSERT_TRUE(operation.find("display") != nullptr);
        EXPECT_TRUE(operation_ids.insert(operation.at("id").string()).second);
        EXPECT_FALSE(operation.at("opcode").string().empty());
        EXPECT_FALSE(operation.at("display").string().empty());
        for (const auto& input : operation.at("inputs").array())
            EXPECT_TRUE(value_ids.contains(input.string()));
        if (!operation.at("output").is_null())
            EXPECT_TRUE(value_ids.contains(operation.at("output").string()));
    }
    for (const auto& value : values)
        for (const auto& use : value.at("uses").array())
            EXPECT_TRUE(operation_ids.contains(use.string()));
    for (const auto& instruction : instructions) {
        ASSERT_TRUE(instruction.find("address") != nullptr);
        ASSERT_TRUE(instruction.find("length") != nullptr);
        ASSERT_TRUE(instruction.find("operations") != nullptr);
        for (const auto& operation : instruction.at("operations").array())
            EXPECT_TRUE(operation_ids.contains(operation.string()));
    }

    const auto simplified =
        service().handle("highPcode/get", object({{"functionId", function_id}, {"mode", "simplified"}}));
    EXPECT_EQ(simplified.at("mode").string(), "simplified");
    std::set<std::string> simplified_operation_ids;
    std::set<std::string> simplified_value_ids;
    for (const auto& value : simplified.at("values").array())
        simplified_value_ids.insert(value.at("id").string());
    for (const auto& operation : simplified.at("operations").array()) {
        const auto& operation_id = operation.at("id").string();
        ASSERT_TRUE(operation_ids.contains(operation_id));
        simplified_operation_ids.insert(operation_id);
        ASSERT_NE(operation.find("provenance"), nullptr);
        ASSERT_NE(operation.find("inputProvenance"), nullptr);
        EXPECT_EQ(operation.at("provenance").at("originalOperationIds").array().front().string(), operation_id);
        EXPECT_EQ(operation.at("inputProvenance").array().size(), operation.at("inputs").array().size());
        for (const auto& input : operation.at("inputs").array())
            EXPECT_TRUE(simplified_value_ids.contains(input.string()));
    }
    for (const auto& value : simplified.at("values").array()) {
        ASSERT_NE(value.find("provenance"), nullptr);
        for (const auto& use : value.at("uses").array())
            EXPECT_TRUE(simplified_operation_ids.contains(use.string()));
    }
    for (const auto& instruction : simplified.at("instructions").array())
        for (const auto& operation : instruction.at("operations").array())
            EXPECT_TRUE(simplified_operation_ids.contains(operation.string()));
    for (const auto& operation : operations)
        if (operation.at("category").string() == "merge")
            EXPECT_TRUE(simplified_operation_ids.contains(operation.at("id").string()));

    const auto edge_label_function_id = function_id_for_export("update_entity_pointer");
    const auto edge_label_graph =
        service().handle("highPcode/get", object({{"functionId", edge_label_function_id}, {"mode", "simplified"}}));
    ASSERT_NE(edge_label_graph.find("edgeOnlyValueIds"), nullptr);
    ASSERT_FALSE(edge_label_graph.at("edgeOnlyValueIds").array().empty());
    std::unordered_map<std::string, const JsonValue*> edge_label_values;
    for (const auto& value : edge_label_graph.at("values").array())
        edge_label_values.emplace(value.at("id").string(), &value);
    std::unordered_map<std::string, const JsonValue*> edge_label_operations;
    for (const auto& operation : edge_label_graph.at("operations").array())
        edge_label_operations.emplace(operation.at("id").string(), &operation);
    for (const auto& edge_value_id : edge_label_graph.at("edgeOnlyValueIds").array()) {
        const auto& edge_value = *edge_label_values.at(edge_value_id.string());
        const auto& kind = edge_value.at("kind").string();
        const auto& space = edge_value.at("space").string();
        EXPECT_TRUE((kind == "temporary" && space == "unique") || (kind == "register" && space == "register"));
        EXPECT_FALSE(edge_value.at("uses").array().empty());
        const auto& definition = *edge_label_operations.at(edge_value.at("definingOperationId").string());
        EXPECT_EQ(definition.at("output").string(), edge_value_id.string());
    }

    expect_rpc_error([&] { return service().handle("highPcode/get", object({})); }, -32602, "functionId");
    expect_rpc_error([&] { return service().handle("highPcode/get", object({{"functionId", "missing"}})); }, -32602,
                     "Unknown function");
    expect_rpc_error(
        [&] { return service().handle("highPcode/get", object({{"functionId", function_id}, {"mode", "invalid"}})); },
        -32602, "mode must be either full or simplified");
}

/// Verifies that decompiler symbols retain their storage address and current source name for debugger evaluation.
TEST_F(BackendServiceIntegrationTest, HighPcodeValuesExposeDebuggerSymbolStorage) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("filler_engine_a");
    const auto response = service().handle("highPcode/get", object({{"functionId", function_id}}));
    const auto& values = response.at("values").array();
    const auto engine_state_symbol_id = global_id_for_export("engine_state");
    const auto global = std::ranges::find_if(values, [&engine_state_symbol_id](const auto& value) {
        return value.find("symbolId") != nullptr && value.at("space").string() == "ram" &&
               value.at("symbolId").string() == engine_state_symbol_id;
    });

    ASSERT_NE(global, values.end()) << "the decompiler did not retain the referenced global's RAM storage";
    EXPECT_EQ(global->at("symbolId").string(), engine_state_symbol_id);
    EXPECT_EQ(global->at("size").integer(), 4);
    EXPECT_FALSE(global->at("symbolName").string().empty());
    EXPECT_FALSE(global->at("displayType").string().empty());
}

/// Verifies bounded listing pages, random address resolution, control-flow edges, and malformed ranges.
TEST_F(BackendServiceIntegrationTest, ListingQueriesPreserveRowsAndEdges) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto image = image_id();
    const auto info = service().handle("listing/info", object({{"imageId", image}}));
    ASSERT_GT(info.at("entryCount").integer(), 0);
    EXPECT_FALSE(info.at("firstAddress").string().empty());
    EXPECT_FALSE(info.at("lastAddress").string().empty());
    EXPECT_TRUE(info.at("settings").is_object());

    const auto first_page = service().handle(
        "listing/range", object({{"imageId", image}, {"startPosition", std::int64_t{0}}, {"count", std::int64_t{4}}}));
    EXPECT_EQ(first_page.at("startPosition").integer(), 0);
    EXPECT_LE(first_page.at("entries").array().size(), 4U);
    const auto large_page = service().handle(
        "listing/range",
        object({{"imageId", image}, {"startPosition", std::int64_t{0}}, {"count", std::int64_t{4096}}}));
    EXPECT_LE(large_page.at("entries").array().size(), 512U);
    const auto first = first_instruction(first_page);
    const auto resolved =
        service().handle("listing/resolvePosition", object({{"imageId", image}, {"address", first.at("address")}}));
    EXPECT_EQ(resolved.at("entryId").string(), first.at("id").string());
    EXPECT_EQ(resolved.at("address").string(), first.at("address").string());
    const auto edges = service().handle(
        "listing/edges",
        object({{"imageId", image}, {"startPosition", std::int64_t{0}}, {"endPosition", info.at("entryCount")}}));
    EXPECT_TRUE(edges.at("edges").array().size() <= 512U);

    const auto empty_page = service().handle(
        "listing/range",
        object({{"imageId", image}, {"startPosition", std::int64_t{9999999}}, {"count", std::int64_t{4}}}));
    EXPECT_TRUE(empty_page.at("entries").array().empty());
    expect_rpc_error([&] { return service().handle("listing/info", object({{"imageId", "wrong"}})); }, -32602,
                     "Unknown image ID");
    expect_rpc_error(
        [&] {
            return service().handle(
                "listing/range",
                object({{"imageId", image}, {"startPosition", std::int64_t{-1}}, {"count", std::int64_t{1}}}));
        },
        -32602, "non-negative");
    expect_rpc_error(
        [&] { return service().handle("listing/resolvePosition", object({{"imageId", image}, {"address", "0x1"}})); },
        -32602, "does not identify");
    expect_rpc_error([&] { return service().handle("listing/edges", object({{"imageId", image}})); }, -32602,
                     "require");
}

/// Verifies that the real listing projects stored instruction p-code into readable, hoverable operands.
TEST_F(BackendServiceIntegrationTest, ListingRangeFormatsStoredPcodeWithInteractiveStorageMetadata) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_at_entry("0x140001150");
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto position = service().handle(
        "listing/resolvePosition", object({{"imageId", image_id()}, {"address", function.at("entry").string()}}));
    const auto listing = service().handle("listing/range", object({{"imageId", image_id()},
                                                                   {"startPosition", position.at("position").integer()},
                                                                   {"count", std::int64_t{1}}}));

    ASSERT_EQ(listing.at("entries").array().size(), 1U);
    const auto& entry = listing.at("entries").array().front();
    ASSERT_EQ(entry.at("kind").string(), "instruction");
    const auto& operations = entry.at("pcode").array();
    ASSERT_FALSE(operations.empty());
    bool found_named_register = false;
    for (const auto& operation : operations) {
        const auto& text = operation.at("text").string();
        EXPECT_EQ(text.find("UNKNOWN"), std::string::npos);
        ASSERT_TRUE(operation.at("varnodes").is_array());
        for (const auto& varnode : operation.at("varnodes").array()) {
            const auto& token = varnode.at("token").string();
            const auto& kind = varnode.at("kind").string();
            EXPECT_FALSE(token.empty());
            EXPECT_FALSE(kind.empty());
            EXPECT_FALSE(varnode.at("space").string().empty());
            EXPECT_FALSE(varnode.at("offset").string().empty());
            EXPECT_GT(varnode.at("size").integer(), 0);
            EXPECT_NE(text.find(token), std::string::npos);
            if (kind == "register") {
                EXPECT_FALSE(token.starts_with("register["));
                found_named_register = true;
            } else if (kind == "unique") {
                EXPECT_TRUE(token.starts_with("$U"));
            } else if (kind == "constant") {
                EXPECT_TRUE(token.starts_with("0x") || std::isdigit(static_cast<unsigned char>(token.front())));
            } else if (kind == "memory") {
                EXPECT_TRUE(token.starts_with("ram["));
            }
        }
    }
    EXPECT_TRUE(found_named_register);
}

/// Verifies that the canonical opcode formatter covers integer and floating-point operators beyond basic control flow.
TEST(PcodeOpcodeNameTest, FormatsArithmeticAndFloatingPointOpcodes) {
    EXPECT_EQ(core::pcode_opcode_name(core::PcodeOpcode::int_sub), "INT_SUB");
    EXPECT_EQ(core::pcode_opcode_name(core::PcodeOpcode::float_nan), "FLOAT_NAN");
    EXPECT_EQ(core::pcode_opcode_name(static_cast<core::PcodeOpcode>(0xFFFF)), "UNKNOWN");
}

/// Verifies bookmark and breakpoint identity, updates, removal, validation, and listing settings round trips.
TEST_F(BackendServiceIntegrationTest, MarkersAndSettingsRoundTripThroughRpc) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto image = image_id();
    const auto entry = first_instruction_entry();
    const auto entry_id = entry.at("id").string();
    const auto address = entry.at("address").string();
    EXPECT_TRUE(service().handle("listing/bookmarks", object({})).array().empty());
    const auto bookmark = service().handle(
        "listing/bookmark/create",
        object({{"entryId", entry_id}, {"address", address}, {"color", "blue"}, {"comment", "Initial"}}));
    ASSERT_FALSE(bookmark.at("id").string().empty());
    EXPECT_EQ(service().handle("listing/bookmarks", object({})).array().size(), 1U);
    const auto updated =
        service().handle("listing/bookmark/update",
                         object({{"bookmarkId", bookmark.at("id")}, {"color", "purple"}, {"comment", "Updated"}}));
    EXPECT_EQ(updated.at("comment").string(), "Updated");
    EXPECT_EQ(service()
                  .handle("listing/bookmark/delete", object({{"bookmarkId", bookmark.at("id")}}))
                  .at("bookmarkId")
                  .string(),
              bookmark.at("id").string());
    expect_rpc_error(
        [&] {
            return service().handle(
                "listing/bookmark/create",
                object({{"entryId", entry_id}, {"address", address}, {"color", "orange"}, {"comment", "bad"}}));
        },
        -32602, "Invalid bookmark color");
    expect_rpc_error([&] { return service().handle("listing/bookmark/delete", object({{"bookmarkId", "missing"}})); },
                     -32602, "Unknown bookmark");

    EXPECT_TRUE(service().handle("listing/breakpoints", object({})).array().empty());
    const auto breakpoint = service().handle("listing/breakpoint/set", object({{"entryId", entry_id},
                                                                               {"address", address},
                                                                               {"enabled", true},
                                                                               {"name", "Global counter update"},
                                                                               {"oneShot", true}}));
    ASSERT_FALSE(breakpoint.at("id").string().empty());
    EXPECT_EQ(breakpoint.at("name").string(), "Global counter update");
    EXPECT_TRUE(breakpoint.at("oneShot").boolean());
    EXPECT_EQ(service().handle("listing/breakpoints", object({})).array().size(), 1U);
    const auto breakpoint_search = service().handle(
        "search/global", object({{"query", "Global counter"}, {"filter", "breakpoints"}, {"requestId", "marker"}}));
    ASSERT_EQ(breakpoint_search.at("results").array().size(), 1U);
    EXPECT_EQ(breakpoint_search.at("results").array().front().at("name").string(), "Global counter update");
    EXPECT_GT(breakpoint_search.at("results").array().front().at("lastModified").integer(), 0);
    EXPECT_EQ(service()
                  .handle("search/delete", object({{"id", breakpoint.at("id")}, {"kind", "breakpoints"}}))
                  .at("deletedId")
                  .string(),
              breakpoint.at("id").string());
    const auto changed_breakpoint = service().handle(
        "listing/breakpoint/set", object({{"entryId", entry_id}, {"address", address}, {"enabled", false}}));
    EXPECT_TRUE(changed_breakpoint.is_null());
    EXPECT_TRUE(service().handle("listing/breakpoints", object({})).array().empty());
    expect_rpc_error(
        [&] {
            return service().handle("listing/breakpoint/set", object({{"entryId", entry_id}, {"address", address}}));
        },
        -32602, "enabled must be boolean");

    const auto defaults = service().handle("listing/settings/get", object({}));
    EXPECT_TRUE(defaults.at("showPCode").boolean());
    auto custom = defaults;
    custom.object()["showPCode"] = false;
    custom.object()["maxPCodeLines"] = std::int64_t{5000};
    custom.object()["columnWidths"].object()["address"] = std::int64_t{1};
    custom.object()["columnWidths"].object()["bytes"] = std::int64_t{999};
    custom.object()["columnWidths"].object()["code"] = std::int64_t{1};
    const auto effective = service().handle("listing/settings/set", custom);
    EXPECT_EQ(effective.at("maxPCodeLines").integer(), 1000);
    EXPECT_EQ(effective.at("columnWidths").at("address").integer(), 80);
    EXPECT_EQ(effective.at("columnWidths").at("bytes").integer(), 240);
    EXPECT_EQ(effective.at("columnWidths").at("code").integer(), 64);
    EXPECT_FALSE(service().handle("listing/settings/get", object({})).at("showPCode").boolean());
    expect_rpc_error([&] { return service().handle("listing/settings/set", object({{"showPCode", false}})); }, -32602,
                     "must be boolean");
    expect_rpc_error([&] { return service().handle("listing/settings/set", JsonValue{nullptr}); }, -32602,
                     "must be an object");
}

/// Verifies generated function/type source files, source maps, and cursor resolution for real artifacts.
TEST_F(BackendServiceIntegrationTest, GeneratedSourceMapsResolveFunctionsAndTypes) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto tree = service().handle("source/tree", object({}));
    const auto& files = tree.at("files").array();
    const auto generated_sources =
        std::ranges::count_if(files, [](const auto& file) { return file.at("kind").string() == "function-source"; });
    const auto generated_headers =
        std::ranges::count_if(files, [](const auto& file) { return file.at("kind").string() == "function-header"; });
    EXPECT_GT(generated_sources, 0);
    EXPECT_EQ(generated_sources, generated_headers);
    const auto type_file = std::ranges::find_if(files, [](const auto& file) {
        return file.at("kind").string() == "type-header" && !file.at("typeIds").array().empty();
    });
    ASSERT_NE(type_file, files.end());
    const auto type_map = service().handle("source/map", object({{"documentPath", type_file->at("absolutePath")}}));
    EXPECT_FALSE(type_map.at("entries").array().empty());
    bool resolved_type_symbol = false;
    for (const auto& entry : type_map.at("entries").array()) {
        const auto& range = entry.at("range");
        const auto symbol =
            service().handle("source/resolveSymbol", object({{"documentPath", type_file->at("absolutePath")},
                                                             {"line", range.at("startLine")},
                                                             {"character", range.at("startCharacter")}}));
        if (!symbol.is_null()) {
            resolved_type_symbol = true;
            EXPECT_FALSE(symbol.at("entityId").string().empty());
            break;
        }
    }
    EXPECT_TRUE(resolved_type_symbol);

    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function_file = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "function-source" && file.at("entityId").string() == function_id;
    });
    ASSERT_NE(function_file, files.end());
    const auto function_map =
        service().handle("source/map", object({{"documentPath", function_file->at("absolutePath")}}));
    EXPECT_FALSE(function_map.at("instructionMappings").array().empty());
    EXPECT_FALSE(function_map.at("entries").array().empty());
    ASSERT_NE(function_map.find("instructionCoverageMappings"), nullptr);
    ASSERT_TRUE(function_map.at("instructionCoverageMappings").is_array());
    if (!function_map.at("instructionCoverageMappings").array().empty()) {
        const auto& coverage_mapping = function_map.at("instructionCoverageMappings").array().front();
        const auto resolved_coverage =
            service().handle("source/resolveAddress", object({{"address", coverage_mapping.at("address")}}));
        ASSERT_FALSE(resolved_coverage.is_null());
        EXPECT_EQ(resolved_coverage.at("documentPath").string(), function_file->at("absolutePath").string());
        EXPECT_EQ(resolved_coverage.at("line").integer(), coverage_mapping.at("range").at("startLine").integer());
    }
    const auto workspace = service().handle("workspace/load", object({}));
    EXPECT_FALSE(workspace.at("image").at("preferredImageBase").string().empty());
    const auto& first_instruction_mapping = function_map.at("instructionMappings").array().front();
    ASSERT_FALSE(first_instruction_mapping.at("addresses").array().empty());
    const auto resolved_instruction = service().handle(
        "source/resolveAddress", object({{"address", first_instruction_mapping.at("addresses").array().front()}}));
    ASSERT_FALSE(resolved_instruction.is_null());
    EXPECT_EQ(resolved_instruction.at("documentPath").string(), function_file->at("absolutePath").string());
    EXPECT_EQ(resolved_instruction.at("line").integer(),
              first_instruction_mapping.at("range").at("startLine").integer());
    EXPECT_EQ(resolved_instruction.at("range").stringify(), first_instruction_mapping.at("range").stringify());
    const auto& function_entry = function_map.at("entries").array().front();
    const auto resolved_function = service().handle(
        "source/resolveSymbol", object({{"documentPath", function_file->at("absolutePath")},
                                        {"line", function_entry.at("range").at("startLine")},
                                        {"character", function_entry.at("range").at("startCharacter")}}));
    ASSERT_FALSE(resolved_function.is_null());
    EXPECT_EQ(resolved_function.at("entityType").string(), "function");
    EXPECT_EQ(resolved_function.at("editTarget").string(), "prototype");

    const auto function_header = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "function-header" && file.at("entityId").string() == function_id;
    });
    ASSERT_NE(function_header, files.end());
    for (const auto* document : {&*function_file, &*function_header}) {
        const auto source_map =
            service().handle("source/map", object({{"documentPath", document->at("absolutePath")}}));
        const auto parameter = std::ranges::find_if(source_map.at("entries").array(), [](const auto& entry) {
            return entry.at("entityType").string() == "parameter";
        });
        ASSERT_NE(parameter, source_map.at("entries").array().end()) << document->at("relativePath").string();
        const auto parameter_name = service().handle(
            "source/resolveSymbol", object({{"documentPath", document->at("absolutePath")},
                                            {"line", parameter->at("range").at("startLine")},
                                            {"character", parameter->at("range").at("startCharacter")}}));
        ASSERT_FALSE(parameter_name.is_null()) << document->at("relativePath").string();
        EXPECT_EQ(parameter_name.at("entityType").string(), "parameter");

        const auto parameter_type = std::ranges::find_if(source_map.at("entries").array(), [&](const auto& entry) {
            return entry.at("entityType").string() == "type" && entry.find("fieldId") != nullptr &&
                   entry.at("ownerTypeId").string() == function_id;
        });
        ASSERT_NE(parameter_type, source_map.at("entries").array().end()) << document->at("relativePath").string();
        const auto resolved_parameter_type = service().handle(
            "source/resolveSymbol", object({{"documentPath", document->at("absolutePath")},
                                            {"line", parameter_type->at("range").at("startLine")},
                                            {"character", parameter_type->at("range").at("startCharacter")}}));
        ASSERT_FALSE(resolved_parameter_type.is_null()) << document->at("relativePath").string();
        EXPECT_EQ(resolved_parameter_type.at("entityType").string(), "type");
        EXPECT_EQ(resolved_parameter_type.at("editTarget").string(), "type");

        const auto return_type = std::ranges::find_if(source_map.at("entries").array(), [&](const auto& entry) {
            return entry.at("entityType").string() == "type" && entry.find("fieldId") == nullptr &&
                   entry.at("ownerTypeId").string() == function_id;
        });
        ASSERT_NE(return_type, source_map.at("entries").array().end()) << document->at("relativePath").string();
        const auto resolved_return_type = service().handle(
            "source/resolveSymbol", object({{"documentPath", document->at("absolutePath")},
                                            {"line", return_type->at("range").at("startLine")},
                                            {"character", return_type->at("range").at("startCharacter")}}));
        ASSERT_FALSE(resolved_return_type.is_null()) << document->at("relativePath").string();
        EXPECT_EQ(resolved_return_type.at("entityType").string(), "type");
        EXPECT_EQ(resolved_return_type.at("editTarget").string(), "type");
    }
    expect_rpc_error(
        [&] {
            return service().handle(
                "source/resolveSymbol",
                object({{"documentPath", "missing.cpp"}, {"line", std::int64_t{0}}, {"character", std::int64_t{0}}}));
        },
        -32602, "Unknown source document");
    expect_rpc_error(
        [&] {
            return service().handle("source/resolveSymbol", object({{"documentPath", function_file->at("absolutePath")},
                                                                    {"line", std::int64_t{-1}},
                                                                    {"character", std::int64_t{0}}}));
        },
        -32602, "non-negative");
}

/// Verifies generated declarations and uses map to stable ordinal parameter IDs before and after a prototype edit.
/// The fixture locates the analyzed test function, edits its prototype, then checks that the declared parameter token
/// and later references resolve to the same ID that the F2 rename RPC consumes; it restores the shared prototype.
TEST_F(BackendServiceIntegrationTest, GeneratedFunctionParameterRenameUsesStableSourceMapIdentity) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end());
    const auto original = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_NE(original.find("prototype"), nullptr);
    const auto original_prototype = original.at("prototype");
    const auto source_tree = service().handle("source/tree", object({}));
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end());

    const JsonValue::Array parameters{
        object({{"id", "parameter.0"}, {"name", "objectArg"}, {"typeId", "type.int8"}, {"ordinal", std::int64_t{0}}}),
        object({{"id", "parameter.1"}, {"name", "countArg"}, {"typeId", "type.int4"}, {"ordinal", std::int64_t{1}}}),
    };
    const auto prototype = object({{"returnTypeId", "type.void"},
                                   {"callingConvention", "unknown"},
                                   {"compilerSpecId", ""},
                                   {"varargs", false},
                                   {"noReturn", false},
                                   {"inline", false},
                                   {"thisCall", false},
                                   {"parameters", JsonValue{parameters}}});
    static_cast<void>(
        service().handle("function/prototype/set", object({{"functionId", function_id}, {"prototype", prototype}})));
    const auto updated_tree = service().handle("source/tree", object({}));
    const auto updated_source_file = std::ranges::find_if(updated_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(updated_source_file, updated_tree.at("files").array().end());
    const auto source_map =
        service().handle("source/map", object({{"documentPath", updated_source_file->at("absolutePath")}}));
    const auto first_parameter_id = function_id + ".parameter.0";
    const auto declaration = std::ranges::find_if(source_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.at("entityId").string() == first_parameter_id &&
               entry.at("name").string() == "objectArg";
    });
    ASSERT_NE(declaration, source_map.at("entries").array().end())
        << "The generated signature must map its parameter name, not only the enclosing prototype";
    const auto resolved_declaration = service().handle(
        "source/resolveSymbol", object({{"documentPath", updated_source_file->at("absolutePath")},
                                        {"line", declaration->at("range").at("startLine")},
                                        {"character", declaration->at("range").at("startCharacter")}}));
    ASSERT_FALSE(resolved_declaration.is_null());
    EXPECT_EQ(resolved_declaration.at("entityType").string(), "parameter");
    EXPECT_EQ(resolved_declaration.at("entityId").string(), first_parameter_id);

    const auto renamed = service().handle("source/renameSymbol",
                                          object({{"symbolId", first_parameter_id}, {"newName", "renamedObject"}}));
    EXPECT_EQ(renamed.at("entityId").string(), first_parameter_id);
    const auto decompiled = service().handle("decompiler/get", object({{"functionId", function_id}}));
    EXPECT_NE(decompiled.at("source").string().find("renamedObject"), std::string::npos)
        << decompiled.at("source").string();
    const auto renamed_map =
        service().handle("source/map", object({{"documentPath", updated_source_file->at("absolutePath")}}));
    const auto body_parameter = std::ranges::find_if(renamed_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.at("entityId").string() == first_parameter_id &&
               entry.at("name").string() == "renamedObject";
    });
    ASSERT_NE(body_parameter, renamed_map.at("entries").array().end())
        << "Every generated occurrence must retain the parameter's stable ordinal identity";
    const auto restored = service().handle("function/prototype/set",
                                           object({{"functionId", function_id}, {"prototype", original_prototype}}));
    EXPECT_EQ(restored.at("entityId").string(), function_id);
}

/// Verifies `param_1` can be renamed to `lol` and then `obj` through RPC using the same stable parameter ID.
/// The test uses the analyzed exported entity-pointer fixture, checks text, metadata, source maps, and the narrow
/// changed-file set after each mutation, then restores the original prototype to isolate the shared RPC fixture.
TEST_F(BackendServiceIntegrationTest, RepeatedImplicitParameterRenamePreservesCanonicalName) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end());
    const auto first_parameter_id = function_id + ".parameter.0";
    const auto original = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_NE(original.find("prototype"), nullptr);
    const auto original_prototype = original.at("prototype");
    const auto initial_tree = service().handle("source/tree", object({}));
    const auto source_file = std::ranges::find_if(initial_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(source_file, initial_tree.at("files").array().end());
    const auto initial_map =
        service().handle("source/map", object({{"documentPath", source_file->at("absolutePath")}}));
    const auto initial_parameter = std::ranges::find_if(initial_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.at("entityId").string() == first_parameter_id &&
               entry.at("name").string() == "param_1";
    });
    ASSERT_NE(initial_parameter, initial_map.at("entries").array().end())
        << "The generated first parameter must resolve to its stable ordinal before it can be renamed";

    const auto renamed_to_lol =
        service().handle("source/renameSymbol", object({{"symbolId", first_parameter_id}, {"newName", "lol"}}));
    EXPECT_EQ(renamed_to_lol.at("entityId").string(), first_parameter_id);
    ASSERT_EQ(renamed_to_lol.at("changedFiles").array().size(), 2U)
        << "A parameter rename should publish only the owning function source and header";
    const auto lol_source =
        service().handle("decompiler/get", object({{"functionId", function_id}})).at("source").string();
    EXPECT_NE(lol_source.find("lol"), std::string::npos) << lol_source;
    EXPECT_EQ(lol_source.find("param_1"), std::string::npos) << lol_source;
    const auto lol_metadata = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_EQ(lol_metadata.at("parameters").array().size(), 2U);
    EXPECT_EQ(lol_metadata.at("parameters").array()[0].at("name").string(), "lol");
    EXPECT_EQ(lol_metadata.at("prototype").at("parameters").array()[0].at("name").string(), "lol");

    const auto renamed_to_obj =
        service().handle("source/renameSymbol", object({{"symbolId", first_parameter_id}, {"newName", "obj"}}));
    EXPECT_EQ(renamed_to_obj.at("entityId").string(), first_parameter_id);
    ASSERT_EQ(renamed_to_obj.at("changedFiles").array().size(), 2U)
        << "Repeated parameter renames must retain the same narrow source invalidation";
    const auto obj_source =
        service().handle("decompiler/get", object({{"functionId", function_id}})).at("source").string();
    EXPECT_NE(obj_source.find("obj"), std::string::npos) << obj_source;
    EXPECT_EQ(obj_source.find("lol"), std::string::npos) << obj_source;
    EXPECT_EQ(obj_source.find("param_1"), std::string::npos) << obj_source;
    const auto obj_metadata = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_EQ(obj_metadata.at("parameters").array().size(), 2U);
    EXPECT_EQ(obj_metadata.at("parameters").array()[0].at("name").string(), "obj");
    EXPECT_EQ(obj_metadata.at("prototype").at("parameters").array()[0].at("name").string(), "obj");

    const auto final_map = service().handle("source/map", object({{"documentPath", source_file->at("absolutePath")}}));
    const auto final_parameter = std::ranges::find_if(final_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.at("entityId").string() == first_parameter_id &&
               entry.at("name").string() == "obj";
    });
    EXPECT_NE(final_parameter, final_map.at("entries").array().end())
        << "The final generated declaration and body mappings must keep the second rename";
    const auto restored = service().handle("function/prototype/set",
                                           object({{"functionId", function_id}, {"prototype", original_prototype}}));
    EXPECT_EQ(restored.at("entityId").string(), function_id);
}

/// Verifies prototype search finds signature types and functions while bounding the returned page.
TEST_F(BackendServiceIntegrationTest, FunctionPrototypeSearchIsBackendFilteredAndBounded) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto created = service().handle(
        "type/create",
        object({{"type", signature_descriptor("type.rpc.search", "RpcSearchCallback", "type-file.rpc.search")},
                {"relativePath", "types/rpc-search.h"}}));
    ASSERT_EQ(created.at("entityId").string(), "type.rpc.search");

    const auto initial_options =
        service().handle("function/prototype/search", object({{"query", ""}, {"limit", std::int64_t{2}}}));
    ASSERT_EQ(initial_options.at("results").array().size(), 2U);
    EXPECT_TRUE(initial_options.at("hasMore").boolean());

    const auto type_matches =
        service().handle("function/prototype/search", object({{"query", "rpcsearch"}, {"limit", std::int64_t{25}}}));
    ASSERT_EQ(type_matches.at("results").array().size(), 1U);
    EXPECT_EQ(type_matches.at("results").array().front().at("kind").string(), "type");
    EXPECT_EQ(type_matches.at("results").array().front().at("id").string(), "type.rpc.search");

    const auto function_matches =
        service().handle("function/prototype/search", object({{"query", "fun_"}, {"limit", std::int64_t{1}}}));
    ASSERT_EQ(function_matches.at("results").array().size(), 1U);
    EXPECT_EQ(function_matches.at("results").array().front().at("kind").string(), "function");
    EXPECT_TRUE(function_matches.at("hasMore").boolean());

    const auto short_query = service().handle("function/prototype/search", object({{"query", "r"}}));
    EXPECT_TRUE(short_query.at("results").array().empty());
    EXPECT_FALSE(short_query.at("hasMore").boolean());
    expect_rpc_error(
        [&] {
            return service().handle("function/prototype/search",
                                    object({{"query", "function"}, {"limit", std::int64_t{0}}}));
        },
        -32602, "positive integer");
}

/// Verifies that a direct CALL instruction maps to its rendered call expression, not the caller declaration.
TEST_F(BackendServiceIntegrationTest, GeneratedCallInstructionMapsToCallExpression) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_at_entry("0x1400011B0");
    const auto source_tree = service().handle("source/tree", object({}));
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end());

    std::ifstream generated_file(source_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(generated_file) << "Unable to read generated caller source";
    const std::string source((std::istreambuf_iterator<char>(generated_file)), std::istreambuf_iterator<char>());
    const auto source_map = service().handle("source/map", object({{"documentPath", source_file->at("absolutePath")}}));
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto& functions = snapshot.at("functions").array();
    const auto function = std::ranges::find_if(
        functions, [&](const auto& candidate) { return candidate.at("id").string() == function_id; });
    ASSERT_NE(function, functions.end());
    const auto instructions = service().handle("instructions/get", object({{"imageId", image_id()},
                                                                           {"startAddress", function->at("entry")},
                                                                           {"endAddress", function->at("end")},
                                                                           {"maxInstructions", std::int64_t{512}}}));

    const auto call_instruction = std::ranges::find_if(instructions.at("instructions").array(), [](const auto& entry) {
        return entry.at("mnemonic").string() == "CALL" &&
               entry.at("operands").string().find("0x140001180") != std::string::npos;
    });
    ASSERT_NE(call_instruction, instructions.at("instructions").array().end())
        << "fixture caller no longer contains the expected direct CALL";
    const auto instruction_mapping =
        std::ranges::find_if(source_map.at("instructionMappings").array(), [&](const auto& mapping) {
            return std::ranges::any_of(mapping.at("addresses").array(), [&](const auto& address) {
                return address.string() == call_instruction->at("address").string();
            });
        });
    ASSERT_NE(instruction_mapping, source_map.at("instructionMappings").array().end())
        << "direct CALL instruction has no generated source range";

    const auto mapped_source = source_text_for_range(source, instruction_mapping->at("range"));
    EXPECT_NE(mapped_source.find("FUN_140001180("), std::string::npos) << mapped_source;
    EXPECT_EQ(mapped_source.find("#include"), std::string::npos) << mapped_source;
}

/// Verifies the generated eight-argument fixture function and header omit the unknown ABI marker.
TEST_F(BackendServiceIntegrationTest, GeneratedRuntimePatchFunctionHasNoDefaultConventionToken) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto function_id = function_id_for_export("snapshot_eight_argument_caller");
    const auto source_tree = service().handle("source/tree", object({}));
    const auto& files = source_tree.at("files").array();
    const auto source_file = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "function-source" && file.at("entityId").string() == function_id;
    });
    const auto header_file = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "function-header" && file.at("entityId").string() == function_id;
    });
    ASSERT_NE(source_file, files.end());
    ASSERT_NE(header_file, files.end());

    /// Reads one generated artifact so the assertion covers the persisted source consumed by Edit Function.
    const auto read_artifact = [](const std::string& path) {
        std::ifstream generated_file(path, std::ios::binary);
        if (!generated_file)
            throw std::runtime_error("Unable to read generated runtime-patch artifact: " + path);
        return std::string{std::istreambuf_iterator<char>(generated_file), std::istreambuf_iterator<char>()};
    };
    const auto source = read_artifact(source_file->at("absolutePath").string());
    const auto header = read_artifact(header_file->at("absolutePath").string());
    const auto function = service().handle("function/get", object({{"functionId", function_id}}));
    const auto function_name = function.at("name").string();
    const auto source_signature_position = source.find(function_name + "(");
    const auto header_signature_position = header.find(function_name + "(");
    ASSERT_NE(source_signature_position, std::string::npos) << source;
    ASSERT_NE(header_signature_position, std::string::npos) << header;
    const auto source_signature_start = source.rfind('\n', source_signature_position);
    const auto source_signature_end = source.find('\n', source_signature_position);
    const auto header_signature_start = header.rfind('\n', header_signature_position);
    const auto header_signature_end = header.find('\n', header_signature_position);
    const auto source_signature = source.substr(
        source_signature_start == std::string::npos ? 0U : source_signature_start + 1U,
        source_signature_end == std::string::npos ? std::string::npos : source_signature_end - source_signature_start);
    const auto header_signature = header.substr(
        header_signature_start == std::string::npos ? 0U : header_signature_start + 1U,
        header_signature_end == std::string::npos ? std::string::npos : header_signature_end - header_signature_start);

    EXPECT_EQ(source_signature.find("default"), std::string::npos) << source_signature;
    EXPECT_EQ(header_signature.find("default"), std::string::npos) << header_signature;
    EXPECT_NE(source.find("snapshot_eight_argument_callee("), std::string::npos) << source;
}

/// Verifies global declarations, per-function imports, and rename propagation across every use.
TEST_F(BackendServiceIntegrationTest, GeneratedGlobalRenamePropagatesAcrossFunctions) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto source_tree = service().handle("source/tree", object({}));
    const auto& files = source_tree.at("files").array();
    const auto function_id = function_id_for_export("filler_engine_a");
    const auto engine_state_symbol_id = global_id_for_export("engine_state");
    const auto function_file = std::ranges::find_if(files, [&](const auto& file) {
        return file.at("kind").string() == "function-source" && file.at("entityId").string() == function_id;
    });
    ASSERT_NE(function_file, files.end());
    const auto source_map =
        service().handle("source/map", object({{"documentPath", function_file->at("absolutePath")}}));
    const auto global_symbol =
        std::ranges::find_if(source_map.at("entries").array(), [&engine_state_symbol_id](const auto& entry) {
            return entry.at("entityType").string() == "global" &&
                   entry.at("entityId").string() == engine_state_symbol_id;
        });
    ASSERT_NE(global_symbol, source_map.at("entries").array().end());
    const auto global_id = global_symbol->at("entityId").string();
    const auto original_name = global_symbol->at("name").string();
    EXPECT_FALSE(original_name.empty());
    EXPECT_EQ(global_id, engine_state_symbol_id);
    const auto symbol_references = service().handle("symbol/references", object({{"symbolId", global_id}}));
    bool has_global_declaration = false;
    bool has_function_use = false;
    for (const auto& reference : symbol_references.array()) {
        ASSERT_TRUE(reference.find("isDeclaration"));
        if (reference.at("documentPath").string().ends_with("globals/default.h"))
            has_global_declaration = reference.at("isDeclaration").boolean();
        if (reference.at("documentPath").string().ends_with(".cpp") && !reference.at("isDeclaration").boolean())
            has_function_use = true;
    }
    EXPECT_TRUE(has_global_declaration);
    EXPECT_TRUE(has_function_use);
    /// Selects the canonical shared header so this regression can inspect its declaration and rename update.
    const auto global_file = std::ranges::find_if(files, [](const auto& file) {
        return file.at("kind").string() == "global-header" && file.at("relativePath").string() == "globals/default.h";
    });
    ASSERT_NE(global_file, files.end());
    std::ifstream initial_global_header(global_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(initial_global_header);
    const std::string initial_global_contents((std::istreambuf_iterator<char>(initial_global_header)),
                                              std::istreambuf_iterator<char>());
    EXPECT_NE(initial_global_contents.find("#include \"types/primitives.h\""), std::string::npos)
        << initial_global_contents;
    EXPECT_NE(initial_global_contents.find(original_name), std::string::npos) << initial_global_contents;
    initial_global_header.close();

    const auto global_header_path = global_file->at("absolutePath").string();
    const auto global_header_map = service().handle("source/map", object({{"documentPath", global_header_path}}));
    const auto& global_entries = global_header_map.at("entries").array();
    /// Finds the editable global identifier range that should activate rename/F2.
    const auto global_name_entry = std::ranges::find_if(global_entries, [&](const auto& entry) {
        return entry.at("entityId").string() == global_id && entry.at("editTarget").string() == "name";
    });
    /// Finds the editable declared-type range that should activate type assignment/context actions.
    const auto global_type_entry = std::ranges::find_if(global_entries, [&](const auto& entry) {
        return entry.at("entityId").string() == global_id && entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(global_name_entry, global_entries.end());
    ASSERT_NE(global_type_entry, global_entries.end());
    EXPECT_EQ(global_type_entry->at("typeId").string(), "type.uint4");
    const auto name_range = global_name_entry->at("range");
    const auto resolved_global_name =
        service().handle("source/resolveSymbol", object({{"documentPath", global_header_path},
                                                         {"line", name_range.at("startLine")},
                                                         {"character", name_range.at("startCharacter")}}));
    ASSERT_FALSE(resolved_global_name.is_null());
    EXPECT_EQ(resolved_global_name.at("editTarget").string(), "name");
    const auto type_range = global_type_entry->at("range");
    const auto resolved_global_type =
        service().handle("source/resolveSymbol", object({{"documentPath", global_header_path},
                                                         {"line", type_range.at("startLine")},
                                                         {"character", type_range.at("startCharacter")}}));
    ASSERT_FALSE(resolved_global_type.is_null());
    EXPECT_EQ(resolved_global_type.at("editTarget").string(), "type");
    EXPECT_EQ(resolved_global_type.at("entityType").string(), "global");

    const auto type_changed = service().handle(
        "source/setSymbolType", object({{"symbolId", global_id}, {"typeId", "type.uint8"}, {"targetKind", "global"}}));
    EXPECT_EQ(type_changed.at("entityId").string(), global_id);
    EXPECT_TRUE(std::ranges::any_of(type_changed.at("changedFiles").array(),
                                    [](const auto& path) { return path.string() == "globals/default.h"; }));
    std::ifstream typed_global_header(global_header_path, std::ios::binary);
    ASSERT_TRUE(typed_global_header);
    const std::string typed_global_contents((std::istreambuf_iterator<char>(typed_global_header)),
                                            std::istreambuf_iterator<char>());
    EXPECT_NE(typed_global_contents.find("extern uint8 " + original_name + ";"), std::string::npos)
        << typed_global_contents;
    typed_global_header.close();

    const auto renamed = service().handle("source/renameSymbol", object({{"symbolId", global_id}, {"newName", "lol"}}));
    EXPECT_EQ(renamed.at("entityId").string(), global_id);
    EXPECT_GE(renamed.at("changedFiles").array().size(), 3U);
    /// Confirms clients are told to refresh the shared header after a global rename.
    EXPECT_TRUE(std::ranges::any_of(renamed.at("changedFiles").array(),
                                    [](const auto& path) { return path.string() == "globals/default.h"; }));
    std::ifstream renamed_global_header(global_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(renamed_global_header);
    const std::string renamed_global_contents((std::istreambuf_iterator<char>(renamed_global_header)),
                                              std::istreambuf_iterator<char>());
    EXPECT_NE(renamed_global_contents.find("lol"), std::string::npos) << renamed_global_contents;
    EXPECT_EQ(renamed_global_contents.find(original_name), std::string::npos) << renamed_global_contents;
    renamed_global_header.close();

    for (const auto* function_name : {"filler_engine_a", "filler_engine_c", "filler_engine_d"}) {
        const auto referenced_function = function_id_for_export(function_name);
        const auto referenced_file = std::ranges::find_if(files, [&](const auto& file) {
            return file.at("kind").string() == "function-source" && file.at("entityId").string() == referenced_function;
        });
        ASSERT_NE(referenced_file, files.end()) << function_name;
        std::ifstream generated_source(referenced_file->at("absolutePath").string(), std::ios::binary);
        ASSERT_TRUE(generated_source) << "Unable to read generated source for " << function_name;
        const std::string source((std::istreambuf_iterator<char>(generated_source)), std::istreambuf_iterator<char>());
        EXPECT_NE(source.find("#include \"globals/default.h\""), std::string::npos) << source;
        EXPECT_NE(source.find("lol"), std::string::npos) << source;
        EXPECT_EQ(source.find(original_name), std::string::npos) << source;
        const auto updated_map =
            service().handle("source/map", object({{"documentPath", referenced_file->at("absolutePath")}}));
        EXPECT_TRUE(std::ranges::any_of(updated_map.at("entries").array(), [&](const auto& entry) {
            return entry.at("entityType").string() == "global" && entry.at("entityId").string() == global_id &&
                   entry.at("name").string() == "lol";
        }));
    }
}

/// Verifies generated type and bit-field width tokens resolve to exact editable identities.
TEST_F(BackendServiceIntegrationTest, GeneratedTypeCursorResolutionUsesIdentifierBoundaries) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto tree = service().handle("source/tree", object({}));
    const auto player_file = std::ranges::find_if(tree.at("files").array(), [](const auto& file) {
        return file.at("relativePath").string() == "types/player.h";
    });
    ASSERT_NE(player_file, tree.at("files").array().end());
    const auto path = player_file->at("absolutePath").string();
    std::ifstream source_file(path);
    ASSERT_TRUE(source_file) << "Unable to read generated player header: " << path;
    std::ostringstream source;
    source << source_file.rdbuf();
    const auto source_text = source.str();
    const auto field_marker = source_text.find("uint32_t id;");
    ASSERT_NE(field_marker, std::string::npos);
    const auto line_start = source_text.rfind('\n', field_marker);
    const auto line_end = source_text.find('\n', field_marker);
    ASSERT_NE(line_end, std::string::npos);
    const auto line_number = static_cast<std::int64_t>(
        std::count(source_text.begin(), source_text.begin() + static_cast<std::ptrdiff_t>(field_marker), '\n'));
    const auto line_text = source_text.substr(line_start == std::string::npos ? 0U : line_start + 1U,
                                              line_end - (line_start == std::string::npos ? 0U : line_start + 1U));
    const auto type_position = line_text.find("uint32_t");
    const auto field_position = line_text.find("id", type_position + std::string_view{"uint32_t"}.size());
    ASSERT_NE(type_position, std::string::npos);
    ASSERT_NE(field_position, std::string::npos);

    const auto type_symbol =
        service().handle("source/resolveSymbol", object({{"documentPath", path},
                                                         {"line", line_number},
                                                         {"character", static_cast<std::int64_t>(type_position)}}));
    ASSERT_FALSE(type_symbol.is_null());
    EXPECT_EQ(type_symbol.at("entityType").string(), "field");
    EXPECT_EQ(type_symbol.at("entityId").string(), "type.player.field.id");
    EXPECT_EQ(type_symbol.at("editTarget").string(), "type");
    EXPECT_EQ(type_symbol.at("fieldId").string(), "type.player.field.id");
    const auto field_type_references =
        service().handle("symbol/references", object({{"symbolId", type_symbol.at("typeId")}}));
    EXPECT_TRUE(std::ranges::any_of(field_type_references.array(), [&](const auto& reference) {
        return reference.at("documentPath").string() == path &&
               reference.at("range").at("startLine").integer() == line_number &&
               !reference.at("isDeclaration").boolean();
    }));

    const auto field_symbol =
        service().handle("source/resolveSymbol", object({{"documentPath", path},
                                                         {"line", line_number},
                                                         {"character", static_cast<std::int64_t>(field_position)}}));
    ASSERT_FALSE(field_symbol.is_null());
    EXPECT_EQ(field_symbol.at("entityId").string(), "type.player.field.id");
    EXPECT_EQ(field_symbol.at("editTarget").string(), "name");

    // The analyzer's bit-field fixture has its own generated header; reading it here protects both file binding and
    // cursor-to-width mapping without coupling it to the unrelated built-in Player declaration.
    const auto integration_file = std::ranges::find_if(tree.at("files").array(), [](const auto& file) {
        return file.at("relativePath").string() == "types/test_analyzers_integration.h";
    });
    ASSERT_NE(integration_file, tree.at("files").array().end());
    const auto integration_path = integration_file->at("absolutePath").string();
    std::ifstream integration_file_stream(integration_path);
    ASSERT_TRUE(integration_file_stream) << "Unable to read analyzer integration header: " << integration_path;
    std::ostringstream integration_source;
    integration_source << integration_file_stream.rdbuf();
    const auto integration_source_text = integration_source.str();
    const auto bitfield_width_marker = integration_source_text.find("uint4 mode : 3;");
    ASSERT_NE(bitfield_width_marker, std::string::npos) << integration_source_text;
    const auto bitfield_line_number = static_cast<std::int64_t>(
        std::count(integration_source_text.begin(),
                   integration_source_text.begin() + static_cast<std::ptrdiff_t>(bitfield_width_marker), '\n'));
    const auto bitfield_line_start = integration_source_text.rfind('\n', bitfield_width_marker);
    const auto bitfield_line_end = integration_source_text.find('\n', bitfield_width_marker);
    ASSERT_NE(bitfield_line_end, std::string::npos);
    const auto bitfield_line = integration_source_text.substr(
        bitfield_line_start == std::string::npos ? 0U : bitfield_line_start + 1U,
        bitfield_line_end - (bitfield_line_start == std::string::npos ? 0U : bitfield_line_start + 1U));
    const auto bitfield_width_position = bitfield_line.find("3", bitfield_line.find(':'));
    ASSERT_NE(bitfield_width_position, std::string::npos);
    const auto type_source_map = service().handle("source/map", object({{"documentPath", integration_path}}));
    const auto mapped_width = std::ranges::find_if(type_source_map.at("entries").array(), [](const auto& entry) {
        const auto* edit_target = entry.find("editTarget");
        return edit_target != nullptr && edit_target->string() == "bit-size" &&
               entry.at("entityId").string() == "type.packet_control_flags.field.mode";
    });
    ASSERT_NE(mapped_width, type_source_map.at("entries").array().end());
    EXPECT_EQ(mapped_width->at("entityId").string(), "type.packet_control_flags.field.mode");
    EXPECT_EQ(mapped_width->at("bitSize").integer(), 3);
    EXPECT_EQ(mapped_width->at("range").at("startLine").integer(), bitfield_line_number);
    EXPECT_EQ(mapped_width->at("range").at("startCharacter").integer(),
              static_cast<std::int64_t>(bitfield_width_position));
    const auto bitfield_symbol = service().handle(
        "source/resolveSymbol", object({{"documentPath", integration_path},
                                        {"line", bitfield_line_number},
                                        {"character", static_cast<std::int64_t>(bitfield_width_position)}}));
    ASSERT_FALSE(bitfield_symbol.is_null());
    EXPECT_EQ(bitfield_symbol.at("entityType").string(), "field");
    EXPECT_EQ(bitfield_symbol.at("entityId").string(), "type.packet_control_flags.field.mode");
    EXPECT_EQ(bitfield_symbol.at("editTarget").string(), "bit-size");
    EXPECT_EQ(bitfield_symbol.at("bitSize").integer(), 3);

    const auto typedef_marker = source_text.find("using PlayerId =");
    ASSERT_NE(typedef_marker, std::string::npos);
    const auto typedef_line_start = source_text.rfind('\n', typedef_marker);
    const auto typedef_line_end = source_text.find('\n', typedef_marker);
    ASSERT_NE(typedef_line_end, std::string::npos);
    const auto typedef_line_number = static_cast<std::int64_t>(
        std::count(source_text.begin(), source_text.begin() + static_cast<std::ptrdiff_t>(typedef_marker), '\n'));
    const auto typedef_line =
        source_text.substr(typedef_line_start == std::string::npos ? 0U : typedef_line_start + 1U,
                           typedef_line_end - (typedef_line_start == std::string::npos ? 0U : typedef_line_start + 1U));
    const auto typedef_name_position = typedef_line.find("PlayerId");
    ASSERT_NE(typedef_name_position, std::string::npos);
    const auto typedef_symbol = service().handle(
        "source/resolveSymbol", object({{"documentPath", path},
                                        {"line", typedef_line_number},
                                        {"character", static_cast<std::int64_t>(typedef_name_position)}}));
    ASSERT_FALSE(typedef_symbol.is_null());
    EXPECT_EQ(typedef_symbol.at("entityType").string(), "type");
    EXPECT_EQ(typedef_symbol.at("entityId").string(), "type.player_id");
    EXPECT_EQ(typedef_symbol.at("editTarget").string(), "name");
    EXPECT_EQ(typedef_symbol.at("typeKind").string(), "typedef");
    EXPECT_EQ(typedef_symbol.at("ownerTypeId").string(), "type.player_id");

    const auto typedef_target_position = typedef_line.find("uint32_t", typedef_name_position + 1U);
    ASSERT_NE(typedef_target_position, std::string::npos);
    const auto typedef_target_symbol = service().handle(
        "source/resolveSymbol", object({{"documentPath", path},
                                        {"line", typedef_line_number},
                                        {"character", static_cast<std::int64_t>(typedef_target_position)}}));
    ASSERT_FALSE(typedef_target_symbol.is_null());
    EXPECT_EQ(typedef_target_symbol.at("entityType").string(), "type");
    EXPECT_EQ(typedef_target_symbol.at("entityId").string(), "type.player_id");
    EXPECT_EQ(typedef_target_symbol.at("editTarget").string(), "type");
    EXPECT_EQ(typedef_target_symbol.at("typeId").string(), "type.uint32");
    EXPECT_EQ(typedef_target_symbol.at("typeKind").string(), "typedef");
    EXPECT_EQ(typedef_target_symbol.at("ownerTypeId").string(), "type.player_id");
}

/// Verifies all editable type families, complete details, stale revisions, impact, and deletion dependencies.
TEST_F(BackendServiceIntegrationTest, DataTypeFamiliesCrudAndImpact) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto struct_create = service().handle(
        "type/create", object({{"type", structure_descriptor("type.rpc.struct", "RpcStruct", "type-file.rpc.struct")},
                               {"relativePath", "types/rpc-struct.h"}}));
    EXPECT_EQ(struct_create.at("entityId").string(), "type.rpc.struct");
    const auto struct_detail = service().handle("type/get", object({{"typeId", "type.rpc.struct"}}));
    EXPECT_EQ(struct_detail.at("fields").array().size(), 2U);
    EXPECT_EQ(struct_detail.at("fields").array().front().at("typeName").string(), "uint32_t");

    const auto enum_create = service().handle(
        "type/create", object({{"type", enum_descriptor("type.rpc.enum", "RpcMode", "type-file.rpc.enum")},
                               {"relativePath", "types/rpc-enum.h"}}));
    EXPECT_EQ(enum_create.at("type").at("enumValues").array().size(), 2U);
    const auto typedef_create =
        service().handle("type/create", object({{"type", object({{"id", "type.rpc.typedef"},
                                                                 {"name", "RpcAlias"},
                                                                 {"kind", "typedef"},
                                                                 {"size", std::int64_t{4}},
                                                                 {"alignment", std::int64_t{4}},
                                                                 {"targetTypeId", "type.uint32"},
                                                                 {"fileId", "type-file.rpc.typedef"}})},
                                                {"relativePath", "types/rpc-typedef.h"}}));
    EXPECT_EQ(typedef_create.at("type").at("targetTypeId").string(), "type.uint32");
    const auto signature_create = service().handle(
        "type/create", object({{"type", signature_descriptor("type.rpc.signature", "RpcCallback", "type-file.rpc.sig")},
                               {"relativePath", "types/rpc-signature.h"}}));
    EXPECT_EQ(signature_create.at("type").at("functionSignature").at("parameters").array().size(), 1U);

    const auto pointer_create =
        service().handle("type/create", object({{"type", object({{"id", "type.rpc.pointer"},
                                                                 {"name", "RpcStructPtr"},
                                                                 {"kind", "pointer"},
                                                                 {"size", std::int64_t{8}},
                                                                 {"alignment", std::int64_t{8}},
                                                                 {"targetTypeId", "type.rpc.struct"},
                                                                 {"fileId", "type-file.rpc.pointer"}})}}));
    EXPECT_EQ(pointer_create.at("type").at("targetTypeId").string(), "type.rpc.struct");
    const auto array_create =
        service().handle("type/create", object({{"type", object({{"id", "type.rpc.array"},
                                                                 {"name", "RpcStructArray"},
                                                                 {"kind", "array"},
                                                                 {"size", std::int64_t{16}},
                                                                 {"alignment", std::int64_t{4}},
                                                                 {"elementTypeId", "type.uint32"},
                                                                 {"elementCount", std::int64_t{4}},
                                                                 {"fileId", "type-file.rpc.array"}})}}));
    EXPECT_EQ(array_create.at("type").at("elementCount").integer(), 4);
    const auto union_field = object({{"id", "field.rpc.union"},
                                     {"name", "value"},
                                     {"typeId", "type.uint32"},
                                     {"offset", std::int64_t{0}},
                                     {"length", std::int64_t{4}}});
    const auto union_create =
        service().handle("type/create", object({{"type", object({{"id", "type.rpc.union"},
                                                                 {"name", "RpcUnion"},
                                                                 {"kind", "union"},
                                                                 {"size", std::int64_t{4}},
                                                                 {"alignment", std::int64_t{4}},
                                                                 {"fields", JsonValue{JsonValue::Array{union_field}}},
                                                                 {"fileId", "type-file.rpc.union"}})}}));
    EXPECT_EQ(union_create.at("type").at("kind").string(), "union");

    const auto old_revision = struct_detail.at("revision").integer();
    expect_rpc_error(
        [&] {
            return service().handle("type/update",
                                    object({{"typeId", "type.rpc.struct"}, {"expectedRevision", old_revision + 1}}));
        },
        -32602, "Stale data type revision");
    const auto updated = service().handle(
        "type/update", object({{"typeId", "type.rpc.struct"},
                               {"expectedRevision", old_revision},
                               {"type", object({{"name", "RpcStructRenamed"}, {"comment", "Updated structure"}})}}));
    EXPECT_EQ(updated.at("type").at("name").string(), "RpcStructRenamed");
    const auto impact = service().handle("type/impact", object({{"typeId", "type.rpc.struct"}}));
    EXPECT_NE(std::ranges::find(impact.at("affectedTypeIds").array(), "type.rpc.pointer",
                                [](const auto& value) { return value.string(); }),
              impact.at("affectedTypeIds").array().end());

    const auto types = service().handle("types/get", object({}));
    EXPECT_FALSE(types.array().empty());
    EXPECT_EQ(find_type_summary(types, "type.rpc.struct").at("name").string(), "RpcStructRenamed");
    expect_rpc_error([&] { return service().handle("type/delete", object({{"typeId", "type.rpc.struct"}})); }, -32602,
                     "dependents");
    const auto orphan = service().handle("type/create", object({{"type", object({{"id", "type.rpc.orphan"},
                                                                                 {"name", "RpcOrphan"},
                                                                                 {"kind", "struct"},
                                                                                 {"size", std::int64_t{1}},
                                                                                 {"alignment", std::int64_t{1}}})},
                                                                {"relativePath", "types/rpc-orphan.h"}}));
    EXPECT_EQ(service().handle("type/delete", object({{"typeId", orphan.at("entityId")}})).at("entityId").string(),
              orphan.at("entityId").string());
    expect_rpc_error([&] { return service().handle("type/get", object({{"typeId", "type.rpc.orphan"}})); }, -32602,
                     "Unknown data type");
}

/// Verifies contradictory field storage, enum representations, and union layouts are rejected at the RPC boundary.
TEST_F(BackendServiceIntegrationTest, TypeMutationRejectsContradictoryLayoutsAndDerivesFieldStorage) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    /// Creates a uniquely identified test type through the same descriptor path used by the editor.
    const auto create_type = [this](JsonValue type, std::string path) {
        return service().handle("type/create", object({{"type", std::move(type)}, {"relativePath", std::move(path)}}));
    };
    const auto normalized =
        create_type(object({{"id", "type.rpc.layout-normalized"},
                            {"name", "RpcLayoutNormalized"},
                            {"kind", "struct"},
                            {"size", std::int64_t{8}},
                            {"alignment", std::int64_t{4}},
                            {"fields", JsonValue{JsonValue::Array{object({{"id", "field.rpc.layout-normalized.value"},
                                                                          {"name", "value"},
                                                                          {"typeId", "type.uint32"},
                                                                          {"offset", std::int64_t{4}},
                                                                          {"length", std::int64_t{1}}})}}}}),
                    "types/rpc-layout-normalized.h");
    const auto normalized_detail = service().handle("type/get", object({{"typeId", normalized.at("entityId")}}));
    EXPECT_EQ(normalized_detail.at("computedSize").integer(), 8);
    ASSERT_EQ(normalized_detail.at("fields").array().size(), 1U);
    EXPECT_EQ(normalized_detail.at("fields").array().front().at("length").integer(), 4);

    expect_rpc_error(
        [&] {
            return create_type(
                object({{"id", "type.rpc.self-by-value"},
                        {"name", "RpcSelfByValue"},
                        {"kind", "struct"},
                        {"size", std::int64_t{4}},
                        {"alignment", std::int64_t{4}},
                        {"fields", JsonValue{JsonValue::Array{object({{"id", "field.rpc.self-by-value"},
                                                                      {"name", "self"},
                                                                      {"typeId", "type.rpc.self-by-value"},
                                                                      {"offset", std::int64_t{0}}})}}}}),
                "types/rpc-self-by-value.h");
        },
        -32602, "cannot contain itself by value");

    expect_rpc_error(
        [&] {
            return create_type(object({{"id", "type.rpc.nonzero-union"},
                                       {"name", "RpcNonzeroUnion"},
                                       {"kind", "union"},
                                       {"size", std::int64_t{8}},
                                       {"alignment", std::int64_t{4}},
                                       {"fields", JsonValue{JsonValue::Array{object({{"id", "field.rpc.nonzero-union"},
                                                                                     {"name", "value"},
                                                                                     {"typeId", "type.uint32"},
                                                                                     {"offset", std::int64_t{4}}})}}}}),
                               "types/rpc-nonzero-union.h");
        },
        -32602, "must start at byte offset zero");

    expect_rpc_error(
        [&] {
            return create_type(object({{"id", "type.rpc.bad-enum-width"},
                                       {"name", "RpcBadEnumWidth"},
                                       {"kind", "enum"},
                                       {"size", std::int64_t{3}},
                                       {"alignment", std::int64_t{1}}}),
                               "types/rpc-bad-enum-width.h");
        },
        -32602, "size must be 1, 2, 4, or 8");
    expect_rpc_error(
        [&] {
            return create_type(
                object({{"id", "type.rpc.duplicate-enum-names"},
                        {"name", "RpcDuplicateEnumNames"},
                        {"kind", "enum"},
                        {"size", std::int64_t{1}},
                        {"alignment", std::int64_t{1}},
                        {"enumValues",
                         JsonValue{JsonValue::Array{
                             object({{"id", "enum.rpc.duplicate.first"}, {"name", "Same"}, {"value", "0"}}),
                             object({{"id", "enum.rpc.duplicate.second"}, {"name", "Same"}, {"value", "1"}})}}}}),
                "types/rpc-duplicate-enum-names.h");
        },
        -32602, "duplicated");
    expect_rpc_error(
        [&] {
            return create_type(
                object({{"id", "type.rpc.unsigned-enum-overflow"},
                        {"name", "RpcUnsignedEnumOverflow"},
                        {"kind", "enum"},
                        {"size", std::int64_t{1}},
                        {"alignment", std::int64_t{1}},
                        {"enumValues", JsonValue{JsonValue::Array{object(
                                           {{"id", "enum.rpc.overflow"}, {"name", "TooLarge"}, {"value", "256"}})}}}}),
                "types/rpc-unsigned-enum-overflow.h");
        },
        -32602, "unsigned underlying type range");
}

/// Verifies RPC bit-field creation, width/layout edits, persistence, generated C++ syntax, and invalid-layout
/// diagnostics.
TEST_F(BackendServiceIntegrationTest, BitFieldTypesRoundTripAndRegenerateHeaders) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    /// Builds one stable, explicit field record for the RPC create/update requests below.
    const auto bitfield = [](std::string id, std::string name, std::int64_t bit_offset, std::int64_t bit_size,
                             std::string comment) {
        return object({{"id", std::move(id)},
                       {"name", std::move(name)},
                       {"typeId", "type.uint32"},
                       {"offset", std::int64_t{0}},
                       {"length", std::int64_t{4}},
                       {"bitOffset", bit_offset},
                       {"bitSize", bit_size},
                       {"comment", std::move(comment)}});
    };
    const auto initial_fields = JsonValue::Array{
        bitfield("field.rpc.flags.ready", "ready", 0, 1, "Ready flag"),
        bitfield("field.rpc.flags.mode", "mode", 1, 3, "Mode bits"),
    };
    const auto created =
        service().handle("type/create", object({{"type", object({{"id", "type.rpc.flags"},
                                                                 {"name", "RpcFlags"},
                                                                 {"kind", "struct"},
                                                                 {"size", std::int64_t{4}},
                                                                 {"alignment", std::int64_t{4}},
                                                                 {"fileId", "type-file.rpc.flags"},
                                                                 {"fields", JsonValue{initial_fields}}})},
                                                {"relativePath", "types/rpc-flags.h"}}));
    ASSERT_FALSE(created.at("type").is_null());
    const auto detail = service().handle("type/get", object({{"typeId", "type.rpc.flags"}}));
    ASSERT_EQ(detail.at("fields").array().size(), 2U);
    EXPECT_EQ(detail.at("fields").array()[1].at("bitOffset").integer(), 1);
    EXPECT_EQ(detail.at("fields").array()[1].at("bitSize").integer(), 3);

    const auto source_tree = service().handle("source/tree", object({}));
    const auto header_path = std::filesystem::path(source_tree.at("rootPath").string()) / "types" / "rpc-flags.h";
    /// Reads the regenerated type header so each mutation is checked against persisted source output.
    const auto read_header = [&header_path]() {
        std::ifstream file(header_path, std::ios::binary);
        if (!file)
            throw std::runtime_error("Unable to read generated bit-field header: " + header_path.string());
        std::ostringstream content;
        content << file.rdbuf();
        return content.str();
    };
    const auto initial_header = read_header();
    EXPECT_NE(initial_header.find("uint32_t ready : 1;"), std::string::npos) << initial_header;
    EXPECT_NE(initial_header.find("uint32_t mode : 3;"), std::string::npos) << initial_header;
    EXPECT_NE(initial_header.find("bit offset 1 | Mode bits"), std::string::npos) << initial_header;

    expect_rpc_error(
        [&] {
            return service().handle("source/setBitFieldSize",
                                    object({{"symbolId", "field.rpc.flags.ready"}, {"bitSize", std::int64_t{2}}}));
        },
        -32602, "overlap");

    const auto width_edit = service().handle(
        "source/setBitFieldSize", object({{"symbolId", "field.rpc.flags.mode"}, {"bitSize", std::int64_t{2}}}));
    EXPECT_EQ(width_edit.at("entityId").string(), "field.rpc.flags.mode");
    EXPECT_FALSE(width_edit.at("changedFiles").array().empty());
    const auto width_edited_detail = service().handle("type/get", object({{"typeId", "type.rpc.flags"}}));
    EXPECT_EQ(width_edited_detail.at("fields").array()[1].at("bitSize").integer(), 2);
    const auto width_edited_header = read_header();
    EXPECT_NE(width_edited_header.find("uint32_t mode : 2;"), std::string::npos) << width_edited_header;
    EXPECT_EQ(width_edited_header.find("uint32_t mode : 3;"), std::string::npos) << width_edited_header;

    expect_rpc_error(
        [&] {
            return service().handle("source/setBitFieldSize",
                                    object({{"symbolId", "field.rpc.flags.ready"}, {"bitSize", std::int64_t{0}}}));
        },
        -32602, "positive");
    expect_rpc_error(
        [&] {
            return service().handle("source/setBitFieldSize",
                                    object({{"symbolId", "field.rpc.flags.ready"}, {"bitSize", std::int64_t{33}}}));
        },
        -32602, "exceeds its integer storage range");
    expect_rpc_error(
        [&] {
            return service().handle("source/setBitFieldSize",
                                    object({{"symbolId", "type.player.field.id"}, {"bitSize", std::int64_t{2}}}));
        },
        -32602, "not a bit-field");

    auto edited_fields = initial_fields;
    edited_fields[1] = bitfield("field.rpc.flags.mode", "mode", 4, 5, "Mode bits");
    const auto updated =
        service().handle("type/update", object({{"typeId", "type.rpc.flags"},
                                                {"expectedRevision", width_edited_detail.at("revision").integer()},
                                                {"type", object({{"fields", JsonValue{edited_fields}}})}}));
    EXPECT_EQ(updated.at("type").at("fields").array()[1].at("bitOffset").integer(), 4);
    EXPECT_EQ(updated.at("type").at("fields").array()[1].at("bitSize").integer(), 5);
    const auto edited_header = read_header();
    EXPECT_NE(edited_header.find("uint32_t mode : 5;"), std::string::npos) << edited_header;
    EXPECT_NE(edited_header.find("bit offset 4 | Mode bits"), std::string::npos) << edited_header;

    const auto overlapping_fields = JsonValue::Array{
        bitfield("field.rpc.flags.bad.first", "first", 0, 3, ""),
        bitfield("field.rpc.flags.bad.second", "second", 2, 2, ""),
    };
    expect_rpc_error(
        [&] {
            return service().handle("type/create",
                                    object({{"type", object({{"id", "type.rpc.flags.overlap"},
                                                             {"name", "OverlappingFlags"},
                                                             {"kind", "struct"},
                                                             {"size", std::int64_t{4}},
                                                             {"alignment", std::int64_t{4}},
                                                             {"fields", JsonValue{overlapping_fields}}})},
                                            {"relativePath", "types/rpc-flags-overlap.h"}}));
        },
        -32602, "Bit-fields");

    const auto out_of_storage_range = JsonValue::Array{bitfield("field.rpc.flags.bad.range", "range", 31, 2, "")};
    expect_rpc_error(
        [&] {
            return service().handle("type/create",
                                    object({{"type", object({{"id", "type.rpc.flags.bad-storage-range"},
                                                             {"name", "OutOfStorageRangeFlags"},
                                                             {"kind", "struct"},
                                                             {"size", std::int64_t{4}},
                                                             {"alignment", std::int64_t{4}},
                                                             {"fields", JsonValue{out_of_storage_range}}})},
                                            {"relativePath", "types/rpc-flags-out-of-storage-range.h"}}));
        },
        -32602, "exceeds its storage length");
}

/// Compiles backend-generated aggregate headers and verifies exact native sizes, alignments, offsets, and bit values.
TEST_F(BackendServiceIntegrationTest, GeneratedAggregateLayoutsCompileAndMatchTheSupportedMsvcAbi) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    /// Creates one uniquely bound generated type through the production RPC validation and projection path.
    const auto create_type = [this](JsonValue type, std::string path) {
        return service().handle("type/create", object({{"type", std::move(type)}, {"relativePath", std::move(path)}}));
    };
    /// Builds ordinary and bit-field records while omitting bit metadata for non-bit-field members.
    const auto make_field = [](std::string id, std::string name, std::string type_id, std::int64_t offset,
                               std::int64_t bit_offset = 0, std::int64_t bit_size = 0) {
        auto field =
            object(
                {{"id", std::move(id)}, {"name", std::move(name)}, {"typeId", std::move(type_id)}, {"offset", offset}})
                .object();
        if (bit_size != 0) {
            field.emplace("bitOffset", bit_offset);
            field.emplace("bitSize", bit_size);
        }
        return JsonValue{std::move(field)};
    };
    const auto inner =
        object({{"id", "type.rpc.layout.inner"},
                {"name", "RpcLayoutInner"},
                {"kind", "struct"},
                {"size", std::int64_t{4}},
                {"alignment", std::int64_t{4}},
                {"fileId", "type-file.rpc.layout.inner"},
                {"fields",
                 JsonValue{JsonValue::Array{make_field("field.rpc.layout.inner.value", "value", "type.uint4", 0)}}}});
    static_cast<void>(create_type(inner, "types/rpc-layout-inner.h"));
    const auto words = object({{"id", "type.rpc.layout.words"},
                               {"name", "RpcLayoutWords"},
                               {"kind", "array"},
                               {"size", std::int64_t{8}},
                               {"alignment", std::int64_t{4}},
                               {"elementTypeId", "type.uint4"},
                               {"elementCount", std::int64_t{2}},
                               {"fileId", "type-file.rpc.layout.words"}});
    static_cast<void>(create_type(words, "types/rpc-layout-words.h"));
    const auto outer = object(
        {{"id", "type.rpc.layout.outer"},
         {"name", "RpcLayoutOuter"},
         {"kind", "struct"},
         {"size", std::int64_t{28}},
         {"alignment", std::int64_t{4}},
         {"fileId", "type-file.rpc.layout.outer"},
         {"fields",
          JsonValue{JsonValue::Array{make_field("field.rpc.layout.outer.inner", "inner", "type.rpc.layout.inner", 0),
                                     make_field("field.rpc.layout.outer.words", "words", "type.rpc.layout.words", 8),
                                     make_field("field.rpc.layout.outer.tail", "tail", "type.uint4", 20)}}}});
    static_cast<void>(create_type(outer, "types/rpc-layout-outer.h"));
    const auto union_type =
        object({{"id", "type.rpc.layout.union"},
                {"name", "RpcLayoutUnion"},
                {"kind", "union"},
                {"size", std::int64_t{8}},
                {"alignment", std::int64_t{4}},
                {"fileId", "type-file.rpc.layout.union"},
                {"fields",
                 JsonValue{JsonValue::Array{make_field("field.rpc.layout.union.wide", "wide", "type.uint4", 0),
                                            make_field("field.rpc.layout.union.narrow", "narrow", "type.uint2", 0)}}}});
    static_cast<void>(create_type(union_type, "types/rpc-layout-union.h"));
    const auto flags = object(
        {{"id", "type.rpc.layout.flags"},
         {"name", "RpcLayoutFlags"},
         {"kind", "struct"},
         {"size", std::int64_t{4}},
         {"alignment", std::int64_t{4}},
         {"fileId", "type-file.rpc.layout.flags"},
         {"fields",
          JsonValue{JsonValue::Array{make_field("field.rpc.layout.flags.ready", "ready", "type.uint4", 0, 0, 1),
                                     make_field("field.rpc.layout.flags.mode", "mode", "type.uint4", 0, 1, 3)}}}});
    static_cast<void>(create_type(flags, "types/rpc-layout-flags.h"));
    const auto enum_type = object(
        {{"id", "type.rpc.layout.mode"},
         {"name", "RpcLayoutMode"},
         {"kind", "enum"},
         {"size", std::int64_t{4}},
         {"alignment", std::int64_t{4}},
         {"signed", true},
         {"fileId", "type-file.rpc.layout.mode"},
         {"enumValues", JsonValue{JsonValue::Array{
                            object({{"id", "enum.rpc.layout.mode.negative"}, {"name", "Negative"}, {"value", "-1"}}),
                            object({{"id", "enum.rpc.layout.mode.active"}, {"name", "Active"}, {"value", "7"}})}}}});
    static_cast<void>(create_type(enum_type, "types/rpc-layout-mode.h"));

    const auto source_tree = service().handle("source/tree", object({}));
    const auto root = std::filesystem::path(source_tree.at("rootPath").string());
    const auto source_path = root / "verify-generated-type-layouts.cpp";
    const auto executable_path = root / "verify-generated-type-layouts.exe";
    const auto object_path = root / "verify-generated-type-layouts.obj";
    /// Writes compiler assertions and a runtime bit test beside the generated headers under test.
    {
        std::ofstream source(source_path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(source) << "Unable to write generated-layout compiler fixture: " << source_path;
        source << R"cpp(#include <cstddef>
#include <cstdint>
#include "types/rpc-layout-outer.h"
#include "types/rpc-layout-union.h"
#include "types/rpc-layout-flags.h"
#include "types/rpc-layout-mode.h"

static_assert(sizeof(RpcLayoutInner) == 4);
static_assert(alignof(RpcLayoutInner) == 4);
static_assert(sizeof(RpcLayoutOuter) == 28);
static_assert(alignof(RpcLayoutOuter) == 4);
static_assert(offsetof(RpcLayoutOuter, inner) == 0);
static_assert(offsetof(RpcLayoutOuter, words) == 8);
static_assert(offsetof(RpcLayoutOuter, tail) == 20);
static_assert(sizeof(RpcLayoutUnion) == 8);
static_assert(alignof(RpcLayoutUnion) == 4);
static_assert(offsetof(RpcLayoutUnion, wide) == 0);
static_assert(offsetof(RpcLayoutUnion, narrow) == 0);
static_assert(sizeof(RpcLayoutFlags) == 4);
static_assert(alignof(RpcLayoutFlags) == 4);
static_assert(sizeof(RpcLayoutMode) == 4);
static_assert(alignof(RpcLayoutMode) == 4);
static_assert(static_cast<std::int32_t>(RpcLayoutMode::Negative) == -1);
static_assert(static_cast<std::int32_t>(RpcLayoutMode::Active) == 7);

int main() {
    RpcLayoutFlags flags{};
    flags.ready = 1;
    flags.mode = 5;
    return reinterpret_cast<const std::uint8_t*>(&flags)[0] == 0x0b ? 0 : 1;
}
)cpp";
        ASSERT_TRUE(source.good()) << "Unable to finish generated-layout compiler fixture: " << source_path;
    }
    const auto compiler_command = shell_path(std::filesystem::path(RECODE_RUNTIME_RPC_CXX_COMPILER)) +
                                  " /nologo /std:c++latest /EHsc /I" + shell_path(root) + " " +
                                  shell_path(source_path) + " /Fo" + shell_path(object_path) + " /Fe" +
                                  shell_path(executable_path);
    const auto compile_command = "cmd.exe /d /s /c " + shell_path(compiler_command);
    ASSERT_EQ(std::system(compile_command.c_str()), 0)
        << "MSVC failed to compile generated type layouts: " << compile_command;
    const auto execution_command = "cmd.exe /d /s /c " + shell_path(shell_path(executable_path));
    ASSERT_EQ(std::system(execution_command.c_str()), 0)
        << "Generated native bit-fields did not occupy the expected low-order bits: " << execution_command;
}

/// Verifies type-file creation, ordering, reassignment on deletion, and strict path/member validation.
TEST_F(BackendServiceIntegrationTest, TypeFileBindingsAreOrderedAndSafe) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto first_file = service().handle(
        "type/file/create",
        object({{"file", object({{"fileId", "type-file.rpc.group"},
                                 {"relativePath", "types/rpc-group.h"},
                                 {"typeIds", JsonValue{strings({"type.player_kind", "type.player_id"})}}})}}));
    EXPECT_EQ(first_file.at("fileBinding").at("fileId").string(), "type-file.rpc.group");
    const auto filtered = service().handle("type/file/list", object({{"fileId", "type-file.rpc.group"}}));
    ASSERT_EQ(filtered.array().size(), 1U);
    ASSERT_EQ(filtered.array().front().at("typeIds").array().size(), 2U);
    EXPECT_EQ(filtered.array().front().at("typeIds").array()[0].string(), "type.player_kind");
    const auto all_files_after_move = service().handle("type/file/list", object({}));
    for (const auto moved_id : {std::string_view{"type.player_kind"}, std::string_view{"type.player_id"}}) {
        std::size_t ownership_count = 0;
        for (const auto& file : all_files_after_move.array())
            ownership_count += static_cast<std::size_t>(std::ranges::count(
                file.at("typeIds").array(), moved_id, [](const auto& value) { return value.string(); }));
        EXPECT_EQ(ownership_count, 1U);
    }

    const auto file_revision = filtered.array().front().at("revision").integer();
    const auto reordered = service().handle(
        "type/file/update", object({{"fileId", "type-file.rpc.group"},
                                    {"expectedRevision", file_revision},
                                    {"relativePath", "types/rpc-group-renamed.h"},
                                    {"typeIds", JsonValue{strings({"type.player_id", "type.player_kind"})}}}));
    EXPECT_EQ(reordered.at("fileBinding").at("relativePath").string(), "types/rpc-group-renamed.h");
    expect_rpc_error(
        [&] {
            return service().handle("type/file/update",
                                    object({{"fileId", "type-file.rpc.group"}, {"expectedRevision", file_revision}}));
        },
        -32602, "Stale type file revision");
    expect_rpc_error(
        [&] {
            return service().handle("type/file/create",
                                    object({{"fileId", "type-file.bad"}, {"relativePath", "../escape.h"}}));
        },
        -32602, "normalized .h path");
    expect_rpc_error(
        [&] {
            return service().handle("type/file/create", object({{"fileId", "type-file.bad"},
                                                                {"relativePath", "types/bad.h"},
                                                                {"typeIds", JsonValue{strings({"missing"})}}}));
        },
        -32602, "unknown type");

    const auto empty = service().handle(
        "type/file/create", object({{"fileId", "type-file.rpc.empty"}, {"relativePath", "types/rpc-empty.h"}}));
    ASSERT_EQ(empty.at("fileBinding").at("fileId").string(), "type-file.rpc.empty");
    const auto non_empty_delete = service().handle(
        "type/file/delete", object({{"fileId", "type-file.rpc.group"}, {"reassignFileId", "type-file.rpc.empty"}}));
    EXPECT_EQ(non_empty_delete.at("entityId").string(), "type-file.rpc.group");
    EXPECT_FALSE(non_empty_delete.at("removedFiles").array().empty());
    EXPECT_TRUE(non_empty_delete.at("invalidatedFiles").is_array());
    EXPECT_TRUE(service().handle("type/file/list", object({{"fileId", "type-file.rpc.group"}})).array().empty());
    EXPECT_EQ(service()
                  .handle("type/file/delete",
                          object({{"fileId", "type-file.rpc.empty"}, {"reassignFileId", "type-file.primitives"}}))
                  .at("entityId")
                  .string(),
              "type-file.rpc.empty");
    expect_rpc_error([&] { return service().handle("type/file/delete", object({{"fileId", "missing"}})); }, -32602,
                     "Unknown type file");
}

/// Verifies path-based type moves reuse existing headers and remove each emptied generated header.
TEST_F(BackendServiceIntegrationTest, TypeUpdateCreatesOrReusesHeaderAndRemovesEmptyOldHeader) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto created = service().handle(
        "type/create",
        object({{"type", structure_descriptor("type.rpc.header.move", "RpcHeaderMove", "type-file.rpc.header.move")},
                {"relativePath", "types/rpc-header-move-old.h"}}));
    const auto initial_revision = created.at("type").at("revision").integer();

    // A custom path creates the destination binding in the same type update, without a separate file-create
    // request.
    const auto custom_move =
        service().handle("type/update", object({{"typeId", "type.rpc.header.move"},
                                                {"expectedRevision", initial_revision},
                                                {"relativePath", "types/rpc-header-move-custom.h"}}));
    EXPECT_EQ(custom_move.at("type").at("fileBinding").at("relativePath").string(), "types/rpc-header-move-custom.h");
    EXPECT_NE(std::ranges::find(custom_move.at("removedFiles").array(), "types/rpc-header-move-old.h",
                                [](const auto& value) { return value.string(); }),
              custom_move.at("removedFiles").array().end());
    EXPECT_TRUE(service().handle("type/file/list", object({{"fileId", "type-file.rpc.header.move"}})).array().empty());

    // Matching an existing path joins its binding and removes the newly empty custom header.
    static_cast<void>(service().handle("type/file/create", object({{"fileId", "type-file.rpc.header.target"},
                                                                   {"relativePath", "types/rpc-header-target.h"}})));
    const auto target_revision = custom_move.at("type").at("revision").integer();
    const auto existing_move = service().handle("type/update", object({{"typeId", "type.rpc.header.move"},
                                                                       {"expectedRevision", target_revision},
                                                                       {"relativePath", "types/rpc-header-target.h"}}));
    EXPECT_EQ(existing_move.at("type").at("fileBinding").at("fileId").string(), "type-file.rpc.header.target");
    EXPECT_NE(std::ranges::find(existing_move.at("removedFiles").array(), "types/rpc-header-move-custom.h",
                                [](const auto& value) { return value.string(); }),
              existing_move.at("removedFiles").array().end());
    const auto target_files = service().handle("type/file/list", object({{"fileId", "type-file.rpc.header.target"}}));
    ASSERT_EQ(target_files.array().size(), 1U);
    EXPECT_NE(std::ranges::find(target_files.array().front().at("typeIds").array(), "type.rpc.header.move",
                                [](const auto& value) { return value.string(); }),
              target_files.array().front().at("typeIds").array().end());
}

/// Verifies rename, type assignment, enum-value, comment, refresh, and optimistic source mutations.
TEST_F(BackendServiceIntegrationTest, GeneratedSourceMutationsUpdateCanonicalTypes) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto has_type = [](std::string_view id) {
        const auto types = service().handle("types/get", object({}));
        return std::ranges::any_of(types.array(), [&](const auto& type) { return type.at("id").string() == id; });
    };
    if (!has_type("type.rpc.mutation.struct")) {
        auto mutation_struct =
            structure_descriptor("type.rpc.mutation.struct", "RpcMutationStruct", "type-file.rpc.mutation.struct");
        mutation_struct.object()["fields"].array()[0].object()["id"] = "field.rpc.mutation.first";
        mutation_struct.object()["fields"].array()[1].object()["id"] = "field.rpc.mutation.second";
        static_cast<void>(service().handle(
            "type/create", object({{"type", mutation_struct}, {"relativePath", "types/rpc-mutation.h"}})));
        auto mutation_enum =
            enum_descriptor("type.rpc.mutation.enum", "RpcMutationMode", "type-file.rpc.mutation.enum");
        mutation_enum.object()["enumValues"].array()[0].object()["id"] = "enum.rpc.mutation.zero";
        mutation_enum.object()["enumValues"].array()[1].object()["id"] = "enum.rpc.mutation.one";
        static_cast<void>(service().handle(
            "type/create", object({{"type", mutation_enum}, {"relativePath", "types/rpc-mutation-enum.h"}})));
        auto mutation_signature = signature_descriptor("type.rpc.mutation.signature", "RpcMutationCallback",
                                                       "type-file.rpc.mutation.signature");
        mutation_signature.object()["functionSignature"].object()["parameters"].array()[0].object()["id"] =
            "parameter.rpc.mutation.value";
        static_cast<void>(service().handle(
            "type/create", object({{"type", mutation_signature}, {"relativePath", "types/rpc-mutation-signature.h"}})));
        static_cast<void>(service().handle("type/create",
                                           object({{"type", object({{"id", "type.rpc.mutation.typedef"},
                                                                    {"name", "RpcMutationAlias"},
                                                                    {"kind", "typedef"},
                                                                    {"size", std::int64_t{4}},
                                                                    {"alignment", std::int64_t{4}},
                                                                    {"targetTypeId", "type.uint32"},
                                                                    {"fileId", "type-file.rpc.mutation.typedef"}})}})));
        static_cast<void>(service().handle("type/create",
                                           object({{"type", object({{"id", "type.rpc.mutation.pointer"},
                                                                    {"name", "RpcMutationStructPtr"},
                                                                    {"kind", "pointer"},
                                                                    {"size", std::int64_t{8}},
                                                                    {"alignment", std::int64_t{8}},
                                                                    {"targetTypeId", "type.rpc.mutation.struct"},
                                                                    {"fileId", "type-file.rpc.mutation.pointer"}})}})));
        static_cast<void>(
            service().handle("type/create", object({{"type", object({{"id", "type.rpc.mutation.array"},
                                                                     {"name", "RpcMutationArray"},
                                                                     {"kind", "array"},
                                                                     {"size", std::int64_t{16}},
                                                                     {"alignment", std::int64_t{4}},
                                                                     {"elementTypeId", "type.uint32"},
                                                                     {"elementCount", std::int64_t{4}},
                                                                     {"fileId", "type-file.rpc.mutation.array"}})}})));
    }
    const auto rename = service().handle(
        "source/renameSymbol", object({{"symbolId", "type.rpc.mutation.struct"}, {"newName", "RpcMutationStruct"}}));
    EXPECT_EQ(rename.at("entityId").string(), "type.rpc.mutation.struct");
    EXPECT_FALSE(rename.at("changedFiles").array().empty());
    expect_rpc_error(
        [&] {
            return service().handle("source/renameSymbol",
                                    object({{"symbolId", "type.rpc.mutation.struct"}, {"newName", "not-valid!"}}));
        },
        -32602, "valid C++ identifier");

    const auto type_comment = service().handle(
        "source/setComment", object({{"symbolId", "type.rpc.mutation.struct"}, {"comment", "Mutation test comment"}}));
    EXPECT_EQ(type_comment.at("entityId").string(), "type.rpc.mutation.struct");
    const auto field_type = service().handle(
        "source/setSymbolType", object({{"symbolId", "field.rpc.mutation.first"}, {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(field_type.at("entityId").string(), "field.rpc.mutation.first");
    const auto field_comment = service().handle(
        "source/setComment", object({{"symbolId", "field.rpc.mutation.first"}, {"comment", "Updated field comment"}}));
    EXPECT_EQ(field_comment.at("entityId").string(), "field.rpc.mutation.first");
    const auto field_rename = service().handle(
        "source/renameSymbol", object({{"symbolId", "field.rpc.mutation.first"}, {"newName", "primary"}}));
    EXPECT_EQ(field_rename.at("entityId").string(), "field.rpc.mutation.first");
    const auto pointer_field = service().handle(
        "source/setSymbolType",
        object({{"symbolId", "field.rpc.mutation.first"}, {"newTypeId", "type.rpc.mutation.pointer"}}));
    EXPECT_EQ(pointer_field.at("entityId").string(), "field.rpc.mutation.first");
    EXPECT_EQ(service()
                  .handle("type/get", object({{"typeId", "type.rpc.mutation.struct"}}))
                  .at("fields")
                  .array()
                  .front()
                  .at("typeId")
                  .string(),
              "type.rpc.mutation.pointer");
    EXPECT_EQ(service()
                  .handle("type/get", object({{"typeId", "type.rpc.mutation.struct"}}))
                  .at("fields")
                  .array()
                  .front()
                  .at("typeName")
                  .string(),
              "RpcMutationStruct*");
    const auto array_field =
        service().handle("source/setSymbolType",
                         object({{"symbolId", "field.rpc.mutation.first"}, {"newTypeId", "type.rpc.mutation.array"}}));
    EXPECT_EQ(array_field.at("entityId").string(), "field.rpc.mutation.first");
    EXPECT_EQ(service()
                  .handle("type/get", object({{"typeId", "type.rpc.mutation.struct"}}))
                  .at("fields")
                  .array()
                  .front()
                  .at("typeId")
                  .string(),
              "type.rpc.mutation.array");
    const auto final_field_type = service().handle(
        "source/setSymbolType", object({{"symbolId", "field.rpc.mutation.first"}, {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(final_field_type.at("entityId").string(), "field.rpc.mutation.first");

    const auto typedef_type =
        service().handle("source/setSymbolType", object({{"symbolId", "type.rpc.mutation.typedef"},
                                                         {"targetKind", "typedef"},
                                                         {"ownerTypeId", "type.rpc.mutation.typedef"},
                                                         {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(typedef_type.at("entityId").string(), "type.rpc.mutation.typedef");
    EXPECT_EQ(
        service().handle("type/get", object({{"typeId", "type.rpc.mutation.typedef"}})).at("targetTypeId").string(),
        "type.uint64");

    expect_rpc_error(
        [&] {
            return service().handle("source/setEnumValue",
                                    object({{"symbolId", "enum.rpc.mutation.zero"}, {"value", "7"}}));
        },
        -32602, "already exists");
    const auto enum_value =
        service().handle("source/setEnumValue", object({{"symbolId", "enum.rpc.mutation.zero"}, {"value", "9"}}));
    EXPECT_EQ(enum_value.at("entityId").string(), "enum.rpc.mutation.zero");
    const auto enum_comment = service().handle(
        "source/setComment", object({{"symbolId", "enum.rpc.mutation.zero"}, {"comment", "Updated enum comment"}}));
    EXPECT_EQ(enum_comment.at("entityId").string(), "enum.rpc.mutation.zero");
    const auto enum_rename = service().handle(
        "source/renameSymbol", object({{"symbolId", "enum.rpc.mutation.zero"}, {"newName", "ZeroValue"}}));
    EXPECT_EQ(enum_rename.at("entityId").string(), "enum.rpc.mutation.zero");

    const auto parameter_type = service().handle(
        "source/setSymbolType", object({{"symbolId", "parameter.rpc.mutation.value"}, {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(parameter_type.at("entityId").string(), "parameter.rpc.mutation.value");
    const auto parameter_comment = service().handle(
        "source/setComment", object({{"symbolId", "parameter.rpc.mutation.value"}, {"comment", "Updated parameter"}}));
    EXPECT_EQ(parameter_comment.at("entityId").string(), "parameter.rpc.mutation.value");
    const auto parameter_rename = service().handle(
        "source/renameSymbol", object({{"symbolId", "parameter.rpc.mutation.value"}, {"newName", "inputValue"}}));
    EXPECT_EQ(parameter_rename.at("entityId").string(), "parameter.rpc.mutation.value");
    const auto return_type =
        service().handle("source/setSymbolType", object({{"symbolId", "type.rpc.mutation.signature"},
                                                         {"targetKind", "return-type"},
                                                         {"ownerTypeId", "type.rpc.mutation.signature"},
                                                         {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(return_type.at("entityId").string(), "type.rpc.mutation.signature");

    const auto refreshed = service().handle("source/refreshEntity", object({{"entityId", "type.rpc.mutation.struct"}}));
    EXPECT_EQ(refreshed.at("entityId").string(), "type.rpc.mutation.struct");
    const auto detail = service().handle("type/get", object({{"typeId", "type.rpc.mutation.struct"}}));
    EXPECT_EQ(detail.at("name").string(), "RpcMutationStruct");
    EXPECT_EQ(detail.at("comment").string(), "Mutation test comment");
    EXPECT_EQ(detail.at("fields").array().front().at("typeId").string(), "type.uint64");
    EXPECT_EQ(detail.at("fields").array().front().at("name").string(), "primary");
    EXPECT_EQ(service()
                  .handle("type/get", object({{"typeId", "type.rpc.mutation.signature"}}))
                  .at("functionSignature")
                  .at("returnTypeId")
                  .string(),
              "type.uint64");
}

/// Verifies real caller/callee artifacts keep root-relative includes and emit a compilable unknown-convention header.
TEST_F(BackendServiceIntegrationTest, GeneratedCallerAndCalleeHeadersOmitUnknownCallingConvention) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [](const auto& candidate) {
        return candidate.at("entry").string() == "0x1400011B0";
    });
    ASSERT_NE(function, snapshot.at("functions").array().end()) << "generated caller 0x1400011B0 is not projected";
    const auto source_tree = service().handle("source/tree", object({}));
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" &&
               candidate.at("entityId").string() == function->at("id").string();
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end()) << "generated caller source is missing";
    std::ifstream file(source_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(file) << "Unable to read generated caller source";
    const std::string source((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    EXPECT_NE(source.find("#include \"functions/FUN_1400011B0/FUN_1400011B0.h\""), std::string::npos) << source;
    EXPECT_NE(source.find("#include \"functions/FUN_140001180/FUN_140001180.h\""), std::string::npos) << source;
    EXPECT_EQ(source.find("../"), std::string::npos) << source;

    const auto callee = std::ranges::find_if(snapshot.at("functions").array(), [](const auto& candidate) {
        return candidate.at("entry").string() == "0x140001180";
    });
    ASSERT_NE(callee, snapshot.at("functions").array().end()) << "generated callee 0x140001180 is not projected";
    const auto callee_header = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-header" &&
               candidate.at("entityId").string() == callee->at("id").string();
    });
    ASSERT_NE(callee_header, source_tree.at("files").array().end()) << "generated callee header is missing";
    std::ifstream header_file(callee_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(header_file) << "Unable to read generated callee header";
    const std::string header((std::istreambuf_iterator<char>(header_file)), std::istreambuf_iterator<char>());
    EXPECT_NE(header.find("int4 FUN_140001180(int4 param_1);"), std::string::npos) << header;
    EXPECT_EQ(header.find(" default "), std::string::npos) << header;
}

/// Verifies generated type and function headers share the recode-root include namespace.
TEST_F(BackendServiceIntegrationTest, GeneratedTypeDependenciesUseRootRelativePaths) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end()) << "entity pointer function is not projected";

    const auto structure = object({
        {"id", "type.rpc.rooted"},
        {"name", "RootedType"},
        {"kind", "struct"},
        {"size", std::int64_t{4}},
        {"alignment", std::int64_t{4}},
        {"fileId", "type-file.rpc.rooted"},
        {"fields", JsonValue{JsonValue::Array{object({{"id", "field.rpc.rooted.value"},
                                                      {"name", "value"},
                                                      {"typeId", "type.uint32"},
                                                      {"offset", std::int64_t{0}},
                                                      {"length", std::int64_t{4}},
                                                      {"ordinal", std::int64_t{0}}})}}},
    });
    static_cast<void>(
        service().handle("type/create", object({{"type", structure}, {"relativePath", "types/rpc-rooted.h"}})));
    static_cast<void>(
        service().handle("source/setSymbolType", object({{"symbolId", function->at("id").string() + ".parameter.0"},
                                                         {"targetKind", "parameter"},
                                                         {"ownerTypeId", function->at("id").string()},
                                                         {"newTypeId", "type.rpc.rooted"}})));

    const auto source_tree = service().handle("source/tree", object({}));
    const auto type_file = std::ranges::find_if(source_tree.at("files").array(), [](const auto& candidate) {
        return candidate.at("relativePath").string() == "types/rpc-rooted.h";
    });
    const auto function_header = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-header" &&
               candidate.at("entityId").string() == function->at("id").string();
    });
    ASSERT_NE(type_file, source_tree.at("files").array().end()) << "generated custom type header is missing";
    ASSERT_NE(function_header, source_tree.at("files").array().end()) << "generated function header is missing";

    std::ifstream type_input(type_file->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(type_input) << "Unable to read generated custom type header";
    const std::string type_source((std::istreambuf_iterator<char>(type_input)), std::istreambuf_iterator<char>());
    EXPECT_NE(type_source.find("#include \"types/primitives.h\""), std::string::npos) << type_source;

    std::ifstream function_input(function_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(function_input) << "Unable to read generated function header";
    const std::string function_source((std::istreambuf_iterator<char>(function_input)),
                                      std::istreambuf_iterator<char>());
    EXPECT_NE(function_source.find("#include \"types/rpc-rooted.h\""), std::string::npos) << function_source;
    EXPECT_EQ(function_source.find("../"), std::string::npos) << function_source;
}

/// Verifies generated headers map parameter names for rename and type-change actions as well as importing primitive
/// aliases.
TEST_F(BackendServiceIntegrationTest, GeneratedFunctionHeadersImportUsedPrimitiveAliases) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end()) << "entity pointer function is not projected";
    static_cast<void>(service().handle("source/setSymbolType", object({{"symbolId", function_id + ".parameter.0"},
                                                                       {"targetKind", "parameter"},
                                                                       {"ownerTypeId", function_id},
                                                                       {"newTypeId", "type.int4"}})));

    const auto source_tree = service().handle("source/tree", object({}));
    const auto function_header = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-header" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(function_header, source_tree.at("files").array().end()) << "generated function header is missing";
    const auto primitive_header = std::ranges::find_if(source_tree.at("files").array(), [](const auto& candidate) {
        return candidate.at("relativePath").string() == "types/primitives.h";
    });
    ASSERT_NE(primitive_header, source_tree.at("files").array().end()) << "generated primitives header is missing";

    std::ifstream file(function_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(file) << "Unable to read generated function header";
    std::string header((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    EXPECT_NE(header.find("#include \"types/primitives.h\""), std::string::npos) << header;
    EXPECT_NE(header.find("int4 param_1"), std::string::npos) << header;

    const auto parameter_name = header.find("param_1");
    ASSERT_NE(parameter_name, std::string::npos) << header;
    const auto parameter_line = static_cast<std::int64_t>(
        std::count(header.begin(), header.begin() + static_cast<std::ptrdiff_t>(parameter_name), '\n'));
    const auto line_start = header.rfind('\n', parameter_name);
    const auto parameter_character =
        static_cast<std::int64_t>(parameter_name - (line_start == std::string::npos ? 0U : line_start + 1U));
    auto parameter_symbol =
        service().handle("source/resolveSymbol", object({{"documentPath", function_header->at("absolutePath")},
                                                         {"line", parameter_line},
                                                         {"character", parameter_character}}));
    ASSERT_FALSE(parameter_symbol.is_null()) << "Header parameter name did not resolve";
    EXPECT_EQ(parameter_symbol.at("entityType").string(), "parameter");
    EXPECT_EQ(parameter_symbol.at("entityId").string(), function_id + ".parameter.0");
    EXPECT_EQ(parameter_symbol.at("name").string(), "param_1");

    const auto renamed = service().handle(
        "source/renameSymbol", object({{"symbolId", parameter_symbol.at("entityId")}, {"newName", "decodedValue"}}));
    EXPECT_EQ(renamed.at("entityId").string(), function_id + ".parameter.0");

    std::ifstream renamed_file(function_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(renamed_file) << "Unable to read regenerated function header";
    std::string renamed_header((std::istreambuf_iterator<char>(renamed_file)), std::istreambuf_iterator<char>());
    renamed_file.close();
    EXPECT_NE(renamed_header.find("int4 decodedValue"), std::string::npos) << renamed_header;

    const auto renamed_name = renamed_header.find("decodedValue");
    ASSERT_NE(renamed_name, std::string::npos) << renamed_header;
    const auto renamed_line = static_cast<std::int64_t>(
        std::count(renamed_header.begin(), renamed_header.begin() + static_cast<std::ptrdiff_t>(renamed_name), '\n'));
    const auto renamed_line_start = renamed_header.rfind('\n', renamed_name);
    const auto renamed_character = static_cast<std::int64_t>(
        renamed_name - (renamed_line_start == std::string::npos ? 0U : renamed_line_start + 1U));
    parameter_symbol =
        service().handle("source/resolveSymbol", object({{"documentPath", function_header->at("absolutePath")},
                                                         {"line", renamed_line},
                                                         {"character", renamed_character}}));
    ASSERT_FALSE(parameter_symbol.is_null()) << "Renamed header parameter name did not resolve";
    EXPECT_EQ(parameter_symbol.at("entityId").string(), function_id + ".parameter.0");
    EXPECT_EQ(parameter_symbol.at("name").string(), "decodedValue");

    const auto retyped = service().handle("source/setSymbolType", object({{"symbolId", parameter_symbol.at("entityId")},
                                                                          {"targetKind", "parameter"},
                                                                          {"ownerTypeId", function_id},
                                                                          {"newTypeId", "type.int8"}}));
    EXPECT_EQ(retyped.at("entityId").string(), function_id + ".parameter.0");

    std::ifstream retyped_file(function_header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(retyped_file) << "Unable to read regenerated function header after type change";
    const std::string retyped_header((std::istreambuf_iterator<char>(retyped_file)), std::istreambuf_iterator<char>());
    retyped_file.close();
    EXPECT_NE(retyped_header.find("int8 decodedValue"), std::string::npos) << retyped_header;

    // The RPC suite shares one project across scenarios, so restore its original parameter name and type.
    static_cast<void>(service().handle("source/setSymbolType", object({{"symbolId", function_id + ".parameter.0"},
                                                                       {"targetKind", "parameter"},
                                                                       {"ownerTypeId", function_id},
                                                                       {"newTypeId", "type.int4"}})));
    static_cast<void>(service().handle("source/renameSymbol",
                                       object({{"symbolId", function_id + ".parameter.0"}, {"newName", "param_1"}})));
}

/// Verifies a complete edited prototype regenerates the function header and restores shared fixture state.
TEST_F(BackendServiceIntegrationTest, OrdinaryFunctionPrototypeCanBeReplacedAndRestored) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end());
    const auto original = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_NE(original.find("prototype"), nullptr);

    const JsonValue::Array parameters{
        object({{"id", "first"},
                {"name", "param_1"},
                {"typeId", "type.uint32"},
                {"ordinal", std::int64_t{0}},
                {"comment", "Input value"}}),
        object({{"id", "second"}, {"name", "context"}, {"typeId", "type.uint32"}, {"ordinal", std::int64_t{1}}}),
        object({{"id", "third"}, {"name", "param_3"}, {"typeId", "type.uint32"}, {"ordinal", std::int64_t{2}}}),
    };
    const auto prototype = object({
        {"comment", "Combines the supplied values"},
        {"returnTypeId", "type.uint32"},
        {"returnTypeName", "uint32_t"},
        {"callingConvention", "cdecl"},
        {"compilerSpecId", "windows"},
        {"varargs", false},
        {"noReturn", false},
        {"inline", true},
        {"thisCall", false},
        {"parameters", JsonValue{parameters}},
    });
    /// Confirms an invalid duplicate name is rejected without first replacing the saved prototype.
    const JsonValue::Array duplicate_parameters{
        parameters[0],
        object({{"name", "param_1"}, {"typeId", "type.uint32"}, {"ordinal", std::int64_t{1}}}),
    };
    const auto duplicate_prototype = object({
        {"returnTypeId", "type.uint32"},
        {"callingConvention", "cdecl"},
        {"parameters", JsonValue{duplicate_parameters}},
    });
    expect_rpc_error(
        [&] {
            return service().handle("function/prototype/set",
                                    object({{"functionId", function_id}, {"prototype", duplicate_prototype}}));
        },
        -32602, "parameter names must be unique");
    const JsonValue::Array duplicate_id_parameters{
        parameters[0],
        object({{"id", "first"}, {"name", "another"}, {"typeId", "type.uint32"}}),
    };
    const auto duplicate_id_prototype = object({
        {"returnTypeId", "type.uint32"},
        {"callingConvention", "cdecl"},
        {"parameters", JsonValue{duplicate_id_parameters}},
    });
    expect_rpc_error(
        [&] {
            return service().handle("function/prototype/set",
                                    object({{"functionId", function_id}, {"prototype", duplicate_id_prototype}}));
        },
        -32602, "parameter IDs must be unique");
    const auto updated =
        service().handle("function/prototype/set", object({{"functionId", function_id}, {"prototype", prototype}}));
    EXPECT_EQ(updated.at("entityId").string(), function_id);
    EXPECT_TRUE(std::ranges::any_of(updated.at("changedFiles").array(),
                                    [](const auto& path) { return path.string().ends_with(".h"); }));

    const auto current = service().handle("function/get", object({{"functionId", function_id}}));
    EXPECT_EQ(current.at("callingConvention").string(), "cdecl");
    EXPECT_EQ(current.at("parameterCount").integer(), 3);
    EXPECT_EQ(current.at("prototype").at("compilerSpecId").string(), "windows");
    EXPECT_EQ(current.at("prototype").at("comment").string(), "Combines the supplied values");
    EXPECT_TRUE(current.at("prototype").at("inline").boolean());
    ASSERT_EQ(current.at("prototype").at("parameters").array().size(), 3U);
    EXPECT_EQ(current.at("prototype").at("parameters").array()[2].at("name").string(), "param_3");
    EXPECT_EQ(current.at("prototype").at("parameters").array()[0].at("comment").string(), "Input value");
    EXPECT_EQ(current.at("prototype").at("parameters").array()[0].at("id").string(), "first");
    EXPECT_EQ(current.at("prototype").at("parameters").array()[1].at("id").string(), "second");
    EXPECT_EQ(current.at("prototype").at("parameters").array()[2].at("id").string(), "third");

    const auto source_tree = service().handle("source/tree", object({}));
    const auto header = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-header" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(header, source_tree.at("files").array().end());
    std::ifstream generated_header(header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(generated_header);
    const std::string generated((std::istreambuf_iterator<char>(generated_header)), std::istreambuf_iterator<char>());
    generated_header.close();
    EXPECT_NE(generated.find("uint32_t param_3"), std::string::npos) << generated;
    EXPECT_NE(generated.find("// Function comment: Combines the supplied values"), std::string::npos) << generated;
    EXPECT_NE(generated.find("// Parameter comment (param_1): Input value"), std::string::npos) << generated;

    const auto implementation = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(implementation, source_tree.at("files").array().end());
    std::ifstream generated_source(implementation->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(generated_source);
    const std::string implementation_text((std::istreambuf_iterator<char>(generated_source)),
                                          std::istreambuf_iterator<char>());
    generated_source.close();
    EXPECT_NE(implementation_text.find("// Function comment: Combines the supplied values"), std::string::npos)
        << implementation_text;
    EXPECT_NE(implementation_text.find("// Parameter comment (param_1): Input value"), std::string::npos)
        << implementation_text;

    const auto header_map = service().handle("source/map", object({{"documentPath", header->at("absolutePath")}}));
    const auto parameter_comment = std::ranges::find_if(header_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.find("editTarget") != nullptr &&
               entry.at("editTarget").string() == "comment";
    });
    ASSERT_NE(parameter_comment, header_map.at("entries").array().end());
    const auto resolved_parameter_comment = service().handle(
        "source/resolveSymbol", object({{"documentPath", header->at("absolutePath")},
                                        {"line", parameter_comment->at("range").at("startLine")},
                                        {"character", parameter_comment->at("range").at("startCharacter")}}));
    ASSERT_FALSE(resolved_parameter_comment.is_null());
    EXPECT_EQ(resolved_parameter_comment.at("editTarget").string(), "comment");
    EXPECT_EQ(resolved_parameter_comment.at("comment").string(), "Input value");

    const auto implementation_map =
        service().handle("source/map", object({{"documentPath", implementation->at("absolutePath")}}));
    EXPECT_TRUE(std::ranges::any_of(implementation_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.find("editTarget") != nullptr &&
               entry.at("editTarget").string() == "comment";
    }));
    const auto parameter_comment_update = service().handle(
        "source/setComment", object({{"symbolId", parameter_comment->at("entityId")}, {"comment", "Updated input"}}));
    EXPECT_EQ(parameter_comment_update.at("entityId").string(), parameter_comment->at("entityId").string());

    const auto function_comment = std::ranges::find_if(header_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "function" && entry.find("editTarget") != nullptr &&
               entry.at("editTarget").string() == "comment";
    });
    ASSERT_NE(function_comment, header_map.at("entries").array().end());
    const auto function_comment_update = service().handle(
        "source/setComment", object({{"symbolId", function_comment->at("entityId")}, {"comment", "Updated function"}}));
    EXPECT_EQ(function_comment_update.at("entityId").string(), function_id);
    const auto edited = service().handle("function/get", object({{"functionId", function_id}}));
    EXPECT_EQ(edited.at("prototype").at("comment").string(), "Updated function");
    EXPECT_EQ(edited.at("prototype").at("parameters").array()[0].at("comment").string(), "Updated input");

    /// Moves parameter rows while keeping each parameter's durable identity attached to its name and data.
    const JsonValue::Array reordered_parameters{parameters[1], parameters[0], parameters[2]};
    auto reordered_prototype = prototype;
    reordered_prototype.object()["parameters"] = JsonValue{reordered_parameters};
    static_cast<void>(service().handle("function/prototype/set",
                                       object({{"functionId", function_id}, {"prototype", reordered_prototype}})));
    const auto reordered = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_EQ(reordered.at("prototype").at("parameters").array().size(), 3U);
    EXPECT_EQ(reordered.at("prototype").at("parameters").array()[0].at("name").string(), "context");
    EXPECT_EQ(reordered.at("prototype").at("parameters").array()[0].at("id").string(), "second");
    EXPECT_EQ(reordered.at("prototype").at("parameters").array()[1].at("name").string(), "param_1");
    EXPECT_EQ(reordered.at("prototype").at("parameters").array()[1].at("id").string(), "first");

    const auto restored = service().handle(
        "function/prototype/set", object({{"functionId", function_id}, {"prototype", original.at("prototype")}}));
    EXPECT_EQ(restored.at("entityId").string(), function_id);
}

/// Verifies inferred native `undefinedN` parameters are returned as editable width-preserving project types.
TEST_F(BackendServiceIntegrationTest, FunctionGetRecoversUndefinedDecompilerParametersForEditing) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    std::optional<std::string> recovered_function_id;
    std::optional<std::string> recovered_placeholder;
    const std::regex undefined_parameter(R"(\b(undefined(?:1|2|4|8)?)\s+[A-Za-z_][A-Za-z0-9_]*\s*(?:,|\)))");
    /// Bounds fixture-wide native decompilation work while still sampling enough unanalyzed functions.
    constexpr std::size_t maximum_inspected_candidates = 48;
    std::size_t inspected_candidates = 0;
    std::string inspected_declarations;
    std::string inspected_summaries;
    std::size_t inspected_functions = 0;

    // Only inspect functions whose summary proves that analysis left the canonical signature unset.
    for (const auto& function : snapshot.at("functions").array()) {
        if (inspected_functions++ < 12)
            inspected_summaries += function.at("entry").string() +
                                   " convention=" + function.at("callingConvention").string() +
                                   " parameters=" + std::to_string(function.at("parameterCount").integer()) +
                                   " blocks=" + std::to_string(function.at("blockCount").integer()) + "\n";
        if (function.at("callingConvention").string() != "unknown" || function.at("parameterCount").integer() != 0)
            continue;
        if (inspected_candidates == maximum_inspected_candidates)
            break;
        ++inspected_candidates;
        const auto decompiled = service().handle("decompiler/get", object({{"functionId", function.at("id")}}));
        const auto source = decompiled.at("source").string();
        const auto body_start = source.find('{');
        const auto declaration = source.substr(0, body_start);
        if (inspected_candidates <= 8)
            inspected_declarations += function.at("entry").string() + ": " + declaration.substr(0, 180) + "\n";
        std::smatch match;
        if (std::regex_search(declaration, match, undefined_parameter)) {
            recovered_function_id = function.at("id").string();
            recovered_placeholder = match[1].str();
            break;
        }
    }

    ASSERT_TRUE(recovered_function_id.has_value()) << "The real fixture must contain an unanalyzed prototype with "
                                                      "an undefined-width parameter after inspecting "
                                                   << inspected_candidates << " candidates. First declarations:\n"
                                                   << inspected_declarations << "First function summaries:\n"
                                                   << inspected_summaries;
    const auto metadata = service().handle("function/get", object({{"functionId", *recovered_function_id}}));
    ASSERT_NE(metadata.find("prototype"), nullptr) << "The recovered prototype must be exposed to the editor";
    const auto& parameters = metadata.at("prototype").at("parameters").array();
    ASSERT_FALSE(parameters.empty());
    const auto placeholder_type = service().handle("type/get", object({{"typeId", "type." + *recovered_placeholder}}));
    EXPECT_EQ(placeholder_type.at("kind").string(), "unknown");
    const auto suffix = recovered_placeholder->substr(std::string_view{"undefined"}.size());
    const auto placeholder_size = suffix.empty() ? 1LL : std::stoll(suffix);
    EXPECT_EQ(placeholder_type.at("size").integer(), placeholder_size);
    // The placeholder's stable ID must retain its spelling and storage width for subsequent user edits.
    EXPECT_TRUE(std::ranges::any_of(parameters, [&](const auto& parameter) {
        return parameter.at("displayType").string() == *recovered_placeholder &&
               parameter.at("typeId").string() == "type." + *recovered_placeholder;
    }));
    EXPECT_EQ(metadata.at("parameterCount").integer(), static_cast<std::int64_t>(parameters.size()));
}

/// Verifies custom structure-pointer headers are imported by the function header, not duplicated in its source.
TEST_F(BackendServiceIntegrationTest, DamageFunctionStructurePointerTypeImportsHeaderAndRegeneratesSource) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("snapshot_damage");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end()) << "entity pointer function is not projected";
    const auto function_name = function->at("name").string();
    const auto source_tree = service().handle("source/tree", object({}));
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end()) << "damage source file is not generated";
    const auto source_path = std::filesystem::path(source_file->at("absolutePath").string());
    /// Reads the regenerated damage function for each mutation assertion.
    const auto read_source = [&source_path]() {
        std::ifstream file(source_path, std::ios::binary);
        if (!file)
            throw std::runtime_error("Unable to read generated entity source: " + source_path.string());
        std::ostringstream content;
        content << file.rdbuf();
        return content.str();
    };

    /// Extracts a parameter declaration from the generated prototype, throwing when its source mapping is
    /// malformed.
    const auto parameter_declaration = [&function_name](const std::string& source, std::string_view parameter_name) {
        const auto signature_start = source.find(function_name + "(");
        if (signature_start == std::string::npos)
            throw std::runtime_error("Generated entity source has no function signature");
        const auto open = source.find('(', signature_start);
        const auto close = source.find(')', open);
        const auto name = source.find(parameter_name, open + 1U);
        if (close == std::string::npos || name == std::string::npos || name >= close)
            throw std::runtime_error("Generated entity signature is missing parameter: " + std::string(parameter_name));
        const auto comma = source.rfind(',', name);
        auto begin = comma != std::string::npos && comma > open ? comma + 1U : open + 1U;
        while (begin < name && (source[begin] == ' ' || source[begin] == '\t'))
            ++begin;
        auto end = name;
        while (end > begin && (source[end - 1U] == ' ' || source[end - 1U] == '\t'))
            --end;
        return source.substr(begin, end - begin) + std::string(parameter_name);
    };

    const auto original_source = read_source();
    const auto original_param_1 = parameter_declaration(original_source, "param_1");
    const auto parameter_2_id = function_id + ".parameter.1";
    const auto first_parameter_2_type =
        service().handle("source/setSymbolType", object({{"symbolId", parameter_2_id},
                                                         {"targetKind", "parameter"},
                                                         {"ownerTypeId", function_id},
                                                         {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(first_parameter_2_type.at("entityId").string(), parameter_2_id);
    const auto first_typed_source = read_source();
    EXPECT_NE(first_typed_source.find("uint64_t param_2"), std::string::npos) << first_typed_source;
    EXPECT_EQ(parameter_declaration(first_typed_source, "param_1"), original_param_1) << first_typed_source;

    const auto second_parameter_2_type =
        service().handle("source/setSymbolType", object({{"symbolId", parameter_2_id},
                                                         {"targetKind", "parameter"},
                                                         {"ownerTypeId", function_id},
                                                         {"newTypeId", "type.uint32"}}));
    EXPECT_EQ(second_parameter_2_type.at("entityId").string(), parameter_2_id);
    const auto second_typed_source = read_source();
    EXPECT_NE(second_typed_source.find("uint32_t param_2"), std::string::npos) << second_typed_source;
    EXPECT_EQ(parameter_declaration(second_typed_source, "param_1"), original_param_1) << second_typed_source;

    const auto structure = object({
        {"id", "type.rpc.damage.ped"},
        {"name", "Ped"},
        {"kind", "struct"},
        {"size", std::int64_t{32}},
        {"alignment", std::int64_t{8}},
        {"fileId", "type-file.rpc.damage.ped"},
        {"fields", JsonValue{JsonValue::Array{object({{"id", "field.rpc.damage.ped.18"},
                                                      {"name", "field_0x18"},
                                                      {"typeId", "type.uint32"},
                                                      {"offset", std::int64_t{24}},
                                                      {"length", std::int64_t{4}},
                                                      {"ordinal", std::int64_t{0}}})}}},
    });
    static_cast<void>(
        service().handle("type/create", object({{"type", structure}, {"relativePath", "types/rpc-damage-ped.h"}})));
    static_cast<void>(
        service().handle("type/create", object({{"type", object({{"id", "type.rpc.damage.ped.pointer"},
                                                                 {"name", "PedPtr"},
                                                                 {"kind", "pointer"},
                                                                 {"size", std::int64_t{8}},
                                                                 {"alignment", std::int64_t{8}},
                                                                 {"targetTypeId", "type.rpc.damage.ped"},
                                                                 {"fileId", "type-file.rpc.damage.ped.pointer"}})}})));

    const auto parameter_id = function_id + ".parameter.0";
    const auto assigned =
        service().handle("source/setSymbolType", object({{"symbolId", parameter_id},
                                                         {"targetKind", "parameter"},
                                                         {"ownerTypeId", function_id},
                                                         {"newTypeId", "type.rpc.damage.ped.pointer"}}));
    EXPECT_EQ(assigned.at("entityId").string(), parameter_id);
    const auto typed_source = read_source();
    EXPECT_NE(typed_source.find("field_0x18"), std::string::npos) << typed_source;
    EXPECT_NE(typed_source.find("uint32_t param_2"), std::string::npos) << typed_source;
    const std::string type_include = "#include \"types/rpc-damage-ped.h\"";
    const std::string primitives_include = "#include \"types/primitives.h\"";
    EXPECT_EQ(typed_source.find(type_include), std::string::npos) << typed_source;
    EXPECT_EQ(typed_source.find(primitives_include), std::string::npos) << typed_source;
    auto function_header_path = std::filesystem::path{source_file->at("relativePath").string()};
    function_header_path.replace_extension(".h");
    const auto function_header_include = std::format("#include \"{}\"", function_header_path.generic_string());
    EXPECT_NE(typed_source.find(function_header_include), std::string::npos) << typed_source;

    auto header_path = source_path;
    header_path.replace_extension(".h");
    std::ifstream header_file(header_path, std::ios::binary);
    ASSERT_TRUE(header_file) << "Unable to read generated damage header: " << header_path;
    std::ostringstream header_content;
    header_content << header_file.rdbuf();
    header_file.close();
    EXPECT_NE(header_content.str().find(type_include), std::string::npos) << header_content.str();
    EXPECT_NE(header_content.str().find(primitives_include), std::string::npos) << header_content.str();
    const auto type_path = std::filesystem::path(source_tree.at("rootPath").string()) / "types" / "rpc-damage-ped.h";
    std::ifstream type_file(type_path, std::ios::binary);
    ASSERT_TRUE(type_file) << "Unable to read generated custom type header: " << type_path;
    const std::string type_content((std::istreambuf_iterator<char>(type_file)), std::istreambuf_iterator<char>());
    EXPECT_NE(type_content.find(primitives_include), std::string::npos) << type_content;
    EXPECT_NE(type_content.find("uint32_t field_0x18;"), std::string::npos) << type_content;
    type_file.close();

    const auto function_map = service().handle("source/map", object({{"documentPath", source_path.string()}}));
    // Generated tokens preserve function identity plus return and parameter type owners in readonly files.
    const auto function_name_entry = std::ranges::find_if(function_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "function" && entry.at("entityId").string() == function_id;
    });
    ASSERT_NE(function_name_entry, function_map.at("entries").array().end())
        << "generated function definition did not map its own name";
    const auto resolved_function = service().handle(
        "source/resolveSymbol", object({{"documentPath", source_path.string()},
                                        {"line", function_name_entry->at("range").at("startLine")},
                                        {"character", function_name_entry->at("range").at("startCharacter")}}));
    ASSERT_FALSE(resolved_function.is_null());
    EXPECT_EQ(resolved_function.at("entityType").string(), "function");
    EXPECT_EQ(resolved_function.at("entityId").string(), function_id);
    const auto return_type_entry = std::ranges::find_if(function_map.at("entries").array(), [&](const auto& entry) {
        return entry.find("ownerTypeId") != nullptr && entry.at("ownerTypeId").string() == function_id &&
               entry.find("fieldId") == nullptr && entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(return_type_entry, function_map.at("entries").array().end())
        << "generated function source did not map its return type";
    const auto resolved_return_type = service().handle(
        "source/resolveSymbol", object({{"documentPath", source_path.string()},
                                        {"line", return_type_entry->at("range").at("startLine")},
                                        {"character", return_type_entry->at("range").at("startCharacter")}}));
    ASSERT_FALSE(resolved_return_type.is_null());
    EXPECT_EQ(resolved_return_type.at("editTarget").string(), "type");
    EXPECT_EQ(resolved_return_type.at("ownerTypeId").string(), function_id);
    const auto parameter_type_entry = std::ranges::find_if(function_map.at("entries").array(), [&](const auto& entry) {
        return entry.find("fieldId") != nullptr && entry.at("fieldId").string() == parameter_2_id &&
               entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(parameter_type_entry, function_map.at("entries").array().end())
        << "generated function source did not map its parameter type";
    EXPECT_EQ(parameter_type_entry->at("typeId").string(), "type.uint32");

    const auto header_map = service().handle("source/map", object({{"documentPath", header_path.string()}}));
    EXPECT_TRUE(std::ranges::any_of(header_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "function" && entry.at("entityId").string() == function_id;
    }));
    EXPECT_TRUE(std::ranges::any_of(header_map.at("entries").array(), [&](const auto& entry) {
        return entry.find("ownerTypeId") != nullptr && entry.at("ownerTypeId").string() == function_id &&
               entry.at("editTarget").string() == "type";
    }));
    const auto return_type_assigned = service().handle("source/setSymbolType", object({{"symbolId", function_id},
                                                                                       {"targetKind", "return-type"},
                                                                                       {"ownerTypeId", function_id},
                                                                                       {"newTypeId", "type.uint32"}}));
    EXPECT_EQ(return_type_assigned.at("entityId").string(), function_id);
    // The imported executable may expose either a named or unknown calling convention for this function.
    const auto expected_typed_signature = std::format("uint32_t {}(", function_name);
    EXPECT_NE(read_source().find(expected_typed_signature), std::string::npos) << read_source();
    std::ifstream changed_header_file(header_path, std::ios::binary);
    ASSERT_TRUE(changed_header_file) << "Unable to read generated damage header: " << header_path;
    const std::string changed_header((std::istreambuf_iterator<char>(changed_header_file)),
                                     std::istreambuf_iterator<char>());
    changed_header_file.close();
    EXPECT_NE(changed_header.find(expected_typed_signature), std::string::npos) << changed_header;

    const auto updated_function_map = service().handle("source/map", object({{"documentPath", source_path.string()}}));
    const auto field_entry = std::ranges::find_if(updated_function_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "field" && entry.at("entityId").string() == "field.rpc.damage.ped.18";
    });
    ASSERT_NE(field_entry, updated_function_map.at("entries").array().end())
        << "generated function source did not map its structure field occurrence";
    const auto field_symbol = service().handle("source/resolveSymbol",
                                               object({{"documentPath", source_path.string()},
                                                       {"line", field_entry->at("range").at("startLine")},
                                                       {"character", field_entry->at("range").at("startCharacter")}}));
    ASSERT_FALSE(field_symbol.is_null());
    EXPECT_EQ(field_symbol.at("entityType").string(), "field");
    EXPECT_EQ(field_symbol.at("fieldId").string(), "field.rpc.damage.ped.18");

    const auto renamed = service().handle("source/renameSymbol",
                                          object({{"symbolId", "field.rpc.damage.ped.18"}, {"newName", "index"}}));
    EXPECT_EQ(renamed.at("entityId").string(), "field.rpc.damage.ped.18");
    const auto renamed_source = read_source();
    EXPECT_NE(renamed_source.find("index"), std::string::npos) << renamed_source;
    EXPECT_EQ(renamed_source.find("field_0x18"), std::string::npos) << renamed_source;
    EXPECT_NE(renamed_source.find("uint32_t param_2"), std::string::npos) << renamed_source;
}

/// Verifies the default packet-control bitfield seed maps through RPC onto the fixture mutator and renders named
/// accesses.
TEST_F(BackendServiceIntegrationTest, BitFieldPointerTypeRendersFixtureReadsAndWrites) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto workspace = service().handle("workspace/load", object({}));
    const auto function = std::ranges::find_if(workspace.at("functions").array(), [](const auto& candidate) {
        return candidate.at("name").string() == "update_packet_control_flags";
    });
    ASSERT_NE(function, workspace.at("functions").array().end())
        << "The compiled PE is missing its packet-control bitfield mutator";
    const auto function_id = function->at("id").string();
    const auto source_tree = service().handle("source/tree", object({}));
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-source" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end())
        << "The packet-control mutator source file is not generated";
    const auto source_path = std::filesystem::path(source_file->at("absolutePath").string());
    /// Reads the fixture function's regenerated C++ after its RPC prototype changes.
    const auto read_source = [&source_path]() {
        std::ifstream file(source_path, std::ios::binary);
        if (!file)
            throw std::runtime_error("Unable to read generated bitfield mutator source: " + source_path.string());
        std::ostringstream content;
        content << file.rdbuf();
        return content.str();
    };

    /// Confirms that the fresh-project seed preserves the fixture's exact storage and bit ranges over the RPC DTO.
    const auto seeded_type = service().handle("type/get", object({{"typeId", "type.packet_control_flags"}}));
    ASSERT_EQ(seeded_type.at("name").string(), "PacketControlFlags");
    ASSERT_EQ(seeded_type.at("fields").array().size(), 4U);
    for (const auto [index, bit_offset, bit_size] :
         {std::tuple<std::size_t, std::int64_t, std::int64_t>{0U, 0, 1}, {1U, 1, 3}, {2U, 4, 4}, {3U, 8, 8}}) {
        EXPECT_EQ(seeded_type.at("fields").array()[index].at("bitOffset").integer(), bit_offset);
        EXPECT_EQ(seeded_type.at("fields").array()[index].at("bitSize").integer(), bit_size);
    }
    static_cast<void>(service().handle(
        "type/create", object({{"type", object({{"id", "type.rpc.bitfield.packet-control-pointer"},
                                                {"name", "PacketControlFlagsPtr"},
                                                {"kind", "pointer"},
                                                {"size", std::int64_t{8}},
                                                {"alignment", std::int64_t{8}},
                                                {"targetTypeId", "type.packet_control_flags"},
                                                {"fileId", "type-file.test_analyzers_integration"}})}})));
    const JsonValue::Array parameters{
        object({{"id", "flags"},
                {"name", "flags"},
                {"typeId", "type.rpc.bitfield.packet-control-pointer"},
                {"ordinal", std::int64_t{0}}}),
        object({{"id", "mode"}, {"name", "mode"}, {"typeId", "type.uint4"}, {"ordinal", std::int64_t{1}}}),
        object(
            {{"id", "retry-count"}, {"name", "retry_count"}, {"typeId", "type.uint4"}, {"ordinal", std::int64_t{2}}}),
    };
    const auto assigned = service().handle("function/prototype/set",
                                           object({{"functionId", function_id},
                                                   {"prototype", object({{"returnTypeId", "type.uint4"},
                                                                         {"callingConvention", "unknown"},
                                                                         {"compilerSpecId", "windows"},
                                                                         {"varargs", false},
                                                                         {"noReturn", false},
                                                                         {"inline", false},
                                                                         {"thisCall", false},
                                                                         {"parameters", JsonValue{parameters}}})}}));
    EXPECT_EQ(assigned.at("entityId").string(), function_id);

    const auto decompiled_source = read_source();
    for (const auto field_name : {"flags->enabled", "flags->mode", "flags->retry_count", "flags->payload_class"})
        EXPECT_NE(decompiled_source.find(field_name), std::string::npos) << decompiled_source;
    EXPECT_EQ(decompiled_source.find("flags.payload_class"), std::string::npos) << decompiled_source;
    const auto type_path =
        std::filesystem::path(source_tree.at("rootPath").string()) / "types" / "test_analyzers_integration.h";
    std::ifstream type_file(type_path, std::ios::binary);
    ASSERT_TRUE(type_file) << "Unable to read generated bitfield type header: " << type_path;
    const std::string type_header((std::istreambuf_iterator<char>(type_file)), std::istreambuf_iterator<char>());
    EXPECT_NE(type_header.find("uint4 enabled : 1;"), std::string::npos) << type_header;
    EXPECT_NE(type_header.find("uint4 mode : 3;"), std::string::npos) << type_header;
    EXPECT_NE(type_header.find("uint4 retry_count : 4;"), std::string::npos) << type_header;
    EXPECT_NE(type_header.find("uint4 payload_class : 8;"), std::string::npos) << type_header;
}

/// Verifies the real analyzer fixture structures are available in their own generated header and can type a function
/// parameter through runtime RPC.
TEST_F(BackendServiceIntegrationTest, AnalyzerFixtureStructuresAreSeededAndAssignable) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    const auto type_files = service().handle("type/file/list", object({}));
    const auto integration_file = std::ranges::find_if(type_files.array(), [](const auto& candidate) {
        return candidate.at("relativePath").string() == "types/test_analyzers_integration.h";
    });
    ASSERT_NE(integration_file, type_files.array().end())
        << "The analyzer fixture type header was not bound to the project";
    EXPECT_TRUE(std::ranges::any_of(integration_file->at("typeIds").array(), [](const auto& type_id) {
        return type_id.string() == "type.packet_control_flags";
    }));

    /// Checks a seeded type's source name, ABI size/alignment, and ordered byte offsets through the RPC descriptor.
    const auto verify_type = [&](std::string_view type_id, std::string_view name, std::int64_t size,
                                 std::int64_t alignment, std::initializer_list<std::int64_t> expected_offsets) {
        const auto detail = service().handle("type/get", object({{"typeId", std::string{type_id}}}));
        EXPECT_EQ(detail.at("name").string(), name);
        EXPECT_EQ(detail.at("size").integer(), size);
        EXPECT_EQ(detail.at("alignment").integer(), alignment);
        ASSERT_EQ(detail.at("fields").array().size(), expected_offsets.size());
        auto expected_offset = expected_offsets.begin();
        for (const auto& field : detail.at("fields").array()) {
            EXPECT_EQ(field.at("offset").integer(), *expected_offset);
            ++expected_offset;
        }
    };
    verify_type("type.integration.engine_config", "EngineConfig", 32, 8, {0, 8, 16, 24});
    verify_type("type.integration.calculator", "Calculator", 1, 1, {});
    verify_type("type.integration.entity", "Entity", 24, 8, {0, 8, 16});
    verify_type("type.integration.vehicle", "Vehicle", 32, 8, {0, 8, 16, 24});
    verify_type("type.integration.ped", "Ped", 32, 8, {0, 8, 16, 24});
    verify_type("type.integration.player", "EnginePlayer", 32, 8, {0, 8, 16, 24, 28});
    verify_type("type.integration.asset", "Asset", 16, 8, {0, 8});
    verify_type("type.integration.texture_asset", "TextureAsset", 24, 8, {0, 8, 16, 20});
    verify_type("type.integration.script_asset", "ScriptAsset", 24, 8, {0, 8, 16});

    const auto entity_pointer = service().handle("type/get", object({{"typeId", "type.integration.entity_pointer"}}));
    EXPECT_EQ(entity_pointer.at("kind").string(), "pointer");
    EXPECT_EQ(entity_pointer.at("targetTypeId").string(), "type.integration.entity");

    const auto source_tree = service().handle("source/tree", object({}));
    const auto source_root = std::filesystem::path(source_tree.at("rootPath").string());
    /// Reads one generated header and returns its complete text so both moved and retained files can be checked.
    const auto read_generated_header = [](const std::filesystem::path& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file)
            throw std::runtime_error("Unable to read generated type header: " + path.string());
        return std::string{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    };
    const auto integration_header = read_generated_header(source_root / "types" / "test_analyzers_integration.h");
    for (const auto type_id :
         {"type.integration.engine_config", "type.integration.calculator", "type.integration.entity",
          "type.integration.vehicle", "type.integration.ped", "type.integration.player", "type.integration.asset",
          "type.integration.texture_asset", "type.integration.script_asset", "type.packet_control_flags"})
        EXPECT_NE(integration_header.find("// <recode-type id=\"" + std::string{type_id} + "\">"), std::string::npos)
            << integration_header;
    const auto player_header = read_generated_header(source_root / "types" / "player.h");
    EXPECT_NE(player_header.find("// <recode-type id=\"type.player\">"), std::string::npos) << player_header;
    EXPECT_EQ(player_header.find("PacketControlFlags"), std::string::npos) << player_header;

    const auto workspace = service().handle("workspace/load", object({}));
    const auto function = std::ranges::find_if(workspace.at("functions").array(), [](const auto& candidate) {
        return candidate.at("name").string() == "update_entity_pointer";
    });
    ASSERT_NE(function, workspace.at("functions").array().end())
        << "The compiled PE is missing its entity pointer fixture function";
    const auto function_id = function->at("id").string();
    const JsonValue::Array parameters{
        object({{"id", "entity"},
                {"name", "entity"},
                {"typeId", "type.integration.entity_pointer"},
                {"ordinal", std::int64_t{0}}}),
        object({{"id", "tick"}, {"name", "tick"}, {"typeId", "type.int4"}, {"ordinal", std::int64_t{1}}}),
    };
    const auto assigned = service().handle("function/prototype/set",
                                           object({{"functionId", function_id},
                                                   {"prototype", object({{"returnTypeId", "type.int4"},
                                                                         {"callingConvention", "unknown"},
                                                                         {"compilerSpecId", "windows"},
                                                                         {"varargs", false},
                                                                         {"noReturn", false},
                                                                         {"inline", false},
                                                                         {"thisCall", false},
                                                                         {"parameters", JsonValue{parameters}}})}}));
    EXPECT_EQ(assigned.at("entityId").string(), function_id);

    const auto updated_tree = service().handle("source/tree", object({}));
    const auto function_header = std::ranges::find_if(updated_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "function-header" && candidate.at("entityId").string() == function_id;
    });
    ASSERT_NE(function_header, updated_tree.at("files").array().end())
        << "The entity pointer function header was not regenerated";
    const auto function_source = read_generated_header(function_header->at("absolutePath").string());
    EXPECT_NE(function_source.find("#include \"types/test_analyzers_integration.h\""), std::string::npos)
        << function_source;
    EXPECT_NE(function_source.find("Entity* entity"), std::string::npos) << function_source;
}

/// Verifies bounded empty-query pages, category totals, keyset continuation, and immutable deletion errors.
TEST_F(BackendServiceIntegrationTest, GlobalSearchReturnsStableEntityCategories) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto listing_entry = first_instruction_entry();
    const auto listing_entry_id = listing_entry.at("id").string();
    const auto listing_address = listing_entry.at("address").string();
    const auto import_search = service().handle(
        "search/global", object({{"query", "GetTickCount"}, {"filter", "functions"}, {"requestId", "rpc-import"}}));
    EXPECT_EQ(import_search.at("requestId").string(), "rpc-import");
    ASSERT_FALSE(import_search.at("results").array().empty());
    EXPECT_EQ(import_search.at("results").array().front().at("category").string(), "import");
    EXPECT_EQ(import_search.at("results").array().front().at("navigation").at("kind").string(), "listing");

    const auto type_search = service().handle(
        "search/global", object({{"query", "Player"}, {"filter", "types"}, {"requestId", "rpc-type"}}));
    ASSERT_FALSE(type_search.at("results").array().empty());
    EXPECT_TRUE(std::ranges::any_of(type_search.at("results").array(), [](const auto& result) {
        return result.at("kind").string() == "types" && result.at("category").string() == "struct" &&
               result.at("name").string() == "Player";
    }));
    const auto& player_result = *std::ranges::find_if(type_search.at("results").array(), [](const auto& result) {
        return result.at("kind").string() == "types" && result.at("name").string() == "Player";
    });
    EXPECT_GT(player_result.at("navigation").at("line").integer(), 0);

    const auto field_search = service().handle(
        "search/global", object({{"query", "health"}, {"filter", "fields"}, {"requestId", "rpc-field"}}));
    ASSERT_FALSE(field_search.at("results").array().empty());
    EXPECT_EQ(field_search.at("results").array().front().at("category").string(), "field");
    // The latest analyzer-promoted `health` field belongs to EnginePlayer, so category ordering must retain its owner.
    EXPECT_EQ(field_search.at("results").array().front().at("parentName").string(), "EnginePlayer");
    EXPECT_EQ(field_search.at("results").array().front().at("navigation").at("kind").string(), "source");
    EXPECT_GT(field_search.at("results").array().front().at("navigation").at("line").integer(), 0);

    const auto bookmark = service().handle("listing/bookmark/create", object({{"entryId", listing_entry_id},
                                                                              {"address", listing_address},
                                                                              {"color", "blue"},
                                                                              {"comment", "Recent marker"}}));
    const auto breakpoint =
        service().handle("listing/breakpoint/set",
                         object({{"entryId", listing_entry_id}, {"address", listing_address}, {"enabled", true}}));
    // This persisted marker maps into later debuggee launches, so scope its cleanup to prevent order-dependent stops.
    ListingBreakpointCleanup breakpoint_cleanup{service(), listing_entry_id, listing_address};
    const auto defaults =
        service().handle("search/global", object({{"query", "   "}, {"filter", "all"}, {"requestId", "rpc-empty"}}));
    EXPECT_EQ(defaults.at("requestId").string(), "rpc-empty");
    const auto& default_results = defaults.at("results").array();
    ASSERT_FALSE(default_results.empty());
    std::set<std::string> result_kinds;
    std::map<std::string, std::size_t> default_group_counts;
    for (const auto& result : default_results) {
        result_kinds.insert(result.at("kind").string());
        ++default_group_counts[result.at("kind").string()];
        EXPECT_GE(result.at("lastModified").integer(), 0);
    }
    for (const auto& [group, count] : default_group_counts) {
        static_cast<void>(group);
        EXPECT_LE(count, 5U);
    }
    std::int64_t counted_results{};
    for (const auto& [group, count] : defaults.at("categoryCounts").object()) {
        static_cast<void>(group);
        counted_results += count.integer();
    }
    EXPECT_EQ(defaults.at("totalCount").integer(), counted_results);
    EXPECT_TRUE(result_kinds.contains("functions"));
    EXPECT_TRUE(result_kinds.contains("types"));
    EXPECT_TRUE(result_kinds.contains("fields"));
    EXPECT_TRUE(result_kinds.contains("bookmarks"));
    EXPECT_TRUE(result_kinds.contains("breakpoints"));
    EXPECT_EQ(default_results.front().at("id").string(), breakpoint.at("id").string());
    for (std::size_t index = 1; index < default_results.size(); ++index)
        EXPECT_GE(default_results[index - 1].at("lastModified").integer(),
                  default_results[index].at("lastModified").integer());
    EXPECT_GT(bookmark.at("lastModified").integer(), 0);

    const auto first_function_page = service().handle("search/global", object({{"query", ""},
                                                                               {"filter", "all"},
                                                                               {"categoryFilter", "all"},
                                                                               {"pageCategory", "functions"},
                                                                               {"limit", std::int64_t{2}},
                                                                               {"requestId", "rpc-page-1"}}));
    ASSERT_EQ(first_function_page.at("results").array().size(), 2U);
    EXPECT_GT(first_function_page.at("categoryCounts").at("functions").integer(), 2);
    const auto& first_page_results = first_function_page.at("results").array();
    const auto& page_cursor = first_page_results.back();
    const auto second_function_page = service().handle(
        "search/global",
        object({{"query", ""},
                {"filter", "all"},
                {"categoryFilter", "all"},
                {"pageCategory", "functions"},
                {"cursor", object({{"lastModified", page_cursor.at("lastModified")}, {"id", page_cursor.at("id")}})},
                {"limit", std::int64_t{2}},
                {"requestId", "rpc-page-2"}}));
    const auto& second_page_results = second_function_page.at("results").array();
    ASSERT_EQ(second_page_results.size(), 2U);
    EXPECT_EQ(second_function_page.at("categoryCounts").at("functions").integer(),
              first_function_page.at("categoryCounts").at("functions").integer());
    EXPECT_NE(second_page_results.front().at("id").string(), page_cursor.at("id").string());
    const auto next_timestamp = second_page_results.front().at("lastModified").integer();
    const auto cursor_timestamp = page_cursor.at("lastModified").integer();
    EXPECT_TRUE(next_timestamp < cursor_timestamp ||
                (next_timestamp == cursor_timestamp &&
                 second_page_results.front().at("id").string() > page_cursor.at("id").string()));
    expect_rpc_error(
        [&] {
            return service().handle(
                "search/global",
                object(
                    {{"query", ""}, {"filter", "all"}, {"limit", std::int64_t{31}}, {"requestId", "rpc-page-limit"}}));
        },
        -32602, "Search page limit must be between 1 and 30");
    expect_rpc_error(
        [&] {
            return service().handle("search/global",
                                    object({{"query", "Player"}, {"filter", "invalid"}, {"requestId", "rpc-invalid"}}));
        },
        -32602, "Unsupported search filter");
    expect_rpc_error(
        [&] { return service().handle("search/delete", object({{"id", "type.player"}, {"kind", "types"}})); }, -32001,
        "cannot be deleted");
}

/// Verifies framed dispatch, request correlation, and source-change notification publication for real mutations.
TEST_F(BackendServiceIntegrationTest, FramedServerCorrelatesMutationAndNotification) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto type_id = "type.rpc.framed";
    const auto request_body = object({{"jsonrpc", "2.0"},
                                      {"id", std::int64_t{71}},
                                      {"method", "type/create"},
                                      {"params", object({{"type", object({{"id", type_id},
                                                                          {"name", "RpcFramed"},
                                                                          {"kind", "struct"},
                                                                          {"size", std::int64_t{1}},
                                                                          {"alignment", std::int64_t{1}}})},
                                                         {"relativePath", "types/rpc-framed.h"}})}});
    const auto body = request_body.stringify();
    std::ostringstream framed;
    framed << "Content-Length: " << body.size() << "\r\n\r\n" << body;
    std::istringstream input{framed.str()};
    std::ostringstream output;
    std::ostringstream diagnostics;
    Transport transport{input, output, diagnostics};
    Server server{transport,
                  [&](std::string_view method, const JsonValue& params) { return service().handle(method, params); }};
    server.set_write_completed_hook([&](std::string_view method, const JsonValue& result) {
        if (method == "type/create")
            server.notify("source/changed", object({{"changedFiles", result.at("changedFiles")},
                                                    {"removedFiles", result.at("removedFiles")},
                                                    {"invalidatedFiles", result.at("invalidatedFiles")},
                                                    {"sourceVersion", result.at("sourceVersion")}}));
    });
    EXPECT_EQ(server.run(), 0);
    const auto output_text = output.str();
    EXPECT_TRUE(output_text.starts_with("Content-Length: "));
    EXPECT_NE(output_text.find("\"id\":71"), std::string::npos);
    EXPECT_NE(output_text.find("\"method\":\"source/changed\""), std::string::npos);
    EXPECT_TRUE(diagnostics.str().empty());
}

/// Verifies the production backend executable, exact frame lengths, response IDs, and stderr/stdout separation.
TEST_F(BackendServiceIntegrationTest, ProductionBackendFramesRequests) {
    const auto process_root = project_root_ / "rpc-process-project";
    const auto input_path = process_root / "rpc-process-input.txt";
    const auto output_path = process_root / "rpc-process-output.txt";
    const auto diagnostics_path = process_root / "rpc-process-diagnostics.txt";
    std::error_code error;
    std::filesystem::remove_all(process_root, error);
    std::filesystem::create_directories(process_root, error);
    ASSERT_FALSE(error) << "Unable to create process project root: " << error.message();
    std::filesystem::remove(input_path, error);
    std::filesystem::remove(output_path, error);
    std::filesystem::remove(diagnostics_path, error);

    std::ostringstream input;
    const auto append_request = [&](std::int64_t id, std::string_view method, JsonValue params) {
        const auto body =
            object({{"jsonrpc", "2.0"}, {"id", id}, {"method", std::string(method)}, {"params", std::move(params)}})
                .stringify();
        input << "Content-Length: " << body.size() << "\r\n\r\n" << body;
    };
    // ProductionBackend dispatches frames concurrently, so pipelined requests must not depend on order.
    append_request(1, "workspace/load", object({}));
    append_request(2, "analysis/catalog", object({}));
    append_request(3, "missing/method", object({}));
    {
        std::ofstream input_file(input_path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(input_file) << "Unable to create process input: " << input_path;
        input_file << input.str();
    }
    const auto process_command = shell_path(std::filesystem::path(RECODE_RUNTIME_RPC_BACKEND_PATH)) + " < " +
                                 shell_path(input_path) + " > " + shell_path(output_path) + " 2> " +
                                 shell_path(diagnostics_path);
    const auto command = "cmd.exe /d /s /c " + shell_path(process_command);
    ASSERT_EQ(std::system(command.c_str()), 0) << "Process command: " << command;
    std::ifstream output_file(output_path, std::ios::binary);
    ASSERT_TRUE(output_file) << "Unable to read process output: " << output_path;
    std::ostringstream output;
    output << output_file.rdbuf();
    std::ifstream diagnostics_file(diagnostics_path, std::ios::binary);
    ASSERT_TRUE(diagnostics_file) << "Unable to read process diagnostics: " << diagnostics_path;
    std::ostringstream diagnostics;
    diagnostics << diagnostics_file.rdbuf();
    const auto messages = parse_framed_output(output.str());
    ASSERT_GE(messages.size(), 3U);
    const auto response_for = [&](std::int64_t id) {
        return std::ranges::find_if(messages, [&](const auto& message) {
            const auto message_id = message.find("id");
            return message_id != nullptr && message_id->integer() == id;
        });
    };
    const auto workspace_response = response_for(1);
    const auto catalog_response = response_for(2);
    const auto error_response = response_for(3);
    ASSERT_NE(workspace_response, messages.end());
    ASSERT_NE(catalog_response, messages.end());
    ASSERT_NE(error_response, messages.end());
    ASSERT_TRUE(workspace_response->find("result") != nullptr) << workspace_response->stringify();
    EXPECT_TRUE(workspace_response->at("result").is_object());
    EXPECT_EQ(workspace_response->at("result").at("image").at("imageId").string(), "no-image");
    ASSERT_TRUE(catalog_response->find("result") != nullptr) << catalog_response->stringify();
    ASSERT_TRUE(catalog_response->at("result").is_array());
    EXPECT_GE(catalog_response->at("result").array().size(), 2U);
    ASSERT_TRUE(error_response->find("error") != nullptr) << error_response->stringify();
    EXPECT_TRUE(error_response->at("error").is_object());
    EXPECT_EQ(error_response->at("error").at("code").integer(), -32601);
    EXPECT_TRUE(diagnostics.str().empty());
    output_file.close();
    diagnostics_file.close();

    std::filesystem::remove(input_path, error);
    std::filesystem::remove(output_path, error);
    std::filesystem::remove(diagnostics_path, error);
    std::filesystem::remove_all(process_root, error);
    ASSERT_FALSE(error) << "Unable to clean production process fixture: " << error.message();
}

/// Verifies the runtime-patch debuggee returns its untouched baseline value before any library is injected.
TEST_F(BackendServiceIntegrationTest, RuntimePatchDebuggeeReturnsBaselineValue) {
#if !defined(_WIN32)
    GTEST_SKIP() << "The runtime-patch process fixture requires Windows";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_PATCH_DEBUGGEE_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    ScopedRuntimePatchProcess process;
    std::wstring command_line = L"\"" + executable.native() + L"\"";
    std::vector<wchar_t> mutable_command(command_line.begin(), command_line.end());
    mutable_command.push_back(L'\0');
    ASSERT_NE(CreateProcessW(executable.c_str(), mutable_command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr,
                             &startup, process.put()),
              FALSE)
        << "CreateProcessW failed with Win32 error " << GetLastError();
    ASSERT_EQ(WaitForSingleObject(process.get().hProcess, 10'000U), WAIT_OBJECT_0);

    DWORD exit_code{};
    ASSERT_NE(GetExitCodeProcess(process.get().hProcess, &exit_code), FALSE)
        << "GetExitCodeProcess failed with Win32 error " << GetLastError();
    EXPECT_EQ(exit_code, 10U);
#endif
}

/// Verifies launched-process stdout reaches clients through the typed debugger RPC event contract.
TEST_F(BackendServiceIntegrationTest, DebuggerForwardsLaunchedProcessStdoutThroughSessionEvents) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Launched-process output capture requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_RPC_DEBUGGER_FIXTURE_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;

    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto launched = backend.handle(
        "debug/launch", object({{"program", executable.string()}, {"operationTimeoutMs", std::int64_t{10'000}}}));
    const auto session_id = launched.at("session").at("sessionId").string();
    cleanup.track(session_id);

    const auto continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
    ASSERT_TRUE(continued.at("running").boolean()) << continued.stringify();
    const auto output =
        wait_for_debuggee_output(backend, session_id, "stdout", "DEBUGGER_READY", std::chrono::seconds{10});
    ASSERT_TRUE(output.has_value()) << "debugger_debuggee.exe stdout did not arrive in debug/session/events";
    EXPECT_EQ(output->at("kind").string(), "processOutput");
    EXPECT_EQ(output->at("stream").string(), "stdout");
    EXPECT_NE(output->at("text").string().find("DEBUGGER_READY"), std::string::npos);
#endif
}

/// Verifies a failed RPC library load returns a structured error and the same session accepts an explicit retry.
TEST_F(BackendServiceIntegrationTest, RuntimePatchRpcFailureCanBeRetriedWithAnExplicitInitializer) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Runtime patch loading requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_PATCH_DEBUGGEE_PATH};
    const std::filesystem::path library{RECODE_RUNTIME_PATCH_DLL_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;
    ASSERT_TRUE(std::filesystem::is_regular_file(library)) << library;

    const auto suffix = std::to_string(GetCurrentProcessId()) + "_" + std::to_string(GetTickCount64());
    const auto ready_name = "Local\\ReCodePatchRetryReady_" + suffix;
    const auto release_name = "Local\\ReCodePatchRetryRelease_" + suffix;
    const std::wstring wide_ready_name{ready_name.begin(), ready_name.end()};
    const std::wstring wide_release_name{release_name.begin(), release_name.end()};
    ScopedRuntimePatchHandle ready_event{CreateEventW(nullptr, TRUE, FALSE, wide_ready_name.c_str())};
    ScopedRuntimePatchHandle release_event{CreateEventW(nullptr, TRUE, FALSE, wide_release_name.c_str())};
    ASSERT_NE(ready_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();
    ASSERT_NE(release_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();

    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto launched =
        backend.handle("debug/launch", object({{"program", executable.string()},
                                               {"arguments", strings({"--wait", ready_name, release_name})},
                                               {"operationTimeoutMs", std::int64_t{30'000}}}));
    const auto session_id = launched.at("session").at("sessionId").string();
    cleanup.track(session_id);
    const auto missing = library.parent_path() / "missing-runtime-patch.dll";
    expect_rpc_error(
        [&] {
            return backend.handle("debug/session/library/load",
                                  object({{"sessionId", session_id}, {"libraryPath", missing.string()}}));
        },
        -32001, "Runtime library file was not found");

    // A launch without an injected patch returns at the initial debugger stop, so resume it to reach the fixture
    // barrier.
    const auto resumed = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
    ASSERT_TRUE(resumed.at("running").boolean());

    ASSERT_EQ(WaitForSingleObject(ready_event.get(), 5'000U), WAIT_OBJECT_0)
        << "The retry fixture did not reach its release barrier";
    const auto paused = backend.handle("debug/session/pause", object({{"sessionId", session_id}}));
    EXPECT_TRUE(paused.is_object());
    const auto loaded =
        backend.handle("debug/session/library/load", object({{"sessionId", session_id},
                                                             {"libraryPath", library.string()},
                                                             {"initializerSymbol", "ReCodePatchInitialize"}}));
    EXPECT_EQ(loaded.at("sessionId").string(), session_id);
    EXPECT_TRUE(loaded.at("initialized").boolean());
    EXPECT_EQ(loaded.at("initializerStatus").integer(), 1);

    ASSERT_NE(SetEvent(release_event.get()), FALSE) << "SetEvent failed with Win32 error " << GetLastError();
    const auto continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
    ASSERT_TRUE(continued.at("running").boolean());
    const auto exited = wait_for_runtime_patch_exit(backend, session_id, std::chrono::seconds{15});
    ASSERT_TRUE(exited.has_value()) << "The retried runtime-patch fixture did not report process exit";
    EXPECT_EQ(exited->at("exitCode").integer(), 42);
#endif
}

/// Holds the fixture before its patched call while launch injection initializes, then verifies idempotence and result.
TEST_F(BackendServiceIntegrationTest, RuntimePatchLoadsBeforeLaunchedTargetCallsPatchedFunction) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Runtime patch injection requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_PATCH_DEBUGGEE_PATH};
    const std::filesystem::path library{RECODE_RUNTIME_PATCH_DLL_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;
    ASSERT_TRUE(std::filesystem::is_regular_file(library)) << library;

    const auto suffix = std::to_string(GetCurrentProcessId()) + "_" + std::to_string(GetTickCount64());
    const auto ready_name = "Local\\ReCodePatchLaunchReady_" + suffix;
    const auto release_name = "Local\\ReCodePatchLaunchRelease_" + suffix;
    const std::wstring wide_ready_name{ready_name.begin(), ready_name.end()};
    const std::wstring wide_release_name{release_name.begin(), release_name.end()};
    ScopedRuntimePatchHandle ready_event{CreateEventW(nullptr, TRUE, FALSE, wide_ready_name.c_str())};
    ScopedRuntimePatchHandle release_event{CreateEventW(nullptr, TRUE, FALSE, wide_release_name.c_str())};
    ASSERT_NE(ready_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();
    ASSERT_NE(release_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();

    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto launched =
        backend.handle("debug/launch", object({{"program", executable.string()},
                                               {"arguments", strings({"--wait", ready_name, release_name})},
                                               {"runtimePatchPath", library.string()},
                                               {"operationTimeoutMs", std::int64_t{30'000}}}));
    const auto session_id = launched.at("session").at("sessionId").string();
    cleanup.track(session_id);
    const auto& load_result = launched.at("runtimeLibrary");
    EXPECT_EQ(load_result.at("sessionId").string(), session_id);
    EXPECT_EQ(load_result.at("processId").string(), launched.at("process").at("id").string());
    EXPECT_FALSE(load_result.at("alreadyLoaded").boolean());
    EXPECT_TRUE(load_result.at("initialized").boolean());
    EXPECT_EQ(load_result.at("initializerStatus").integer(), 1);
    EXPECT_FALSE(load_result.at("moduleBase").string().empty());

    // Exercise idempotent initialization while the PE entry-point thread is still held at the launch stop.
    const auto repeated = backend.handle("debug/session/library/load",
                                         object({{"sessionId", session_id}, {"libraryPath", library.string()}}));
    EXPECT_EQ(repeated.at("sessionId").string(), session_id);
    EXPECT_TRUE(repeated.at("alreadyLoaded").boolean());
    EXPECT_TRUE(repeated.at("initialized").boolean());
    EXPECT_EQ(repeated.at("initializerStatus").integer(), 2);

    // Runtime-library injection completes at an internal debugger stop; resume the target so its entry point can
    // reach the fixture barrier before the test inspects the live process.
    const auto launch_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto launch_state_name = launch_state.at("session").at("state").string();
    ASSERT_TRUE(launch_state_name == "stopped" || launch_state_name == "running") << launch_state.stringify();
    if (launch_state_name == "stopped") {
        const auto launch_continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
        ASSERT_TRUE(launch_continued.at("running").boolean());
    }
    ASSERT_EQ(WaitForSingleObject(ready_event.get(), 5'000U), WAIT_OBJECT_0)
        << "The patched launch fixture did not reach its release barrier";

    ASSERT_NE(SetEvent(release_event.get()), FALSE) << "SetEvent failed with Win32 error " << GetLastError();
    const auto exited = wait_for_runtime_patch_exit(backend, session_id, std::chrono::seconds{15});
    ASSERT_TRUE(exited.has_value()) << "The patched launch fixture did not report process exit";
    EXPECT_EQ(exited->at("exitCode").integer(), 42);
#endif
}

/// Verifies PDB source lookup, mixed EXE/DLL frames, scoped values, evaluation, and source stepping through the hook.
TEST_F(BackendServiceIntegrationTest, RuntimePatchPdbDebuggingCrossesTheInjectedModuleBoundary) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Native PDB debugger coverage requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_PATCH_DEBUGGEE_PATH};
    const std::filesystem::path library{RECODE_RUNTIME_PATCH_DLL_PATH};
    const std::filesystem::path executable_source{RECODE_RUNTIME_PATCH_DEBUGGEE_SOURCE_PATH};
    const std::filesystem::path library_source{RECODE_RUNTIME_PATCH_DLL_SOURCE_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;
    ASSERT_TRUE(std::filesystem::is_regular_file(library)) << library;
    ASSERT_TRUE(std::filesystem::is_regular_file(executable_source)) << executable_source;
    ASSERT_TRUE(std::filesystem::is_regular_file(library_source)) << library_source;

    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto launched = backend.handle("debug/launch", object({{"program", executable.string()},
                                                                 {"runtimePatchPath", library.string()},
                                                                 {"operationTimeoutMs", std::int64_t{30'000}}}));
    const auto session_id = launched.at("session").at("sessionId").string();
    cleanup.track(session_id);
    ASSERT_TRUE(launched.at("runtimeLibrary").at("initialized").boolean()) << launched.stringify();

    const auto modules = backend.handle("debug/session/modules", object({{"sessionId", session_id}}));
    const auto patch_module = std::ranges::find_if(modules.array(), [](const JsonValue& module) {
        return std::filesystem::path{module.at("path").string()}.filename() == "recode_runtime_patch_test_dll.dll";
    });
    ASSERT_NE(patch_module, modules.array().end()) << modules.stringify();
    const auto startup_events = backend.handle("debug/session/events", object({{"sessionId", session_id}}));
    EXPECT_TRUE(std::ranges::any_of(startup_events.array(),
                                    [&](const JsonValue& event) {
                                        const auto* module = event.find("module");
                                        return event.at("kind").string() == "moduleLoaded" && module != nullptr &&
                                               std::filesystem::path{module->at("path").string()}.filename() ==
                                                   "recode_runtime_patch_test_dll.dll";
                                    }))
        << "The injected DLL must participate in the live module lifecycle stream: " << startup_events.stringify();
    const auto dll_line = source_line_containing(library_source, "const int original_value =");
    // The second statement is past the target prologue and aggregate initialization, making its PDB scope stable.
    const auto exe_line = source_line_containing(executable_source, "volatile int result =");
    const auto dll_locations =
        backend.handle("debug/session/source/resolve", object({{"sessionId", session_id},
                                                               {"path", library_source.string()},
                                                               {"line", static_cast<std::int64_t>(dll_line)},
                                                               {"moduleBase", patch_module->at("base")}}));
    ASSERT_FALSE(dll_locations.array().empty())
        << "The patch DLL PDB did not resolve " << library_source << ':' << dll_line;
    EXPECT_EQ(native_windows_path(dll_locations.array().front().at("modulePath").string()),
              native_windows_path(library.string()));

    const auto absent_source = backend.handle(
        "debug/session/source/resolve",
        object({{"sessionId", session_id}, {"path", "missing/recode_fixture.cpp"}, {"line", std::int64_t{1}}}));
    EXPECT_TRUE(absent_source.array().empty())
        << "Unloaded or unavailable PDB source should remain pending instead of becoming a false location";

    JsonValue::Array dll_breakpoints;
    std::vector<std::string> dll_addresses;
    for (const auto& address : dll_locations.array()) {
        const auto instruction = address.at("instruction").string();
        dll_addresses.push_back(instruction);
        dll_breakpoints.push_back(object({{"address", instruction}, {"oneShot", false}}));
    }
    const auto installed =
        backend.handle("debug/session/breakpoints/set", object({{"sessionId", session_id},
                                                                {"groupId", "native-pdb:runtime-patch-dll"},
                                                                {"breakpoints", std::move(dll_breakpoints)}}));
    ASSERT_EQ(installed.array().size(), dll_addresses.size());
    ASSERT_TRUE(std::ranges::any_of(installed.array(), [](const JsonValue& breakpoint) {
        return breakpoint.at("verified").boolean();
    })) << installed.stringify();

    const auto exe_locations =
        backend.handle("debug/session/source/resolve", object({{"sessionId", session_id},
                                                               {"path", executable_source.string()},
                                                               {"line", static_cast<std::int64_t>(exe_line)}}));
    ASSERT_FALSE(exe_locations.array().empty())
        << "The executable PDB did not resolve " << executable_source << ':' << exe_line;
    JsonValue::Array exe_breakpoints;
    std::vector<std::string> exe_addresses;
    for (const auto& address : exe_locations.array()) {
        const auto instruction = address.at("instruction").string();
        exe_addresses.push_back(instruction);
        exe_breakpoints.push_back(object({{"address", instruction}, {"oneShot", false}}));
    }
    const auto exe_installed =
        backend.handle("debug/session/breakpoints/set", object({{"sessionId", session_id},
                                                                {"groupId", "native-pdb:runtime-patch-exe"},
                                                                {"breakpoints", std::move(exe_breakpoints)}}));
    ASSERT_EQ(exe_installed.array().size(), exe_addresses.size());
    ASSERT_TRUE(std::ranges::any_of(exe_installed.array(), [](const JsonValue& breakpoint) {
        return breakpoint.at("verified").boolean();
    })) << exe_installed.stringify();
    const auto symbolized_modules = backend.handle("debug/session/modules", object({{"sessionId", session_id}}));
    EXPECT_TRUE(std::ranges::all_of(symbolized_modules.array(),
                                    [&](const JsonValue& module) {
                                        const auto image_name =
                                            std::filesystem::path{module.at("path").string()}.filename();
                                        return (image_name == "recode_runtime_patch_test_dll.dll" ||
                                                image_name == "recode_runtime_patch_debuggee.exe")
                                                   ? module.at("symbolsLoaded").boolean()
                                                   : true;
                                    }))
        << "Resolving source lines must refresh the loaded EXE and DLL PDB state: " << symbolized_modules.stringify();

    const auto continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
    ASSERT_TRUE(continued.at("running").boolean()) << continued.stringify();
    std::optional<JsonValue> stopped;
    for (const auto& instruction : dll_addresses) {
        stopped = wait_for_debugger_instruction(backend, session_id, instruction, std::chrono::seconds{10});
        if (stopped)
            break;
    }
    ASSERT_TRUE(stopped.has_value()) << "The DbgEng source breakpoint in the injected DLL was not reached";

    const auto thread_id = stopped->at("currentThreadId").string();
    const auto frames =
        backend.handle("debug/session/stackTrace", object({{"sessionId", session_id}, {"threadId", thread_id}}));
    const auto dll_frame = std::ranges::find_if(frames.array(), [](const JsonValue& frame) {
        return frame.at("function").string().find("runtime_patch_replacement") != std::string::npos;
    });
    ASSERT_NE(dll_frame, frames.array().end()) << frames.stringify();
    EXPECT_EQ(dll_frame->at("nativeSource").at("provider").string(), "pdb");
    EXPECT_EQ(native_windows_path(dll_frame->at("nativeSource").at("path").string()),
              native_windows_path(library_source.string()));
    const auto exe_caller = std::ranges::find_if(frames.array(), [](const JsonValue& frame) {
        return frame.at("function").string().find("wmain") != std::string::npos;
    });
    ASSERT_NE(exe_caller, frames.array().end())
        << "The native stack must preserve the EXE caller below the injected DLL frame: " << frames.stringify();
    EXPECT_EQ(exe_caller->at("nativeSource").at("provider").string(), "pdb");

    const auto dll_level = static_cast<std::int64_t>(dll_frame->at("level").integer());
    const auto arguments = backend.handle(
        "debug/session/frame/variables",
        object(
            {{"sessionId", session_id}, {"threadId", thread_id}, {"frameLevel", dll_level}, {"scope", "arguments"}}));
    const auto seed_argument = std::ranges::find_if(
        arguments.array(), [](const JsonValue& variable) { return variable.at("name").string() == "seed"; });
    ASSERT_NE(seed_argument, arguments.array().end()) << arguments.stringify();
    EXPECT_EQ(seed_argument->at("value").string(), "0n1");
    const auto locals = backend.handle(
        "debug/session/frame/variables",
        object({{"sessionId", session_id}, {"threadId", thread_id}, {"frameLevel", dll_level}, {"scope", "locals"}}));
    const auto bias = std::ranges::find_if(
        locals.array(), [](const JsonValue& variable) { return variable.at("name").string() == "patch_bias"; });
    ASSERT_NE(bias, locals.array().end()) << locals.stringify();
    EXPECT_EQ(bias->at("value").string(), "0n32");
    EXPECT_EQ(bias->at("type").string(), "int");
    const auto evaluated = backend.handle("debug/session/frame/evaluate", object({{"sessionId", session_id},
                                                                                  {"threadId", thread_id},
                                                                                  {"frameLevel", dll_level},
                                                                                  {"expression", "patch_bias"}}));
    EXPECT_EQ(evaluated.at("value").string(), "0n32");

    const auto source_step = backend.handle(
        "debug/session/step", object({{"sessionId", session_id}, {"action", "into"}, {"sourceLevel", true}}));
    EXPECT_TRUE(source_step.at("kind").string() == "stepComplete" || source_step.at("kind").string() == "breakpoint")
        << source_step.stringify();
    auto stepped_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    auto stepped_frames =
        backend.handle("debug/session/stackTrace",
                       object({{"sessionId", session_id}, {"threadId", stepped_state.at("currentThreadId")}}));
    const auto find_target_frame = [&] {
        return std::ranges::find_if(stepped_frames.array(), [](const JsonValue& frame) {
            return frame.at("function").string().find("RuntimePatchTarget") != std::string::npos;
        });
    };
    const auto is_executable_source_stop = [&] {
        const auto instruction = stepped_state.at("instructionPointer").string();
        return std::ranges::find(exe_addresses, instruction) != exe_addresses.end();
    };
    auto target_frame = find_target_frame();
    // A source step can first land in MinHook's executable trampoline; keep stepping the same selected frame until
    // DbgEng reaches the original function's PDB record or the bounded transition budget is exhausted.
    for (std::size_t attempt = 0; attempt < 8U && !is_executable_source_stop(); ++attempt) {
        const auto trampoline_step = backend.handle(
            "debug/session/step", object({{"sessionId", session_id}, {"action", "into"}, {"sourceLevel", true}}));
        EXPECT_TRUE(trampoline_step.at("kind").string() == "stepComplete" ||
                    trampoline_step.at("kind").string() == "breakpoint")
            << trampoline_step.stringify();
        stepped_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
        stepped_frames =
            backend.handle("debug/session/stackTrace",
                           object({{"sessionId", session_id}, {"threadId", stepped_state.at("currentThreadId")}}));
        target_frame = find_target_frame();
    }
    ASSERT_TRUE(is_executable_source_stop())
        << "Source Step Into must reach the EXE PDB breakpoint through the MinHook trampoline: "
        << stepped_state.stringify() << "\n"
        << stepped_frames.stringify();
    ASSERT_NE(target_frame, stepped_frames.array().end())
        << "Source Step Into must cross the MinHook trampoline into the original EXE source: "
        << stepped_frames.stringify();
    EXPECT_EQ(native_windows_path(target_frame->at("nativeSource").at("path").string()),
              native_windows_path(executable_source.string()));
    const auto target_level = static_cast<std::int64_t>(target_frame->at("level").integer());
    const auto target_arguments =
        backend.handle("debug/session/frame/variables", object({{"sessionId", session_id},
                                                                {"threadId", stepped_state.at("currentThreadId")},
                                                                {"frameLevel", target_level},
                                                                {"scope", "arguments"}}));
    EXPECT_TRUE(std::ranges::any_of(target_arguments.array(), [](const JsonValue& variable) {
        return variable.at("name").string() == "seed" && variable.at("value").string() == "0n1";
    })) << target_arguments.stringify();

    const auto next_source_step = backend.handle(
        "debug/session/step", object({{"sessionId", session_id}, {"action", "over"}, {"sourceLevel", true}}));
    EXPECT_EQ(next_source_step.at("kind").string(), "stepComplete") << next_source_step.stringify();
    const auto next_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto target_locals =
        backend.handle("debug/session/frame/variables", object({{"sessionId", session_id},
                                                                {"threadId", next_state.at("currentThreadId")},
                                                                {"frameLevel", target_level},
                                                                {"scope", "locals"}}));
    const auto details = std::ranges::find_if(
        target_locals.array(), [](const JsonValue& variable) { return variable.at("name").string() == "details"; });
    ASSERT_NE(details, target_locals.array().end()) << target_locals.stringify();
    // DbgEng reports a type-derived estimate until the symbol is expanded; the child RPC below checks exact members.
    EXPECT_GE(details->at("childCount").integer(), 2);
    const auto children =
        backend.handle("debug/session/frame/variables", object({{"sessionId", session_id},
                                                                {"threadId", next_state.at("currentThreadId")},
                                                                {"frameLevel", target_level},
                                                                {"scope", "children"},
                                                                {"expression", "details"}}));
    EXPECT_TRUE(std::ranges::any_of(children.array(), [](const JsonValue& variable) {
        return variable.at("name").string().find("input") != std::string::npos &&
               variable.at("value").string() == "0n1";
    })) << children.stringify();
    EXPECT_TRUE(std::ranges::any_of(children.array(), [](const JsonValue& variable) {
        return variable.at("name").string().find("increment") != std::string::npos &&
               variable.at("value").string() == "0n9";
    })) << children.stringify();
    const auto nested_expression =
        backend.handle("debug/session/frame/evaluate", object({{"sessionId", session_id},
                                                               {"threadId", next_state.at("currentThreadId")},
                                                               {"frameLevel", target_level},
                                                               {"expression", "details.input + details.increment"}}));
    EXPECT_EQ(nested_expression.at("value").string(), "0n10");

    const auto stepped_out =
        backend.handle("debug/session/step", object({{"sessionId", session_id}, {"action", "out"}}));
    EXPECT_EQ(stepped_out.at("kind").string(), "stepComplete") << stepped_out.stringify();
    const auto returned_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto returned_frames =
        backend.handle("debug/session/stackTrace",
                       object({{"sessionId", session_id}, {"threadId", returned_state.at("currentThreadId")}}));
    EXPECT_TRUE(std::ranges::any_of(returned_frames.array(),
                                    [](const JsonValue& frame) {
                                        return frame.at("function").string().find("runtime_patch_replacement") !=
                                                   std::string::npos &&
                                               frame.find("nativeSource") != nullptr;
                                    }))
        << "Step Out from the original EXE must return to the injected DLL replacement: "
        << returned_frames.stringify();
    const auto dll_step_over = backend.handle(
        "debug/session/step", object({{"sessionId", session_id}, {"action", "over"}, {"sourceLevel", true}}));
    EXPECT_EQ(dll_step_over.at("kind").string(), "stepComplete") << dll_step_over.stringify();
    const auto after_dll_step = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto after_dll_frames =
        backend.handle("debug/session/stackTrace",
                       object({{"sessionId", session_id}, {"threadId", after_dll_step.at("currentThreadId")}}));
    const auto active_dll_frame = std::ranges::find_if(after_dll_frames.array(), [](const JsonValue& frame) {
        return frame.at("function").string().find("runtime_patch_replacement") != std::string::npos;
    });
    ASSERT_NE(active_dll_frame, after_dll_frames.array().end()) << after_dll_frames.stringify();
    EXPECT_EQ(active_dll_frame->at("nativeSource").at("provider").string(), "pdb");
    const auto dll_stepped_out =
        backend.handle("debug/session/step", object({{"sessionId", session_id}, {"action", "out"}}));
    EXPECT_EQ(dll_stepped_out.at("kind").string(), "stepComplete") << dll_stepped_out.stringify();
    const auto exe_return_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto exe_return_frames =
        backend.handle("debug/session/stackTrace",
                       object({{"sessionId", session_id}, {"threadId", exe_return_state.at("currentThreadId")}}));
    EXPECT_TRUE(std::ranges::any_of(exe_return_frames.array(),
                                    [](const JsonValue& frame) {
                                        return frame.at("function").string().find("wmain") != std::string::npos &&
                                               frame.find("nativeSource") != nullptr;
                                    }))
        << "Step Out from the injected DLL must return to the executable caller: " << exe_return_frames.stringify();
#endif
}

/// Verifies launch-time auto-injection hooks the real analyzer fixture and writes the replacement's marker file.
TEST_F(BackendServiceIntegrationTest, RuntimePatchLaunchInjectsAnalyzerHookAndWritesMarker) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Runtime patch injection requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_RPC_FIXTURE_PATH};
    const std::filesystem::path library{RECODE_RUNTIME_PATCH_ANALYZER_DLL_PATH};
    const auto minhook_runtime = library.parent_path() / "minhook.x64d.dll";
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;
    ASSERT_TRUE(std::filesystem::is_regular_file(library)) << library;
    ASSERT_TRUE(std::filesystem::is_regular_file(minhook_runtime)) << minhook_runtime;

    // The PE fixture lives in a dedicated fixtures folder, so stage MinHook beside it for Windows import resolution.
    std::error_code copy_error;
    const auto fixture_minhook = executable.parent_path() / minhook_runtime.filename();
    std::filesystem::copy_file(minhook_runtime, fixture_minhook, std::filesystem::copy_options::overwrite_existing,
                               copy_error);
    ASSERT_FALSE(copy_error) << "Unable to stage the patch DLL's MinHook dependency: " << copy_error.message();

    const auto suffix = std::to_string(GetCurrentProcessId()) + "_" + std::to_string(GetTickCount64());
    ScopedRuntimePatchDirectory output_directory{std::filesystem::temp_directory_path() /
                                                 ("recode-runtime-patch-analyzer-" + suffix)};
    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto launched = backend.handle("debug/launch", object({{"program", executable.string()},
                                                                 {"workingDirectory", output_directory.path().string()},
                                                                 {"runtimePatchPath", library.string()},
                                                                 {"operationTimeoutMs", std::int64_t{30'000}}}));
    const auto session_id = launched.at("session").at("sessionId").string();
    cleanup.track(session_id);
    ASSERT_NE(launched.find("runtimeLibrary"), nullptr);
    const auto& loaded = launched.at("runtimeLibrary");
    EXPECT_EQ(loaded.at("sessionId").string(), session_id);
    EXPECT_EQ(loaded.at("processId").string(), launched.at("process").at("id").string());
    EXPECT_FALSE(loaded.at("alreadyLoaded").boolean());
    EXPECT_TRUE(loaded.at("initialized").boolean());
    EXPECT_EQ(loaded.at("initializerStatus").integer(), 1);
    EXPECT_FALSE(loaded.at("moduleBase").string().empty());

    // Launch injection leaves the debuggee stopped after initialization, so continue only when it has not exited.
    const auto state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
    const auto state_name = state.at("session").at("state").string();
    ASSERT_TRUE(state_name == "stopped" || state_name == "running" || state_name == "exited") << state.stringify();
    if (state_name == "stopped") {
        const auto continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
        ASSERT_TRUE(continued.at("running").boolean());
    }
    const auto marker_path = output_directory.path() / "ReCodeRuntimePatch_filler_engine_a.txt";
    if (!wait_for_runtime_patch_marker(marker_path, std::chrono::seconds{30})) {
        // Preserve the final debugger state and queued native events so suite-only launch failures are diagnosable.
        const auto final_state = backend.handle("debug/session/state", object({{"sessionId", session_id}}));
        const auto final_events = backend.handle("debug/session/events", object({{"sessionId", session_id}}));
        ADD_FAILURE() << "The replacement did not create its marker file: " << marker_path
                      << "; final debugger state: " << final_state.stringify()
                      << "; retained events: " << final_events.stringify();
        return;
    }
    std::ifstream marker_file(marker_path, std::ios::binary);
    ASSERT_TRUE(marker_file) << "Unable to open the hook marker file: " << marker_path;
    std::ostringstream marker_text;
    marker_text << marker_file.rdbuf();
    EXPECT_EQ(marker_text.str(), "hello world\r\n");
#endif
}

/// Verifies attach injection lets an existing waiter release its loader lock and return through the installed hook.
TEST_F(BackendServiceIntegrationTest, RuntimePatchLoadsIntoAnAttachedTarget) {
#if !defined(_WIN32)
    GTEST_SKIP() << "Runtime patch injection requires the Windows DbgEng adapter";
#else
    const std::filesystem::path executable{RECODE_RUNTIME_PATCH_DEBUGGEE_PATH};
    const std::filesystem::path library{RECODE_RUNTIME_PATCH_DLL_PATH};
    ASSERT_TRUE(std::filesystem::is_regular_file(executable)) << executable;
    ASSERT_TRUE(std::filesystem::is_regular_file(library)) << library;

    const auto suffix = std::to_wstring(GetCurrentProcessId()) + L"_" + std::to_wstring(GetTickCount64());
    const auto ready_name = L"Local\\ReCodePatchReady_" + suffix;
    const auto release_name = L"Local\\ReCodePatchRelease_" + suffix;
    ScopedRuntimePatchHandle ready_event{CreateEventW(nullptr, TRUE, FALSE, ready_name.c_str())};
    ScopedRuntimePatchHandle release_event{CreateEventW(nullptr, TRUE, FALSE, release_name.c_str())};
    ASSERT_NE(ready_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();
    ASSERT_NE(release_event.get(), nullptr) << "CreateEventW failed with Win32 error " << GetLastError();

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    ScopedRuntimePatchProcess process;
    std::wstring command_line =
        L"\"" + executable.native() + L"\" --wait \"" + ready_name + L"\" \"" + release_name + L"\"";
    std::vector<wchar_t> mutable_command(command_line.begin(), command_line.end());
    mutable_command.push_back(L'\0');
    ASSERT_NE(CreateProcessW(executable.c_str(), mutable_command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr,
                             &startup, process.put()),
              FALSE)
        << "CreateProcessW failed with Win32 error " << GetLastError();
    ASSERT_EQ(WaitForSingleObject(ready_event.get(), 10'000U), WAIT_OBJECT_0)
        << "The attach fixture did not reach its release barrier";

    auto& backend = service();
    DebugSessionCleanup cleanup{backend};
    const auto attached =
        backend.handle("debug/attach", object({{"processId", std::to_string(process.get().dwProcessId)},
                                               {"runtimePatchPath", library.string()},
                                               {"operationTimeoutMs", std::int64_t{30'000}}}));
    const auto session_id = attached.at("session").at("sessionId").string();
    cleanup.track(session_id, "detach");
    const auto& load_result = attached.at("runtimeLibrary");
    EXPECT_EQ(load_result.at("sessionId").string(), session_id);
    EXPECT_EQ(load_result.at("processId").string(), std::to_string(process.get().dwProcessId));
    EXPECT_FALSE(load_result.at("alreadyLoaded").boolean());
    EXPECT_TRUE(load_result.at("initialized").boolean());
    EXPECT_EQ(load_result.at("initializerStatus").integer(), 1);

    ASSERT_NE(SetEvent(release_event.get()), FALSE) << "SetEvent failed with Win32 error " << GetLastError();
    const auto continued = backend.handle("debug/session/continue", object({{"sessionId", session_id}}));
    ASSERT_TRUE(continued.at("running").boolean());
    const auto exited = wait_for_runtime_patch_exit(backend, session_id, std::chrono::seconds{15});
    ASSERT_TRUE(exited.has_value()) << "The patched attach fixture did not report process exit";
    EXPECT_EQ(exited->at("exitCode").integer(), 42);
    const auto closed =
        backend.handle("debug/session/close", object({{"sessionId", session_id}, {"action", "detach"}}));
    EXPECT_TRUE(closed.at("closed").boolean());
    ASSERT_EQ(WaitForSingleObject(process.get().hProcess, 5'000U), WAIT_OBJECT_0);

    DWORD exit_code{};
    ASSERT_NE(GetExitCodeProcess(process.get().hProcess, &exit_code), FALSE)
        << "GetExitCodeProcess failed with Win32 error " << GetLastError();
    EXPECT_EQ(exit_code, 42U);
#endif
}

/// Verifies process discovery, isolated launch/attach sessions, typed inspection, and asynchronous notifications.
/// It also proves a persisted PE listing breakpoint hits at its mapped runtime VA and line stepping advances beyond
/// the current instruction address, reporting the actual line transition.
/// Listing-owned one-shot changes remain authoritative when the same native breakpoint has DAP owners.
/// The HTTP-mode JSON-RPC dispatcher is used throughout so address routing and execution are exercised together.
TEST_F(BackendServiceIntegrationTest, DebuggerSupportsConcurrentLaunchAttachAndBreakpoints) {
#ifndef _WIN32
    GTEST_SKIP() << "The live debugger RPC integration uses the Windows DbgEng adapter";
#else
    auto& backend_service = service();
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto capabilities = backend_service.handle("debug/capabilities", object({}));
    if (!capabilities.at("liveAvailable").boolean())
        GTEST_SKIP() << capabilities.at("liveDiagnostic").string();

    std::istringstream http_input;
    std::ostringstream http_output;
    std::ostringstream http_diagnostics;
    Transport http_transport{http_input, http_output, http_diagnostics};
    Server http_server{http_transport, [&](std::string_view method, const JsonValue& params) {
                           return backend_service.handle(method, params);
                       }};
    HttpRpcTestClient backend{http_server};
    const auto workspace = backend.handle("workspace/load", object({}));
    const auto listing_page = backend.handle("listing/range", object({{"imageId", workspace.at("image").at("imageId")},
                                                                      {"startPosition", std::int64_t{0}},
                                                                      {"count", std::int64_t{8}}}));
    const auto& listing_instruction = first_instruction(listing_page);
    const auto listing_entry_id = listing_instruction.at("id").string();
    const auto listing_address = listing_instruction.at("address").string();
    for (const auto& existing : backend.handle("listing/breakpoints", object({})).array())
        static_cast<void>(backend.handle(
            "listing/breakpoint/set",
            object({{"entryId", existing.at("entryId")}, {"address", existing.at("address")}, {"enabled", false}})));
    static_cast<void>(
        backend.handle("listing/breakpoint/set",
                       object({{"entryId", listing_entry_id}, {"address", listing_address}, {"enabled", true}})));
    ListingBreakpointCleanup listing_cleanup{backend_service, listing_entry_id, listing_address};
    const auto local_processes = backend.handle("debug/processes", object({}));
    const auto own_process_id = std::to_string(GetCurrentProcessId());
    const auto own_process = std::ranges::find_if(
        local_processes.array(), [&](const JsonValue& process) { return process.at("id").string() == own_process_id; });
    ASSERT_NE(own_process, local_processes.array().end()) << "The native attach picker omitted its own process";
    EXPECT_FALSE(own_process->at("image").string().empty());
    EXPECT_EQ(own_process->at("state").string(), "unknown");

    const auto fixture = std::filesystem::path(RECODE_RUNTIME_RPC_DEBUGGER_FIXTURE_PATH);
    ASSERT_TRUE(std::filesystem::is_regular_file(fixture)) << fixture;
    AttachTarget attach_target{std::filesystem::path(RECODE_RUNTIME_RPC_ATTACH_FIXTURE_PATH)};
    std::atomic_size_t notifications{};
    std::mutex notification_mutex;
    std::set<std::string> notification_session_ids;
    DebugSessionCleanup cleanup{backend_service};
    backend_service.set_debug_event_publisher([&](JsonValue notification) {
        notifications.fetch_add(1U, std::memory_order_release);
        if (const auto* session_id = notification.find("sessionId"); session_id != nullptr && session_id->is_string()) {
            const std::scoped_lock lock(notification_mutex);
            notification_session_ids.insert(session_id->string());
        }
    });
    std::string stage{"checking empty debugger registry"};
    /// Emits the latest integration phase immediately so a native engine stall can be localized.
    const auto mark_stage = [&stage](std::string_view next) {
        stage = next;
        std::cerr << "[debug-rpc] " << stage << std::endl;
    };

    try {
        mark_stage("checking empty debugger registry");
        EXPECT_TRUE(backend.handle("debug/sessions", object({})).array().empty());
        mark_stage("validating launch arguments");
        expect_rpc_error([&] { return backend.handle("debug/launch", object({})); }, -32602, "program");
        EXPECT_TRUE(backend.handle("debug/sessions", object({})).array().empty());
        mark_stage("cleaning up a rejected worker launch");
        const auto missing_fixture = fixture.parent_path() / "missing-debugger-fixture.exe";
        expect_rpc_error(
            [&] {
                return backend.handle("debug/launch", object({{"program", missing_fixture.string()},
                                                              {"operationTimeoutMs", std::int64_t{10'000}}}));
            },
            -32001, "CreateProcess");
        EXPECT_TRUE(backend.handle("debug/sessions", object({})).array().empty());

        /// Launches the same stable debuggee executable as an independent backend session.
        const auto launch_target = [&] {
            return backend.handle(
                "debug/launch", object({{"program", fixture.string()}, {"operationTimeoutMs", std::int64_t{10'000}}}));
        };
        mark_stage("launching first debuggee");
        auto first_launch = std::async(std::launch::async, launch_target);
        std::size_t session_snapshots{};
        do {
            const auto sessions = backend.handle("debug/sessions", object({}));
            EXPECT_LE(sessions.array().size(), 1U);
            ++session_snapshots;
        } while (first_launch.wait_for(std::chrono::milliseconds::zero()) != std::future_status::ready);
        EXPECT_GE(session_snapshots, 1U);
        const auto first = first_launch.get();
        const auto first_id = first.at("session").at("sessionId").string();
        cleanup.track(first_id);
        mark_stage("launching second debuggee");
        const auto second = launch_target();
        const auto second_id = second.at("session").at("sessionId").string();
        cleanup.track(second_id);
        mark_stage("attaching to independent debuggee");
        const auto attached = backend.handle("debug/attach", object({{"processId", attach_target.process_id()},
                                                                     {"operationTimeoutMs", std::int64_t{10'000}}}));
        const auto attached_id = attached.at("session").at("sessionId").string();
        cleanup.track(attached_id);

        EXPECT_NE(first_id, second_id);
        EXPECT_NE(first.at("process").at("id").string(), second.at("process").at("id").string());
        EXPECT_EQ(attached.at("process").at("id").string(), attach_target.process_id());
        mark_stage("enumerating all live sessions");
        EXPECT_EQ(backend.handle("debug/sessions", object({})).array().size(), 3U);
        mark_stage("receiving initial debugger events");
        EXPECT_TRUE(wait_for_debug_notifications(notifications, 3U, std::chrono::seconds{5}));
        {
            const std::scoped_lock lock(notification_mutex);
            EXPECT_TRUE(notification_session_ids.contains(first_id));
            EXPECT_TRUE(notification_session_ids.contains(second_id));
            EXPECT_TRUE(notification_session_ids.contains(attached_id));
        }
        EXPECT_FALSE(backend.handle("debug/session/events", object({{"sessionId", first_id}})).array().empty());

        mark_stage("enumerating selected-session threads");
        const auto threads = backend.handle("debug/session/threads", object({{"sessionId", first_id}}));
        ASSERT_FALSE(threads.array().empty());
        mark_stage("stepping the first session");
        const auto stepped =
            backend.handle("debug/session/step", object({{"sessionId", first_id}, {"action", "into"}}));
        EXPECT_EQ(stepped.at("kind").string(), "stepComplete");
        mark_stage("reading the first session's registers");
        const auto registers = backend.handle("debug/session/registers", object({{"sessionId", first_id}}));
        const auto instruction_pointer_register = std::ranges::find_if(
            registers.array(), [](const JsonValue& value) { return value.at("instructionPointer").boolean(); });
        ASSERT_NE(instruction_pointer_register, registers.array().end());
        EXPECT_TRUE(instruction_pointer_register->at("hexBytes").is_string());
        EXPECT_EQ(instruction_pointer_register->at("byteOrder").string(), "little");
        mark_stage("reading the first session's instruction pointer");
        const auto state = backend.handle("debug/session/state", object({{"sessionId", first_id}}));
        ASSERT_NE(state.find("instructionPointer"), nullptr);
        const auto instruction = state.at("instructionPointer").string();
        mark_stage("installing a named read watchpoint");
        const auto watchpoint =
            backend.handle("debug/session/watchpoint/add", object({{"sessionId", first_id},
                                                                   {"address", instruction},
                                                                   {"size", std::int64_t{1}},
                                                                   {"access", "read"},
                                                                   {"name", "Read instruction memory"}}));
        EXPECT_EQ(watchpoint.at("name").string(), "Read instruction memory");
        EXPECT_EQ(watchpoint.at("size").integer(), 1);
        EXPECT_EQ(watchpoint.at("access").string(), "read");
        const auto listed_watchpoints = backend.handle("debug/session/watchpoints", object({{"sessionId", first_id}}));
        ASSERT_EQ(listed_watchpoints.array().size(), 1U);
        EXPECT_EQ(listed_watchpoints.array().front().at("name").string(), "Read instruction memory");
        const auto watchpoint_search = backend.handle(
            "search/global",
            object({{"query", "Read instruction memory"}, {"filter", "breakpoints"}, {"requestId", "watchpoint"}}));
        ASSERT_EQ(watchpoint_search.at("results").array().size(), 1U);
        EXPECT_EQ(watchpoint_search.at("results").array().front().at("name").string(), "Read instruction memory");
        static_cast<void>(backend.handle(
            "search/delete",
            object({{"id", watchpoint_search.at("results").array().front().at("id")}, {"kind", "breakpoints"}})));
        EXPECT_TRUE(backend.handle("debug/session/watchpoints", object({{"sessionId", first_id}})).array().empty());

        mark_stage("installing source-owned breakpoint");
        auto first_owner = backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id},
                    {"groupId", "dap:generated-source"},
                    {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", true}})}}}));
        ASSERT_EQ(first_owner.array().size(), 1U);
        EXPECT_TRUE(first_owner.array().front().at("oneShot").boolean());
        mark_stage("reconfiguring a sole owner's one-shot setting");
        first_owner = backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id},
                    {"groupId", "dap:generated-source"},
                    {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", false}})}}}));
        ASSERT_EQ(first_owner.array().size(), 1U);
        EXPECT_FALSE(first_owner.array().front().at("oneShot").boolean());
        mark_stage("deduplicating listing-owned breakpoint");
        const auto second_owner = backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id},
                    {"groupId", "listing:instruction"},
                    {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", false}})}}}));
        ASSERT_EQ(second_owner.array().size(), 1U);
        EXPECT_EQ(first_owner.array().front().at("id").integer(), second_owner.array().front().at("id").integer());
        auto breakpoints = backend.handle("debug/session/breakpoints", object({{"sessionId", first_id}}));
        ASSERT_EQ(breakpoints.array().size(), 1U);
        EXPECT_EQ(breakpoints.array().front().at("owners").array().size(), 2U);
        EXPECT_FALSE(breakpoints.array().front().at("oneShot").boolean());
        expect_rpc_error(
            [&] {
                return backend.handle(
                    "debug/session/breakpoints/set",
                    object({{"sessionId", first_id},
                            {"groupId", "dap:incompatible-owner"},
                            {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", true}})}}}));
            },
            -32602, "A breakpoint at this address is already owned with a different one-shot setting");

        mark_stage("updating the one-shot option on a shared listing-owned breakpoint");
        const auto shared_reconfigured = backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id},
                    {"groupId", "listing:instruction"},
                    {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", true}})}}}));
        ASSERT_EQ(shared_reconfigured.array().size(), 1U);
        EXPECT_TRUE(shared_reconfigured.array().front().at("oneShot").boolean());
        breakpoints = backend.handle("debug/session/breakpoints", object({{"sessionId", first_id}}));
        ASSERT_EQ(breakpoints.array().size(), 1U);
        EXPECT_TRUE(breakpoints.array().front().at("oneShot").boolean());
        EXPECT_EQ(breakpoints.array().front().at("owners").array().size(), 2U);
        first_owner = backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id},
                    {"groupId", "dap:generated-source"},
                    {"breakpoints", JsonValue::Array{object({{"address", instruction}, {"oneShot", true}})}}}));
        ASSERT_EQ(first_owner.array().size(), 1U);
        EXPECT_TRUE(first_owner.array().front().at("oneShot").boolean());

        static_cast<void>(backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id}, {"groupId", "dap:generated-source"}, {"addresses", JsonValue::Array{}}})));
        breakpoints = backend.handle("debug/session/breakpoints", object({{"sessionId", first_id}}));
        ASSERT_EQ(breakpoints.array().size(), 1U);
        EXPECT_EQ(breakpoints.array().front().at("owners").array().size(), 1U);
        static_cast<void>(backend.handle(
            "debug/session/breakpoints/set",
            object({{"sessionId", first_id}, {"groupId", "listing:instruction"}, {"addresses", JsonValue::Array{}}})));
        EXPECT_TRUE(backend.handle("debug/session/breakpoints", object({{"sessionId", first_id}})).array().empty());
        EXPECT_EQ(backend.handle("debug/session/state", object({{"sessionId", second_id}}))
                      .at("session")
                      .at("state")
                      .string(),
                  "stopped");
        EXPECT_EQ(backend.handle("debug/session/state", object({{"sessionId", attached_id}}))
                      .at("session")
                      .at("state")
                      .string(),
                  "stopped");

        mark_stage("closing only the second worker session");
        const auto closed_second =
            backend.handle("debug/session/close", object({{"sessionId", second_id}, {"action", "terminate"}}));
        EXPECT_EQ(closed_second.at("sessionId").string(), second_id);
        EXPECT_EQ(backend.handle("debug/sessions", object({})).array().size(), 2U);
        EXPECT_EQ(backend.handle("debug/session/state", object({{"sessionId", attached_id}}))
                      .at("session")
                      .at("state")
                      .string(),
                  "stopped");

        mark_stage("detaching from the attach target by default");
        const auto closed_attach = backend.handle("debug/session/close", object({{"sessionId", attached_id}}));
        EXPECT_EQ(closed_attach.at("action").string(), "detach");
        EXPECT_TRUE(attach_target.is_running());
        EXPECT_EQ(backend.handle("debug/sessions", object({})).array().size(), 1U);

        mark_stage("terminating the launched target by default");
        const auto closed_first = backend.handle("debug/session/close", object({{"sessionId", first_id}}));
        EXPECT_EQ(closed_first.at("action").string(), "terminate");
        EXPECT_TRUE(backend.handle("debug/sessions", object({})).array().empty());

        mark_stage("launching the analyzed executable with a persisted listing breakpoint");
        const auto analyzed_launch =
            backend.handle("debug/launch",
                           object({{"program", fixture_path_.string()}, {"operationTimeoutMs", std::int64_t{10'000}}}));
        const auto analyzed_session_id = analyzed_launch.at("session").at("sessionId").string();
        cleanup.track(analyzed_session_id);
        const auto analyzed_modules =
            backend.handle("debug/session/modules", object({{"sessionId", analyzed_session_id}}));
        const auto expected_binary = std::filesystem::weakly_canonical(fixture_path_);
        const auto analyzed_module = std::ranges::find_if(analyzed_modules.array(), [&](const auto& module) {
            std::error_code path_error;
            return std::filesystem::equivalent(std::filesystem::path{module.at("path").string()}, expected_binary,
                                               path_error) &&
                   !path_error;
        });
        ASSERT_NE(analyzed_module, analyzed_modules.array().end());
        const auto static_address = debugger_detail::parse_address(listing_address);
        const auto preferred_base =
            debugger_detail::parse_address(workspace.at("image").at("preferredImageBase").string());
        ASSERT_GE(static_address.offset, preferred_base.offset);
        const auto runtime_module_base = debugger_detail::parse_address(analyzed_module->at("base").string());
        const auto expected_runtime_address =
            runtime_module_base.offset + static_address.offset - preferred_base.offset;
        const auto active_breakpoints =
            backend.handle("debug/session/breakpoints", object({{"sessionId", analyzed_session_id}}));
        const auto listing_owner = "listing:" + listing_address;
        const auto active_breakpoint = std::ranges::find_if(active_breakpoints.array(), [&](const auto& breakpoint) {
            return std::ranges::any_of(breakpoint.at("owners").array(),
                                       [&](const auto& owner) { return owner.string() == listing_owner; });
        });
        ASSERT_NE(active_breakpoint, active_breakpoints.array().end())
            << "The persisted PE address was not installed in the matching runtime module";
        EXPECT_EQ(debugger_detail::parse_address(active_breakpoint->at("address").string()).offset,
                  expected_runtime_address);
        mark_stage(
            "continuing the analyzed executable to its persisted listing breakpoint through HTTP-style JSON-RPC");
        const auto expected_runtime_address_text =
            debugger_detail::address_string(core::Address{runtime_module_base.space, expected_runtime_address});
        ASSERT_TRUE(continue_until_breakpoint_hit(backend, analyzed_session_id, expected_runtime_address_text,
                                                  std::chrono::seconds{15}))
            << "The mapped listing breakpoint did not produce a native breakpoint-hit event";
        const auto stopped_at_listing_breakpoint =
            backend.handle("debug/session/state", object({{"sessionId", analyzed_session_id}}));
        ASSERT_NE(stopped_at_listing_breakpoint.find("instructionPointer"), nullptr);
        EXPECT_EQ(
            debugger_detail::parse_address(stopped_at_listing_breakpoint.at("instructionPointer").string()).offset,
            expected_runtime_address);
        mark_stage("stepping past the current line address through HTTP-style JSON-RPC");
        expect_rpc_error(
            [&] {
                return backend.handle("debug/session/stepLine",
                                      object({{"sessionId", analyzed_session_id},
                                              {"addresses", JsonValue::Array{expected_runtime_address_text}},
                                              {"maximumInstructions", std::int64_t{257}}}));
            },
            -32602, "maximumInstructions");
        const auto analyzed_step = backend.handle(
            "debug/session/stepLine", object({{"sessionId", analyzed_session_id},
                                              {"addresses", JsonValue::Array{expected_runtime_address_text}},
                                              {"maximumInstructions", std::int64_t{8}}}));
        EXPECT_EQ(analyzed_step.at("reason").at("kind").string(), "stepComplete");
        EXPECT_GT(analyzed_step.at("instructionsExecuted").integer(), 0);
        EXPECT_TRUE(analyzed_step.at("lineChanged").boolean());
        const auto stepped_state = backend.handle("debug/session/state", object({{"sessionId", analyzed_session_id}}));
        EXPECT_EQ(stepped_state.at("session").at("state").string(), "stopped");
        ASSERT_NE(stepped_state.find("instructionPointer"), nullptr);
        EXPECT_NE(debugger_detail::parse_address(stepped_state.at("instructionPointer").string()).offset,
                  expected_runtime_address);
    } catch (const std::exception& error) {
        ADD_FAILURE() << "Debug RPC integration failed while " << stage << ": " << error.what();
    } catch (...) {
        ADD_FAILURE() << "Debug RPC integration failed while " << stage << " with an unknown exception";
    }
#endif
}

/// Verifies recorded-trace RPCs expose snapshots, directional stepping, breakpoints, and read-only memory.
TEST_F(BackendServiceIntegrationTest, RecordedTraceRpcSupportsReplayInspectionAndContinue) {
#ifndef _WIN32
    GTEST_SKIP() << "Windows TTD replay integration requires the Microsoft Replay API";
#else
    const char* trace_path = std::getenv("TTD_TEST_TRACE");
    if (trace_path == nullptr || *trace_path == '\0')
        GTEST_SKIP() << "Set TTD_TEST_TRACE to a finalized .run file for replay RPC coverage";
    const auto capabilities = service().handle("debug/capabilities", object({}));
    if (!capabilities.at("traceAvailable").boolean())
        GTEST_SKIP() << capabilities.at("traceDiagnostic").string();

    DebugSessionCleanup cleanup{service()};
    const auto opened = service().handle("debug/trace/open", object({{"tracePath", trace_path}}));
    const auto session_id = opened.at("session").at("sessionId").string();
    cleanup.track(session_id, "close");
    EXPECT_EQ(opened.at("session").at("kind").string(), "trace");
    EXPECT_GT(opened.at("trace").at("threadCount").integer(), 0);

    const auto threads = service().handle("debug/session/threads", object({{"sessionId", session_id}}));
    ASSERT_FALSE(threads.array().empty());
    const auto registers = service().handle("debug/session/registers", object({{"sessionId", session_id}}));
    EXPECT_TRUE(std::ranges::any_of(registers.array(), [](const JsonValue& value) {
        return value.at("name").string() == "r8" && value.at("hexBytes").is_string();
    }));
    const auto state = service().handle("debug/session/state", object({{"sessionId", session_id}}));
    ASSERT_NE(state.find("currentThreadId"), nullptr);
    ASSERT_NE(state.find("instructionPointer"), nullptr);
    ASSERT_EQ(
        std::ranges::count_if(threads.array(), [](const JsonValue& thread) { return thread.at("current").boolean(); }),
        1U);
    const auto current_thread =
        std::ranges::find_if(threads.array(), [](const JsonValue& thread) { return thread.at("current").boolean(); });
    ASSERT_NE(current_thread, threads.array().end());
    EXPECT_EQ(current_thread->at("id").string(), state.at("currentThreadId").string());
    const auto frames = service().handle("debug/session/stackTrace", object({{"sessionId", session_id}}));
    ASSERT_FALSE(frames.array().empty());
    EXPECT_EQ(frames.array().front().at("instruction").string(), state.at("instructionPointer").string());
    const auto modules = service().handle("debug/session/modules", object({{"sessionId", session_id}}));
    EXPECT_FALSE(modules.array().empty());
    const auto memory = service().handle(
        "debug/session/memory/read",
        object({{"sessionId", session_id}, {"address", state.at("instructionPointer")}, {"size", std::int64_t{1}}}));
    EXPECT_EQ(memory.at("transferredSize").integer(), 1);
    expect_rpc_error(
        [&] {
            return service().handle(
                "debug/session/memory/write",
                object({{"sessionId", session_id}, {"address", state.at("instructionPointer")}, {"hexBytes", "90"}}));
        },
        -32002, "read-only");

    const auto instruction = state.at("instructionPointer").string();
    const auto breakpoint =
        service().handle("debug/session/breakpoints/set", object({{"sessionId", session_id},
                                                                  {"groupId", "dap:trace-test"},
                                                                  {"addresses", JsonValue::Array{instruction}}}));
    ASSERT_EQ(breakpoint.array().size(), 1U);
    EXPECT_TRUE(breakpoint.array().front().at("verified").boolean());
    const auto continued =
        service().handle("debug/session/trace/continue", object({{"sessionId", session_id}, {"direction", "forward"}}));
    EXPECT_EQ(continued.at("reason").string(), "watchpoint");
    const auto hit_breakpoints = service().handle("debug/session/breakpoints", object({{"sessionId", session_id}}));
    ASSERT_EQ(hit_breakpoints.array().size(), 1U);
    EXPECT_EQ(hit_breakpoints.array().front().at("hitCount").integer(), 1);
    const auto reversed = service().handle("debug/session/trace/continue",
                                           object({{"sessionId", session_id}, {"direction", "backward"}}));
    EXPECT_EQ(reversed.at("reason").string(), "boundary");

    const auto closed =
        service().handle("debug/session/close", object({{"sessionId", session_id}, {"action", "close"}}));
    EXPECT_TRUE(closed.at("closed").boolean());
#endif
}

/// Verifies RPC Step Over and Step Out stop at a real recorded caller return address around compute_value calls.
TEST_F(BackendServiceIntegrationTest, RecordedTraceRpcStepOverAndOutStayAtCallerBoundaries) {
#ifndef _WIN32
    GTEST_SKIP() << "Windows TTD replay integration requires the Microsoft Replay API";
#else
    const char* trace_path = std::getenv("TTD_TEST_TRACE");
    if (trace_path == nullptr || *trace_path == '\0')
        GTEST_SKIP() << "Set TTD_TEST_TRACE to a finalized .run file for replay RPC coverage";
    const auto capabilities = service().handle("debug/capabilities", object({}));
    if (!capabilities.at("traceAvailable").boolean())
        GTEST_SKIP() << capabilities.at("traceDiagnostic").string();

    DebugSessionCleanup cleanup{service()};
    const auto opened = service().handle("debug/trace/open", object({{"tracePath", trace_path}}));
    const auto session_id = opened.at("session").at("sessionId").string();
    cleanup.track(session_id, "close");
    const auto compute = service().handle("debug/session/symbol/resolve",
                                          object({{"sessionId", session_id}, {"name", "compute_value"}}));
    const auto compute_address = compute.at("address").string();
    const auto breakpoint_group =
        service().handle("debug/session/breakpoints/set", object({{"sessionId", session_id},
                                                                  {"groupId", "rpc:ttd-step-boundaries"},
                                                                  {"addresses", JsonValue::Array{compute_address}}}));
    ASSERT_EQ(breakpoint_group.array().size(), 1U);
    EXPECT_TRUE(breakpoint_group.array().front().at("verified").boolean());

    /// Continues to the next compute_value entry and selects the thread whose DAP step behavior is under test.
    const auto enter_first_call = [&]() {
        const auto hit = service().handle("debug/session/trace/continue",
                                          object({{"sessionId", session_id}, {"direction", "forward"}}));
        EXPECT_EQ(hit.at("reason").string(), "watchpoint");
        const auto state = service().handle("debug/session/state", object({{"sessionId", session_id}}));
        EXPECT_EQ(state.at("instructionPointer").string(), compute_address);
        const auto selected_thread =
            service().handle("debug/session/thread/select",
                             object({{"sessionId", session_id}, {"threadId", state.at("currentThreadId").string()}}));
        EXPECT_TRUE(selected_thread.at("selected").boolean());
        return state.at("instructionPointer").string();
    };

    const auto first_entry = enter_first_call();
    ASSERT_EQ(first_entry, compute_address);
    const auto stepped_out =
        service().handle("debug/session/step", object({{"sessionId", session_id}, {"action", "out"}}));
    EXPECT_EQ(stepped_out.at("reason").string(), "completed");
    auto state = service().handle("debug/session/state", object({{"sessionId", session_id}}));
    EXPECT_NE(state.at("instructionPointer").string(), compute_address);

    const auto second_entry = enter_first_call();
    ASSERT_EQ(second_entry, compute_address);
    bool rewound_to_call = false;
    for (std::size_t attempt = 0; attempt < 1'024U; ++attempt) {
        state = service().handle("debug/session/state", object({{"sessionId", session_id}}));
        if (state.at("instructionPointer").string() != compute_address) {
            rewound_to_call = true;
            break;
        }
        const auto backward =
            service().handle("debug/session/step", object({{"sessionId", session_id}, {"action", "back"}}));
        if (backward.at("reason").string() == "boundary")
            break;
    }
    ASSERT_TRUE(rewound_to_call) << "Reverse replay did not reach the compute_value CALL instruction";
    const auto stepped_over =
        service().handle("debug/session/step", object({{"sessionId", session_id}, {"action", "over"}}));
    EXPECT_EQ(stepped_over.at("reason").string(), "completed");
    EXPECT_GT(stepped_over.at("instructionsExecuted").integer(), 1);
    state = service().handle("debug/session/state", object({{"sessionId", session_id}}));
    EXPECT_NE(state.at("instructionPointer").string(), compute_address);
#endif
}

/// Verifies active-project close semantics and that the process-local snapshot returns to the closed state.
TEST_F(BackendServiceIntegrationTest, ProjectCloseReturnsClosedSnapshot) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto closed = service().handle("project/close", object({}));
    EXPECT_EQ(closed.at("state").string(), "closed");
    EXPECT_EQ(closed.at("analysisStatus").string(), "not-analyzed");
    EXPECT_EQ(service().handle("workspace/load", object({})).at("image").at("imageId").string(), "no-image");
    EXPECT_TRUE(service().handle("listing/bookmarks", object({})).array().empty());
    EXPECT_TRUE(service().handle("listing/breakpoints", object({})).array().empty());
    EXPECT_TRUE(service().handle("source/tree", object({})).at("files").array().empty());
    EXPECT_FALSE(std::filesystem::exists(project_root_ / "recode"));
}

} // namespace
} // namespace recode::runtime::rpc::tests
