// Module purpose: This module defines generated-function artifact values that pair rendered source with address and
// source associations for navigation.
export module recode.runtime.rpc.service.source.generated_function_artifact;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.service.source.generated_global_symbol;
import std;

namespace generated_function_artifact_detail {

namespace core = recode::core;
namespace rpc = recode::runtime::rpc;

/// Converts one fact-state discriminator to its stable durable spelling.
/// @param state Variable fact certainty retained with a generated local binding.
/// @return Stable vocabulary understood by every supported artifact schema version.
[[nodiscard]] std::string_view fact_state_name(core::FactState state) noexcept {
    switch (state) {
    case core::FactState::unknown:
        return "unknown";
    case core::FactState::unavailable:
        return "unavailable";
    case core::FactState::empty:
        return "empty";
    case core::FactState::present:
        return "present";
    }
    return "unknown";
}

/// Parses the stable fact-state spelling and rejects future values instead of misreading their meaning.
/// @param value JSON string containing one supported fact-state name.
/// @return Matching core fact state.
/// @throws std::runtime_error when the persisted name is unsupported.
[[nodiscard]] core::FactState parse_fact_state(const rpc::JsonValue& value) {
    if (!value.is_string())
        throw std::runtime_error("Generated artifact variable fact state must be a string");
    const auto& name = value.string();
    if (name == "unknown")
        return core::FactState::unknown;
    if (name == "unavailable")
        return core::FactState::unavailable;
    if (name == "empty")
        return core::FactState::empty;
    if (name == "present")
        return core::FactState::present;
    throw std::runtime_error("Generated artifact contains an unsupported variable fact state");
}

/// Parses one decimal unsigned JSON string without accepting partial or overflowing values.
/// @param value JSON string containing a decimal storage offset.
/// @param label Field name used to locate malformed persisted data.
/// @return Parsed unsigned value.
/// @throws std::runtime_error when the string is not a complete unsigned integer.
[[nodiscard]] std::uint64_t parse_u64(const rpc::JsonValue& value, std::string_view label) {
    if (!value.is_string())
        throw std::runtime_error("Generated artifact " + std::string(label) + " must be a decimal string");
    const auto& text = value.string();
    std::uint64_t parsed{};
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed);
    if (error != std::errc{} || end != text.data() + text.size())
        throw std::runtime_error("Generated artifact contains an invalid " + std::string(label));
    return parsed;
}

/// Parses one nonnegative integer that must fit a 32-bit storage-size field.
/// @param value JSON integer encoding a byte count.
/// @param label Field name used to locate malformed persisted data.
/// @return Parsed 32-bit count.
/// @throws std::runtime_error for negative or out-of-range counts.
[[nodiscard]] std::uint32_t parse_u32(const rpc::JsonValue& value, std::string_view label) {
    if (!value.is_integer())
        throw std::runtime_error("Generated artifact " + std::string(label) + " must be an integer");
    const auto parsed = value.integer();
    if (parsed < 0 || static_cast<std::uint64_t>(parsed) > std::numeric_limits<std::uint32_t>::max())
        throw std::runtime_error("Generated artifact contains an out-of-range " + std::string(label));
    return static_cast<std::uint32_t>(parsed);
}

/// Serializes one ABI storage location as a stable address-space, offset and width tuple.
[[nodiscard]] rpc::JsonValue storage_location_json(const core::StorageLocation& location) {
    return rpc::JsonValue::Object{{"space", std::string{location.space.name()}},
                                  {"offset", std::to_string(location.offset)},
                                  {"size", static_cast<std::int64_t>(location.size)}};
}

/// Restores a bounded storage-location vector from one versioned signature record.
[[nodiscard]] std::vector<core::StorageLocation> parse_storage_locations(const rpc::JsonValue& value,
                                                                          std::string_view label) {
    if (!value.is_array())
        throw std::runtime_error("Generated artifact " + std::string(label) + " must be an array");
    std::vector<core::StorageLocation> result;
    result.reserve(value.array().size());
    for (const auto& item : value.array()) {
        if (!item.is_object() || !item.at("space").is_string())
            throw std::runtime_error("Generated artifact " + std::string(label) + " contains an invalid location");
        result.emplace_back(item.at("space").string(), parse_u64(item.at("offset"), "ABI storage offset"),
                            parse_u32(item.at("size"), "ABI storage size"));
    }
    return result;
}

