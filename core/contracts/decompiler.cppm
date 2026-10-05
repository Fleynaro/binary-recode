// Module purpose: This module declares the decompilation service boundary. It keeps shared callers independent of
// runtime infrastructure so implementations can be composed or replaced without changing the core interface.
export module recode.core.contracts.decompiler;

import std;
import recode.core.architecture;
import recode.core.decompilation;
import recode.core.diagnostics;
import recode.core.function;
import recode.core.identifiers;
import recode.core.contracts.memory_provider;
import recode.core.contracts.operation;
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
};

/// Requests decompilation of one revision-stamped function snapshot.
struct DecompileRequest {
    /// Function identity or snapshot to which this value applies.
    FunctionSnapshot function;
    /// Exact durable body interpretation used when this request does not target the compatibility function view.
    std::optional<HypothesisId> body_hypothesis;
    /// Project revision captured for consistent read-only work.
    Revision read_revision;
    /// Provider set used to resolve decompilation inputs.
    ProviderContext providers;
    /// Whether the response includes generated C source text.
    bool include_text{true};
    /// Whether the response includes control-flow details.
    bool include_control_flow{true};
};

/// Applies caller-owned publication or projection work to one successful native decompilation before its task resolves.
/// @param result Complete mutable value whose caller-specific metadata or durable references are being attached.
using DecompilationCompletionHandler = std::function<Result<void>(Decompilation& result)>;

/// Consumes one completed decompilation wave while its bounded result storage remains alive.
/// The first value is the input offset; the span must not be retained after the callback returns.
using DecompilationBatchConsumer = std::function<Result<void>(std::size_t, std::span<const Decompilation>)>;

/// Runs the native decompiler against immutable providers.
class IDecompiler {
public:
    /// Releases a decompiler service through its contract.
    virtual ~IDecompiler() = default;

    /// Queues an expensive decompilation task and runs an optional completion handler on its worker before resolution.
    /// @param request Typed request containing the caller's inputs for this operation.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    /// @param completion_handler Optional synchronous callback for complete results; an error rejects task completion.
    [[nodiscard]] virtual Task<Result<Decompilation>>
    decompile(DecompileRequest request, OperationContext context,
              DecompilationCompletionHandler completion_handler = {}) = 0;

    /// Runs one explicitly synchronous test/CLI decompilation.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] virtual Result<Decompilation> decompile_now(const DecompileRequest& request) = 0;
};

} // namespace recode::core::contracts
