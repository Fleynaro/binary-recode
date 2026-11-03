// Module purpose: This module is the public C++ module import for the source-materialization service.
// It exposes the pure renderer and the core contract while keeping internal implementation units independently buildable.
export module recode.services.source_materialization;

export import recode.core.contracts.source_materialization;
export import recode.services.source_materialization.generated_global_symbol;
export import recode.services.source_materialization.type_rendering;
export import recode.services.source_materialization.text_builder;
export import recode.services.source_materialization.source_text_rewriter;
export import recode.services.source_materialization.source_map_builder;
export import recode.services.source_materialization.high_pcode_projector;
export import recode.services.source_materialization.materialization_service;