/// Persists the exact typed ABI snapshot recovered from native decompiler input for later source-map and MASM use.
[[nodiscard]] rpc::JsonValue function_signature_json(const core::FunctionSignature& signature) {
    rpc::JsonValue::Array parameters;
    parameters.reserve(signature.parameters.size());
    for (const auto& parameter : signature.parameters) {
        rpc::JsonValue::Array storage;
        storage.reserve(parameter.storage.size());
        for (const auto& location : parameter.storage)
            storage.emplace_back(storage_location_json(location));
        parameters.emplace_back(rpc::JsonValue::Object{
            {"name", parameter.name}, {"typeId", parameter.type.value()}, {"storage", std::move(storage)},
            {"ordinal", static_cast<std::int64_t>(parameter.ordinal)}, {"indirect", parameter.indirect},
            {"comment", parameter.comment}, {"id", parameter.id}});
    }
    rpc::JsonValue::Array return_storage;
    return_storage.reserve(signature.return_storage.size());
    for (const auto& location : signature.return_storage)
        return_storage.emplace_back(storage_location_json(location));
    return rpc::JsonValue::Object{
        {"parameters", std::move(parameters)}, {"comment", signature.comment},
        {"returnTypeId", signature.return_type.value()}, {"returnStorage", std::move(return_storage)},
        {"callingConvention", rpc::JsonValue::Object{{"name", signature.calling_convention.name},
                                                       {"compilerSpecId", signature.calling_convention.compiler_spec_id}}},
        {"variadic", signature.variadic}, {"noReturn", signature.no_return},
        {"inlineHint", signature.inline_hint}, {"thisCall", signature.this_call}, {"source", signature.source}};
}

/// Restores the exact typed ABI snapshot retained with one generated-source presentation.
[[nodiscard]] core::FunctionSignature parse_function_signature(const rpc::JsonValue& value) {
    if (!value.is_object() || !value.at("parameters").is_array() || !value.at("returnTypeId").is_string() ||
        !value.at("callingConvention").is_object())
        throw std::runtime_error("Generated artifact function signature has an invalid shape");
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{value.at("returnTypeId").string()};
    signature.return_storage = parse_storage_locations(value.at("returnStorage"), "return storage");
    signature.comment = value.at("comment").string();
    const auto& calling_convention = value.at("callingConvention");
    signature.calling_convention.name = calling_convention.at("name").string();
    signature.calling_convention.compiler_spec_id = calling_convention.at("compilerSpecId").string();
    signature.variadic = value.at("variadic").boolean();
    signature.no_return = value.at("noReturn").boolean();
    signature.inline_hint = value.at("inlineHint").boolean();
    signature.this_call = value.at("thisCall").boolean();
    signature.source = value.at("source").string();
    signature.parameters.reserve(value.at("parameters").array().size());
    for (const auto& parameter : value.at("parameters").array()) {
        if (!parameter.is_object() || !parameter.at("typeId").is_string() || !parameter.at("ordinal").is_integer() ||
            !parameter.at("indirect").is_boolean())
            throw std::runtime_error("Generated artifact function parameter has an invalid shape");
        core::FunctionParameter restored;
        restored.name = parameter.at("name").string();
        restored.type = core::DataTypeId{parameter.at("typeId").string()};
        restored.storage = parse_storage_locations(parameter.at("storage"), "parameter storage");
        restored.ordinal = parse_u32(parameter.at("ordinal"), "parameter ordinal");
        restored.indirect = parameter.at("indirect").boolean();
        restored.comment = parameter.at("comment").string();
        restored.id = parameter.at("id").string();
        signature.parameters.push_back(std::move(restored));
    }
    return signature;
}

