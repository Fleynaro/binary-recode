// Module purpose: This module is the public C++ module import for the source-materialization service.
// It exposes the pure renderer and the core contract while keeping internal implementation units independently buildable.
export module recode.services.source_materialization;

export import recode.core.contracts.source_materialization;
export import recode.services.source_materialization.generated_global_symbol;
export import recode.services.source_materialization.type_rendering;
export import recode.services.source_materialization.text_builder;
export import recode.services.source_materialization.source_text_rewriter;
export import recode.services.source_materialization.structure_method_planner;
export import recode.services.source_materialization.source_map_builder;
export import recode.services.source_materialization.function_source_map_builder;
export import recode.services.source_materialization.function_signature_recovery;
export import recode.services.source_materialization.generated_source_layout_scanner;
export import recode.services.source_materialization.type_dependency_closure;
export import recode.services.source_materialization.global_symbol_merger;
export import recode.services.source_materialization.global_symbol_resolver;
export import recode.services.source_materialization.global_symbol_policy;
export import recode.services.source_materialization.global_shard_ownership;
export import recode.services.source_materialization.global_shard_planner;
export import recode.services.source_materialization.global_source_map_builder;
export import recode.services.source_materialization.global_initializer_planner;
export import recode.services.source_materialization.import_definition_files;
export import recode.services.source_materialization.high_pcode_projector;
export import recode.services.source_materialization.materialization_service;
