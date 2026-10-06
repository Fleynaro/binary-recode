// Module purpose: This module simplifies high-level p-code for RPC presentation, providing readable analysis output
// without changing canonical low-level semantics.
export module recode.runtime.rpc.high_pcode_simplifier;

import recode.runtime.rpc.json;
import std;

export namespace recode::runtime::rpc {

/// Contracts safe COPY chains and identifies temporary SSA values the viewer may represent as labeled edges.
/// @param full_graph A complete backend-owned High P-Code graph in the shared RPC JSON shape.
/// @return A Simplified graph with stable surviving IDs, rewritten dependencies, and provenance.
/// @throws std::exception when the input graph violates the required RPC JSON shape.
[[nodiscard]] JsonValue simplify_high_pcode_graph(const JsonValue& full_graph);

} // namespace recode::runtime::rpc

namespace recode::runtime::rpc {
namespace {

/// Describes one pure COPY edge that can be removed without changing fan-out or storage meaning.
struct CopyAliasCandidate final {
    /// Logical operation identity propagated across runtime boundaries.
    std::string operation_id;
    /// Instruction address containing the removable COPY operation.
    std::string operation_address;
    /// Output value identity produced by the COPY operation.
    std::string output_value_id;
    /// Input value identity that the COPY operation aliases.
    std::string input_value_id;
};

/// Describes the original nodes and operations represented by one resolved alias path.
struct ResolvedAlias final {
    /// Original source value identity reached by following the COPY chain.
    std::string source_value_id;
    /// Original value identities in the copy chain collapsed into this alias.
    std::vector<std::string> original_value_ids;
    /// P-code operation identities bypassed while resolving this alias.
    std::vector<std::string> bypassed_operation_ids;
    /// Instruction addresses containing the bypassed P-code operations.
    std::vector<std::string> bypassed_operation_addresses;
};

/// Associates each removed temporary value with the stable operation and source that absorb its identity.
struct AliasIdentity final {
    /// Temporary value identity being mapped to its surviving operation.
    std::string value_id;
    /// Logical operation identity propagated across runtime boundaries.
    std::string operation_id;
};

/// Returns a required string field from a backend-produced JSON object.
/// @param value JSON value to encode, validate, or store.
/// @param name Name to resolve, look up, or assign.
[[nodiscard]] const std::string& string_member(const JsonValue& value, std::string_view name) {
    return value.at(name).string();
}

/// Returns true when an optional HighVariable or source-symbol field identifies user-visible storage.
/// @param value JSON value to encode, validate, or store.
[[nodiscard]] bool has_semantic_identity(const JsonValue& value) {
    for (const std::string_view name : {"highVariable", "symbolId", "symbolName"}) {
        const auto* member = value.find(name);
        if (member != nullptr && !member->is_null() && (!member->is_string() || !member->string().empty()))
            return true;
    }
    return false;
}

/// Rejects operations whose memory, control, call, merge, or type semantics must remain visible.
/// @param operation JSON operation value to validate and dispatch.
[[nodiscard]] bool is_semantic_boundary(const JsonValue& operation) {
    const auto& category = string_member(operation, "category");
    if (category == "memory" || category == "call" || category == "branch" || category == "merge" || category == "cast")
        return true;

    const auto& opcode = string_member(operation, "opcode");
    return opcode == "LOAD" || opcode == "STORE" || opcode == "RETURN" || opcode == "BRANCH" || opcode == "CBRANCH" ||
           opcode == "BRANCHIND" || opcode == "CALL" || opcode == "CALLIND" || opcode == "CALLOTHER" ||
           opcode == "MULTIEQUAL";
}

/// Allows transparent copies to feed a return directly while retaining other semantic boundaries.
/// @param consumer P-code consumer operation that determines whether contraction is safe.
[[nodiscard]] bool allows_copy_contraction_at_consumer(const JsonValue& consumer) {
    return !is_semantic_boundary(consumer) || string_member(consumer, "opcode") == "RETURN";
}

/// Resolves one already-vetted alias path iteratively to avoid recursion and repeated graph-wide analysis.
/// @param value_id P-code value identity to resolve through the alias map.
/// @param candidates Candidate values to filter or select from.
/// @param removable Copy-chain aliases eligible for removal after contraction.
[[nodiscard]] ResolvedAlias resolve_alias(std::string_view value_id,
                                          const std::unordered_map<std::string, CopyAliasCandidate>& candidates,
                                          const std::unordered_set<std::string>& removable) {
    std::vector<const CopyAliasCandidate*> path;
    std::string source_value_id{value_id};
    while (removable.contains(source_value_id)) {
        const auto& candidate = candidates.at(source_value_id);
        path.push_back(&candidate);
        source_value_id = candidate.input_value_id;
    }

    ResolvedAlias resolved{source_value_id, {source_value_id}, {}, {}};
    resolved.original_value_ids.reserve(path.size() + 1U);
    resolved.bypassed_operation_ids.reserve(path.size());
    resolved.bypassed_operation_addresses.reserve(path.size());
    for (auto iterator = path.rbegin(); iterator != path.rend(); ++iterator) {
        resolved.original_value_ids.push_back((*iterator)->output_value_id);
        resolved.bypassed_operation_ids.push_back((*iterator)->operation_id);
        resolved.bypassed_operation_addresses.push_back((*iterator)->operation_address);
    }
    return resolved;
}

/// Finds all acyclic candidate aliases in linear time and conservatively excludes paths leading into loops.
/// @param candidates Candidate values to filter or select from.
[[nodiscard]] std::unordered_set<std::string>
find_removable_aliases(const std::unordered_map<std::string, CopyAliasCandidate>& candidates) {
    std::unordered_map<std::string, std::uint8_t> state;
    state.reserve(candidates.size());
    for (const auto& [output_value_id, candidate] : candidates) {
        static_cast<void>(candidate);
        if (state.contains(output_value_id))
            continue;

        std::vector<std::string> path;
        auto current = output_value_id;
        while (candidates.contains(current) && !state.contains(current)) {
            state.emplace(current, std::uint8_t{1});
            path.push_back(current);
            current = candidates.at(current).input_value_id;
        }
        const bool acyclic = !candidates.contains(current) || state.at(current) == 2U;
        for (auto iterator = path.rbegin(); iterator != path.rend(); ++iterator)
            state.insert_or_assign(*iterator, acyclic ? std::uint8_t{2} : std::uint8_t{3});
    }

    std::unordered_set<std::string> removable;
    removable.reserve(candidates.size());
    for (const auto& [output_value_id, result] : state)
        if (result == 2U)
            removable.insert(output_value_id);
    return removable;
}

/// Converts stable string identities to the JSON array representation shared with the frontend.
/// @param values Ordered values supplied to the encoder or query.
[[nodiscard]] JsonValue string_array(const std::vector<std::string>& values) {
    JsonValue::Array result;
    result.reserve(values.size());
    for (const auto& value : values)
        result.emplace_back(value);
    return JsonValue{std::move(result)};
}

/// Creates node provenance fields without changing the node's stable identity or semantic metadata.
/// @param node JSON graph node to augment with provenance metadata.
/// @param operation_ids P-code operation identities attached to the provenance entry.
/// @param value_ids P-code value identities attached to the provenance entry.
void attach_node_provenance(JsonValue& node, std::vector<std::string> operation_ids,
                            std::vector<std::string> value_ids) {
    node.object().insert_or_assign("provenance", object({{"originalOperationIds", string_array(operation_ids)},
                                                         {"originalValueIds", string_array(value_ids)}}));
}

/// Creates edge provenance for one rewritten operation input in original source-to-consumer order.
/// @param alias Copy-chain alias to add to the simplification candidate set.
[[nodiscard]] JsonValue input_provenance(const ResolvedAlias& alias) {
    return object({{"sourceValueId", alias.source_value_id},
                   {"originalValueIds", string_array(alias.original_value_ids)},
                   {"bypassedOperationIds", string_array(alias.bypassed_operation_ids)},
                   {"bypassedOperationAddresses", string_array(alias.bypassed_operation_addresses)}});
}

/// Selects unnamed unique temporaries and register outputs that can be drawn as labeled operation edges.
/// @param values The simplified value records after COPY contraction and use rewriting.
/// @param operations The surviving operations whose input and output identities define graph flow.
/// @return Value IDs with one valid producer, at least one consumer, and consistent def-use metadata.
[[nodiscard]] JsonValue edge_only_values(const JsonValue::Array& values, const JsonValue::Array& operations) {
    std::unordered_map<std::string, const JsonValue*> operations_by_id;
    std::unordered_map<std::string, std::unordered_set<std::string>> consumers_by_value;
    operations_by_id.reserve(operations.size());
    consumers_by_value.reserve(values.size());
    for (const auto& operation : operations) {
        const auto& operation_id = string_member(operation, "id");
        operations_by_id.emplace(operation_id, &operation);
        for (const auto& input : operation.at("inputs").array())
            consumers_by_value[input.string()].insert(operation_id);
    }

    JsonValue::Array result;
    for (const auto& value : values) {
        const auto& kind = string_member(value, "kind");
        const auto& space = string_member(value, "space");
        const bool is_unique_temporary = kind == "temporary" && space == "unique";
        const bool is_register_value = kind == "register" && space == "register";
        if ((!is_unique_temporary && !is_register_value) || has_semantic_identity(value))
            continue;

        const auto value_id = string_member(value, "id");
        const auto* definition = value.find("definingOperationId");
        if (definition == nullptr || !definition->is_string())
            continue;
        const auto producer = operations_by_id.find(definition->string());
        if (producer == operations_by_id.end() || producer->second->at("output").is_null() ||
            producer->second->at("output").string() != value_id)
            continue;

        const auto consumers = consumers_by_value.find(value_id);
        if (consumers == consumers_by_value.end() || consumers->second.empty())
            continue;
        std::unordered_set<std::string> declared_uses;
        for (const auto& use : value.at("uses").array())
            declared_uses.insert(use.string());
        if (declared_uses != consumers->second)
            continue;

        result.emplace_back(value_id);
    }
    return JsonValue{std::move(result)};
}

} // namespace

/// Contracts safe COPY chains, records SSA provenance, and marks verified temporaries for labeled-edge rendering.
/// @param full_graph Complete P-code graph before the simplification pass.
JsonValue simplify_high_pcode_graph(const JsonValue& full_graph) {
    if (!full_graph.is_object() || !full_graph.at("operations").is_array() || !full_graph.at("values").is_array())
        throw std::invalid_argument("High P-Code graph must contain operation and value arrays");

    auto operations = full_graph.at("operations").array();
    const auto original_values = full_graph.at("values").array();
    std::unordered_map<std::string, std::size_t> value_indices;
    std::unordered_map<std::string, std::size_t> operation_indices;
    value_indices.reserve(original_values.size());
    operation_indices.reserve(operations.size());
    for (std::size_t index = 0; index < original_values.size(); ++index)
        value_indices.emplace(string_member(original_values[index], "id"), index);
    for (std::size_t index = 0; index < operations.size(); ++index)
        operation_indices.emplace(string_member(operations[index], "id"), index);

    std::unordered_map<std::string, std::size_t> use_counts;
    std::unordered_map<std::string, std::vector<std::string>> consumers;
    for (const auto& operation : operations) {
        const auto& operation_id = string_member(operation, "id");
        for (const auto& input : operation.at("inputs").array()) {
            const auto& input_id = input.string();
            ++use_counts[input_id];
            consumers[input_id].push_back(operation_id);
        }
    }

    std::unordered_map<std::string, CopyAliasCandidate> candidates;
    candidates.reserve(operations.size());
    for (const auto& operation : operations) {
        if (string_member(operation, "opcode") != "COPY" || is_semantic_boundary(operation))
            continue;
        const auto& inputs = operation.at("inputs").array();
        const auto& output = operation.at("output");
        if (inputs.size() != 1U || output.is_null())
            continue;

        const auto& input_id = inputs.front().string();
        const auto& output_id = output.string();
        const auto output_index = value_indices.find(output_id);
        const auto input_index = value_indices.find(input_id);
        const auto use_iterator = use_counts.find(output_id);
        const auto consumer_iterator = consumers.find(output_id);
        if (output_index == value_indices.end() || input_index == value_indices.end() ||
            use_iterator == use_counts.end() || use_iterator->second != 1U || consumer_iterator == consumers.end() ||
            consumer_iterator->second.size() != 1U)
            continue;

        const auto& output_value = original_values[output_index->second];
        const auto& input_value = original_values[input_index->second];
        const auto& kind = string_member(output_value, "kind");
        const auto& space = string_member(output_value, "space");
        if ((kind != "temporary" && kind != "register") || (space != "unique" && space != "register") ||
            has_semantic_identity(output_value) ||
            output_value.at("size").integer() != input_value.at("size").integer())
            continue;

        const auto consumer_index = operation_indices.find(consumer_iterator->second.front());
        if (consumer_index == operation_indices.end() ||
            !allows_copy_contraction_at_consumer(operations[consumer_index->second]))
            continue;

        const auto& operation_id = string_member(operation, "id");
        candidates.emplace(output_id,
                           CopyAliasCandidate{operation_id, string_member(operation, "address"), output_id, input_id});
    }

    const auto removable_aliases = find_removable_aliases(candidates);

    std::unordered_set<std::string> removed_operations;
    removed_operations.reserve(removable_aliases.size());
    for (const auto& output_value_id : removable_aliases)
        removed_operations.insert(candidates.at(output_value_id).operation_id);

    JsonValue::Array simplified_operations;
    simplified_operations.reserve(operations.size() - removed_operations.size());
    std::unordered_map<std::string, std::vector<std::string>> rewritten_uses;
    std::unordered_map<std::string, std::string> instruction_operation_targets;
    std::unordered_set<std::string> seen_uses;
    for (auto& operation : operations) {
        const auto& operation_id = string_member(operation, "id");
        if (removed_operations.contains(operation_id))
            continue;

        JsonValue::Array rewritten_inputs;
        JsonValue::Array input_edges;
        const auto& inputs = operation.at("inputs").array();
        rewritten_inputs.reserve(inputs.size());
        input_edges.reserve(inputs.size());
        for (const auto& input : inputs) {
            const auto& input_id = input.string();
            const auto alias = resolve_alias(input_id, candidates, removable_aliases);
            rewritten_inputs.emplace_back(alias.source_value_id);
            input_edges.push_back(input_provenance(alias));
            for (const auto& bypassed_operation_id : alias.bypassed_operation_ids)
                instruction_operation_targets.try_emplace(bypassed_operation_id, operation_id);
            if (seen_uses.insert(alias.source_value_id + "\n" + operation_id).second)
                rewritten_uses[alias.source_value_id].push_back(operation_id);
        }
        operation.object().insert_or_assign("inputs", JsonValue{std::move(rewritten_inputs)});
        operation.object().insert_or_assign("inputProvenance", JsonValue{std::move(input_edges)});
        attach_node_provenance(operation, {operation_id}, {});
        simplified_operations.push_back(std::move(operation));
    }

    std::unordered_set<std::string> resolved_instruction_targets;
    resolved_instruction_targets.reserve(instruction_operation_targets.size());
    for (const auto& [removed_operation_id, immediate_target] : instruction_operation_targets) {
        static_cast<void>(immediate_target);
        if (resolved_instruction_targets.contains(removed_operation_id))
            continue;

        std::vector<std::string> path;
        std::unordered_set<std::string> seen_path;
        auto current = removed_operation_id;
        while (!resolved_instruction_targets.contains(current)) {
            const auto target = instruction_operation_targets.find(current);
            if (target == instruction_operation_targets.end())
                break;
            if (!seen_path.insert(current).second)
                throw std::logic_error("Simplified instruction remapping contains an alias cycle");
            path.push_back(current);
            current = target->second;
        }
        if (resolved_instruction_targets.contains(current))
            current = instruction_operation_targets.at(current);

        for (const auto& operation_id : path) {
            instruction_operation_targets.insert_or_assign(operation_id, current);
            resolved_instruction_targets.insert(operation_id);
        }
    }

    JsonValue::Array simplified_values;
    simplified_values.reserve(original_values.size() - removed_operations.size());
    std::unordered_map<std::string, std::string> alias_sources;
    alias_sources.reserve(removable_aliases.size());
    for (const auto& output_value_id : removable_aliases) {
        if (alias_sources.contains(output_value_id))
            continue;
        std::vector<std::string> path;
        auto current = output_value_id;
        while (removable_aliases.contains(current) && !alias_sources.contains(current)) {
            path.push_back(current);
            current = candidates.at(current).input_value_id;
        }
        const auto source = alias_sources.contains(current) ? alias_sources.at(current) : current;
        for (const auto& alias_value_id : path)
            alias_sources.emplace(alias_value_id, source);
    }

    std::unordered_map<std::string, std::vector<AliasIdentity>> aliases_by_source;
    for (const auto& original_value : original_values) {
        const auto& alias_value_id = string_member(original_value, "id");
        const auto source = alias_sources.find(alias_value_id);
        if (source != alias_sources.end())
            aliases_by_source[source->second].push_back(
                AliasIdentity{alias_value_id, candidates.at(alias_value_id).operation_id});
    }
    for (const auto& value : original_values) {
        const auto& value_id = string_member(value, "id");
        if (removable_aliases.contains(value_id))
            continue;

        std::vector<std::string> original_value_ids{value_id};
        std::vector<std::string> original_operation_ids;
        std::unordered_set<std::string> seen_value_ids{value_id};
        std::unordered_set<std::string> seen_operation_ids;
        for (const auto& alias : aliases_by_source[value_id]) {
            if (seen_value_ids.insert(alias.value_id).second)
                original_value_ids.push_back(alias.value_id);
            if (seen_operation_ids.insert(alias.operation_id).second)
                original_operation_ids.push_back(alias.operation_id);
        }

        JsonValue simplified_value = value;
        simplified_value.object().insert_or_assign("uses", string_array(rewritten_uses[value_id]));
        attach_node_provenance(simplified_value, std::move(original_operation_ids), std::move(original_value_ids));
        simplified_values.push_back(std::move(simplified_value));
    }

    JsonValue::Object graph = full_graph.object();
    JsonValue::Array simplified_instructions;
    const auto& instructions = full_graph.at("instructions").array();
    simplified_instructions.reserve(instructions.size());
    for (const auto& instruction : instructions) {
        JsonValue rewritten_instruction = instruction;
        JsonValue::Array rewritten_instruction_operations;
        std::unordered_set<std::string> seen_operations;
        for (const auto& original_operation : instruction.at("operations").array()) {
            const auto& original_operation_id = original_operation.string();
            const auto target = instruction_operation_targets.find(original_operation_id);
            const auto& projected_operation_id =
                target == instruction_operation_targets.end() ? original_operation_id : target->second;
            if (seen_operations.insert(projected_operation_id).second)
                rewritten_instruction_operations.emplace_back(projected_operation_id);
        }
        rewritten_instruction.object().insert_or_assign("operations",
                                                        JsonValue{std::move(rewritten_instruction_operations)});
        simplified_instructions.push_back(std::move(rewritten_instruction));
    }
    const auto edge_only_value_ids = edge_only_values(simplified_values, simplified_operations);
    graph.insert_or_assign("mode", "simplified");
    graph.insert_or_assign("operations", JsonValue{std::move(simplified_operations)});
    graph.insert_or_assign("values", JsonValue{std::move(simplified_values)});
    graph.insert_or_assign("edgeOnlyValueIds", edge_only_value_ids);
    graph.insert_or_assign("instructions", JsonValue{std::move(simplified_instructions)});
    return JsonValue{std::move(graph)};
}

} // namespace recode::runtime::rpc