/// Converts a local variable binding into a versioned JSON object, including ABI pieces and live-range scope.
/// @param variable Generated local identity and recovered storage/type facts.
/// @return Portable object that can be restored without retaining a native decompiler pointer.
[[nodiscard]] rpc::JsonValue variable_json(const core::VariableDescription& variable) {
    rpc::JsonValue::Array storage;
    for (const auto& piece : variable.storage.pieces)
        storage.emplace_back(rpc::JsonValue::Object{
            {"space", std::string(piece.space.name())}, {"offset", std::to_string(piece.offset)},
            {"size", static_cast<std::int64_t>(piece.size)}});
    rpc::JsonValue::Array live_ranges;
    for (const auto& range : variable.live_ranges)
        live_ranges.emplace_back(rpc::JsonValue::Object{
            {"startSpace", std::string(range.start.space.name())},
            {"startOffset", std::to_string(range.start.offset)},
            {"endSpace", std::string(range.end.space.name())},
            {"endOffset", std::to_string(range.end.offset)}});
    return rpc::JsonValue::Object{
        {"id", variable.id.value()}, {"nameState", std::string(fact_state_name(variable.name_state))},
        {"name", variable.name}, {"typeState", std::string(fact_state_name(variable.type_state))},
        {"type", variable.type.value()}, {"storageState", std::string(fact_state_name(variable.storage_state))},
        {"storage", std::move(storage)}, {"liveRangesState", std::string(fact_state_name(variable.live_ranges_state))},
        {"liveRanges", std::move(live_ranges)}, {"source", variable.source}, {"isolated", variable.isolated},
        {"committed", variable.committed},
        {"firstUseAddress", variable.first_use_address ? rpc::JsonValue{std::to_string(*variable.first_use_address)}
                                                        : rpc::JsonValue{}}};
}

/// Restores one local binding after validating every identity, state, address, and storage piece.
/// @param value JSON object produced by `variable_json` for one source artifact generation.
/// @return Owned variable description with no process-local native dependencies.
/// @throws std::runtime_error when a required field is missing or malformed.
[[nodiscard]] core::VariableDescription parse_variable(const rpc::JsonValue& value) {
    if (!value.is_object())
        throw std::runtime_error("Generated artifact local binding must be an object");
    core::VariableDescription variable;
    variable.id = core::EntityId{value.at("id").string()};
    variable.name_state = parse_fact_state(value.at("nameState"));
    variable.name = value.at("name").string();
    variable.type_state = parse_fact_state(value.at("typeState"));
    variable.type = core::DataTypeId{value.at("type").string()};
    variable.storage_state = parse_fact_state(value.at("storageState"));
    for (const auto& piece : value.at("storage").array()) {
        variable.storage.pieces.emplace_back(piece.at("space").string(), parse_u64(piece.at("offset"), "storage offset"),
                                             parse_u32(piece.at("size"), "storage size"));
    }
    variable.live_ranges_state = parse_fact_state(value.at("liveRangesState"));
    for (const auto& range : value.at("liveRanges").array()) {
        variable.live_ranges.push_back(core::AddressRange{
            core::Address{core::AddressSpaceId{range.at("startSpace").string()},
                         parse_u64(range.at("startOffset"), "live-range start")},
            core::Address{core::AddressSpaceId{range.at("endSpace").string()},
                         parse_u64(range.at("endOffset"), "live-range end")}});
    }
    variable.source = value.at("source").string();
    variable.isolated = value.at("isolated").boolean();
    variable.committed = value.at("committed").boolean();
    if (const auto* first_use = value.find("firstUseAddress"); first_use != nullptr && !first_use->is_null())
        variable.first_use_address = parse_u64(*first_use, "first-use address");
    return variable;
}

/// Converts verified imported-call ABI facts into the durable source-artifact representation.
[[nodiscard]] rpc::JsonValue imported_call_json(const core::SourceMaterializationImportedFunctionCall& call) {
    const auto string_array = [](const std::vector<std::string>& values) {
        rpc::JsonValue::Array result;
        result.reserve(values.size());
        for (const auto& value : values)
            result.emplace_back(value);
        return result;
    };
    const auto boolean_array = [](const std::vector<bool>& values) {
        rpc::JsonValue::Array result;
        result.reserve(values.size());
        for (const auto value : values)
            result.emplace_back(value);
        return result;
    };
    return rpc::JsonValue::Object{
        {"importedSymbolName", call.imported_symbol_name}, {"callName", call.call_name},
        {"libraryName", call.library_name}, {"libraryHeaderPath", call.library_header_path},
        {"parameterTypeSpellings", string_array(call.parameter_type_spellings)},
        {"typedObjectPointerParameters", boolean_array(call.typed_object_pointer_parameters)},
        {"pointerParameters", boolean_array(call.pointer_parameters)},
        {"pointerPointeeTypeSpellings", string_array(call.pointer_pointee_type_spellings)},
        {"voidPointerParameters", boolean_array(call.void_pointer_parameters)},
        {"pointerReturn", call.pointer_return},
        {"integralUnionMemberNames", string_array(call.integral_union_member_names)},
        {"exactDirectCall", call.exact_direct_call}, {"returnPointerType", call.return_pointer_type},
        {"returnTypeId", call.return_type_id},
        {"pointerWidthScalarParameters", boolean_array(call.pointer_width_scalar_parameters)}};
}

