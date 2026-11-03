// Module purpose: This module declares the decompilation service boundary. It keeps shared callers independent of
// runtime infrastructure so implementations can be composed or replaced without changing the core interface.
export module recode.core.contracts.decompiler;

import std;
import recode.core.architecture;
import recode.core.decompilation;
import recode.core.diagnostics;
import recode.core.function;
import recode.core.function_signature;
import recode.core.identifiers;
import recode.core.contracts.memory_provider;
import recode.core.contracts.pcode_decoder;
import recode.core.contracts.project_query;

export namespace recode::core::contracts {

/// Bundles immutable providers for one native decompiler session.
struct ProviderContext {
    /// P-code provider used by the decompilation operation.
    std::shared_ptr<const IPCodeDecoder> pcode;
    /// Read-only provider used to access program memory.
    std::shared_ptr<const IMemoryProvider> memory;
    /// Project identity that scopes this value or operation.
    std::shared_ptr<const IProjectQuery> project;
    /// Supplies the same immutable architecture snapshot captured by analysis.
    std::shared_ptr<const ArchitectureDescription> architecture;
    /// During one coordinator run, signatures from task-run IDs at or above this watermark are excluded. This keeps
    /// parallel decompilations from consuming sibling artifacts that were created after the run was admitted.
    std::uint64_t artifact_source_run_id_exclusive_ceiling{};
    /// Recovers a function signature only from already available metadata/artifacts; implementations must not start
    /// source generation or decompilation from this callback. The decompiler uses it for bounded exact-target ABI reads.
    std::function<std::optional<FunctionSignature>(const FunctionSnapshot&,
                                                   std::shared_ptr<const IProjectQuery>,
                                                   std::uint64_t artifact_source_run_id_exclusive_ceiling)>
        recover_existing_function_signature;
};

/// Requests decompilation of one revision-stamped function snapshot.
struct DecompileRequest {
    /// Function identity or snapshot to which this value applies.
    FunctionSnapshot function;
    /// Project revision captured for consistent read-only work.
    Revision read_revision;
    /// Provider set used to resolve decompilation inputs.
    ProviderContext providers;
    /// Whether the response includes generated C source text.
    bool include_text{true};
    /// Whether the response includes control-flow details.
    bool include_control_flow{true};
};

/// Consumes one completed decompilation wave while its bounded result storage remains alive.
/// The first value is the input offset; the span must not be retained after the callback returns.
using DecompilationBatchConsumer = std::function<Result<void>(std::size_t, std::span<const Decompilation>)>;

/// Runs the native decompiler against immutable providers.
class IDecompiler {
public:
    /// Releases a decompiler service through its contract.
    virtual ~IDecompiler() = default;

    /// Runs one decompilation against the exact immutable providers captured in the request.
    /// @param request Typed request containing the caller's inputs for this operation.
    /// @return Complete native output, a listing fallback, or a domain diagnostic when execution cannot continue.
    [[nodiscard]] virtual Result<Decompilation> decompile_now(const DecompileRequest& request) = 0;
};

} // namespace recode::core::contracts
