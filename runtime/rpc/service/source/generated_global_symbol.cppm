// Module purpose: This compatibility module re-exports the canonical global value for RPC service callers.
// New service and domain code imports the value from core rather than depending on this RPC adapter.
export module recode.runtime.rpc.service.source.generated_global_symbol;

import recode.core.generated_global_symbol;

export namespace recode::runtime::rpc::service::source {

/// Preserves the previous source namespace spelling for RPC artifact adapters.
using recode::core::GeneratedGlobalSymbol;

} // namespace recode::runtime::rpc::service::source