/// Restores one verified imported-call binding after validating its bounded ABI metadata arrays.
[[nodiscard]] core::SourceMaterializationImportedFunctionCall parse_imported_call(const rpc::JsonValue& value) {
    if (!value.is_object())
        throw std::runtime_error("Generated artifact imported-function binding must be an object");
    const auto parse_strings = [](const rpc::JsonValue& item, std::string_view label) {
        if (!item.is_array())
            throw std::runtime_error("Generated artifact " + std::string(label) + " must be an array");
        std::vector<std::string> result;
        result.reserve(item.array().size());
        for (const auto& value : item.array()) {
            if (!value.is_string())
                throw std::runtime_error("Generated artifact " + std::string(label) + " entries must be strings");
            result.push_back(value.string());
        }
        return result;
    };
    const auto parse_booleans = [](const rpc::JsonValue& item, std::string_view label) {
        if (!item.is_array())
            throw std::runtime_error("Generated artifact " + std::string(label) + " must be an array");
        std::vector<bool> result;
        result.reserve(item.array().size());
        for (const auto& value : item.array()) {
            if (!value.is_boolean())
                throw std::runtime_error("Generated artifact " + std::string(label) + " entries must be booleans");
            result.push_back(value.boolean());
        }
        return result;
    };
    const auto* pointer_return = value.find("pointerReturn");
    if (pointer_return == nullptr || !pointer_return->is_boolean())
        throw std::runtime_error("Generated artifact imported-function pointer return must be a boolean");
    return core::SourceMaterializationImportedFunctionCall{
        .imported_symbol_name = value.at("importedSymbolName").string(),
        .call_name = value.at("callName").string(),
        .library_name = value.at("libraryName").string(),
        .library_header_path = value.at("libraryHeaderPath").string(),
        .parameter_type_spellings = parse_strings(value.at("parameterTypeSpellings"), "parameter type spellings"),
        .typed_object_pointer_parameters =
            parse_booleans(value.at("typedObjectPointerParameters"), "typed object-pointer parameters"),
        .pointer_parameters = parse_booleans(value.at("pointerParameters"), "pointer parameters"),
        .pointer_pointee_type_spellings =
            parse_strings(value.at("pointerPointeeTypeSpellings"), "pointer pointee type spellings"),
        .void_pointer_parameters = parse_booleans(value.at("voidPointerParameters"), "void-pointer parameters"),
        .pointer_return = pointer_return->boolean(),
        .integral_union_member_names =
            parse_strings(value.at("integralUnionMemberNames"), "integral union member names"),
        .exact_direct_call = value.find("exactDirectCall") && value.at("exactDirectCall").boolean(),
        .return_pointer_type = value.find("returnPointerType") ? value.at("returnPointerType").string() : std::string{},
        .return_type_id = value.find("returnTypeId") ? value.at("returnTypeId").string() : std::string{},
        .pointer_width_scalar_parameters = value.find("pointerWidthScalarParameters")
            ? parse_booleans(value.at("pointerWidthScalarParameters"), "pointer-width scalar parameters")
            : std::vector<bool>{}};
}

} // namespace generated_function_artifact_detail

export namespace recode::runtime::rpc::service::source {

using recode::runtime::rpc::JsonValue;

/// Captures one direct callee property that can affect generated caller text or its include graph.
struct GeneratedFunctionCalleeDependency final {
    /// Stable project identity of the resolved callee.
    std::string function_id;
    /// Canonical function name used by source-call rewriting.
    std::string name;
    /// Canonical namespace used by source-call qualification.
    std::string namespace_name;
    /// Stable source-facing name used to recognize native call spellings.
    std::string source_name;
    /// Current root-relative generated header path; empty when this callee has no managed header assignment.
    std::string header_path;

