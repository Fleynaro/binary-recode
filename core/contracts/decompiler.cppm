export module recode.core.contracts.decompiler;

import std;
import recode.core.architecture;
import recode.core.decompilation;
import recode.core.diagnostics;
import recode.core.function;
import recode.core.contracts.memory_provider;
import recode.core.contracts.operation;
import recode.core.contracts.pcode_decoder;
import recode.core.contracts.project_query;

export namespace recode::core::contracts {

/// Bundles immutable providers for one native decompiler session.
struct ProviderContext {
    std::shared_ptr<const IPCodeDecoder> pcode;
    std::shared_ptr<const IMemoryProvider> memory;
    std::shared_ptr<const IProjectQuery> project;
    /// Supplies the same immutable architecture snapshot captured by analysis.
    std::shared_ptr<const ArchitectureDescription> architecture;
};

/// Requests decompilation of one revision-stamped function snapshot.
struct DecompileRequest {
    FunctionSnapshot function;
    Revision read_revision;
    ProviderContext providers;
    bool include_text{true};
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

    /// Queues an expensive decompilation task.
    [[nodiscard]] virtual Task<Result<Decompilation>> decompile(DecompileRequest request, OperationContext context) = 0;

    /// Runs one explicitly synchronous test/CLI decompilation.
    [[nodiscard]] virtual Result<Decompilation> decompile_now(const DecompileRequest& request) = 0;
};

} // namespace recode::core::contracts
