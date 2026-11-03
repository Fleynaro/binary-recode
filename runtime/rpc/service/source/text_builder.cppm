// Module purpose: This compatibility module re-exports source text algorithms from the service for RPC callers.
// It allows backend handlers to migrate incrementally without changing the generated-source wire contract.
export module recode.runtime.rpc.service.source.text_builder;

export import recode.services.source_materialization.text_builder;

export namespace recode::runtime::rpc::service::source {

/// Preserves the existing caller-visible rendering context name during migration.
using recode::services::source_materialization::GeneratedSourceTextContext;
/// Preserves the existing caller-visible include-plan name during migration.
using recode::services::source_materialization::GeneratedTypeFileDependencyPlan;
/// Preserves the existing text-builder name while its implementation is owned by the service.
using recode::services::source_materialization::GeneratedSourceTextBuilder;

} // namespace recode::runtime::rpc::service::source