    friend auto operator<=>(const GeneratedFunctionCalleeDependency&, const GeneratedFunctionCalleeDependency&) =
        default;
};

/// Stores one immutable generated C artifact and its source/navigation mappings.
/// It owns serialized DTO snapshots so tree, map, and symbol-resolution calls observe the same publication.
struct GeneratedFunctionArtifact final {
    /// Current durable presentation schema; version changes force stale generated text to rebuild from native inputs.
    // Version 7 stores function declaration maps; version 9 records direct callee source dependencies; version 10
    // fixes namespace-wrapped declaration extraction and adapts mismatched direct-call arities; version 11 removes
    // native free-function qualifications that conflict with collision-resolved source namespaces; version 12
    // removes function-local fallback global declarations because globals now live in inline headers; version 19
    // preserves compact local type roots in source-only presentations for implementation include closure; version 20
    // invalidates cached source text after generic C++ post-processing changes so regenerated files use current rules;
    // version 21 invalidates source generated before thiscall receiver arguments were included in call-arity checks;
    // version 22 persists structured hidden-return ABI metadata for declaration and header regeneration;
    // version 23 rebuilds import bindings and implicit global declarations from native address provenance;
    // version 24 counts arity through named C++ casts in call arguments;
    // version 25 preserves initialized bytes for unmodeled read-only mappings; version 26 retains import-call ABI
    // bindings required when grouped implementations are rebuilt from durable function artifacts.
    // Version 27 rebuilds ordinary source composed before typed member-to-pointer repair; version 28 retains C
    // language linkage recovered from native decompiler input so MASM never has to inspect generated C++; version 29
    // persists the exact recovered typed ABI so source maps and later file workers do not parse generated C++.
    // Version 31 retains exact direct-call ABI bindings and rebuilds sources after global/opaque-load repairs.
    // Version 32 preserves callable result type identities and repairs native register result boundaries.
    // Version 33 retains address-valued scalar formals and native CALL result evidence during source rebuilds.
    // Version 34 invalidates source that used native-only instead of effective emitted call prototypes.
    // Version 35 retains formal parameter evidence and reconciles raw call-result assignments.
    // Version 36 resolves unqualified global stores against their emitted function namespace.
    // Version 37 preserves global identities and resolves address stores against emitted declarations.
    // Version 38 adapts bare address stores even when the global declaration is absent from function metadata.
    // Version 39 isolates recovered CRT definitions from host SDK import declarations.
    static constexpr std::int64_t presentation_schema_version{39};

    /// Reports whether a durable source presentation was produced by the current source-generation rules.
    /// Older schemas remain parseable as cached data, but their generated source must be rebuilt from native input.
    [[nodiscard]] static bool has_current_presentation_schema(const JsonValue& value) noexcept {
        if (!value.is_object())
            return false;
        const auto* schema_version = value.find("schemaVersion");
        return schema_version != nullptr && schema_version->is_integer() &&
               schema_version->integer() == presentation_schema_version;
    }

    /// Reports whether cached generated source reflects the current typed signature.
    /// Signature origin metadata is excluded because it describes provenance, not emitted C++ bytes.
    [[nodiscard]] static bool source_signature_matches(
        const JsonValue& presentation,
        const std::optional<recode::core::FunctionSignature>& current_signature) {
        if (!current_signature)
            return true;
        if (!presentation.is_object())
            return false;
        const auto* stored_signature = presentation.find("signature");
        if (stored_signature == nullptr || !stored_signature->is_object())
            return false;

        auto expected = generated_function_artifact_detail::function_signature_json(*current_signature);
        auto stored = *stored_signature;
        expected.object().erase("source");
        stored.object().erase("source");
        return expected.stringify() == stored.stringify();
    }

