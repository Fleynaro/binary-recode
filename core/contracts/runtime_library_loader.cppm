export module recode.core.contracts.runtime_library_loader;

import recode.core.runtime_library;
import recode.core.contracts.operation;
import recode.core.diagnostics;
import std;

export namespace recode::core::contracts {

/// Loads a native runtime library into one live target and applies its requested initialization policy.
class IRuntimeLibraryLoader {
public:
    /// Releases the loader contract implementation.
    virtual ~IRuntimeLibraryLoader() = default;

    /// Loads a library for the selected session/process and completes after its initializer returns.
    [[nodiscard]] virtual Task<recode::core::Result<RuntimeLibraryLoadOutcome>>
    load_runtime_library(RuntimeLibraryLoadRequest request, OperationContext context) = 0;
};

} // namespace recode::core::contracts
