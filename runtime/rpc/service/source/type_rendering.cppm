// Module purpose: This compatibility module re-exports source type algorithms from the service for existing RPC callers.
// It keeps RPC DTO and handler imports stable while renderer ownership moves out of runtime.
export module recode.runtime.rpc.service.source.type_rendering;

export import recode.services.source_materialization.type_rendering;

export namespace recode::runtime::rpc::service::source {

/// Preserves the prior namespace for consumers during the service extraction.
using recode::services::source_materialization::ParsedSourceParameter;
/// Preserves the prior renderer entry point for consumers during the service extraction.
using recode::services::source_materialization::TypeRendering;

} // namespace recode::runtime::rpc::service::source