    /// Complete generated C source for this function.
    std::string source;
    /// Whether this presentation retains the debugger-only High-Pcode graph and source-navigation mappings.
    /// Source-text reads and queued file publication may retain only source/ABI/local bindings; graph consumers must
    /// rebuild from durable native provenance when this flag is false.
    bool high_pcode_complete{true};
    /// Whether native ABI recovery found a hidden first parameter for aggregate return storage.
    bool has_hidden_return_parameter{};
    /// Whether the source declaration recovered from native decompiler input has C language linkage.
    bool c_linkage{};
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
    /// Unique local types needed to resolve declarations while publishing source without retaining the High-Pcode graph.
    JsonValue::Array source_local_types;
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
    /// Direct callee identity, spelling, namespace, and header-path inputs used to build this presentation.
    std::vector<GeneratedFunctionCalleeDependency> callee_dependencies;
    /// Verified import signatures used to preserve C++ argument conversions in later grouped-file publication.
    std::vector<recode::core::SourceMaterializationImportedFunctionCall> imported_function_calls;
    /// The entries associated with this generated function artifact.
    JsonValue::Array entries;
    /// The instruction mappings associated with this generated function artifact.
    JsonValue::Array instruction_mappings;
    /// The instruction coverage mappings associated with this generated function artifact.
    JsonValue::Array instruction_coverage_mappings;

    /// Converts every RPC-ready field to JSON so the durable sidecar can replace the process-local LRU after restart.
    /// @return Versioned portable projection including the exact typed signature captured during native generation.
    [[nodiscard]] JsonValue to_json() const {
        JsonValue::Array serialized_globals;
        for (const auto& global : globals)
            serialized_globals.emplace_back(JsonValue::Object{{"id", global.id}, {"name", global.name},
                                                               {"namespaceName", global.namespace_name},
                                                               {"typeId", global.type_id}, {"space", global.space},
                                                               {"address", std::to_string(global.address)},
                                                               {"size", static_cast<std::int64_t>(global.size)}});
        JsonValue::Array serialized_callee_dependencies;
        serialized_callee_dependencies.reserve(callee_dependencies.size());
        for (const auto& callee : callee_dependencies)
            serialized_callee_dependencies.emplace_back(JsonValue::Object{
                {"functionId", callee.function_id}, {"name", callee.name},
                {"namespaceName", callee.namespace_name}, {"sourceName", callee.source_name},
                {"headerPath", callee.header_path}});
        JsonValue::Array serialized_imported_function_calls;
        serialized_imported_function_calls.reserve(imported_function_calls.size());
        for (const auto& call : imported_function_calls)
            serialized_imported_function_calls.emplace_back(
                generated_function_artifact_detail::imported_call_json(call));
        JsonValue::Object serialized_locals;
        for (const auto& [identity, variable] : local_symbol_bindings)
            serialized_locals.emplace(identity, generated_function_artifact_detail::variable_json(variable));
        return JsonValue::Object{
            {"schemaVersion", presentation_schema_version}, {"source", source},
            {"highPcodeComplete", high_pcode_complete},
            {"hasHiddenReturnParameter", has_hidden_return_parameter}, {"cLinkage", c_linkage},
            {"signature", signature ? generated_function_artifact_detail::function_signature_json(*signature)
                                    : JsonValue{}},
            {"highPcode", high_pcode},
            {"highPcodeOperations", high_pcode_operations}, {"highPcodeValues", high_pcode_values},
            {"highPcodeLocalVariables", high_pcode_local_variables}, {"sourceLocalTypes", source_local_types},
            {"localSymbolBindings", std::move(serialized_locals)},
            {"highPcodeInstructions", high_pcode_instructions}, {"highControlFlowBlocks", high_control_flow_blocks},
            {"highControlFlowEdges", high_control_flow_edges}, {"highPcodeSourceNodes", high_pcode_source_nodes},
            {"globals", std::move(serialized_globals)},
            {"calleeDependencies", std::move(serialized_callee_dependencies)},
            {"importedFunctionCalls", std::move(serialized_imported_function_calls)}, {"entries", entries},
            {"instructionMappings", instruction_mappings}, {"instructionCoverageMappings", instruction_coverage_mappings}};
    }

