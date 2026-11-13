// Module purpose: This is the public aggregate import for backend-independent service and infrastructure contracts,
// letting runtime composition depend on stable interfaces.
export module recode.core.contracts;

export import recode.core.contracts.operation;
export import recode.core.contracts.bsim;
export import recode.core.contracts.memory_provider;
export import recode.core.contracts.architecture_provider;
export import recode.core.contracts.project_query;
export import recode.core.contracts.source_materialization;
export import recode.core.contracts.pcode_decoder;
export import recode.core.contracts.pe_loader;
export import recode.core.contracts.decompiler;
export import recode.core.contracts.global_dfg;
export import recode.core.contracts.semantic_row_page_store;
export import recode.core.contracts.semantic_paged_row_view;
export import recode.core.contracts.class_recovery;
export import recode.core.contracts.function_id;
export import recode.core.contracts.function_id_database;
export import recode.core.contracts.analyzer;
export import recode.core.contracts.command;
export import recode.core.contracts.event_store;
export import recode.core.contracts.projection;
export import recode.core.contracts.event_bus;
export import recode.core.contracts.resource_manager;
export import recode.core.contracts.debugger_execution;
export import recode.core.contracts.debugger;
export import recode.core.contracts.virtual_machine;
export import recode.core.contracts.runtime_library_loader;
export import recode.core.contracts.trace_recorder;
export import recode.core.contracts.trace_analysis;
export import recode.core.contracts.test_snapshot_recorder;
export import recode.core.contracts.migration;
