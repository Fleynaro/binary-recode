export module recode.core.runtime_library;

import recode.core.debugger;
import std;

export namespace recode::core {

/// Selects how a loaded library receives its runtime initialization opportunity.
enum class RuntimeLibraryInitializationPolicy : std::uint8_t {
    automatic,
    exported_symbol,
    load_only,
};

/// Identifies a stable machine-readable reason why a runtime library operation failed.
enum class RuntimeLibraryLoadErrorCode : std::uint8_t {
    invalid_request,
    library_not_found,
    access_denied,
    architecture_mismatch,
    process_unavailable,
    loader_unavailable,
    load_failed,
    initializer_missing,
    initializer_failed,
    hook_installation_failed,
    duplicate_conflict,
    timed_out,
    process_terminated,
    debugger_detached,
    unsupported,
};

/// Carries portable failure details without exposing a platform error structure.
struct RuntimeLibraryLoadFailure final {
    RuntimeLibraryLoadErrorCode code{RuntimeLibraryLoadErrorCode::unsupported};
    std::string message;
    std::string remediation;

    /// Compares runtime-library failures as stable value data.
    friend bool operator==(const RuntimeLibraryLoadFailure&, const RuntimeLibraryLoadFailure&) = default;
};

/// Describes one native library load request against a live debugger target.
struct RuntimeLibraryLoadRequest final {
    debugger::SessionId session_id;
    debugger::ProcessId process_id;
    std::filesystem::path library_path;
    RuntimeLibraryInitializationPolicy initialization{RuntimeLibraryInitializationPolicy::load_only};
    std::optional<std::string> initializer_symbol;

    /// Compares runtime-library requests as stable value data.
    friend bool operator==(const RuntimeLibraryLoadRequest&, const RuntimeLibraryLoadRequest&) = default;
};

/// Reports a successful library load and any explicit initializer outcome.
struct RuntimeLibraryLoadResult final {
    debugger::SessionId session_id;
    debugger::ProcessId process_id;
    std::uint64_t module_base{};
    bool already_loaded{};
    bool initialized{};
    std::optional<std::int32_t> initializer_status;

    /// Compares runtime-library load results as stable value data.
    friend bool operator==(const RuntimeLibraryLoadResult&, const RuntimeLibraryLoadResult&) = default;
};

/// Holds either the completed load result or its portable structured failure.
using RuntimeLibraryLoadOutcome = std::expected<RuntimeLibraryLoadResult, RuntimeLibraryLoadFailure>;

} // namespace recode::core