    /// Restores only the bounded fields needed for a durable source-text cache hit.
    /// Graph and navigation arrays are intentionally left unloaded; their consumers rebuild from native provenance.
    /// @param value Persisted presentation for the current generated-source schema.
    /// @param recovered_signature Compatibility fallback for source presentations without a typed signature field.
    /// @param dependencies Indexed callee dependencies that matched the current project snapshot.
    /// @return A source-only artifact that retains the exact ABI linkage facts used by MASM generation.
    /// @throws std::runtime_error when a persisted source-only field has an invalid type.
    [[nodiscard]] static GeneratedFunctionArtifact from_source_text_json(
        const JsonValue& value, std::optional<recode::core::FunctionSignature> recovered_signature,
        std::vector<GeneratedFunctionCalleeDependency> dependencies) {
        if (!value.is_object())
            throw std::runtime_error("Generated artifact source-text presentation must be an object");
        const auto* source_text = value.find("source");
        if (source_text == nullptr || !source_text->is_string())
            throw std::runtime_error("Generated artifact source-text presentation must contain source text");

        GeneratedFunctionArtifact artifact;
        artifact.source = source_text->string();
        if (const auto* signature = value.find("signature"); signature != nullptr && !signature->is_null())
            artifact.signature = generated_function_artifact_detail::parse_function_signature(*signature);
        else
            artifact.signature = std::move(recovered_signature);
        artifact.callee_dependencies = std::move(dependencies);
        artifact.high_pcode_complete = false;
        if (const auto* hidden_return = value.find("hasHiddenReturnParameter"); hidden_return != nullptr) {
            if (!hidden_return->is_boolean())
                throw std::runtime_error("Generated artifact hidden return flag must be a boolean");
            artifact.has_hidden_return_parameter = hidden_return->boolean();
        }
        if (const auto* c_linkage = value.find("cLinkage"); c_linkage != nullptr) {
            if (!c_linkage->is_boolean())
                throw std::runtime_error("Generated artifact C-linkage state must be a boolean");
            artifact.c_linkage = c_linkage->boolean();
        }
        if (const auto* local_variables = value.find("highPcodeLocalVariables");
            local_variables != nullptr && local_variables->is_array())
            artifact.high_pcode_local_variables = local_variables->array();
        if (const auto* source_local_types = value.find("sourceLocalTypes"); source_local_types != nullptr) {
            if (!source_local_types->is_array())
                throw std::runtime_error("Generated artifact source local types must be an array");
            artifact.source_local_types = source_local_types->array();
        }
        if (const auto* global_values = value.find("globals")) {
            if (!global_values->is_array())
                throw std::runtime_error("Generated artifact globals must be an array");
            artifact.globals.reserve(global_values->array().size());
            for (const auto& global_value : global_values->array()) {
                std::string namespace_name;
                if (const auto* namespace_value = global_value.find("namespaceName");
                    namespace_value != nullptr && namespace_value->is_string())
                    namespace_name = namespace_value->string();
                artifact.globals.push_back(GeneratedGlobalSymbol{
                    global_value.at("id").string(), global_value.at("name").string(), global_value.at("typeId").string(),
                    global_value.at("space").string(),
                    generated_function_artifact_detail::parse_u64(global_value.at("address"), "global address"),
                    generated_function_artifact_detail::parse_u32(global_value.at("size"), "global size"),
                    std::move(namespace_name)});
            }
        }
        if (const auto* imported_calls = value.find("importedFunctionCalls"); imported_calls != nullptr) {
            if (!imported_calls->is_array())
                throw std::runtime_error("Generated artifact imported-function bindings must be an array");
            artifact.imported_function_calls.reserve(imported_calls->array().size());
            for (const auto& imported_call : imported_calls->array())
                artifact.imported_function_calls.push_back(
                    generated_function_artifact_detail::parse_imported_call(imported_call));
        }
        return artifact;
    }

