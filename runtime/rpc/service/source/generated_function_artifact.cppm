// Module purpose: This module defines generated-function artifact values that pair rendered source with address and
// source associations for navigation.
export module recode.runtime.rpc.service.source.generated_function_artifact;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.service.source.generated_global_symbol;
import std;

export namespace recode::runtime::rpc::service::source {

using recode::runtime::rpc::JsonValue;

/// Stores one immutable generated C artifact and its source/navigation mappings.
/// It owns serialized DTO snapshots so tree, map, and symbol-resolution calls observe the same publication.
struct GeneratedFunctionArtifact final {
    /// Complete generated C source for this function.
    std::string source;
    /// High-level P-code representation used for debugger inspection.
    std::string high_pcode;
    /// Function signature applied to the function.
    std::optional<recode::core::FunctionSignature> signature;
    /// The high p-code operations associated with this generated function artifact.
    JsonValue::Array high_pcode_operations;
    /// The high p-code values associated with this generated function artifact.
    JsonValue::Array high_pcode_values;
    /// Recovered HighSymbol locals with source types and each mapped stack or register storage piece.
    JsonValue::Array high_pcode_local_variables;
    /// Stable local IDs paired with native mapped storage for names lacking selectable High-Pcode markup.
    std::map<std::string, recode::core::VariableDescription> local_symbol_bindings;
    /// The high p-code instructions associated with this generated function artifact.
    JsonValue::Array high_pcode_instructions;
    /// Native High CFG blocks that own the operations in this function artifact.
    JsonValue::Array high_control_flow_blocks;
    /// Native High CFG edges with reciprocal slot ordinals for exact phi routing.
    JsonValue::Array high_control_flow_edges;
    /// The high p-code source nodes associated with this generated function artifact.
    JsonValue::Array high_pcode_source_nodes;
    /// The globals associated with this generated function artifact.
    std::vector<GeneratedGlobalSymbol> globals;
    /// The entries associated with this generated function artifact.
    JsonValue::Array entries;
    /// The instruction mappings associated with this generated function artifact.
    JsonValue::Array instruction_mappings;
    /// The instruction coverage mappings associated with this generated function artifact.
    JsonValue::Array instruction_coverage_mappings;
};

} // namespace recode::runtime::rpc::service::source
