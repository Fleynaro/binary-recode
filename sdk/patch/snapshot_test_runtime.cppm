// Module purpose: This module loads historical SDK invocations and adapts linked schema-driven snapshots for the
// standalone generated test executable. It allocates bounded aligned objects, fixes normalized pointers, routes
// references through a scoped context, dispatches call effects, and compares edited results without oracle repair.
module;

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <nlohmann/json.hpp>
#include <windows.h>

export module recode.patch.snapshot_test_runtime;

import recode.patch;
import recode.patch.snapshot_schema_adapter;
import std;

export namespace recode::patch {

namespace snapshot_runtime_detail {

using Json = nlohmann::json;

/// Converts a Windows module name into its lower-case UTF-8 basename for stable comparisons.
[[nodiscard]] inline std::string normalize_module_name(std::wstring_view module) {
    std::wstring name{module};
    const auto separator = name.find_last_of(L"\\/");
    if (separator != std::wstring::npos)
        name.erase(0U, separator + 1U);
    if (name.empty())
        throw std::runtime_error{"Snapshot module identity is empty."};
    const int required = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, name.data(), static_cast<int>(name.size()),
                                             nullptr, 0, nullptr, nullptr);
    if (required <= 0)
        throw std::runtime_error{"Snapshot module name could not be encoded as UTF-8."};
    std::string converted(static_cast<std::size_t>(required), '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, name.data(), static_cast<int>(name.size()), converted.data(),
                            required, nullptr, nullptr) != required)
        throw std::runtime_error{"Snapshot module name conversion failed."};
    std::ranges::transform(converted, converted.begin(),
                           [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return converted;
}

/// Normalizes a persisted or generated module identity without loading or resolving that image.
/// @param module UTF-8 module basename or diagnostic path from snapshot metadata.
/// @return Lower-case UTF-8 basename used only for snapshot identity comparison.
/// @throws std::runtime_error When the supplied identity has no basename.
[[nodiscard]] inline std::string normalize_snapshot_module_name(std::string_view module) {
    std::string name{module};
    std::ranges::replace(name, '\\', '/');
    if (const auto separator = name.find_last_of('/'); separator != std::string::npos)
        name.erase(0U, separator + 1U);
    if (name.empty())
        throw std::runtime_error{"Snapshot module identity is empty."};
    std::ranges::transform(name, name.begin(),
                           [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
    return name;
}

/// Resolves the stable basename represented by an SDK target without retaining a process address.
[[nodiscard]] inline std::string module_name(TargetAddress target) {
    if (target.kind() == TargetAddressKind::named_module)
        return normalize_module_name(target.module_name());
    const HMODULE executable = GetModuleHandleW(nullptr);
    if (executable == nullptr)
        throw std::runtime_error{"Snapshot test could not identify the current executable module."};
    std::wstring buffer(32768U, L'\0');
    const DWORD length = GetModuleFileNameW(executable, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (length == 0U || length >= buffer.size())
        throw std::runtime_error{"Snapshot test could not read the current executable module name."};
    buffer.resize(length);
    return normalize_module_name(buffer);
}

/// Reads a non-negative integer field and rejects malformed schema values.
[[nodiscard]] inline std::uint64_t unsigned_field(const Json& object, std::string_view field) {
    const auto& value = object.at(field);
    if (!value.is_number_unsigned() && (!value.is_number_integer() || value.get<std::int64_t>() < 0))
        throw std::runtime_error{"Snapshot field '" + std::string{field} + "' must be a non-negative integer."};
    return value.get<std::uint64_t>();
}

/// Decodes an array of canonical bytes while rejecting values outside the byte range.
[[nodiscard]] inline std::vector<std::uint8_t> byte_array(const Json& value) {
    if (!value.is_array())
        throw std::runtime_error{"Snapshot byte payload must be an array."};
    std::vector<std::uint8_t> bytes;
    bytes.reserve(value.size());
    for (const auto& item : value) {
        if (!item.is_number_integer() || item.get<std::int64_t>() < 0 ||
            item.get<std::uint64_t>() > std::numeric_limits<std::uint8_t>::max())
            throw std::runtime_error{"Snapshot byte payload contains a value outside the byte range."};
        bytes.push_back(item.get<std::uint8_t>());
    }
    return bytes;
}

/// Describes a fixed non-variadic free-function pointer for generated argument materialization.
template <class FunctionPointer> struct FunctionTraits;

/// Extracts the return and ordered parameter types from a free-function pointer.
template <class Return, class... Arguments> struct FunctionTraits<Return (*)(Arguments...)> {
    /// Static return type used for semantic output comparison.
    using return_type = Return;
    /// Ordered types used to construct the invocation arguments.
    using arguments = std::tuple<Arguments...>;
    /// Number of statically declared arguments.
    static constexpr std::size_t argument_count = sizeof...(Arguments);
};

} // namespace snapshot_runtime_detail

/// Selects how much of a portable snapshot is checked at each mocked-call boundary.
enum class SnapshotValidationMode : std::uint8_t {
    /// Checks only the target function's required final outputs after replay; this is the generated-test default.
    non_strict,
    /// Checks target deltas and callee inputs at every mock before applying that mock's recorded effect and result.
    strict
};

/// Owns one hermetic invocation, aligned object arena, and ordered mock cursor for a generated test adapter.
class SnapshotTestRuntime final : public SnapshotTestContext {
public:
    /// Loads one schema-v1 snapshot and validates its compiled target identity before memory allocation.
    /// @param snapshot_file JSON file containing exactly one invocation record.
    /// @param target_identity Stable snapshot identity metadata; it never resolves a process or executable address.
    /// @param prototype_fingerprint Normalized source prototype expected by the adapter.
    /// @param validation_mode Per-mock boundary checking policy for portable snapshots; legacy snapshots remain strict.
    /// @return An owned test runtime ready for one call to run.
    /// @throws std::runtime_error When the file, schema, target, ABI, or object graph is invalid.
    [[nodiscard]] static std::unique_ptr<SnapshotTestRuntime> open(const std::filesystem::path& snapshot_file,
                                                                   SnapshotFunctionIdentity target_identity,
                                                                   std::string_view prototype_fingerprint,
                                                                   SnapshotValidationMode validation_mode =
                                                                       SnapshotValidationMode::non_strict) {
        return std::unique_ptr<SnapshotTestRuntime>{
            new SnapshotTestRuntime{snapshot_file, std::move(target_identity), prototype_fingerprint, validation_mode}};
    }

    /// Releases every RAII-owned allocation after the test scope and generated function have returned.
    ~SnapshotTestRuntime() override = default;

    /// Prevents copying ownership of invocation storage and ordered mock state.
    SnapshotTestRuntime(const SnapshotTestRuntime&) = delete;
    /// Prevents copy assignment from aliasing invocation storage.
    SnapshotTestRuntime& operator=(const SnapshotTestRuntime&) = delete;
    /// Prevents moving the context while its thread-local scope may point to it.
    SnapshotTestRuntime(SnapshotTestRuntime&&) = delete;
    /// Prevents move assignment from invalidating the scope owner.
    SnapshotTestRuntime& operator=(SnapshotTestRuntime&&) = delete;

    /// Calls one edited function with statically typed snapshot arguments and compares its actual outputs.
    /// @tparam FunctionPointer Non-variadic pointer type of the editable function compiled into this test process.
    /// @param function Edited function pointer; it must not point into the original target process.
    /// @return The actual edited return value for non-void functions.
    /// @throws std::runtime_error When an argument, mock, return, or final memory value differs.
    template <class FunctionPointer>
        requires std::is_pointer_v<FunctionPointer> && std::is_function_v<std::remove_pointer_t<FunctionPointer>>
    auto run(FunctionPointer function) ->
        typename snapshot_runtime_detail::FunctionTraits<FunctionPointer>::return_type {
        using Traits = snapshot_runtime_detail::FunctionTraits<FunctionPointer>;
        using Return = typename Traits::return_type;
        static_assert(!std::is_reference_v<Return>, "Reference returns require an explicit generated adapter.");
        if (has_run_)
            throw std::runtime_error{"A snapshot runtime can execute its invocation only once."};
        has_run_ = true;
        if (portable_snapshot_ && Traits::argument_count != snapshot_.at("arguments").size())
            throw std::runtime_error{"Portable snapshot argument count differs from the compiled function prototype."};
        clear_snapshot_trampoline_error();
        install_external_import_hooks();
        try {
            ScopedSnapshotTestContext scope{*this};
            if constexpr (std::is_void_v<Return>) {
                invoke_with_materialized_arguments<FunctionPointer>(function,
                                                                    std::make_index_sequence<Traits::argument_count>{});
                rethrow_snapshot_trampoline_error();
                finish_and_compare(nullptr, 0U, false);
                restore_external_import_hooks();
            } else {
                Return result = invoke_with_materialized_arguments<FunctionPointer>(
                    function, std::make_index_sequence<Traits::argument_count>{});
                rethrow_snapshot_trampoline_error();
                finish_and_compare(std::addressof(result), sizeof(Return), std::is_pointer_v<Return>);
                restore_external_import_hooks();
                return result;
            }
        } catch (...) {
            restore_external_import_hooks_noexcept();
            throw;
        }
    }

    /// Dispatches the next expected external call and reconciles only its recorded mock effects.
    /// @param target Stable SDK identity supplied by the generated function reference.
    /// @param arguments Actual edited-function call-site values.
    /// @param return_type Static return type expected by the call site.
    /// @return Canonical result bytes or an arena pointer for the recorded result.
    /// @throws std::runtime_error When target, arguments, occurrence, or order differ.
    [[nodiscard]] SnapshotDispatchResult invoke_function(TargetAddress target,
                                                         std::span<const SnapshotDispatchArgument> arguments,
                                                         const std::type_info& return_type) override {
        const auto& calls = snapshot_.at("mockCalls");
        if (next_mock_ >= calls.size())
            throw std::runtime_error{"Edited function called an external reference absent from this snapshot."};
        const auto& expected = calls.at(next_mock_);
        if (!identity_matches(expected.at("callee"), target))
            throw std::runtime_error{"Edited function called an unexpected callee or changed recorded call order."};
        active_mock_arguments_ = arguments;
        active_mock_ordinal_ =
            static_cast<std::uint32_t>(snapshot_runtime_detail::unsigned_field(expected, "callOrdinal"));
        verify_mock_boundary(expected, arguments);
        // Only state observed across this callee boundary is restored; target-owned computations remain untouched.
        apply_memory_values(expected.at("effects"), arguments);
        if (expected.contains("pointerEffects"))
            apply_pointer_edges(expected.at("pointerEffects"));
        if (expected.contains("functionPointerEffects"))
            apply_function_pointer_relocations(expected.at("functionPointerEffects"));
        auto result = decode_mock_result(expected, return_type);
        ++next_mock_;
        active_mock_arguments_ = {};
        return result;
    }

    /// Dispatches a relocated trampoline by original target after validating its positional ABI arguments.
    /// @param target_index Cached target token embedded in the selected executable thunk.
    /// @param frame Captured Windows x64 argument state with result registers filled on success.
    /// @throws std::runtime_error When the target or call record is stale or any value/effect is incompatible.
    void invoke_trampoline(std::uint64_t target_index, SnapshotIndirectCallFrame& frame) override {
        static_assert(offsetof(SnapshotIndirectCallFrame, integer_arguments) == 0U);
        static_assert(offsetof(SnapshotIndirectCallFrame, floating_arguments) == 0x20U);
        static_assert(offsetof(SnapshotIndirectCallFrame, entry_stack_pointer) == 0x60U);
        static_assert(offsetof(SnapshotIndirectCallFrame, integer_result) == 0x68U);
        static_assert(offsetof(SnapshotIndirectCallFrame, floating_result) == 0x70U);
        if (target_index >= trampoline_targets_.size())
            throw std::runtime_error{"Snapshot trampoline target token is outside its invocation-local table."};
        const auto& calls = snapshot_.at("mockCalls");
        const auto& target = trampoline_targets_[static_cast<std::size_t>(target_index)];
        if (next_mock_ >= calls.size())
            throw std::runtime_error{"Edited function called an indirect target absent from this snapshot."};
        const auto& expected = calls.at(next_mock_);
        const auto& expected_target = expected.at("callee");
        // Imported calls have no RVA; their ordered mock identity is the validated DLL basename plus export name.
        const bool target_identity_matches = expected_target.contains("symbol")
                                                 ? target.symbol == expected_target.at("symbol").get<std::string>()
                                                 : target.symbol.empty() &&
                                                       snapshot_runtime_detail::unsigned_field(expected_target,
                                                                                               "relativeEntry") ==
                                                           target.relative_entry;
        if (!module_matches(expected_target.at("module"), target.module) || !target_identity_matches)
            throw std::runtime_error{"Edited function selected an unexpected indirect callee or changed call order."};
        auto arguments = read_trampoline_arguments(expected, frame);
        active_mock_arguments_ = arguments;
        active_mock_ordinal_ =
            static_cast<std::uint32_t>(snapshot_runtime_detail::unsigned_field(expected, "callOrdinal"));
        verify_mock_boundary(expected, arguments);
        // Restore only recorded callee-owned changes before returning its value to the unchanged call expression.
        apply_memory_values(expected.at("effects"), arguments);
        if (expected.contains("pointerEffects"))
            apply_pointer_edges(expected.at("pointerEffects"));
        if (expected.contains("functionPointerEffects"))
            apply_function_pointer_relocations(expected.at("functionPointerEffects"));
        const auto result = expected.at("result");
        frame.integer_result = 0U;
        frame.floating_result.fill(0U);
        if (!result.is_null()) {
            const auto kind = result.at("kind").get<std::string>();
            if (kind == "object_pointer") {
                frame.integer_result = reinterpret_cast<std::uintptr_t>(value_pointer(result));
            } else if (kind == "scalar" || kind == "opaque_bytes") {
                const auto bytes = snapshot_runtime_detail::byte_array(result.at("bytes"));
                const auto type = result.at("typeFingerprint").get<std::string>();
                if (bytes.size() > sizeof(frame.integer_result))
                    throw std::runtime_error{"Snapshot indirect scalar result exceeds the Windows x64 return width."};
                if (type.starts_with("type.float")) {
                    if (bytes.size() != sizeof(float) && bytes.size() != sizeof(double))
                        throw std::runtime_error{"Snapshot floating-point result has an unsupported width."};
                    std::memcpy(frame.floating_result.data(), bytes.data(), bytes.size());
                } else if (!bytes.empty()) {
                    std::memcpy(std::addressof(frame.integer_result), bytes.data(), bytes.size());
                }
            } else if (kind != "null_pointer") {
                throw std::runtime_error{"Snapshot indirect result kind is not supported by the Windows x64 ABI."};
            }
        }
        ++next_mock_;
        active_mock_arguments_ = {};
    }

    /// Resolves a generated data reference into an isolated module-global allocation alias.
    /// @param target Stable module-relative identity of the requested global or interior global slot.
    /// @param data_type Static data type expected by generated code.
    /// @param size Required byte count for typed access.
    /// @param alignment Required alignment for typed access.
    /// @return Aligned writable arena storage or null only for an absent identity.
    /// @throws std::runtime_error When the global cannot be safely resolved to recorded storage.
    [[nodiscard]] void* resolve_data(TargetAddress target, const std::type_info& data_type, std::size_t size,
                                     std::size_t alignment) override {
        static_cast<void>(data_type);
        const auto module = module_name_for_snapshot(target);
        std::byte* resolved_storage{};
        for (const auto& object : snapshot_.at("objects")) {
            for (const auto& alias : object.at("aliases")) {
                const auto& root = alias.at("root");
                if (root.at("kind") != "module_global" || !module_matches(root.at("module"), module) ||
                    !alias.at("steps").empty())
                    continue;
                const auto root_rva = snapshot_runtime_detail::unsigned_field(root, "relativeAddress");
                const auto alias_offset = snapshot_runtime_detail::unsigned_field(alias, "byteOffset");
                if (alias_offset > std::numeric_limits<std::uint64_t>::max() - root_rva)
                    continue;
                const auto alias_rva = root_rva + alias_offset;
                if (target.rva() < alias_rva)
                    continue;
                // Global objects may hold several callback slots; resolve each slot from the shared table base.
                const auto object_offset = target.rva() - alias_rva;
                const auto object_size = snapshot_runtime_detail::unsigned_field(object, "byteSize");
                if (alias_offset > object_size || object_offset > object_size - alias_offset ||
                    size > object_size - alias_offset - object_offset)
                    continue;
                auto* storage = resolve_allocation_alias(object, alias);
                if (object_offset > std::numeric_limits<std::size_t>::max())
                    continue;
                auto* selected_storage = storage + static_cast<std::size_t>(object_offset);
                if (!contains(selected_storage, size) || alignment == 0U ||
                    reinterpret_cast<std::uintptr_t>(selected_storage) % alignment != 0U)
                    throw std::runtime_error{"Snapshot global reference exceeds aligned arena storage."};
                if (resolved_storage != nullptr && resolved_storage != selected_storage)
                    throw std::runtime_error{"Snapshot global reference maps to more than one isolated object alias."};
                resolved_storage = selected_storage;
            }
        }
        if (resolved_storage != nullptr)
            return resolved_storage;
        throw std::runtime_error{"Snapshot test blocked an unrecorded global reference to protect isolation."};
    }

private:
    /// Chooses the matching deallocation overload for one ordinary or over-aligned object.
    struct AllocationDeleter {
        /// Alignment used when the allocation was created.
        std::size_t alignment{alignof(std::max_align_t)};

        /// Releases one allocation with the matching C++ delete contract.
        /// @param address Base pointer returned by the corresponding new overload.
        void operator()(std::byte* address) const noexcept {
            if (address == nullptr)
                return;
            if (alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__)
                ::operator delete(address, std::align_val_t{alignment});
            else
                ::operator delete(address);
        }
    };

    /// Owns one aligned allocation and its validated writable byte extent.
    struct Allocation {
        /// RAII owner that frees the base pointer with its matching delete overload.
        std::unique_ptr<std::byte, AllocationDeleter> bytes{nullptr, AllocationDeleter{}};
        /// Number of bytes that belong to the normalized object.
        std::size_t size{};
        /// Required alignment preserved for typed global resolution.
        std::size_t alignment{};
    };

    /// Releases one page of executable trampoline code after the invocation has finished.
    struct ExecutableMemoryDeleter {
        /// Returns a VirtualAlloc reservation to the process after no snapshot slot can call it.
        /// @param address Executable page owned by one runtime trampoline.
        void operator()(void* address) const noexcept {
            if (address != nullptr)
                static_cast<void>(VirtualFree(address, 0U, MEM_RELEASE));
        }
    };

    /// Owns one ABI-preserving machine-code bridge to the shared mock dispatcher.
    struct RuntimeTrampoline {
        /// Executable address embedded into relocated snapshot function-pointer slots.
        std::unique_ptr<void, ExecutableMemoryDeleter> memory{nullptr};
    };

    /// Stores one temporarily redirected import-address-table slot and its original page protection.
    struct ImportSlotPatch final {
        /// Loaded executable's IAT slot that points to the imported function.
        std::uintptr_t* slot{};
        /// Original OS import address restored when the snapshot invocation exits.
        std::uintptr_t original_address{};
        /// Page protection observed before this slot was made writable.
        DWORD original_protection{};
    };

    /// Parses, validates, allocates, and initializes input memory for one invocation.
    /// @param snapshot_file JSON input retained only for concise diagnostics.
    /// @param target_identity Stable snapshot identity metadata, never a call target.
    /// @param prototype_fingerprint Expected source prototype identity.
    explicit SnapshotTestRuntime(const std::filesystem::path& snapshot_file, SnapshotFunctionIdentity target_identity,
                                 std::string_view prototype_fingerprint, SnapshotValidationMode validation_mode)
        : snapshot_file_(snapshot_file), snapshot_(read_snapshot(snapshot_file)), validation_mode_(validation_mode) {
        if (snapshot_.value("format", std::string{}) == "recode.schema_function_snapshot") {
            const auto recording_schema = read_recording_schema(snapshot_file_, snapshot_);
            snapshot_ = snapshot_runtime_detail::Json::parse(
                adapt_schema_function_snapshot(snapshot_.dump(), recording_schema.dump(), prototype_fingerprint));
            portable_snapshot_ = true;
        }
        validate_header(target_identity, prototype_fingerprint);
        allocate_objects();
        // Pointer paths must resolve into the allocated graph before ordinary entry bytes are restored.
        apply_pointer_edges(snapshot_.at("pointerEdges"));
        apply_memory_values(snapshot_.at("inputs"), {});
        apply_function_pointer_relocations();
    }

    /// Resolves and reads the relative recording-schema sidecar without traversing symbolic links.
    /// @param snapshot_file Portable snapshot path whose directory owns the schema reference.
    /// @param snapshot Parsed portable invocation containing the relative schemaPath field.
    /// @return Parsed recording schema required to interpret portable cells and ABI bindings.
    /// @throws std::runtime_error When the reference escapes its directory or the sidecar is missing or linked.
    [[nodiscard]] static snapshot_runtime_detail::Json read_recording_schema(
        const std::filesystem::path& snapshot_file, const snapshot_runtime_detail::Json& snapshot) {
        const auto relative_text = snapshot.at("schemaPath").get<std::string>();
        const std::filesystem::path relative{relative_text};
        if (relative.empty() || relative.is_absolute() || relative.has_root_name() || relative.has_root_directory() ||
            std::ranges::any_of(relative, [](const auto& component) {
                return component == ".." || component == ".";
            }))
            throw std::runtime_error{"Portable snapshot schemaPath must be a safe relative path."};
        auto candidate = snapshot_file.parent_path();
        std::error_code error;
        for (const auto& component : relative) {
            candidate /= component;
            const auto status = std::filesystem::symlink_status(candidate, error);
            if (error || std::filesystem::is_symlink(status))
                throw std::runtime_error{"Portable recording schema is missing or uses a symbolic link."};
        }
        if (!std::filesystem::is_regular_file(candidate, error) || error)
            throw std::runtime_error{"Portable recording-schema sidecar is not a regular file."};
        return read_snapshot(candidate);
    }

    /// Reads actual positional arguments from the raw register frame and caller stack using the recorded ABI kinds.
    /// @param expected Ordered mock record whose argument kinds and widths describe the callee contract.
    /// @param frame Trampoline capture containing four GP/XMM positions and the original entry RSP.
    /// @return Transient arguments suitable for existing pointer checks and mock-effect path resolution.
    /// @throws std::runtime_error When the recorded argument shape exceeds the supported x64 scalar ABI.
    [[nodiscard]] std::vector<SnapshotDispatchArgument>
    read_trampoline_arguments(const snapshot_runtime_detail::Json& expected,
                              const SnapshotIndirectCallFrame& frame) const {
        const auto& values = expected.at("arguments");
        std::vector<SnapshotDispatchArgument> arguments;
        arguments.reserve(values.size());
        for (std::size_t index = 0U; index < values.size(); ++index) {
            const auto& value = values.at(index);
            const auto kind = value.at("kind").get<std::string>();
            const bool pointer = kind == "object_pointer" || kind == "null_pointer" || kind == "opaque_address";
            const bool function_pointer = kind == "function_pointer";
            const bool address_value = pointer || function_pointer;
            const auto expected_bytes = address_value ? std::vector<std::uint8_t>{}
                                                      : snapshot_runtime_detail::byte_array(value.at("bytes"));
            const auto width = address_value ? sizeof(std::uintptr_t) : expected_bytes.size();
            if (width == 0U || width > sizeof(std::uint64_t))
                throw std::runtime_error{"Snapshot trampoline argument has an unsupported scalar width."};
            const auto type = value.at("typeFingerprint").get<std::string>();
            const bool floating = !pointer && type.starts_with("type.float");
            std::vector<std::uint8_t> representation(width);
            if (index < frame.integer_arguments.size()) {
                const auto* source =
                    floating ? frame.floating_arguments[index].data()
                             : reinterpret_cast<const std::uint8_t*>(std::addressof(frame.integer_arguments[index]));
                std::memcpy(representation.data(), source, width);
            } else {
                const auto stack_index = index - frame.integer_arguments.size();
                constexpr std::uintptr_t first_stack_argument_offset = 0x28U;
                if (stack_index > (std::numeric_limits<std::uintptr_t>::max() - first_stack_argument_offset) /
                                      sizeof(std::uint64_t) ||
                    frame.entry_stack_pointer > std::numeric_limits<std::uintptr_t>::max() -
                                                    first_stack_argument_offset - stack_index * sizeof(std::uint64_t))
                    throw std::runtime_error{"Snapshot trampoline stack argument address overflows the x64 width."};
                const auto* source = reinterpret_cast<const std::uint8_t*>(
                    frame.entry_stack_pointer + first_stack_argument_offset + stack_index * sizeof(std::uint64_t));
                std::memcpy(representation.data(), source, width);
            }
            SnapshotDispatchArgument argument{.type = std::type_index{typeid(void)},
                                              .representation = std::move(representation),
                                              .is_pointer_value = pointer};
            if (pointer) {
                std::uintptr_t pointer_value{};
                std::memcpy(std::addressof(pointer_value), argument.representation.data(), sizeof(pointer_value));
                argument.pointer_value = reinterpret_cast<const void*>(pointer_value);
                argument.mutable_pointee = reinterpret_cast<void*>(pointer_value);
            }
            arguments.push_back(std::move(argument));
        }
        return arguments;
    }

    /// Adds a little-endian immediate to the machine-code byte stream without relying on host endianness.
    /// @param code Mutable trampoline instruction stream.
    /// @param value Immediate address or target token encoded in the Windows x64 stub.
    static void append_trampoline_immediate(std::vector<std::uint8_t>& code, std::uint64_t value) {
        for (std::size_t byte = 0U; byte < sizeof(value); ++byte)
            code.push_back(static_cast<std::uint8_t>((value >> (byte * 8U)) & 0xffU));
    }

    /// Temporarily redirects named external imports to the ordered mock dispatcher used by indirect calls.
    /// @throws std::runtime_error When the executable has no matching named import or an IAT slot cannot be patched.
    void install_external_import_hooks() {
        try {
            const auto& calls = snapshot_.at("mockCalls");
            std::map<std::pair<std::string, std::string>, std::string> imports;
            for (const auto& call : calls) {
                const auto& callee = call.at("callee");
                if (callee.contains("symbol")) {
                    const auto module = callee.at("module").get<std::string>();
                    const auto symbol = callee.at("symbol").get<std::string>();
                    imports.try_emplace(
                        std::pair{snapshot_runtime_detail::normalize_snapshot_module_name(module), symbol}, module);
                }
            }
            for (const auto& [key, module] : imports) {
                const auto& symbol = key.second;
                auto* trampoline = runtime_trampoline_for(module, 0U, symbol);
                patch_import_slots(module, symbol, reinterpret_cast<std::uintptr_t>(trampoline));
            }
        } catch (...) {
            restore_external_import_hooks_noexcept();
            throw;
        }
    }

    /// Finds every matching named IAT entry in the generated test executable and redirects it to one mock thunk.
    /// @param module Recorded imported DLL basename; comparison is case-insensitive and path independent.
    /// @param symbol Exact imported symbol name from the trace schema.
    /// @param replacement Address of the invocation-local Windows x64 mock trampoline.
    /// @throws std::runtime_error When the PE import directory is malformed or no matching import slot exists.
    void patch_import_slots(std::string_view module, std::string_view symbol, std::uintptr_t replacement) {
        const auto executable = reinterpret_cast<std::uintptr_t>(GetModuleHandleW(nullptr));
        if (executable == 0U)
            throw std::runtime_error{"Snapshot test could not identify its executable for imported-call replay."};
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(executable);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0)
            throw std::runtime_error{"Snapshot test executable has an invalid DOS image header."};
        const auto nt_offset = static_cast<std::uintptr_t>(dos->e_lfanew);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(executable + nt_offset);
        if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
            nt->OptionalHeader.SizeOfImage < nt_offset + sizeof(*nt))
            throw std::runtime_error{"Snapshot test executable has an invalid Windows x64 image header."};
        const auto image_size = static_cast<std::uintptr_t>(nt->OptionalHeader.SizeOfImage);
        const auto& directory = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
        const auto directory_begin = static_cast<std::uintptr_t>(directory.VirtualAddress);
        const auto directory_size = static_cast<std::uintptr_t>(directory.Size);
        if (directory_begin == 0U || directory_size < sizeof(IMAGE_IMPORT_DESCRIPTOR) ||
            directory_begin > image_size || directory_size > image_size - directory_begin)
            throw std::runtime_error{"Snapshot test executable has no bounded Windows import directory."};
        const auto normalized_module = snapshot_runtime_detail::normalize_snapshot_module_name(module);
        const auto* first = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(executable + directory_begin);
        const auto descriptor_count = directory_size / sizeof(IMAGE_IMPORT_DESCRIPTOR);
        std::size_t matched_slots{};
        for (std::size_t descriptor_index = 0U; descriptor_index < descriptor_count; ++descriptor_index) {
            const auto& descriptor = first[descriptor_index];
            if (descriptor.Name == 0U)
                break;
            if (descriptor.Name >= image_size)
                throw std::runtime_error{"Snapshot test executable contains an out-of-range import module name."};
            const auto* imported_module = reinterpret_cast<const char*>(executable + descriptor.Name);
            const auto module_name_limit = image_size - descriptor.Name;
            const auto* module_name_end = static_cast<const char*>(
                std::memchr(imported_module, '\0', static_cast<std::size_t>(module_name_limit)));
            if (module_name_end == nullptr)
                throw std::runtime_error{"Snapshot test executable contains an unterminated import module name."};
            if (snapshot_runtime_detail::normalize_snapshot_module_name(
                    std::string_view{imported_module, static_cast<std::size_t>(module_name_end - imported_module)}) !=
                normalized_module)
                continue;
            if (descriptor.OriginalFirstThunk == 0U || descriptor.FirstThunk == 0U ||
                descriptor.OriginalFirstThunk >= image_size || descriptor.FirstThunk >= image_size)
                throw std::runtime_error{"Snapshot external import has no bounded name and address tables."};
            const auto* names = reinterpret_cast<const IMAGE_THUNK_DATA64*>(executable + descriptor.OriginalFirstThunk);
            auto* addresses = reinterpret_cast<IMAGE_THUNK_DATA64*>(executable + descriptor.FirstThunk);
            const auto max_thunks = std::min((image_size - descriptor.OriginalFirstThunk) / sizeof(*names),
                                             (image_size - descriptor.FirstThunk) / sizeof(*addresses));
            for (std::uintptr_t thunk_index = 0U;
                 thunk_index < max_thunks && names[thunk_index].u1.AddressOfData != 0U; ++thunk_index) {
                // Ordinal-only imports cannot be matched to the trace's stable DLL/export identity.
                if (IMAGE_SNAP_BY_ORDINAL64(names[thunk_index].u1.Ordinal))
                    continue;
                const auto name_rva = names[thunk_index].u1.AddressOfData;
                if (name_rva >= image_size || name_rva > image_size - sizeof(WORD))
                    throw std::runtime_error{"Snapshot test executable contains an out-of-range imported symbol."};
                const auto* import_name = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(executable + name_rva);
                const auto symbol_name_rva = name_rva + offsetof(IMAGE_IMPORT_BY_NAME, Name);
                const auto* imported_symbol = reinterpret_cast<const char*>(executable + symbol_name_rva);
                const auto symbol_name_limit = image_size - symbol_name_rva;
                const auto* symbol_name_end = static_cast<const char*>(
                    std::memchr(imported_symbol, '\0', static_cast<std::size_t>(symbol_name_limit)));
                if (symbol_name_end == nullptr)
                    throw std::runtime_error{"Snapshot test executable contains an unterminated imported symbol."};
                if (std::string_view{imported_symbol, static_cast<std::size_t>(symbol_name_end - imported_symbol)} != symbol)
                    continue;
                auto* slot = reinterpret_cast<std::uintptr_t*>(std::addressof(addresses[thunk_index].u1.Function));
                DWORD original_protection{};
                if (VirtualProtect(slot, sizeof(*slot), PAGE_READWRITE, &original_protection) == 0)
                    throw std::runtime_error{"Windows could not make an external import slot writable for snapshot replay."};
                import_slot_patches_.push_back(ImportSlotPatch{slot, *slot, original_protection});
                *slot = replacement;
                DWORD ignored_protection{};
                if (VirtualProtect(slot, sizeof(*slot), original_protection, &ignored_protection) == 0)
                    throw std::runtime_error{"Windows could not restore external import-slot protection after snapshot setup."};
                ++matched_slots;
            }
        }
        if (matched_slots == 0U)
            throw std::runtime_error{"Snapshot requires imported function '" + std::string{module} + "!" +
                                     std::string{symbol} + "', but the test executable has no matching named import."};
    }

    /// Restores every patched import slot and reports a failed memory-protection or pointer restoration operation.
    /// @throws std::runtime_error When Windows prevents restoring a slot or its prior protection.
    void restore_external_import_hooks() {
        std::string failure;
        for (auto iterator = import_slot_patches_.rbegin(); iterator != import_slot_patches_.rend(); ++iterator) {
            DWORD writable_protection{};
            if (VirtualProtect(iterator->slot, sizeof(*iterator->slot), PAGE_READWRITE, &writable_protection) == 0) {
                failure = "Windows could not make an external import slot writable during snapshot cleanup.";
                continue;
            }
            *iterator->slot = iterator->original_address;
            DWORD ignored_protection{};
            if (VirtualProtect(iterator->slot, sizeof(*iterator->slot), iterator->original_protection,
                               &ignored_protection) == 0)
                failure = "Windows could not restore an external import-slot page protection after snapshot replay.";
        }
        if (!failure.empty())
            throw std::runtime_error{std::move(failure)};
        import_slot_patches_.clear();
    }

    /// Makes a best-effort cleanup attempt while an earlier replay error is already propagating.
    void restore_external_import_hooks_noexcept() noexcept {
        try {
            restore_external_import_hooks();
        } catch (...) {
        }
    }

    /// Allocates one W^X Windows x64 thunk that saves arguments, calls the shared bridge, and restores the result.
    /// @param target_index Invocation-local identity token passed to the shared mock dispatcher.
    /// @return Owned RX code page whose entry obeys the ordinary Windows x64 function-call convention.
    /// @throws std::runtime_error When executable memory cannot be allocated, protected, or flushed.
    [[nodiscard]] RuntimeTrampoline create_runtime_trampoline(std::uint64_t target_index) const {
        static_assert(sizeof(void*) == 8U, "Snapshot indirect trampolines require Windows x64.");
        std::vector<std::uint8_t> code{
            0x48U, 0x81U, 0xecU, 0xa8U, 0x00U, 0x00U, 0x00U,        // sub rsp, 0xa8; aligned frame plus shadow space
            0x48U, 0x89U, 0x4cU, 0x24U, 0x20U,                      // save rcx
            0x48U, 0x89U, 0x54U, 0x24U, 0x28U,                      // save rdx
            0x4cU, 0x89U, 0x44U, 0x24U, 0x30U,                      // save r8
            0x4cU, 0x89U, 0x4cU, 0x24U, 0x38U,                      // save r9
            0xf3U, 0x0fU, 0x7fU, 0x44U, 0x24U, 0x40U,               // save xmm0
            0xf3U, 0x0fU, 0x7fU, 0x4cU, 0x24U, 0x50U,               // save xmm1
            0xf3U, 0x0fU, 0x7fU, 0x54U, 0x24U, 0x60U,               // save xmm2
            0xf3U, 0x0fU, 0x7fU, 0x5cU, 0x24U, 0x70U,               // save xmm3
            0x4cU, 0x8dU, 0x94U, 0x24U, 0xa8U, 0x00U, 0x00U, 0x00U, // r10 = original entry rsp
            0x4cU, 0x89U, 0x94U, 0x24U, 0x80U, 0x00U, 0x00U, 0x00U, // save entry rsp
            0x48U, 0x8dU, 0x4cU, 0x24U, 0x20U,                      // rcx = frame address
            0x48U, 0xbaU,                                           // rdx = target index
        };
        append_trampoline_immediate(code, target_index);
        code.insert(code.end(), {0x48U, 0xb8U}); // rax = shared C ABI bridge
        append_trampoline_immediate(
            code, static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(&snapshot_indirect_call_bridge)));
        code.insert(code.end(), {0xffU, 0xd0U,                                                  // call rax
                                 0x48U, 0x8bU, 0x84U, 0x24U, 0x88U, 0x00U, 0x00U, 0x00U,        // restore rax
                                 0xf3U, 0x0fU, 0x6fU, 0x84U, 0x24U, 0x90U, 0x00U, 0x00U, 0x00U, // restore xmm0
                                 0x48U, 0x81U, 0xc4U, 0xa8U, 0x00U, 0x00U, 0x00U, 0xc3U});
        RuntimeTrampoline trampoline;
        trampoline.memory.reset(VirtualAlloc(nullptr, code.size(), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
        if (!trampoline.memory)
            throw std::runtime_error{"Windows could not allocate isolated indirect-call trampoline memory."};
        std::memcpy(trampoline.memory.get(), code.data(), code.size());
        DWORD previous_protection{};
        if (VirtualProtect(trampoline.memory.get(), code.size(), PAGE_EXECUTE_READ, &previous_protection) == 0)
            throw std::runtime_error{"Windows could not mark an isolated indirect-call trampoline executable."};
        if (FlushInstructionCache(GetCurrentProcess(), trampoline.memory.get(), code.size()) == 0)
            throw std::runtime_error{"Windows could not flush generated indirect-call trampoline instructions."};
        return trampoline;
    }

    /// Reuses one executable bridge for a stable module-relative callback identity.
    /// @param module Stable callback module basename from the snapshot.
    /// @param relative_entry Image-relative callback entry, never a loaded process address.
    /// @return Private executable trampoline whose dispatch identity matches the callback.
    /// @throws std::runtime_error When Windows cannot allocate or protect the trampoline page.
    [[nodiscard]] void* runtime_trampoline_for(std::string module, std::uint64_t relative_entry,
                                               std::string symbol = {}) {
        const auto key = std::tuple{snapshot_runtime_detail::normalize_snapshot_module_name(module), relative_entry,
                                    symbol};
        auto target_index = trampoline_target_indexes_.find(key);
        if (target_index == trampoline_target_indexes_.end()) {
            const auto index = static_cast<std::uint64_t>(trampoline_targets_.size());
            auto trampoline = create_runtime_trampoline(index);
            trampoline_targets_.push_back(SnapshotFunctionIdentity{.module = std::move(module),
                                                                   .relative_entry = relative_entry,
                                                                   .symbol = std::move(symbol)});
            runtime_trampolines_.push_back(std::move(trampoline));
            target_index = trampoline_target_indexes_.emplace(key, index).first;
        }
        return runtime_trampolines_.at(static_cast<std::size_t>(target_index->second)).memory.get();
    }

    /// Resolves one runtime trampoline address back to the stable callback identity stored in the snapshot.
    /// @param address Executable pointer value observed at a mock-call boundary inside this runtime.
    /// @return Stable identity when the value is one of this invocation's registered trampolines.
    [[nodiscard]] std::optional<SnapshotFunctionIdentity>
    function_identity_for_trampoline(std::uintptr_t address) const {
        for (std::size_t index = 0U; index < runtime_trampolines_.size(); ++index)
            if (reinterpret_cast<std::uintptr_t>(runtime_trampolines_[index].memory.get()) == address)
                return trampoline_targets_.at(index);
        return std::nullopt;
    }

    /// Replaces each trace executable pointer with a cached trampoline while leaving all other arena bytes untouched.
    /// @throws std::runtime_error When slot metadata is invalid or an executable bridge cannot be created.
    void apply_function_pointer_relocations() {
        if (!snapshot_.contains("functionPointers"))
            return;
        apply_function_pointer_relocations(snapshot_.at("functionPointers"));
    }

    /// Rewrites a selected set of recorded code-pointer slots to invocation-local mock trampolines.
    /// @param references Pointer slots to relocate at entry or after one mock effect.
    /// @throws std::runtime_error When a slot is out of bounds or a trampoline cannot be created.
    void apply_function_pointer_relocations(const snapshot_runtime_detail::Json& references) {
        if (!references.is_array())
            throw std::runtime_error{"Snapshot executable pointer relocation collection must be an array."};
        for (const auto& reference : references) {
            auto& source = allocation(snapshot_runtime_detail::unsigned_field(reference, "sourceObjectId"));
            const auto offset = snapshot_runtime_detail::unsigned_field(reference, "sourceOffset");
            if (offset > source.size || sizeof(void*) > source.size - offset)
                throw std::runtime_error{"Snapshot executable pointer relocation exceeds its source object."};
            const auto& target = reference.at("target");
            const auto module = target.at("module").get<std::string>();
            const auto relative_entry = snapshot_runtime_detail::unsigned_field(target, "relativeEntry");
            void* trampoline_address = runtime_trampoline_for(module, relative_entry);
            std::memcpy(source.bytes.get() + static_cast<std::size_t>(offset), std::addressof(trampoline_address),
                        sizeof(trampoline_address));
        }
    }

    /// Reads one bounded JSON document without exposing parser payloads in diagnostics.
    /// @param path Selected snapshot path.
    /// @return Parsed schema object containing one invocation.
    /// @throws std::runtime_error When the file is missing, too large, or malformed.
    [[nodiscard]] static snapshot_runtime_detail::Json read_snapshot(const std::filesystem::path& path) {
        std::error_code error;
        const auto size = std::filesystem::file_size(path, error);
        if (error || size == 0U || size > 64U * 1024U * 1024U)
            throw std::runtime_error{"Snapshot file is missing, empty, or exceeds the 64 MiB safety limit."};
        std::ifstream input{path, std::ios::binary};
        if (!input)
            throw std::runtime_error{"Snapshot file could not be opened: " + path.filename().string()};
        try {
            auto document = snapshot_runtime_detail::Json::parse(input);
            if (!document.is_object())
                throw std::runtime_error{"Snapshot root must be a JSON object."};
            return document;
        } catch (const nlohmann::json::exception&) {
            throw std::runtime_error{"Snapshot JSON is malformed: " + path.filename().string()};
        }
    }

    /// Validates schema, hermetic completion, identity, prototype, and supported Windows x64 ABI.
    /// @param target_identity Stable snapshot identity metadata compiled into the generated test adapter.
    /// @param prototype_fingerprint Normalized prototype expected by editable source.
    /// @throws std::runtime_error When the snapshot is stale, unsupported, or not hermetic.
    void validate_header(const SnapshotFunctionIdentity& target_identity,
                         std::string_view prototype_fingerprint) const {
        if (snapshot_runtime_detail::unsigned_field(snapshot_.at("schemaVersion"), "major") != 1U)
            throw std::runtime_error{"Snapshot schema major version is unsupported; regenerate function tests."};
        const auto& invocation = snapshot_.at("invocation");
        if (!invocation.at("hermetic").get<bool>() || invocation.at("completion") != "normal_return" ||
            !snapshot_.at("diagnostics").empty())
            throw std::runtime_error{
                "Snapshot is non-hermetic or unsupported; resolve its diagnostics and regenerate."};
        const auto& target = snapshot_.at("targetFunction");
        if (!module_matches(target.at("module"), target_identity.module) ||
            snapshot_runtime_detail::unsigned_field(target, "relativeEntry") != target_identity.relative_entry)
            throw std::runtime_error{"Snapshot target module or RVA no longer matches the edited function."};
        const auto& abi = snapshot_.at("abi");
        const auto actual_prototype = abi.at("prototypeFingerprint").get<std::string>();
        if (!snapshot_.at("abi").value("portableSchema", false) && actual_prototype != prototype_fingerprint)
            throw std::runtime_error{
                "Snapshot prototype is stale; regenerate after refreshing the function signature."};
        if (snapshot_runtime_detail::unsigned_field(abi, "pointerWidth") != sizeof(void*) * 8U ||
            abi.at("byteOrder") != "little_endian" || abi.at("callingConvention") != "windows-x64" ||
            sizeof(void*) != 8U)
            throw std::runtime_error{"Snapshot ABI is unsupported by this Windows x64 test runtime."};
        for (const auto field : {"objects", "inputs", "mockCalls", "expectedOutputs", "pointerEdges"})
            if (!snapshot_.at(field).is_array())
                throw std::runtime_error{"Snapshot is missing a required schema-v1 collection."};
        for (const auto& call : snapshot_.at("mockCalls")) {
            if (!call.is_object() || !call.contains("arguments") || !call.at("arguments").is_array())
                throw std::runtime_error{"Snapshot mock call has no positional ABI argument array."};
            if (call.contains("verifyArguments") && !call.at("verifyArguments").is_boolean())
                throw std::runtime_error{"Snapshot legacy ABI argument policy has an invalid type."};
            if (call.contains("verifyArguments") && !call.at("verifyArguments").get<bool>())
                throw std::runtime_error{"Snapshot disables ABI argument checks; regenerate this snapshot."};
            if (call.contains("argumentVerification")) {
                const auto& verification = call.at("argumentVerification");
                if (!verification.is_array() || verification.size() != call.at("arguments").size())
                    throw std::runtime_error{"Snapshot mock argument-verification metadata has an invalid shape."};
                // An unverified slot can be a stale volatile register, so it cannot safely drive dispatch or effects.
                if (std::ranges::any_of(verification, [](const auto& position) {
                        return !position.is_boolean() || !position.get<bool>();
                    }))
                    throw std::runtime_error{"Snapshot contains an unverified ABI argument position."};
            }
        }
        if (snapshot_.contains("expectedPointerEdges") && !snapshot_.at("expectedPointerEdges").is_array())
            throw std::runtime_error{"Snapshot expected pointer edges must be an array."};
        if (snapshot_.contains("functionPointers") && !snapshot_.at("functionPointers").is_array())
            throw std::runtime_error{"Snapshot executable pointer relocations must be an array."};
    }

    /// Compares a persisted module-relative identity with an SDK target descriptor.
    /// @param identity JSON object containing module and relativeEntry fields.
    /// @param target SDK descriptor supplied by a generated function reference.
    /// @return True only when normalized module basename and RVA match.
    [[nodiscard]] bool identity_matches(const snapshot_runtime_detail::Json& identity, TargetAddress target) const {
        return module_matches(identity.at("module"), module_name_for_snapshot(target)) &&
               snapshot_runtime_detail::unsigned_field(identity, "relativeEntry") == target.rva();
    }

    /// Resolves the original image identity when a generated reference uses the existing main-executable RVA API.
    /// @param target SDK address retained by a generated function or data reference.
    /// @return Snapshot module identity for main-image references, or the explicit named-module identity.
    [[nodiscard]] std::string module_name_for_snapshot(TargetAddress target) const {
        if (target.kind() == TargetAddressKind::main_executable)
            return module_name_from_json(snapshot_.at("targetFunction").at("module"));
        return snapshot_runtime_detail::module_name(target);
    }

    /// Compares a JSON UTF-8 module name to a normalized loaded module basename.
    /// @param json_module Persisted module identity.
    /// @param normalized_module Lower-case UTF-8 basename resolved from TargetAddress.
    /// @return True when names match after case-insensitive basename normalization.
    [[nodiscard]] static bool module_matches(const snapshot_runtime_detail::Json& json_module,
                                             std::string_view normalized_module) {
        return snapshot_runtime_detail::normalize_snapshot_module_name(json_module.get<std::string>()) ==
               snapshot_runtime_detail::normalize_snapshot_module_name(normalized_module);
    }

    /// Allocates unique objects with bounded sizes and poisons bytes before explicit inputs are written.
    /// @throws std::runtime_error When identity, size, alignment, or total memory limits are invalid.
    void allocate_objects() {
        constexpr std::uint64_t max_total_bytes = 256U * 1024U * 1024U;
        std::uint64_t total_bytes{};
        for (const auto& object : snapshot_.at("objects")) {
            const auto identity = snapshot_runtime_detail::unsigned_field(object, "objectId");
            const auto size = snapshot_runtime_detail::unsigned_field(object, "byteSize");
            const auto alignment = snapshot_runtime_detail::unsigned_field(object, "alignment");
            if (identity == 0U || size == 0U || alignment == 0U || !std::has_single_bit(alignment) ||
                size > max_total_bytes - total_bytes || allocations_.contains(identity))
                throw std::runtime_error{"Snapshot object graph has invalid identity or exceeds arena limits."};
            total_bytes += size;
            Allocation allocation;
            allocation.size = static_cast<std::size_t>(size);
            allocation.alignment = static_cast<std::size_t>(alignment);
            auto* storage =
                allocation.alignment > __STDCPP_DEFAULT_NEW_ALIGNMENT__
                    ? static_cast<std::byte*>(::operator new(allocation.size, std::align_val_t{allocation.alignment}))
                    : static_cast<std::byte*>(::operator new(allocation.size));
            allocation.bytes = decltype(allocation.bytes){storage, AllocationDeleter{allocation.alignment}};
            std::ranges::fill(std::span{allocation.bytes.get(), allocation.size}, std::byte{0xcd});
            allocations_.emplace(identity, std::move(allocation));
        }
    }

    /// Resolves an invocation-local object ID to allocation metadata.
    /// @param identity Stable object ID from a snapshot value or pointer edge.
    /// @return Mutable allocation metadata owned by this runtime.
    /// @throws std::runtime_error When the object is missing from the validated arena.
    [[nodiscard]] Allocation& allocation(std::uint64_t identity) {
        const auto found = allocations_.find(identity);
        if (found == allocations_.end())
            throw std::runtime_error{"Snapshot refers to an object absent from the bounded arena."};
        return found->second;
    }

    /// Resolves an invocation-local object ID to immutable allocation metadata.
    /// @param identity Stable object ID from a snapshot value or pointer edge.
    /// @return Allocation metadata owned by this runtime.
    /// @throws std::runtime_error When the object is missing from the validated arena.
    [[nodiscard]] const Allocation& allocation(std::uint64_t identity) const {
        const auto found = allocations_.find(identity);
        if (found == allocations_.end())
            throw std::runtime_error{"Snapshot refers to an object absent from the bounded arena."};
        return found->second;
    }

    /// Resolves a normalized null or object pointer into its isolated arena address.
    /// @param value Snapshot value containing a null or object-pointer encoding.
    /// @return Null or an interior pointer into a known object allocation.
    /// @throws std::runtime_error When the payload or object offset is malformed.
    [[nodiscard]] void* value_pointer(const snapshot_runtime_detail::Json& value) {
        const auto kind = value.at("kind").get<std::string>();
        if (kind == "null_pointer")
            return nullptr;
        if (kind != "object_pointer" || !value.at("object").is_object())
            throw std::runtime_error{"Snapshot pointer value is not normalized to an object identity."};
        const auto& reference = value.at("object");
        auto& target = allocation(snapshot_runtime_detail::unsigned_field(reference, "objectId"));
        const auto offset = snapshot_runtime_detail::unsigned_field(reference, "offset");
        if (offset > target.size)
            throw std::runtime_error{"Snapshot pointer offset exceeds its arena object."};
        return target.bytes.get() + static_cast<std::size_t>(offset);
    }

    /// Decodes one trivially copyable scalar or aggregate from canonical bytes.
    /// @tparam Value Static function parameter or result type.
    /// @param value JSON value with a matching scalar or opaque-byte encoding.
    /// @return A value with the recorded native representation.
    /// @throws std::runtime_error When the kind or byte width is incompatible.
    template <class Value> [[nodiscard]] static Value value_scalar(const snapshot_runtime_detail::Json& value) {
        static_assert(std::is_trivially_copyable_v<Value> && !std::is_pointer_v<Value>);
        if (value.at("kind") != "scalar" && value.at("kind") != "opaque_bytes")
            throw std::runtime_error{"Snapshot scalar value has an incompatible kind."};
        const auto bytes = snapshot_runtime_detail::byte_array(value.at("bytes"));
        if (bytes.size() != sizeof(Value))
            throw std::runtime_error{"Snapshot scalar width differs from the generated function prototype."};
        Value decoded{};
        std::memcpy(std::addressof(decoded), bytes.data(), sizeof(Value));
        return decoded;
    }

    /// Materializes a value, pointer, lvalue-reference, or p-code-proven integer-encoded pointer argument.
    /// @tparam Argument Exact parameter type from the edited function pointer.
    /// @param index Zero-based argument position in the snapshot.
    /// @return A value or a reference bound directly into test-arena storage.
    /// @throws std::runtime_error When a value cannot safely produce the compiled parameter type.
    template <class Argument> decltype(auto) materialize_argument(std::size_t index) {
        const auto& values = snapshot_.at("arguments");
        if (index >= values.size())
            throw std::runtime_error{"Snapshot argument count differs from the generated function prototype."};
        using Value = std::remove_cvref_t<Argument>;
        if constexpr (std::is_lvalue_reference_v<Argument>) {
            auto* pointer = static_cast<Value*>(value_pointer(values.at(index)));
            if (pointer == nullptr)
                throw std::runtime_error{"Snapshot cannot bind a reference argument to null."};
            return static_cast<Argument>(*pointer);
        } else if constexpr (std::is_pointer_v<Value> && std::is_function_v<std::remove_pointer_t<Value>>) {
            const auto& value = values.at(index);
            const auto kind = value.at("kind").get<std::string>();
            if (kind == "null_pointer")
                return static_cast<Value>(nullptr);
            if (kind != "function_pointer" || !value.contains("functionTarget") ||
                !value.at("functionTarget").is_object())
                throw std::runtime_error{
                    "Snapshot function-pointer argument has no stable analyzed callback identity."};
            const auto& target = value.at("functionTarget");
            const auto module = target.at("module").get<std::string>();
            const auto relative_entry = snapshot_runtime_detail::unsigned_field(target, "relativeEntry");
            return reinterpret_cast<Value>(runtime_trampoline_for(module, relative_entry));
        } else if constexpr (std::is_pointer_v<Value>) {
            return static_cast<Value>(value_pointer(values.at(index)));
        } else if constexpr (std::is_integral_v<Value> && sizeof(Value) == sizeof(std::uintptr_t)) {
            const auto& value = values.at(index);
            const auto kind = value.at("kind").get<std::string>();
            if (kind == "object_pointer" || kind == "null_pointer") {
                // An edited decompiler signature can spell an address as int8. The extractor emits an object
                // reference only after p-code proves address use, so the original process address can be replaced
                // with this invocation's arena address without changing the generated function's ABI type.
                const auto address = reinterpret_cast<std::uintptr_t>(value_pointer(value));
                return std::bit_cast<Value>(address);
            }
            return value_scalar<Value>(value);
        } else {
            return value_scalar<Value>(values.at(index));
        }
    }

    /// Invokes the edited function after expanding arguments according to its static function-pointer type.
    /// @tparam FunctionPointer Exact non-variadic free-function pointer type.
    /// @tparam Indices Ordered compile-time parameter positions.
    /// @param function Edited implementation compiled in the separate test executable.
    /// @param indices Index sequence matching each declared argument.
    /// @return Actual return value or no value for a void function.
    template <class FunctionPointer, std::size_t... Indices>
    decltype(auto) invoke_with_materialized_arguments(FunctionPointer function, std::index_sequence<Indices...>) {
        using Arguments = typename snapshot_runtime_detail::FunctionTraits<FunctionPointer>::arguments;
        return std::invoke(function, materialize_argument<std::tuple_element_t<Indices, Arguments>>(Indices)...);
    }

    /// Checks whether a full address range lies inside one of the known object allocations.
    /// @param address Candidate pointer into the arena.
    /// @param size Required bytes beginning at address.
    /// @return True only when the complete half-open range is bounded by one allocation.
    [[nodiscard]] bool contains(const void* address, std::size_t size) const noexcept {
        if (address == nullptr)
            return false;
        const auto value = reinterpret_cast<std::uintptr_t>(address);
        for (const auto& [identity, candidate] : allocations_) {
            static_cast<void>(identity);
            const auto begin = reinterpret_cast<std::uintptr_t>(candidate.bytes.get());
            if (value >= begin && value - begin <= candidate.size)
                return size <= candidate.size - static_cast<std::size_t>(value - begin);
        }
        return false;
    }

    /// Maps a live pointer back to a stable object identity and interior byte offset.
    /// @param pointer Pointer returned or passed by the edited implementation.
    /// @return Normalized object ID/offset for arena pointers, or no value otherwise.
    [[nodiscard]] std::optional<std::pair<std::uint64_t, std::uint64_t>> normalize_pointer(const void* pointer) const {
        if (pointer == nullptr)
            return std::nullopt;
        const auto value = reinterpret_cast<std::uintptr_t>(pointer);
        for (const auto& [identity, candidate] : allocations_) {
            const auto begin = reinterpret_cast<std::uintptr_t>(candidate.bytes.get());
            if (value >= begin && value - begin <= candidate.size)
                return std::pair{identity, static_cast<std::uint64_t>(value - begin)};
        }
        return std::nullopt;
    }

    /// Resolves one module-global alias from its owning allocation and stable relative path.
    /// @param object JSON allocation that contains the alias.
    /// @param alias Canonical global path recorded in the object alias list.
    /// @return Address represented by the alias within the arena.
    [[nodiscard]] std::byte* resolve_allocation_alias(const snapshot_runtime_detail::Json& object,
                                                      const snapshot_runtime_detail::Json& alias) {
        auto& owner = allocation(snapshot_runtime_detail::unsigned_field(object, "objectId"));
        return resolve_steps(owner.bytes.get(), alias.at("steps"),
                             snapshot_runtime_detail::unsigned_field(alias, "byteOffset"));
    }

    /// Resolves a portable memory path root and ordered relative steps into test-arena storage.
    /// @param path Canonical path from an argument, module global, mock argument, or mock pointer result.
    /// @param mock_arguments Actual call arguments, or an empty span for a lifted zero-argument call.
    /// @return Resolved path address, proven to be inside a known arena allocation.
    /// @throws std::runtime_error When the root is unsupported, missing, or escapes bounded memory.
    [[nodiscard]] std::byte* resolve_path(const snapshot_runtime_detail::Json& path,
                                          std::span<const SnapshotDispatchArgument> mock_arguments) {
        const auto& root = path.at("root");
        const auto root_kind = root.at("kind").get<std::string>();
        std::byte* base{};
        if (root_kind == "function_argument" || root_kind == "this_pointer") {
            const std::size_t index =
                root_kind == "this_pointer"
                    ? 0U
                    : static_cast<std::size_t>(snapshot_runtime_detail::unsigned_field(root, "argumentIndex"));
            if (index >= snapshot_.at("arguments").size())
                throw std::runtime_error{"Snapshot memory path refers to a missing function argument."};
            base = static_cast<std::byte*>(value_pointer(snapshot_.at("arguments").at(index)));
        } else if (root_kind == "module_global") {
            const auto module = root.at("module");
            const auto rva = snapshot_runtime_detail::unsigned_field(root, "relativeAddress");
            for (const auto& object : snapshot_.at("objects")) {
                for (const auto& alias : object.at("aliases")) {
                    const auto& alias_root = alias.at("root");
                    if (alias_root.at("kind") == "module_global" &&
                        module_matches(alias_root.at("module"), module_name_from_json(module)) &&
                        snapshot_runtime_detail::unsigned_field(alias_root, "relativeAddress") == rva) {
                        base = resolve_allocation_alias(object, alias);
                        break;
                    }
                }
                if (base != nullptr)
                    break;
            }
        } else if (root_kind == "arena_object") {
            base = allocation(snapshot_runtime_detail::unsigned_field(root, "objectId")).bytes.get();
        } else if (root_kind == "mock_argument") {
            const auto ordinal = snapshot_runtime_detail::unsigned_field(root, "callOrdinal");
            const auto index = snapshot_runtime_detail::unsigned_field(root, "callArgumentIndex");
            if (ordinal != active_mock_ordinal_)
                throw std::runtime_error{
                    std::format("Snapshot mock effect belongs to call ordinal {}, but active call ordinal is {}.",
                                ordinal, active_mock_ordinal_)};
            if (index < mock_arguments.size()) {
                const auto& argument = mock_arguments[static_cast<std::size_t>(index)];
                if (!argument.is_pointer_value || argument.pointer_value == nullptr)
                    throw std::runtime_error{std::format(
                        "Snapshot mock effect call {} argument {} requires a non-null edited object pointer.", ordinal,
                        index)};
                base = const_cast<std::byte*>(static_cast<const std::byte*>(argument.pointer_value));
            } else if (mock_arguments.empty()) {
                // Decompiled call syntax can omit ABI arguments; the trace's normalized object reference still
                // identifies the isolated arena root needed to apply this observed callee effect safely.
                const auto& calls = snapshot_.at("mockCalls");
                const auto expected_call = std::ranges::find_if(calls, [ordinal](const auto& candidate) {
                    return snapshot_runtime_detail::unsigned_field(candidate, "callOrdinal") == ordinal;
                });
                if (expected_call == calls.end())
                    throw std::runtime_error{
                        std::format("Snapshot mock effect call ordinal {} has no recorded mock-call entry.", ordinal)};
                const auto& expected_arguments = expected_call->at("arguments");
                if (index >= expected_arguments.size() || expected_arguments.at(index).at("kind") != "object_pointer")
                    throw std::runtime_error{std::format(
                        "Snapshot mock effect call {} argument {} has no recorded normalized object pointer.", ordinal,
                        index)};
                base = static_cast<std::byte*>(value_pointer(expected_arguments.at(index)));
            } else {
                throw std::runtime_error{
                    std::format("Snapshot mock effect call {} argument {} is absent from the edited call's {} supplied "
                                "arguments.",
                                ordinal, index, mock_arguments.size())};
            }
        } else if (root_kind == "mock_return") {
            const auto ordinal = snapshot_runtime_detail::unsigned_field(root, "callOrdinal");
            const auto& calls = snapshot_.at("mockCalls");
            const auto expected_call = std::ranges::find_if(calls, [ordinal](const auto& candidate) {
                return snapshot_runtime_detail::unsigned_field(candidate, "callOrdinal") == ordinal;
            });
            if (expected_call == calls.end() || expected_call->at("result").is_null() ||
                expected_call->at("result").at("kind") != "object_pointer")
                throw std::runtime_error{std::format(
                    "Snapshot mock-return root call ordinal {} has no normalized pointer result.", ordinal)};
            // A mock may produce a pointer to memory that did not exist in the target's entry object graph. Its
            // result allocation is the isolated root used both to seed observed bytes and to compare later writes.
            base = static_cast<std::byte*>(value_pointer(expected_call->at("result")));
        } else {
            throw std::runtime_error{"Snapshot TLS or unknown memory roots are unsupported by this runtime."};
        }
        if (base == nullptr)
            throw std::runtime_error{"Snapshot memory path root has no arena-backed object."};
        return resolve_steps(base, path.at("steps"), snapshot_runtime_detail::unsigned_field(path, "byteOffset"));
    }

    /// Converts a module name stored in JSON into the normalized form used by alias lookup.
    /// @param module JSON string containing a module basename or path.
    /// @return Lower-case UTF-8 module basename.
    [[nodiscard]] static std::string module_name_from_json(const snapshot_runtime_detail::Json& module) {
        return snapshot_runtime_detail::normalize_snapshot_module_name(module.get<std::string>());
    }

    /// Applies relative field, array, and pointer steps with overflow and arena-bound checks.
    /// @param initial Starting allocation or pointer argument.
    /// @param steps Ordered schema path traversal steps.
    /// @param terminal_offset Final byte offset after traversal.
    /// @return Resolved interior address.
    /// @throws std::runtime_error When arithmetic overflows or traversal escapes the arena.
    [[nodiscard]] std::byte* resolve_steps(std::byte* initial, const snapshot_runtime_detail::Json& steps,
                                           std::uint64_t terminal_offset) const {
        std::byte* current = initial;
        for (const auto& step : steps) {
            const auto kind = step.at("kind").get<std::string>();
            if (kind == "field_offset") {
                const auto displacement = step.at("displacement").get<std::int64_t>();
                const auto address = reinterpret_cast<std::uintptr_t>(current);
                if ((displacement < 0 && static_cast<std::uint64_t>(-(displacement + 1)) + 1U > address) ||
                    (displacement > 0 &&
                     static_cast<std::uint64_t>(displacement) > std::numeric_limits<std::uintptr_t>::max() - address))
                    throw std::runtime_error{"Snapshot field path displacement overflows the address width."};
                current = reinterpret_cast<std::byte*>(address + static_cast<std::uintptr_t>(displacement));
            } else if (kind == "array_index") {
                const auto index = snapshot_runtime_detail::unsigned_field(step, "index");
                const auto stride = snapshot_runtime_detail::unsigned_field(step, "elementSize");
                if (stride == 0U || index > std::numeric_limits<std::uintptr_t>::max() / stride)
                    throw std::runtime_error{"Snapshot array path has invalid or overflowing stride metadata."};
                const auto amount = static_cast<std::uintptr_t>(index * stride);
                const auto address = reinterpret_cast<std::uintptr_t>(current);
                if (amount > std::numeric_limits<std::uintptr_t>::max() - address)
                    throw std::runtime_error{"Snapshot array path overflows the address width."};
                current = reinterpret_cast<std::byte*>(address + amount);
            } else if (kind == "pointer_dereference") {
                if (!contains(current, sizeof(std::uintptr_t)))
                    throw std::runtime_error{"Snapshot pointer dereference is outside its source allocation."};
                std::uintptr_t address{};
                std::memcpy(std::addressof(address), current, sizeof(address));
                current = reinterpret_cast<std::byte*>(address);
            } else {
                throw std::runtime_error{"Snapshot memory path contains an unknown traversal step."};
            }
            if (!contains(current, 0U))
                throw std::runtime_error{"Snapshot memory path escaped the isolated object arena."};
        }
        const auto address = reinterpret_cast<std::uintptr_t>(current);
        if (terminal_offset > std::numeric_limits<std::uintptr_t>::max() - address)
            throw std::runtime_error{"Snapshot memory path terminal offset overflows the address width."};
        current = reinterpret_cast<std::byte*>(address + static_cast<std::uintptr_t>(terminal_offset));
        if (!contains(current, 0U))
            throw std::runtime_error{"Snapshot memory path terminal offset escaped the isolated object arena."};
        return current;
    }

    /// Writes one bounded input or mock-effect range into its resolved arena location.
    /// @param values JSON memory-value array for a semantic execution boundary.
    /// @param mock_arguments Actual call arguments when mock-argument roots are present.
    /// @throws std::runtime_error When a path or byte range is empty or out of bounds.
    void apply_memory_values(const snapshot_runtime_detail::Json& values,
                             std::span<const SnapshotDispatchArgument> mock_arguments) {
        for (const auto& value : values) {
            const auto bytes = snapshot_runtime_detail::byte_array(value.at("bytes"));
            if (bytes.empty())
                throw std::runtime_error{"Snapshot memory boundary contains an empty byte range."};
            auto* destination = resolve_path(value.at("path"), mock_arguments);
            if (!contains(destination, bytes.size()))
                throw std::runtime_error{"Snapshot memory range exceeds its resolved arena object."};
            std::memcpy(destination, bytes.data(), bytes.size());
        }
    }

    /// Applies normalized pointer relationships at the entry or an ordered mock return boundary.
    /// @param edges JSON pointer-edge array using the same object-relative representation at both boundaries.
    /// @throws std::runtime_error When an edge does not fit its source allocation or names an unknown target.
    void apply_pointer_edges(const snapshot_runtime_detail::Json& edges) {
        for (const auto& edge : edges) {
            auto& source = allocation(snapshot_runtime_detail::unsigned_field(edge, "sourceObjectId"));
            const auto offset = snapshot_runtime_detail::unsigned_field(edge, "sourceOffset");
            if (offset > source.size || sizeof(void*) > source.size - offset)
                throw std::runtime_error{"Snapshot pointer fixup exceeds its source allocation."};
            void* pointer{};
            if (edge.at("target").is_object())
                pointer = value_pointer(
                    snapshot_runtime_detail::Json{{"kind", "object_pointer"}, {"object", edge.at("target")}});
            std::memcpy(source.bytes.get() + static_cast<std::size_t>(offset), std::addressof(pointer),
                        sizeof(pointer));
        }
    }

    /// Verifies recorded scalar, null, or arena-pointer arguments at one ordered mock boundary.
    /// @param expected JSON mock call selected by its invocation-local order.
    /// @param actual Decayed arguments supplied by the edited function.
    /// @throws std::runtime_error When a verifiable call argument differs from the trace.
    void verify_call_arguments(const snapshot_runtime_detail::Json& expected,
                               std::span<const SnapshotDispatchArgument> actual) const {
        const auto& values = expected.at("arguments");
        if (values.size() != actual.size())
            throw std::runtime_error{"Mock call argument count differs from the recorded caller boundary."};
        for (std::size_t index = 0U; index < values.size(); ++index) {
            const auto kind = values.at(index).at("kind").get<std::string>();
            // Absolute addresses not covered by a portable object reference cannot be compared after ASLR rebasing.
            if (kind == "opaque_address")
                continue;
            if (kind == "function_pointer") {
                if (actual[index].representation.size() != sizeof(std::uintptr_t))
                    throw std::runtime_error{"Mock callback argument has an unsupported executable pointer width."};
                std::uintptr_t address{};
                std::memcpy(std::addressof(address), actual[index].representation.data(), sizeof(address));
                const auto identity = function_identity_for_trampoline(address);
                const auto& expected_target = values.at(index).at("functionTarget");
                if (!identity || !module_matches(expected_target.at("module"), identity->module) ||
                    snapshot_runtime_detail::unsigned_field(expected_target, "relativeEntry") !=
                        identity->relative_entry)
                    throw std::runtime_error{"Mock callback argument differs in stable function identity."};
            } else if (kind == "object_pointer" || kind == "null_pointer") {
                if (!actual[index].is_pointer_value)
                    throw std::runtime_error{"Mock expected a pointer at an edited non-pointer call site."};
                if (kind == "null_pointer") {
                    if (actual[index].pointer_value != nullptr)
                        throw std::runtime_error{"Mock expected a null pointer argument."};
                    continue;
                }
                const auto normalized = normalize_pointer(actual[index].pointer_value);
                const auto& reference = values.at(index).at("object");
                if (!normalized ||
                    normalized->first != snapshot_runtime_detail::unsigned_field(reference, "objectId") ||
                    normalized->second != snapshot_runtime_detail::unsigned_field(reference, "offset"))
                    throw std::runtime_error{"Mock pointer argument differs in object identity or offset."};
            } else if (snapshot_runtime_detail::byte_array(values.at(index).at("bytes")) !=
                       actual[index].representation) {
                throw std::runtime_error{"Mock scalar argument differs from the recorded value."};
            }
        }
    }

    /// Applies the selected strictness policy to one mock boundary before its recorded effects are installed.
    /// @param expected Adapted mock call carrying ABI arguments and optional portable state checks.
    /// @param actual Actual arguments from the edited call or captured x64 trampoline frame.
    /// @throws std::runtime_error When strict checks find a caller, callee, or argument mismatch.
    void verify_mock_boundary(const snapshot_runtime_detail::Json& expected,
                              std::span<const SnapshotDispatchArgument> actual) {
        const bool strict = !portable_snapshot_ || validation_mode_ == SnapshotValidationMode::strict;
        if (!strict)
            return;
        verify_call_arguments(expected, actual);
        if (!portable_snapshot_)
            return;
        compare_memory_values(expected.at("strictCallerValues"));
        compare_pointer_edge_values(expected.at("strictCallerReferences"));
        compare_memory_values(expected.at("strictCalleeValues"));
        compare_pointer_edge_values(expected.at("strictCalleeReferences"));
    }

    /// Converts a recorded mock result to the type-erased representation consumed by a typed SDK reference.
    /// @param expected JSON mock call selected by call order.
    /// @param return_type Static return type requested by the edited call site.
    /// @return Canonical result bytes or a normalized arena pointer, including null pointer results.
    /// @throws std::runtime_error When the call completion or return value is unsupported.
    [[nodiscard]] SnapshotDispatchResult decode_mock_result(const snapshot_runtime_detail::Json& expected,
                                                            const std::type_info& return_type) {
        if (expected.at("completion") != "normal_return")
            throw std::runtime_error{"Snapshot mock completion is unsupported by this test adapter."};
        const auto& result = expected.at("result");
        if (return_type == typeid(void)) {
            if (!result.is_null())
                throw std::runtime_error{"Void mock call contains a recorded return value."};
            return {};
        }
        if (result.is_null())
            throw std::runtime_error{"Mock call has no return value for a non-void call site."};
        const auto kind = result.at("kind").get<std::string>();
        if (kind == "null_pointer")
            return SnapshotDispatchResult{.is_pointer_value = true};
        if (kind == "object_pointer")
            return SnapshotDispatchResult{.object_pointer = value_pointer(result), .is_pointer_value = true};
        return SnapshotDispatchResult{.representation = snapshot_runtime_detail::byte_array(result.at("bytes"))};
    }

    /// Confirms all expected calls were consumed before comparing actual return and final memory values.
    /// @param actual_return Address of the local result, or null for void.
    /// @param return_size Exact sizeof the statically compiled return type.
    /// @param is_pointer True when actual_return stores an object pointer.
    /// @throws std::runtime_error When a call is missing or an output differs from the trace.
    void finish_and_compare(const void* actual_return, std::size_t return_size, bool is_pointer) {
        if (next_mock_ != snapshot_.at("mockCalls").size())
            throw std::runtime_error{"Edited function returned before every recorded external call was dispatched "
                                     "(dispatched " +
                                     std::to_string(next_mock_) + " of " +
                                     std::to_string(snapshot_.at("mockCalls").size()) + ")."};
        compare_return(actual_return, return_size, is_pointer);
        compare_memory_values(snapshot_.at("expectedOutputs"));
        compare_pointer_edges();
    }

    /// Compares an actual return against scalar bytes or a normalized null/object pointer.
    /// @param actual_return Address of result storage, or null for a void result.
    /// @param return_size Size of the compiled return type.
    /// @param is_pointer True for object-pointer return types.
    /// @throws std::runtime_error When the actual return kind, bytes, or object identity differs.
    void compare_return(const void* actual_return, std::size_t return_size, bool is_pointer) const {
        const auto& expected = snapshot_.at("expectedReturn");
        if (return_size == 0U) {
            if (!expected.is_null())
                throw std::runtime_error{"Snapshot records a return value for a void edited function."};
            return;
        }
        if (expected.is_null() || actual_return == nullptr)
            throw std::runtime_error{"Snapshot or edited function is missing a required return value."};
        const auto kind = expected.at("kind").get<std::string>();
        if (is_pointer) {
            const void* actual_pointer{};
            if (return_size != sizeof(actual_pointer))
                throw std::runtime_error{"Edited pointer return width differs from the supported target ABI."};
            std::memcpy(std::addressof(actual_pointer), actual_return, sizeof(actual_pointer));
            if (kind == "null_pointer") {
                if (actual_pointer != nullptr)
                    throw std::runtime_error{"Edited function returned non-null where the trace returned null."};
                return;
            }
            const auto actual_identity = normalize_pointer(actual_pointer);
            const auto& reference = expected.at("object");
            if (kind != "object_pointer" || !actual_identity ||
                actual_identity->first != snapshot_runtime_detail::unsigned_field(reference, "objectId") ||
                actual_identity->second != snapshot_runtime_detail::unsigned_field(reference, "offset"))
                throw std::runtime_error{"Edited function return pointer has different object identity or offset."};
            return;
        }
        if (kind != "scalar" && kind != "opaque_bytes")
            throw std::runtime_error{"Snapshot pointer return is incompatible with the edited scalar return type."};
        const auto expected_bytes = snapshot_runtime_detail::byte_array(expected.at("bytes"));
        if (expected_bytes.size() != return_size)
            throw std::runtime_error{"Snapshot return width differs from the generated function prototype."};
        std::vector<std::uint8_t> actual_bytes(return_size);
        std::memcpy(actual_bytes.data(), actual_return, return_size);
        if (actual_bytes != expected_bytes)
            throw std::runtime_error{"Edited function return differs from the trace oracle."};
    }

    /// Compares final output bytes at normalized paths without modifying the edited function's result.
    /// @param expected_values JSON array containing target-owned final values.
    /// @throws std::runtime_error When an output path is missing, unbounded, or has different bytes.
    void compare_memory_values(const snapshot_runtime_detail::Json& expected_values) {
        for (const auto& expected : expected_values) {
            const auto bytes = snapshot_runtime_detail::byte_array(expected.at("bytes"));
            const auto* actual = resolve_path(expected.at("path"), {});
            if (bytes.empty() || !contains(actual, bytes.size()))
                throw std::runtime_error{"Snapshot output path exceeds its resolved arena object."};
            if (!std::ranges::equal(bytes, std::span{reinterpret_cast<const std::uint8_t*>(actual), bytes.size()}))
                throw std::runtime_error{"Edited function output differs at a normalized memory path."};
        }
    }

    /// Compares final object-pointer identities after the edited function has completed.
    /// @throws std::runtime_error When a pointer slot changes its nullness, object identity, or interior offset.
    void compare_pointer_edges() const {
        if (!snapshot_.contains("expectedPointerEdges"))
            return;
        for (const auto& edge : snapshot_.at("expectedPointerEdges")) {
            const auto source_object_id = snapshot_runtime_detail::unsigned_field(edge, "sourceObjectId");
            const auto source_offset = snapshot_runtime_detail::unsigned_field(edge, "sourceOffset");
            // Function-pointer slots are rewritten to private trampolines before execution; their callee identity is
            // verified by mock dispatch, so comparing them as ordinary object pointers would compare the trampoline
            // address with the trace's original code address and reject a valid replay.
            const snapshot_runtime_detail::Json no_function_pointer_slots = snapshot_runtime_detail::Json::array();
            const auto& function_pointer_slots = snapshot_.contains("functionPointerSlots")
                                                     ? snapshot_.at("functionPointerSlots")
                                                 : snapshot_.contains("functionPointers")
                                                     ? snapshot_.at("functionPointers")
                                                     : no_function_pointer_slots;
            const bool is_relocated_function_pointer =
                std::ranges::any_of(function_pointer_slots, [&](const auto& function_pointer) {
                    return snapshot_runtime_detail::unsigned_field(function_pointer, "sourceObjectId") ==
                               source_object_id &&
                           snapshot_runtime_detail::unsigned_field(function_pointer, "sourceOffset") == source_offset;
                });
            if (is_relocated_function_pointer)
                continue;
            const auto& source = allocation(source_object_id);
            const auto offset = source_offset;
            if (offset > source.size || sizeof(void*) > source.size - offset)
                throw std::runtime_error{"Snapshot final pointer check exceeds its source allocation."};
            void* actual{};
            std::memcpy(std::addressof(actual), source.bytes.get() + static_cast<std::size_t>(offset), sizeof(actual));
            const auto& expected = edge.at("target");
            if (expected.is_null()) {
                if (actual != nullptr)
                    throw std::runtime_error{"Edited function left a non-null pointer where the trace ended null."};
                continue;
            }
            const auto normalized = normalize_pointer(actual);
            if (!normalized || normalized->first != snapshot_runtime_detail::unsigned_field(expected, "objectId") ||
                normalized->second != snapshot_runtime_detail::unsigned_field(expected, "offset"))
                throw std::runtime_error{"Edited function final pointer topology differs from the trace."};
        }
    }

    /// Compares pointer identities at an intermediate boundary without changing the arena bytes.
    /// @param edges Expected source slots and null/object targets from one strict mock boundary.
    /// @throws std::runtime_error When an actual pointer does not match the recorded arena identity.
    void compare_pointer_edge_values(const snapshot_runtime_detail::Json& edges) const {
        for (const auto& edge : edges) {
            const auto source_object_id = snapshot_runtime_detail::unsigned_field(edge, "sourceObjectId");
            const auto source_offset = snapshot_runtime_detail::unsigned_field(edge, "sourceOffset");
            const auto& source = allocation(source_object_id);
            if (source_offset > source.size || sizeof(void*) > source.size - source_offset)
                throw std::runtime_error{"Strict mock pointer check exceeds its source arena allocation."};
            void* actual{};
            std::memcpy(std::addressof(actual), source.bytes.get() + static_cast<std::size_t>(source_offset),
                        sizeof(actual));
            const auto& expected = edge.at("target");
            if (expected.is_null()) {
                if (actual != nullptr)
                    throw std::runtime_error{"Strict mock boundary expected a null pointer."};
                continue;
            }
            const auto normalized = normalize_pointer(actual);
            if (!normalized || normalized->first != snapshot_runtime_detail::unsigned_field(expected, "objectId") ||
                normalized->second != snapshot_runtime_detail::unsigned_field(expected, "offset"))
                throw std::runtime_error{"Strict mock pointer differs from the recorded object identity."};
        }
    }

    /// Snapshot source path retained for stable, concise load errors.
    std::filesystem::path snapshot_file_;
    /// Parsed JSON object holding exactly one invocation.
    snapshot_runtime_detail::Json snapshot_;
    /// Stable object identities mapped to their aligned isolated storage.
    std::map<std::uint64_t, Allocation> allocations_;
    /// Index of the next expected function-reference call.
    std::size_t next_mock_{};
    /// Call ordinal whose effect roots are currently being applied.
    std::uint32_t active_mock_ordinal_{};
    /// Actual call arguments for one synchronous mock-effects boundary.
    std::span<const SnapshotDispatchArgument> active_mock_arguments_;
    /// Cached target identities embedded in trampoline stubs, indexed independently for each loaded snapshot.
    std::vector<SnapshotFunctionIdentity> trampoline_targets_;
    /// Executable code pages whose index matches the cached target identity token.
    std::vector<RuntimeTrampoline> runtime_trampolines_;
    /// Normalized module/RVA keys ensure repeated function-pointer slots reuse one executable thunk.
    std::map<std::tuple<std::string, std::uint64_t, std::string>, std::uint64_t> trampoline_target_indexes_;
    /// Temporarily redirected IAT entries restored before this invocation's executable thunks are released.
    std::vector<ImportSlotPatch> import_slot_patches_;
    /// Selected portable snapshot per-call verification behavior; historical snapshots retain their strict contract.
    SnapshotValidationMode validation_mode_{SnapshotValidationMode::non_strict};
    /// Marks an internal adapted portable record so final and mock paths use portable-specific checks.
    bool portable_snapshot_{};
    /// Prevents replaying this invocation more than once.
    bool has_run_{};
};

} // namespace recode::patch

/// Provides the compact generated-test entry point for one function's versioned invocation files.
export namespace recode::patch::test {

/// Discovers and runs every JSON snapshot in deterministic filename order against one compiled function.
/// @tparam Function Edited function with a fixed, non-variadic free-function prototype.
/// @param snapshot_directory Directory containing legacy invocations or portable snapshots and their schema sidecars.
/// @param target_identity Stable module basename and image-relative RVA used only to validate snapshot ownership.
/// @param prototype_fingerprint Backend-generated ABI token compiled into this test adapter.
/// @param validation_mode Portable per-mock validation policy; defaults to final-output checks only.
/// @return Number of invocation snapshots successfully executed and compared.
/// @throws std::runtime_error When the directory is unavailable, empty, or contains an invalid/failing snapshot.
template <auto Function>
[[nodiscard]] std::size_t run_all_snapshots(const std::filesystem::path& snapshot_directory,
                                            SnapshotFunctionIdentity target_identity,
                                            std::string_view prototype_fingerprint,
                                            SnapshotValidationMode validation_mode =
                                                SnapshotValidationMode::non_strict) {
    std::error_code error;
    const auto root_status = std::filesystem::symlink_status(snapshot_directory, error);
    if (error || std::filesystem::is_symlink(root_status) || !std::filesystem::is_directory(root_status))
        throw std::runtime_error{"Snapshot test directory is unavailable or is not a directory."};
    std::vector<std::filesystem::path> snapshots;
    for (std::filesystem::directory_iterator iterator{snapshot_directory, error}, end; !error && iterator != end;
         iterator.increment(error)) {
        const auto entry_status = iterator->symlink_status(error);
        if (error)
            break;
        auto extension = iterator->path().extension().string();
        std::ranges::transform(extension, extension.begin(),
                               [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
        // Do not follow a JSON symlink out of the test-owned directory into arbitrary user or workspace files.
        if (std::filesystem::is_symlink(entry_status)) {
            if (extension == ".json")
                throw std::runtime_error{"Snapshot JSON entries must be regular files, not symbolic links."};
            continue;
        }
        if (std::filesystem::is_regular_file(entry_status) && extension == ".json")
            snapshots.push_back(iterator->path());
    }
    if (error)
        throw std::runtime_error{"Snapshot test directory could not be enumerated."};
    std::ranges::sort(snapshots, {}, [](const auto& path) { return path.filename().native(); });
    if (snapshots.empty())
        throw std::runtime_error{"No JSON snapshots were found; record a TTD invocation before running tests."};
    for (const auto& path : snapshots)
        SnapshotTestRuntime::open(path, target_identity, prototype_fingerprint, validation_mode)->run(Function);
    return snapshots.size();
}

} // namespace recode::patch::test