    /// Restores one RPC-ready projection after checking its schema and reconstructing strongly typed local bindings.
    /// @param value Parsed JSON object produced by `to_json`.
    /// @param recovered_signature Compatibility fallback for artifact rows without a persisted signature.
    /// @return Reusable generated artifact detached from the current process cache.
    /// @throws std::runtime_error when schema, graph arrays, globals, or local bindings are malformed.
    [[nodiscard]] static GeneratedFunctionArtifact from_json(const JsonValue& value,
                                                              std::optional<recode::core::FunctionSignature>
                                                                  recovered_signature = std::nullopt) {
        if (!value.is_object() || !value.at("schemaVersion").is_integer() ||
            value.at("schemaVersion").integer() < 1 ||
            value.at("schemaVersion").integer() > presentation_schema_version)
            throw std::runtime_error("Generated artifact presentation schema is unsupported");
        GeneratedFunctionArtifact artifact;
        artifact.source = value.at("source").string();
        if (const auto* high_pcode_complete = value.find("highPcodeComplete"); high_pcode_complete != nullptr) {
            if (!high_pcode_complete->is_boolean())
                throw std::runtime_error("Generated artifact High-Pcode completeness must be a boolean");
            artifact.high_pcode_complete = high_pcode_complete->boolean();
        }
        artifact.high_pcode = value.at("highPcode").string();
        if (const auto* hidden_return = value.find("hasHiddenReturnParameter"); hidden_return != nullptr) {
            if (!hidden_return->is_boolean())
                throw std::runtime_error("Generated artifact hidden return flag must be a boolean");
            artifact.has_hidden_return_parameter = hidden_return->boolean();
        }
        if (const auto* c_linkage = value.find("cLinkage"); c_linkage != nullptr) {
            if (!c_linkage->is_boolean())
                throw std::runtime_error("Generated artifact C-linkage state must be a boolean");
            artifact.c_linkage = c_linkage->boolean();
        }
        if (const auto* signature = value.find("signature"); signature != nullptr && !signature->is_null())
            artifact.signature = generated_function_artifact_detail::parse_function_signature(*signature);
        else
            artifact.signature = std::move(recovered_signature);
        artifact.high_pcode_operations = value.at("highPcodeOperations").array();
        artifact.high_pcode_values = value.at("highPcodeValues").array();
        artifact.high_pcode_local_variables = value.at("highPcodeLocalVariables").array();
        if (const auto* source_local_types = value.find("sourceLocalTypes"); source_local_types != nullptr) {
            if (!source_local_types->is_array())
                throw std::runtime_error("Generated artifact source local types must be an array");
            artifact.source_local_types = source_local_types->array();
        }
        for (const auto& [identity, variable] : value.at("localSymbolBindings").object())
            artifact.local_symbol_bindings.emplace(
                identity, generated_function_artifact_detail::parse_variable(variable));
        artifact.high_pcode_instructions = value.at("highPcodeInstructions").array();
        artifact.high_control_flow_blocks = value.at("highControlFlowBlocks").array();
        artifact.high_control_flow_edges = value.at("highControlFlowEdges").array();
        artifact.high_pcode_source_nodes = value.at("highPcodeSourceNodes").array();
        for (const auto& global_value : value.at("globals").array()) {
            std::string namespace_name;
            if (const auto* namespace_value = global_value.find("namespaceName");
                namespace_value != nullptr && namespace_value->is_string())
                namespace_name = namespace_value->string();
            artifact.globals.push_back(GeneratedGlobalSymbol{
                global_value.at("id").string(), global_value.at("name").string(), global_value.at("typeId").string(),
                global_value.at("space").string(),
                generated_function_artifact_detail::parse_u64(global_value.at("address"), "global address"),
                generated_function_artifact_detail::parse_u32(global_value.at("size"), "global size"),
                std::move(namespace_name)});
        }
        if (const auto* dependencies = value.find("calleeDependencies"); dependencies != nullptr) {
            if (!dependencies->is_array())
                throw std::runtime_error("Generated artifact callee dependencies must be an array");
            artifact.callee_dependencies.reserve(dependencies->array().size());
            for (const auto& dependency : dependencies->array()) {
                if (!dependency.is_object())
                    throw std::runtime_error("Generated artifact callee dependency must be an object");
                artifact.callee_dependencies.push_back({dependency.at("functionId").string(),
                                                        dependency.at("name").string(),
                                                        dependency.at("namespaceName").string(),
                                                        dependency.at("sourceName").string(),
                                                        dependency.at("headerPath").string()});
            }
        }
        if (const auto* imported_calls = value.find("importedFunctionCalls"); imported_calls != nullptr) {
            if (!imported_calls->is_array())
                throw std::runtime_error("Generated artifact imported-function bindings must be an array");
            artifact.imported_function_calls.reserve(imported_calls->array().size());
            for (const auto& imported_call : imported_calls->array())
                artifact.imported_function_calls.push_back(
                    generated_function_artifact_detail::parse_imported_call(imported_call));
        }
        artifact.entries = value.at("entries").array();
        artifact.instruction_mappings = value.at("instructionMappings").array();
        artifact.instruction_coverage_mappings = value.at("instructionCoverageMappings").array();
        return artifact;
    }
};

} // namespace recode::runtime::rpc::service::source
