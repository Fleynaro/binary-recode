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
    std::string source;
    std::string high_pcode;
    std::optional<recode::core::FunctionSignature> signature;
    JsonValue::Array high_pcode_operations;
    JsonValue::Array high_pcode_values;
    JsonValue::Array high_pcode_instructions;
    JsonValue::Array high_pcode_source_nodes;
    std::vector<GeneratedGlobalSymbol> globals;
    JsonValue::Array entries;
    JsonValue::Array instruction_mappings;
    JsonValue::Array instruction_coverage_mappings;
};

} // namespace recode::runtime::rpc::service::source
