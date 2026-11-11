// Module purpose: Builds typed navigation ranges from the exact emitted type and global source text.
// It contains no RPC DTO, project query, filesystem, or editor-position dependency.
export module recode.services.source_materialization.source_map_builder;

import recode.core;
import recode.services.source_materialization.type_rendering;
import recode.services.source_materialization.source_text_rewriter;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// Builds versioned half-open source ranges for generated type and global declarations.
class SourceMapBuilder final {
public:
    /// Selects the narrowest half-open source range containing one cursor, preferring an editable facet on ties.
    /// @param entries Typed mappings for one bounded generated file.
    /// @param line Zero-based cursor line.
    /// @param column Zero-based cursor column using the entries' coordinate encoding.
    /// @return The selected entry index, or no value when the cursor is not over a mapped range.
    [[nodiscard]] static core::Result<std::optional<std::size_t>>
    resolve_source_cursor(std::span<const core::SourceMapEntry> entries, std::uint32_t line, std::uint32_t column) {
        constexpr std::size_t maximum_entries = 250000U;
        if (entries.size() > maximum_entries)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Source cursor map exceeds the 250,000-entry service limit",
                                               {}});

        std::optional<std::size_t> best_index;
        std::uint32_t best_line_span = std::numeric_limits<std::uint32_t>::max();
        std::uint32_t best_column_span = std::numeric_limits<std::uint32_t>::max();
        bool best_has_edit_target{};
        for (std::size_t index{}; index < entries.size(); ++index) {
            const auto& entry = entries[index];
            if (entry.end_line < entry.start_line ||
                (entry.end_line == entry.start_line && entry.end_column < entry.start_column))
                return std::unexpected(core::Error{
                    core::DiagnosticCode::invalid_argument, "Source cursor map contains an inverted source range", {}});
            const bool after_start =
                line > entry.start_line || (line == entry.start_line && column >= entry.start_column);
            const bool before_end = line < entry.end_line || (line == entry.end_line && column < entry.end_column);
            if (!after_start || !before_end)
                continue;

            const auto line_span = entry.end_line - entry.start_line;
            const auto column_span =
                line_span == 0U ? entry.end_column - entry.start_column : std::numeric_limits<std::uint32_t>::max();
            const bool has_edit_target = !entry.edit_target.empty();
            if (!best_index || line_span < best_line_span ||
                (line_span == best_line_span && column_span < best_column_span) ||
                (line_span == best_line_span && column_span == best_column_span && has_edit_target &&
                 !best_has_edit_target)) {
                best_index = index;
                best_line_span = line_span;
                best_column_span = column_span;
                best_has_edit_target = has_edit_target;
            }
        }
        return best_index;
    }

    /// Finds byte ranges for already-resolved native markup text in one generated function source.
    /// @param request Exact source text, ordered resolved node spellings, and bounded provenance.
    /// @return Node, address-token, and statement-anchor ranges for runtime DTO adaptation.
    [[nodiscard]] static core::Result<core::SourceMaterializationFunctionMarkupMap>
    map_function_markup(const core::SourceMaterializationFunctionMarkupRequest& request) {
        if (request.maximum_source_bytes == 0U || request.maximum_nodes == 0U ||
            request.maximum_function_instructions == 0U || request.maximum_output_entries == 0U ||
            request.maximum_navigation_entries == 0U || request.maximum_search_work_bytes == 0U)
            return std::unexpected(core::Error{
                core::DiagnosticCode::invalid_argument, "Function source-map budgets must be positive", {}});
        if (request.source.size() > request.maximum_source_bytes || request.nodes.size() > request.maximum_nodes)
            return std::unexpected(core::Error{
                core::DiagnosticCode::invalid_argument, "Function source-map input exceeds its configured budget", {}});
        if (request.function_instructions.size() > request.maximum_function_instructions)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function instruction snapshot exceeds its configured budget",
                                               {}});
        if (request.instruction_provenance.size() > request.maximum_function_instructions ||
            request.pcode_provenance.size() > request.maximum_function_instructions ||
            request.debug_instruction_mappings.size() > request.maximum_navigation_entries)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function provenance exceeds its configured navigation budget",
                                               {}});
        if (!request.function && !request.function_instructions.empty())
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function instructions require their owning function snapshot",
                                               {}});
        if (request.search_start > request.source.size() || request.statement_search_start > request.source.size() ||
            request.declaration_search_start > request.source.size())
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function source-map search offsets exceed the source buffer",
                                               {}});

        core::SourceMaterializationFunctionMarkupMap result;
        const auto output_entry_count = [&] {
            return result.node_locations.size() + result.address_locations.size() + result.statement_locations.size() +
                   result.branch_condition_addresses.size() + (result.function_declaration ? 1U : 0U);
        };

        // Build this reverse-navigation aid once per function. The previous runtime callback recomputed the complete
        // function instruction index for every provenance record, making branch map generation quadratic in body size.
        if (request.function) {
            std::optional<std::uint64_t> preceding_comparison;
            for (const auto& body_range : request.function->body.ranges()) {
                auto instruction = std::ranges::lower_bound(
                    request.function_instructions, body_range.start, std::ranges::less{},
                    [](const core::Instruction& value) -> const core::Address& { return value.key.address; });
                while (instruction != request.function_instructions.end() &&
                       instruction->key.address.space == body_range.start.space &&
                       instruction->key.address.offset <= body_range.end.offset) {
                    const auto address = instruction->key.address.offset;
                    const bool conditional_branch =
                        instruction->mnemonic.starts_with("J") || instruction->mnemonic.starts_with("B");
                    if (conditional_branch && preceding_comparison) {
                        if (output_entry_count() >= request.maximum_output_entries)
                            return output_limit();
                        result.branch_condition_addresses.try_emplace(address, *preceding_comparison);
                    }
                    if (instruction->mnemonic == "CMP" || instruction->mnemonic == "TEST" ||
                        instruction->mnemonic == "TST")
                        preceding_comparison = address;
                    ++instruction;
                }
            }
        }
        if (request.function && !request.pcode_provenance.empty()) {
            std::map<std::uint32_t, const core::DecompilationPcodeOperationProvenance*> definitions;
            for (const auto& operation : request.pcode_provenance)
                if (operation.output_varnode)
                    definitions.insert_or_assign(*operation.output_varnode, std::addressof(operation));
            const auto is_comparison = [](std::uint32_t value) {
                switch (static_cast<core::PcodeOpcode>(value)) {
                    case core::PcodeOpcode::int_equal:
                    case core::PcodeOpcode::int_not_equal:
                    case core::PcodeOpcode::int_sless:
                    case core::PcodeOpcode::int_sless_equal:
                    case core::PcodeOpcode::int_less:
                    case core::PcodeOpcode::int_less_equal:
                    case core::PcodeOpcode::float_equal:
                    case core::PcodeOpcode::float_not_equal:
                    case core::PcodeOpcode::float_less:
                    case core::PcodeOpcode::float_less_equal:
                        return true;
                    default:
                        return false;
                }
            };
            for (const auto& operation : request.pcode_provenance) {
                if (operation.opcode_value != static_cast<std::uint32_t>(core::PcodeOpcode::cbranch) ||
                    operation.input_varnodes.size() < 2U)
                    continue;
                const auto instruction_key =
                    std::pair<std::string_view, std::uint64_t>{operation.address_space, operation.address};
                const auto instruction_key_for = [](const core::DecompilationInstructionProvenance& instruction) {
                    return std::pair<std::string_view, std::uint64_t>{instruction.address_space, instruction.address};
                };
                const auto instruction = std::ranges::lower_bound(request.instruction_provenance, instruction_key,
                                                                  std::ranges::less{}, instruction_key_for);
                // A normalized High-Pcode CBRANCH can share one machine address with later COPYs (for example,
                // x86 CMOV lowering). Only treat a branch-only machine instruction as a native conditional jump.
                if (instruction == request.instruction_provenance.end() ||
                    instruction_key_for(*instruction) != instruction_key ||
                    instruction->pcode_operations.size() != 1U ||
                    instruction->pcode_operations.front() != operation.sequence)
                    continue;
                const auto definition = definitions.find(operation.input_varnodes.back());
                if (definition == definitions.end() || !is_comparison(definition->second->opcode_value) ||
                    definition->second->address_space != operation.address_space ||
                    definition->second->address >= operation.address)
                    continue;
                // Some migrated functions retain exact P-code and instruction provenance but no decoded
                // instruction rows. The CBRANCH condition's SSA definition still identifies the comparison address.
                result.branch_condition_addresses.try_emplace(operation.address, definition->second->address);
            }
        }

        const auto function_node =
            std::ranges::find_if(request.nodes, [](const auto& node) { return node.element == "function"; });
        if (function_node != request.nodes.end()) {
            auto declaration_end = request.source.find('\n', request.declaration_search_start);
            if (declaration_end == std::string_view::npos)
                declaration_end = request.source.size();
            if (declaration_end > request.declaration_search_start) {
                if (output_entry_count() >= request.maximum_output_entries)
                    return output_limit();
                result.function_declaration =
                    core::SourceMaterializationTextRange{request.declaration_search_start, declaration_end};
            }
        }

        std::size_t search_cursor = request.search_start;
        std::size_t search_work_bytes{};
        const auto find_markup_text = [&](std::string_view text, std::size_t start, std::size_t end) {
            if (start > end || end > request.source.size())
                return std::pair{std::string_view::npos, false};
            if (text.empty())
                return std::pair{std::string_view::npos, false};
            const auto bounded_source = request.source.substr(start, end - start);
            const auto identifier_character = [](char value) {
                return std::isalnum(static_cast<unsigned char>(value)) != 0 || value == '_';
            };
            const bool identifier_token = std::isdigit(static_cast<unsigned char>(text.front())) == 0 &&
                                          std::ranges::all_of(text, identifier_character);
            std::size_t search_offset{};
            while (search_offset <= bounded_source.size()) {
                const auto relative_match = bounded_source.find(text, search_offset);
                const auto searched_end =
                    relative_match == std::string_view::npos
                        ? bounded_source.size()
                        : relative_match + std::min(text.size(), bounded_source.size() - relative_match);
                const auto searched_bytes = searched_end - search_offset;
                if (searched_bytes > request.maximum_search_work_bytes - search_work_bytes)
                    return std::pair{std::string_view::npos, true};
                search_work_bytes += searched_bytes;
                if (relative_match == std::string_view::npos)
                    return std::pair{std::string_view::npos, false};
                if (!identifier_token ||
                    ((relative_match == 0U || !identifier_character(bounded_source[relative_match - 1U])) &&
                     (relative_match + text.size() == bounded_source.size() ||
                      !identifier_character(bounded_source[relative_match + text.size()]))))
                    return std::pair{start + relative_match, false};
                search_offset = relative_match + 1U;
            }
            return std::pair{std::string_view::npos, false};
        };
        /// Finds one field spelling as a complete C++ identifier token outside comments and literals.
        /// @param text Field spelling supplied by native markup.
        /// @param start First byte in the current markup search window.
        /// @param end Exclusive end of the current markup search window.
        /// @return Token offset or the shared-work-budget exceeded flag.
        const auto find_markup_field_token = [&](std::string_view text, std::size_t start, std::size_t end) {
            if (start > end || end > request.source.size())
                return std::pair{std::string_view::npos, false};
            const auto identifier_character = [](char value) {
                return std::isalnum(static_cast<unsigned char>(value)) != 0 || value == '_';
            };
            if (text.empty() || std::isdigit(static_cast<unsigned char>(text.front())) != 0 ||
                !std::ranges::all_of(text, identifier_character))
                return find_markup_text(text, start, end);
            const auto raw_prefixes = std::array<std::string_view, 5>{"u8R\"", "uR\"", "UR\"", "LR\"", "R\""};
            auto offset = start;
            while (offset < end) {
                const auto remainder = request.source.substr(offset, end - offset);
                bool skipped_raw_literal{};
                for (const auto prefix : raw_prefixes) {
                    if (!remainder.starts_with(prefix))
                        continue;
                    const auto quote = offset + prefix.size() - 1U;
                    const auto open = request.source.find('(', quote + 1U);
                    if (open == std::string_view::npos || open >= end || open - quote > 17U)
                        continue;
                    const auto delimiter = request.source.substr(quote + 1U, open - quote - 1U);
                    if (std::ranges::any_of(delimiter, [](char value) {
                            return std::isspace(static_cast<unsigned char>(value)) != 0 || value == '(' ||
                                   value == ')' || value == '\\';
                        }))
                        continue;
                    std::string closing{")"};
                    closing.append(delimiter);
                    closing.push_back('"');
                    const auto close = request.source.find(closing, open + 1U);
                    offset =
                        close == std::string_view::npos || close + closing.size() > end ? end : close + closing.size();
                    skipped_raw_literal = true;
                    break;
                }
                if (skipped_raw_literal) {
                    const auto searched_bytes = offset - start;
                    if (searched_bytes > request.maximum_search_work_bytes - search_work_bytes)
                        return std::pair{std::string_view::npos, true};
                    continue;
                }
                const auto current = request.source[offset];
                const auto next = offset + 1U < end ? request.source[offset + 1U] : '\0';
                if (current == '/' && next == '/') {
                    const auto newline = request.source.find('\n', offset + 2U);
                    offset = newline == std::string_view::npos || newline >= end ? end : newline + 1U;
                    continue;
                }
                if (current == '/' && next == '*') {
                    const auto close = request.source.find("*/", offset + 2U);
                    offset = close == std::string_view::npos || close + 2U > end ? end : close + 2U;
                    continue;
                }
                if (current == '"' || current == '\'') {
                    const auto quote = current;
                    bool escaped{};
                    ++offset;
                    while (offset < end) {
                        const auto value = request.source[offset++];
                        if (escaped) {
                            escaped = false;
                        } else if (value == '\\') {
                            escaped = true;
                        } else if (value == quote) {
                            break;
                        }
                    }
                    continue;
                }
                if (identifier_character(current) && std::isdigit(static_cast<unsigned char>(current)) == 0) {
                    const auto token_start = offset;
                    while (offset < end && identifier_character(request.source[offset]))
                        ++offset;
                    if (request.source.substr(token_start, offset - token_start) == text) {
                        const auto searched_bytes = offset - start;
                        if (searched_bytes > request.maximum_search_work_bytes - search_work_bytes)
                            return std::pair{std::string_view::npos, true};
                        search_work_bytes += searched_bytes;
                        return std::pair{token_start, false};
                    }
                    continue;
                }
                ++offset;
            }
            const auto searched_bytes = end - start;
            if (searched_bytes > request.maximum_search_work_bytes - search_work_bytes)
                return std::pair{std::string_view::npos, true};
            search_work_bytes += searched_bytes;
            return std::pair{std::string_view::npos, false};
        };

        // Retain the resolved token position for every bounded markup node. P-code provenance references Clang node
        // identities directly, including nodes which do not themselves carry an instruction address. Parent-local
        // search cursors keep nested tokens inside their rendered parent expression instead of rewinding to an earlier
        // duplicate spelling in the function.
        std::unordered_map<std::uint64_t, std::size_t> node_indices;
        node_indices.reserve(request.nodes.size());
        for (std::size_t index = 0; index < request.nodes.size(); ++index)
            node_indices.try_emplace(request.nodes[index].node_id, index);
        std::map<std::uint64_t, const core::DecompilationPcodeOperationProvenance*> operations_by_sequence;
        for (const auto& operation : request.pcode_provenance)
            operations_by_sequence.try_emplace(operation.sequence, std::addressof(operation));
        std::vector<std::optional<core::SourceMaterializationTextRange>> resolved_node_locations(request.nodes.size());
        std::unordered_map<std::uint64_t, std::size_t> parent_search_cursors;
        std::unordered_map<std::uint64_t, std::size_t> statement_search_cursors;
        std::map<std::uint64_t, core::SourceMaterializationTextRange> statement_ranges;
        std::size_t next_statement_search_cursor = request.statement_search_start;

        for (std::size_t node_index = 0; node_index < request.nodes.size(); ++node_index) {
            const auto& node = request.nodes[node_index];
            if (node.emitted_text.empty())
                continue;

            std::size_t start = search_cursor;
            std::size_t end = request.source.size();
            bool parent_scoped{};
            if (node.parent_id) {
                const auto parent_index = node_indices.find(*node.parent_id);
                if (parent_index != node_indices.end() && resolved_node_locations[parent_index->second]) {
                    const auto parent_range = *resolved_node_locations[parent_index->second];
                    auto [cursor, inserted] = parent_search_cursors.try_emplace(*node.parent_id, parent_range.first);
                    static_cast<void>(inserted);
                    start = std::clamp(cursor->second, parent_range.first, parent_range.second);
                    end = parent_range.second;
                    parent_scoped = true;
                }
            }
            if (!parent_scoped && node.statement_id) {
                auto [cursor, inserted] =
                    statement_search_cursors.try_emplace(*node.statement_id, next_statement_search_cursor);
                static_cast<void>(inserted);
                // Statement tokens are emitted in Clang traversal order, while declarations and non-statement
                // markup may be serialized before them even when those tokens occur later in the C body. Keep a
                // separate forward cursor per statement so an unrelated markup match cannot skip its source range.
                start = cursor->second;
            }

            auto [match, search_exceeded] = node.element == "field"
                                                ? find_markup_field_token(node.emitted_text, start, end)
                                                : find_markup_text(node.emitted_text, start, end);
            if (search_exceeded)
                return search_limit();
            // A statement root or one of its parents may contain only part of a nested expression in the emitted
            // source. If a child token does not fit inside the parent's range, retry from this point through the
            // remaining source. For an unscoped node, retry from the first located token of its statement so a
            // parent's complete spelling can still map after one of its children was visited.
            if (match == std::string_view::npos && (parent_scoped || node.statement_id)) {
                const auto statement_range =
                    node.statement_id ? statement_ranges.find(*node.statement_id) : statement_ranges.end();
                if (parent_scoped) {
                    const auto fallback_start = statement_range != statement_ranges.end()
                                                    ? std::max(start, statement_range->second.first)
                                                    : start;
                    std::tie(match, search_exceeded) =
                        node.element == "field"
                            ? find_markup_field_token(node.emitted_text, fallback_start, request.source.size())
                            : find_markup_text(node.emitted_text, fallback_start, request.source.size());
                } else if (node.statement_id && statement_range != statement_ranges.end()) {
                    std::tie(match, search_exceeded) =
                        node.element == "field"
                            ? find_markup_field_token(node.emitted_text, statement_range->second.first,
                                                      request.source.size())
                            : find_markup_text(node.emitted_text, statement_range->second.first, request.source.size());
                    if (search_exceeded)
                        return search_limit();
                }
                if (search_exceeded)
                    return search_limit();
            }
            if (match == std::string_view::npos)
                continue;
            const core::SourceMaterializationTextRange node_range{match, match + node.emitted_text.size()};
            resolved_node_locations[node_index] = node_range;
            if (node.parent_id && parent_scoped)
                parent_search_cursors[*node.parent_id] = node_range.second;
            else if (node.statement_id) {
                auto [statement_cursor, inserted] =
                    statement_search_cursors.try_emplace(*node.statement_id, node_range.second);
                static_cast<void>(inserted);
                statement_cursor->second = std::max(statement_cursor->second, node_range.second);
                next_statement_search_cursor = std::max(next_statement_search_cursor, node_range.second);
            } else {
                search_cursor = std::max(search_cursor, node_range.second);
            }

            if (node.statement_id) {
                const auto statement = statement_ranges.find(*node.statement_id);
                if (statement == statement_ranges.end())
                    statement_ranges.emplace(*node.statement_id, node_range);
                else {
                    statement->second.first = std::min(statement->second.first, node_range.first);
                    statement->second.second = std::max(statement->second.second, node_range.second);
                }
            }

            if (!node.originating_addresses.empty() || node.selectable || node.varnode_ref ||
                node.primary_operation_ref) {
                const auto existing_node = result.node_locations.find(node.node_id);
                if (existing_node == result.node_locations.end()) {
                    if (output_entry_count() >= request.maximum_output_entries)
                        return output_limit();
                    result.node_locations.emplace(node.node_id, node_range);
                } else {
                    existing_node->second = node_range;
                }
            }
            for (const auto address : node.originating_addresses) {
                const auto indexed = result.address_locations.find(address);
                if (indexed == result.address_locations.end()) {
                    if (output_entry_count() >= request.maximum_output_entries)
                        return output_limit();
                    result.address_locations.emplace(address, node_range);
                } else {
                    auto& current = indexed->second;
                    if (current.second == 0U || node_range.second - node_range.first < current.second - current.first)
                        current = node_range;
                }
            }
        }

        for (const auto& [statement_id, range] : statement_ranges) {
            if (output_entry_count() >= request.maximum_output_entries)
                return output_limit();
            result.statement_locations.try_emplace(statement_id, range);
        }

        std::size_t navigation_entries{};
        const auto admit_navigation_entry = [&] {
            if (navigation_entries >= request.maximum_navigation_entries)
                return false;
            ++navigation_entries;
            return true;
        };
        for (const auto& node : request.nodes) {
            if (!node.selectable && !node.varnode_ref && !node.primary_operation_ref && node.element != "statement")
                continue;
            const auto range = result.node_locations.find(node.node_id);
            if (range == result.node_locations.end())
                continue;
            if (!admit_navigation_entry())
                return output_limit();
            core::SourceMaterializationFunctionSourceNode mapped_node{
                .node_id = node.node_id,
                .element = std::string{node.element},
                .range = range->second,
                .selectable = node.selectable,
                .parent_id = node.parent_id,
                .primary_operation_ref = node.primary_operation_ref,
                .varnode_ref = node.varnode_ref,
            };
            if (!node.primary_operation_ref && !node.varnode_ref)
                mapped_node.operation_refs.assign(node.operation_refs.begin(), node.operation_refs.end());
            result.source_nodes.push_back(std::move(mapped_node));
        }

        const auto source_anchor = [&](std::uint64_t anchor_id) -> std::optional<core::SourceMaterializationTextRange> {
            if (const auto statement = result.statement_locations.find(anchor_id);
                statement != result.statement_locations.end())
                return statement->second;
            if (function_node != request.nodes.end() && function_node->node_id == anchor_id &&
                result.function_declaration)
                return *result.function_declaration;
            return std::nullopt;
        };

        struct ExactOperationRange final {
            std::uint64_t sequence{};
            core::SourceMaterializationTextRange range;
            std::optional<std::uint64_t> parent_id;
            std::string_view opcode;
            std::uint32_t opcode_value{};
            bool control_flow{};
            bool mixed_control_flow{};
        };
        const auto is_call_operation = [](const core::DecompilationPcodeOperationProvenance& operation) {
            return operation.opcode == "CALL" || operation.opcode == "CALLIND" ||
                   operation.opcode_value == std::to_underlying(core::PcodeOpcode::call) ||
                   operation.opcode_value == std::to_underlying(core::PcodeOpcode::call_ind);
        };
        const auto is_control_flow_operation = [](const core::DecompilationPcodeOperationProvenance& operation) {
            const auto opcode = static_cast<core::PcodeOpcode>(operation.opcode_value);
            return operation.opcode == "BRANCH" || operation.opcode == "CBRANCH" || operation.opcode == "BRANCHIND" ||
                   operation.opcode == "RETURN" || opcode == core::PcodeOpcode::branch ||
                   opcode == core::PcodeOpcode::cbranch || opcode == core::PcodeOpcode::branch_ind ||
                   opcode == core::PcodeOpcode::return_op;
        };
        std::map<std::uint64_t, ExactOperationRange> exact_operation_ranges;
        const auto offer_exact_operation_range = [&](const core::DecompilationPcodeOperationProvenance& operation,
                                                     core::SourceMaterializationTextRange range,
                                                     std::optional<std::uint64_t> parent_id) {
            const bool candidate_is_call = is_call_operation(operation);
            const bool candidate_is_control_flow = is_control_flow_operation(operation);
            const auto [candidate, inserted] = exact_operation_ranges.try_emplace(
                operation.address, ExactOperationRange{operation.sequence, range, parent_id, operation.opcode,
                                                       operation.opcode_value, candidate_is_control_flow, false});
            if (inserted)
                return;
            const bool current_is_call =
                candidate->second.opcode == "CALL" || candidate->second.opcode == "CALLIND" ||
                candidate->second.opcode_value == std::to_underlying(core::PcodeOpcode::call) ||
                candidate->second.opcode_value == std::to_underlying(core::PcodeOpcode::call_ind);
            const bool mixed_control_flow =
                candidate->second.mixed_control_flow || candidate_is_control_flow != candidate->second.control_flow;
            const auto priority = [](bool is_call, bool is_control_flow) {
                return is_call ? 2U : is_control_flow ? 0U : 1U;
            };
            const auto candidate_priority = priority(candidate_is_call, candidate_is_control_flow);
            const auto current_priority = priority(current_is_call, candidate->second.control_flow);
            const bool same_priority = candidate_priority == current_priority;
            // One native instruction can yield a synthetic high-P-code branch plus multiple assignment copies.
            // Keep the final data operation in that mixed case so CMOV-like instructions resolve to the selected
            // assignment; for ordinary same-address expression operations, preserve the established first-sequence
            // tie-break.
            const bool prefer_final_data_operation = mixed_control_flow && candidate_priority == 1U &&
                                                     current_priority == 1U &&
                                                     operation.sequence > candidate->second.sequence;
            const bool replace =
                candidate_priority > current_priority ||
                (same_priority && (prefer_final_data_operation ||
                                   (!mixed_control_flow && operation.sequence < candidate->second.sequence)));
            if (replace) {
                candidate->second = ExactOperationRange{operation.sequence,
                                                        range,
                                                        parent_id,
                                                        operation.opcode,
                                                        operation.opcode_value,
                                                        candidate_is_control_flow,
                                                        mixed_control_flow};
            } else {
                candidate->second.mixed_control_flow = mixed_control_flow;
            }
        };
        for (const auto& node : request.nodes) {
            if (!node.primary_operation_ref)
                continue;
            const auto operation = operations_by_sequence.find(*node.primary_operation_ref);
            if (operation == operations_by_sequence.end())
                continue;
            const auto node_index = node_indices.find(node.node_id);
            if (node_index == node_indices.end() || !resolved_node_locations[node_index->second]) {
                if (node.statement_id) {
                    if (const auto statement_range = source_anchor(*node.statement_id))
                        offer_exact_operation_range(*operation->second, *statement_range, node.parent_id);
                }
                continue;
            }
            offer_exact_operation_range(*operation->second, *resolved_node_locations[node_index->second],
                                        node.parent_id);
        }
        for (const auto& operation : request.pcode_provenance) {
            const bool is_call = operation.opcode == "CALL" || operation.opcode == "CALLIND";
            std::optional<std::size_t> best_node_index;
            std::optional<std::size_t> best_preference;
            for (const auto node_id : operation.clang_node_ids) {
                const auto node_index = node_indices.find(node_id);
                if (node_index == node_indices.end() || !resolved_node_locations[node_index->second])
                    continue;
                const auto& node = request.nodes[node_index->second];
                const std::size_t preference =
                    is_call ? (node.element == "funcname" ? 0U : 1U) : (node.element == "op" ? 0U : 1U);
                if (!best_preference || preference < *best_preference) {
                    best_node_index = node_index->second;
                    best_preference = preference;
                    if (preference == 0U)
                        break;
                }
            }
            if (best_node_index) {
                const auto& node = request.nodes[*best_node_index];
                const auto exact = exact_operation_ranges.find(operation.address);
                if (exact != exact_operation_ranges.end() && exact->second.sequence == operation.sequence) {
                    const auto mixed_control_flow = exact->second.mixed_control_flow;
                    exact->second =
                        ExactOperationRange{operation.sequence,     *resolved_node_locations[*best_node_index],
                                            node.parent_id,         operation.opcode,
                                            operation.opcode_value, is_control_flow_operation(operation),
                                            mixed_control_flow};
                } else
                    offer_exact_operation_range(operation, *resolved_node_locations[*best_node_index], node.parent_id);
            }
        }
        std::set<std::uint64_t> call_instruction_addresses;
        for (const auto& operation : request.pcode_provenance)
            if (operation.opcode == "CALL" || operation.opcode == "CALLIND")
                call_instruction_addresses.emplace(operation.address);

        // A CALL's primary Clang node is commonly only its callee token. Widen it to the balanced call expression so
        // clicking the machine call selects `callee(arguments)` instead of only the function name. The scan shares the
        // request's aggregate work budget with markup lookup and skips comments and literals when balancing parens.
        const auto widen_call_expression =
            [&](core::SourceMaterializationTextRange range) -> std::pair<core::SourceMaterializationTextRange, bool> {
            auto cursor = range.second;
            const auto charge = [&](std::size_t amount) {
                if (amount > request.maximum_search_work_bytes - search_work_bytes)
                    return false;
                search_work_bytes += amount;
                return true;
            };
            while (cursor < request.source.size()) {
                const char value = request.source[cursor];
                if (value == ' ' || value == '\t' || value == '\r' || value == '\n') {
                    if (!charge(1U))
                        return {range, true};
                    ++cursor;
                    continue;
                }
                if (value == '/' && cursor + 1U < request.source.size() &&
                    (request.source[cursor + 1U] == '/' || request.source[cursor + 1U] == '*')) {
                    if (request.source[cursor + 1U] == '/') {
                        const auto newline = request.source.find('\n', cursor + 2U);
                        const auto next = newline == std::string_view::npos ? request.source.size() : newline + 1U;
                        if (!charge(next - cursor))
                            return {range, true};
                        cursor = next;
                    } else {
                        const auto close = request.source.find("*/", cursor + 2U);
                        const auto next = close == std::string_view::npos ? request.source.size() : close + 2U;
                        if (!charge(next - cursor))
                            return {range, true};
                        cursor = next;
                    }
                    continue;
                }
                break;
            }
            if (cursor >= request.source.size() || request.source[cursor] != '(')
                return {range, false};

            std::size_t depth{};
            bool in_string{};
            bool in_character{};
            bool escaped{};
            bool in_line_comment{};
            bool in_block_comment{};
            std::string raw_terminator;
            for (; cursor < request.source.size(); ++cursor) {
                if (!charge(1U))
                    return {range, true};
                const char value = request.source[cursor];
                if (!raw_terminator.empty()) {
                    if (value == ')' && request.source.substr(cursor, raw_terminator.size()) == raw_terminator) {
                        cursor += raw_terminator.size() - 1U;
                        raw_terminator.clear();
                    }
                    continue;
                }
                if (in_line_comment) {
                    if (value == '\n')
                        in_line_comment = false;
                    continue;
                }
                if (in_block_comment) {
                    if (value == '*' && cursor + 1U < request.source.size() && request.source[cursor + 1U] == '/') {
                        if (!charge(1U))
                            return {range, true};
                        ++cursor;
                        in_block_comment = false;
                    }
                    continue;
                }
                if (in_string || in_character) {
                    if (escaped) {
                        escaped = false;
                        continue;
                    }
                    if (value == '\\') {
                        escaped = true;
                        continue;
                    }
                    if ((in_string && value == '"') || (in_character && value == '\'')) {
                        in_string = false;
                        in_character = false;
                    }
                    continue;
                }
                if (value == '/' && cursor + 1U < request.source.size()) {
                    if (request.source[cursor + 1U] == '/') {
                        if (!charge(1U))
                            return {range, true};
                        ++cursor;
                        in_line_comment = true;
                        continue;
                    }
                    if (request.source[cursor + 1U] == '*') {
                        if (!charge(1U))
                            return {range, true};
                        ++cursor;
                        in_block_comment = true;
                        continue;
                    }
                }
                if (value == 'R' && cursor + 1U < request.source.size() && request.source[cursor + 1U] == '"') {
                    const auto delimiter_start = cursor + 2U;
                    const auto open = request.source.find('(', delimiter_start);
                    if (open != std::string_view::npos && open - delimiter_start <= 16U) {
                        raw_terminator =
                            ")" + std::string{request.source.substr(delimiter_start, open - delimiter_start)} + "\"";
                        if (!charge(open - cursor))
                            return {range, true};
                        cursor = open;
                        continue;
                    }
                }
                if (value == '"') {
                    in_string = true;
                    continue;
                }
                if (value == '\'') {
                    in_character = true;
                    continue;
                }
                if (value == '(')
                    ++depth;
                else if (value == ')' && depth != 0U && --depth == 0U)
                    return {{range.first, cursor + 1U}, false};
            }
            return {range, false};
        };

        std::map<std::uint64_t, core::SourceMaterializationTextRange> debug_statement_ranges;
        for (const auto& mapping : request.debug_instruction_mappings) {
            if (mapping.kind == core::DecompilationDebugMappingKind::coverage)
                continue;
            if (const auto range = source_anchor(mapping.source_anchor_id))
                debug_statement_ranges.try_emplace(mapping.address, *range);
        }
        std::set<std::uint64_t> branch_condition_addresses;
        for (const auto& [unused_branch, comparison] : result.branch_condition_addresses) {
            static_cast<void>(unused_branch);
            branch_condition_addresses.emplace(comparison);
        }
        std::map<std::uint64_t, core::SourceMaterializationTextRange> fallthrough_condition_ranges;
        for (const auto& [branch_address, comparison_address] : result.branch_condition_addresses) {
            if (!request.function)
                break;
            std::optional<std::uint64_t> fallthrough_address;
            if (!request.function_instructions.empty()) {
                const auto branch = std::ranges::lower_bound(
                    request.function_instructions, branch_address, std::ranges::less{},
                    [](const core::Instruction& instruction) { return instruction.key.address.offset; });
                if (branch == request.function_instructions.end() || branch->key.address.offset != branch_address ||
                    std::next(branch) == request.function_instructions.end())
                    continue;
                const auto& fallthrough = *std::next(branch);
                if (fallthrough.key.address.space != branch->key.address.space ||
                    fallthrough.key.address.offset <= branch_address)
                    continue;
                fallthrough_address = fallthrough.key.address.offset;
            } else {
                // Decompilation provenance is captured in address order and remains ordered in durable artifacts.
                // Use it as the bounded neighbor index when a migrated function has no decoded Listing rows.
                const auto branch_space = request.function->key.entry.space.name();
                const auto branch_key = std::pair<std::string_view, std::uint64_t>{branch_space, branch_address};
                const auto provenance_key = [](const core::DecompilationInstructionProvenance& instruction) {
                    return std::pair<std::string_view, std::uint64_t>{instruction.address_space, instruction.address};
                };
                const auto branch = std::ranges::lower_bound(request.instruction_provenance, branch_key,
                                                             std::ranges::less{}, provenance_key);
                if (branch == request.instruction_provenance.end() || provenance_key(*branch) != branch_key ||
                    std::next(branch) == request.instruction_provenance.end())
                    continue;
                const auto& fallthrough = *std::next(branch);
                if (fallthrough.address_space != branch->address_space || fallthrough.address <= branch_address)
                    continue;
                fallthrough_address = fallthrough.address;
            }
            if (!fallthrough_address)
                continue;
            std::optional<core::SourceMaterializationTextRange> fallthrough_range;
            if (const auto exact = exact_operation_ranges.find(*fallthrough_address);
                exact != exact_operation_ranges.end())
                fallthrough_range = exact->second.range;
            else if (const auto token = result.address_locations.find(*fallthrough_address);
                     token != result.address_locations.end())
                fallthrough_range = token->second;
            if (!fallthrough_range || fallthrough_range->first < request.statement_search_start)
                continue;

            constexpr std::size_t maximum_condition_lookback_bytes = 1024U;
            const auto lookback =
                std::min(maximum_condition_lookback_bytes, fallthrough_range->first - request.statement_search_start);
            const auto search_start = fallthrough_range->first - lookback;
            const auto before_fallthrough = request.source.substr(search_start, lookback);
            auto candidate = before_fallthrough.rfind("if");
            while (candidate != std::string_view::npos) {
                const auto absolute = search_start + candidate;
                const auto after = absolute + 2U;
                const bool identifier_before =
                    absolute > search_start &&
                    (std::isalnum(static_cast<unsigned char>(request.source[absolute - 1U])) != 0 ||
                     request.source[absolute - 1U] == '_');
                const bool identifier_after = after < fallthrough_range->first &&
                                              (std::isalnum(static_cast<unsigned char>(request.source[after])) != 0 ||
                                               request.source[after] == '_');
                if (!identifier_before && !identifier_after) {
                    auto condition_range = core::SourceMaterializationTextRange{absolute, after};
                    auto open_parenthesis = after;
                    while (open_parenthesis < fallthrough_range->first &&
                           std::isspace(static_cast<unsigned char>(request.source[open_parenthesis])) != 0)
                        ++open_parenthesis;
                    if (open_parenthesis < fallthrough_range->first && request.source[open_parenthesis] == '(') {
                        const auto widened = widen_call_expression({absolute, open_parenthesis});
                        if (!widened.second && widened.first.second > open_parenthesis)
                            condition_range = widened.first;
                    }
                    fallthrough_condition_ranges.try_emplace(branch_address, condition_range);
                    fallthrough_condition_ranges.try_emplace(comparison_address, condition_range);
                    break;
                }
                if (candidate == 0U)
                    break;
                candidate = before_fallthrough.rfind("if", candidate - 1U);
            }
        }
        std::set<std::uint64_t> mapped_addresses;
        std::set<std::uint64_t> mapped_source_addresses;
        for (const auto& provenance : request.instruction_provenance) {
            const auto address = provenance.address;
            mapped_addresses.emplace(address);
            const auto token = result.address_locations.find(address);
            const auto exact_operation = exact_operation_ranges.find(address);
            const auto debug_statement = debug_statement_ranges.find(address);
            if (token == result.address_locations.end() && exact_operation == exact_operation_ranges.end() &&
                debug_statement == debug_statement_ranges.end())
                continue;
            if (!admit_navigation_entry())
                return output_limit();
            core::SourceMaterializationFunctionInstructionMapping mapping;
            mapping.range =
                token == result.address_locations.end() ? core::SourceMaterializationTextRange{} : token->second;
            mapping.addresses.emplace_back(address);
            mapped_source_addresses.emplace(address);
            const auto preceding = result.branch_condition_addresses.find(address);
            if (preceding != result.branch_condition_addresses.end()) {
                if (std::ranges::find(mapping.addresses, preceding->second) == mapping.addresses.end())
                    mapping.addresses.emplace_back(preceding->second);
                mapped_source_addresses.emplace(preceding->second);
            }
            // Keep exact expression mappings for data operations. Branches and their comparison instructions are
            // statement-level control-flow evidence; prefer their shared debug statement anchor when available so
            // a token lookup that drifted to a repeated expression cannot split the condition from the branch.
            const bool prefer_debug_statement =
                debug_statement != debug_statement_ranges.end() &&
                (exact_operation == exact_operation_ranges.end() || exact_operation->second.control_flow ||
                 branch_condition_addresses.contains(address));
            if (const auto fallthrough_condition = fallthrough_condition_ranges.find(address);
                fallthrough_condition != fallthrough_condition_ranges.end()) {
                mapping.range = fallthrough_condition->second;
            } else if (exact_operation != exact_operation_ranges.end() && !prefer_debug_statement) {
                mapping.range = exact_operation->second.range;
                if (exact_operation->second.parent_id) {
                    const auto operation_line_start = request.source.rfind('\n', mapping.range.first);
                    const auto operation_line_end = request.source.find('\n', mapping.range.second);
                    const auto first_byte_on_line =
                        operation_line_start == std::string_view::npos ? 0U : operation_line_start + 1U;
                    const auto last_byte_on_line =
                        operation_line_end == std::string_view::npos ? request.source.size() : operation_line_end;
                    for (const auto& sibling : request.nodes) {
                        if (sibling.parent_id != exact_operation->second.parent_id)
                            continue;
                        const auto sibling_index = node_indices.find(sibling.node_id);
                        if (sibling_index == node_indices.end() || !resolved_node_locations[sibling_index->second])
                            continue;
                        const auto sibling_range = *resolved_node_locations[sibling_index->second];
                        if (sibling_range.first < first_byte_on_line || sibling_range.first > last_byte_on_line)
                            continue;
                        mapping.range.first = std::min(mapping.range.first, sibling_range.first);
                        mapping.range.second = std::max(mapping.range.second, sibling_range.second);
                    }
                }
            } else if (debug_statement != debug_statement_ranges.end())
                mapping.range = debug_statement->second;
            if (call_instruction_addresses.contains(address)) {
                auto [call_range, search_exceeded] = widen_call_expression(mapping.range);
                if (search_exceeded)
                    return search_limit();
                mapping.range = call_range;
            }
            result.instruction_mappings.emplace_back(std::move(mapping));
        }
        for (const auto& mapping : request.debug_instruction_mappings) {
            const auto range = source_anchor(mapping.source_anchor_id);
            if (!range)
                continue;
            if (mapping.kind == core::DecompilationDebugMappingKind::coverage) {
                if (mapped_source_addresses.contains(mapping.address))
                    continue;
                if (!admit_navigation_entry())
                    return output_limit();
                result.instruction_coverage_mappings.push_back(
                    core::SourceMaterializationFunctionCoverageMapping{.range = *range, .address = mapping.address});
                continue;
            }
            if (!mapped_source_addresses.emplace(mapping.address).second)
                continue;
            if (!admit_navigation_entry())
                return output_limit();
            result.instruction_mappings.push_back(core::SourceMaterializationFunctionInstructionMapping{
                .range = *range,
                .addresses = {mapping.address},
            });
        }
        if (result.instruction_mappings.empty() && !mapped_addresses.empty() &&
            request.debug_instruction_mappings.empty()) {
            if (!admit_navigation_entry())
                return output_limit();
            core::SourceMaterializationFunctionInstructionMapping mapping;
            mapping.range = {0U, request.source.size()};
            mapping.whole_source_extent = true;
            mapping.addresses.assign(mapped_addresses.begin(), mapped_addresses.end());
            result.instruction_mappings.emplace_back(std::move(mapping));
        }
        return result;
    }

    /// Maps resolved local, parameter, and direct-call tokens with one bounded Aho-Corasick source scan.
    /// @param request Exact source bytes and the caller-resolved set of stable entity identities.
    /// @return Token ranges in source order, excluding comments, literals, and identifier substrings.
    [[nodiscard]] static core::Result<std::vector<core::SourceMaterializationFunctionSymbolMapping>>
    map_function_symbols(const core::SourceMaterializationFunctionSymbolMapRequest& request) {
        constexpr std::size_t maximum_source_bytes = 64U * 1024U * 1024U;
        constexpr std::size_t maximum_candidates = 98304U;
        constexpr std::size_t maximum_candidate_bytes = 2U * 1024U * 1024U;
        constexpr std::size_t maximum_output_entries = 250000U;
        constexpr std::size_t maximum_output_bytes = 16U * 1024U * 1024U;
        if (request.maximum_source_bytes == 0U || request.maximum_candidates == 0U ||
            request.maximum_candidate_bytes == 0U || request.maximum_output_entries == 0U ||
            request.maximum_output_bytes == 0U || request.maximum_source_bytes > maximum_source_bytes ||
            request.maximum_candidates > maximum_candidates ||
            request.maximum_candidate_bytes > maximum_candidate_bytes ||
            request.maximum_output_entries > maximum_output_entries ||
            request.maximum_output_bytes > maximum_output_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function symbol-map budgets exceed the service's bounded scan limits",
                                               {}});
        if (request.source.size() > request.maximum_source_bytes ||
            request.candidates.size() > request.maximum_candidates)
            return std::unexpected(core::Error{
                core::DiagnosticCode::invalid_argument, "Function symbol-map input exceeds its configured budget", {}});
        if (request.candidates.empty())
            return std::vector<core::SourceMaterializationFunctionSymbolMapping>{};

        struct TrieNode final {
            std::map<unsigned char, std::size_t> transitions;
            std::vector<std::size_t> candidates;
            std::size_t failure{};
            std::size_t output_link{};
        };
        std::vector<TrieNode> trie(1U);
        std::size_t candidate_bytes{};
        for (std::size_t candidate_index{}; candidate_index < request.candidates.size(); ++candidate_index) {
            const auto& candidate = request.candidates[candidate_index];
            if (candidate.token.empty() || candidate.entity_id.empty() ||
                (candidate.entity_kind != core::SourceMaterializationEntityKind::local &&
                 candidate.entity_kind != core::SourceMaterializationEntityKind::function_parameter &&
                 candidate.entity_kind != core::SourceMaterializationEntityKind::function))
                return std::unexpected(core::Error{
                    core::DiagnosticCode::invalid_argument,
                    "Function symbol-map candidates require a local, parameter, or function identity and token",
                    {}});
            const auto remaining_candidate_bytes = request.maximum_candidate_bytes - candidate_bytes;
            if (candidate.token.size() > remaining_candidate_bytes ||
                candidate.entity_id.size() > remaining_candidate_bytes - candidate.token.size() ||
                candidate.name.size() >
                    remaining_candidate_bytes - candidate.token.size() - candidate.entity_id.size() ||
                (candidate.type_id && candidate.type_id->size() > remaining_candidate_bytes - candidate.token.size() -
                                                                      candidate.entity_id.size() -
                                                                      candidate.name.size()))
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Function symbol-map candidate text exceeds its byte budget",
                                                   {}});
            candidate_bytes += candidate.token.size() + candidate.entity_id.size() + candidate.name.size() +
                               (candidate.type_id ? candidate.type_id->size() : 0U);
            std::size_t state{};
            for (const auto value : candidate.token) {
                const auto character = static_cast<unsigned char>(value);
                auto transition = trie[state].transitions.find(character);
                if (transition == trie[state].transitions.end()) {
                    const auto next = trie.size();
                    trie[state].transitions.emplace(character, next);
                    trie.emplace_back();
                    state = next;
                } else {
                    state = transition->second;
                }
            }
            trie[state].candidates.push_back(candidate_index);
        }

        std::queue<std::size_t> pending;
        for (const auto& [character, child] : trie.front().transitions) {
            static_cast<void>(character);
            pending.push(child);
        }
        while (!pending.empty()) {
            const auto parent = pending.front();
            pending.pop();
            for (const auto& [character, child] : trie[parent].transitions) {
                auto fallback = trie[parent].failure;
                while (fallback != 0U && !trie[fallback].transitions.contains(character))
                    fallback = trie[fallback].failure;
                const auto fallback_transition = trie[fallback].transitions.find(character);
                if (fallback_transition != trie[fallback].transitions.end() && fallback_transition->second != child)
                    trie[child].failure = fallback_transition->second;
                const auto failure = trie[child].failure;
                trie[child].output_link = !trie[failure].candidates.empty() ? failure : trie[failure].output_link;
                pending.push(child);
            }
        }

        std::vector<core::SourceMaterializationFunctionSymbolMapping> result;
        std::size_t output_bytes{};
        std::size_t state{};
        const auto append_mapping = [&](const core::SourceMaterializationFunctionSymbolCandidate& candidate,
                                        core::SourceMaterializationTextRange range, std::string edit_target = {},
                                        std::optional<std::string> type_id = std::nullopt) {
            const auto emitted_bytes = candidate.entity_id.size() + candidate.name.size() + edit_target.size() +
                                       (type_id ? type_id->size() : 0U);
            if (result.size() >= request.maximum_output_entries ||
                emitted_bytes > request.maximum_output_bytes - output_bytes)
                return false;
            output_bytes += emitted_bytes;
            result.push_back(core::SourceMaterializationFunctionSymbolMapping{
                .range = range,
                .entity_id = candidate.entity_id,
                .entity_kind = candidate.entity_kind,
                .name = candidate.name,
                .edit_target = std::move(edit_target),
                .type_id = std::move(type_id),
            });
            return true;
        };
        bool in_line_comment{};
        bool in_block_comment{};
        bool in_string{};
        bool in_character{};
        bool escaped{};
        const auto identifier_character = [](char value) {
            return std::isalnum(static_cast<unsigned char>(value)) != 0 || value == '_';
        };
        const auto raw_prefixes = std::array<std::string_view, 5>{"u8R\"", "uR\"", "UR\"", "LR\"", "R\""};
        for (std::size_t offset{}; offset < request.source.size();) {
            const char current = request.source[offset];
            const char next = offset + 1U < request.source.size() ? request.source[offset + 1U] : '\0';
            if (in_line_comment) {
                if (current == '\n')
                    in_line_comment = false;
                ++offset;
                continue;
            }
            if (in_block_comment) {
                if (current == '*' && next == '/') {
                    in_block_comment = false;
                    offset += 2U;
                } else {
                    ++offset;
                }
                continue;
            }
            if (in_string || in_character) {
                if (escaped) {
                    escaped = false;
                } else if (current == '\\') {
                    escaped = true;
                } else if ((in_string && current == '"') || (in_character && current == '\'')) {
                    in_string = false;
                    in_character = false;
                }
                ++offset;
                continue;
            }
            if (current == '/' && next == '/') {
                in_line_comment = true;
                state = 0U;
                offset += 2U;
                continue;
            }
            if (current == '/' && next == '*') {
                in_block_comment = true;
                state = 0U;
                offset += 2U;
                continue;
            }
            bool raw_literal{};
            for (const auto prefix : raw_prefixes) {
                if (!request.source.substr(offset).starts_with(prefix))
                    continue;
                const auto quote = offset + prefix.size() - 1U;
                const auto open = request.source.find('(', quote + 1U);
                if (open == std::string_view::npos || open - quote > 17U)
                    continue;
                const auto delimiter = request.source.substr(quote + 1U, open - quote - 1U);
                if (std::ranges::any_of(delimiter, [](char value) {
                        return std::isspace(static_cast<unsigned char>(value)) != 0 || value == '(' || value == ')' ||
                               value == '\\';
                    }))
                    continue;
                std::string closing{")"};
                closing.append(delimiter);
                closing.push_back('"');
                const auto close = request.source.find(closing, open + 1U);
                state = 0U;
                offset = close == std::string_view::npos ? request.source.size() : close + closing.size();
                raw_literal = true;
                break;
            }
            if (raw_literal)
                continue;
            if (current == '"' || current == '\'') {
                in_string = current == '"';
                in_character = current == '\'';
                state = 0U;
                ++offset;
                continue;
            }

            const auto character = static_cast<unsigned char>(current);
            while (state != 0U && !trie[state].transitions.contains(character))
                state = trie[state].failure;
            if (const auto transition = trie[state].transitions.find(character);
                transition != trie[state].transitions.end())
                state = transition->second;
            for (auto output_state = state; output_state != 0U; output_state = trie[output_state].output_link) {
                for (const auto candidate_index : trie[output_state].candidates) {
                    const auto& candidate = request.candidates[candidate_index];
                    if (candidate.token.size() > offset + 1U)
                        continue;
                    const auto start = offset + 1U - candidate.token.size();
                    const auto end = offset + 1U;
                    if ((start != 0U && identifier_character(request.source[start - 1U])) ||
                        (end < request.source.size() && identifier_character(request.source[end])))
                        continue;
                    if (!append_mapping(candidate, {start, end}))
                        return output_limit();
                }
            }
            ++offset;
        }
        if (!request.function_name.empty()) {
            for (const auto& candidate : request.candidates) {
                if (!candidate.map_local_declaration ||
                    candidate.entity_kind != core::SourceMaterializationEntityKind::local)
                    continue;
                const auto declaration = SourceTextRewriter::find_local_declaration_range(
                    request.source, request.function_name, candidate.token);
                if (!declaration)
                    continue;
                const auto already_mapped = [&](core::SourceMaterializationTextRange range,
                                                std::string_view edit_target) {
                    return std::ranges::any_of(result, [&](const auto& mapping) {
                        return mapping.entity_id == candidate.entity_id && mapping.range == range &&
                               mapping.edit_target == edit_target;
                    });
                };
                if (!already_mapped(*declaration, {}) && !append_mapping(candidate, *declaration))
                    return output_limit();
                const auto type_ranges = SourceTextRewriter::find_local_declaration_type_ranges(
                    request.source, request.function_name, candidate.token);
                for (const auto& type_range : type_ranges) {
                    if (already_mapped(type_range, "type"))
                        continue;
                    if (!append_mapping(candidate, type_range, "type", candidate.type_id))
                        return output_limit();
                }
            }
        }
        return result;
    }

    /// Maps direct variable member accesses to canonical fields in one bounded, literal-aware source scan.
    /// @param request Exact function bytes, resolved variable types, and an indexed type lookup.
    /// @return Field identities with exact member-token byte ranges.
    [[nodiscard]] static core::Result<std::vector<core::SourceMaterializationFunctionFieldMapping>>
    map_function_member_accesses(const core::SourceMaterializationFunctionMemberAccessMapRequest& request) {
        constexpr std::size_t maximum_source_bytes = 64U * 1024U * 1024U;
        constexpr std::size_t maximum_candidates = 16384U;
        constexpr std::size_t maximum_candidate_bytes = 64U * 1024U;
        constexpr std::size_t maximum_markup_nodes = 250000U;
        constexpr std::size_t maximum_varnode_types = 250000U;
        constexpr std::size_t maximum_type_depth = 256U;
        constexpr std::size_t maximum_output_entries = 250000U;
        constexpr std::size_t maximum_output_bytes = 16U * 1024U * 1024U;
        if (request.maximum_source_bytes == 0U || request.maximum_candidates == 0U ||
            request.maximum_candidate_bytes == 0U || request.maximum_type_depth == 0U ||
            request.maximum_markup_nodes == 0U || request.maximum_varnode_types == 0U ||
            request.maximum_output_entries == 0U || request.maximum_output_bytes == 0U ||
            request.maximum_source_bytes > maximum_source_bytes || request.maximum_candidates > maximum_candidates ||
            request.maximum_candidate_bytes > maximum_candidate_bytes ||
            request.maximum_type_depth > maximum_type_depth || request.maximum_markup_nodes > maximum_markup_nodes ||
            request.maximum_varnode_types > maximum_varnode_types ||
            request.maximum_output_entries > maximum_output_entries ||
            request.maximum_output_bytes > maximum_output_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function member-map budgets exceed the service's bounded scan limits",
                                               {}});
        if (request.source.size() > request.maximum_source_bytes || request.search_start > request.source.size() ||
            request.variables.size() > request.maximum_candidates ||
            request.markup_fields.size() > request.maximum_candidates - request.variables.size() ||
            request.markup_nodes.size() > request.maximum_markup_nodes ||
            request.varnode_types.size() > request.maximum_varnode_types)
            return std::unexpected(core::Error{
                core::DiagnosticCode::invalid_argument, "Function member-map input exceeds its configured budget", {}});
        if (request.variables.empty() && request.markup_fields.empty())
            return std::vector<core::SourceMaterializationFunctionFieldMapping>{};
        if (!request.find_type)
            return std::unexpected(core::Error{
                core::DiagnosticCode::invalid_argument, "Function member mapping requires indexed type lookup", {}});

        const auto identifier_character = [](char value) {
            return std::isalnum(static_cast<unsigned char>(value)) != 0 || value == '_';
        };
        std::size_t candidate_bytes{};
        const auto account_candidate_bytes = [&](std::size_t first, std::size_t second) {
            const auto remaining = request.maximum_candidate_bytes - candidate_bytes;
            if (first > remaining || second > remaining - first)
                return false;
            candidate_bytes += first + second;
            return true;
        };
        std::unordered_map<std::string_view, const core::SourceMaterializationFunctionVariableTypeCandidate*> by_name;
        by_name.reserve(request.variables.size());
        std::unordered_map<std::uint64_t, const core::DecompilationMarkupNode*> markup_nodes_by_id;
        std::unordered_map<std::uint32_t, const core::SourceMaterializationFunctionVarnodeTypeCandidate*>
            varnode_types_by_index;
        const bool needs_markup_owner =
            std::ranges::any_of(request.markup_fields, [](const auto& field) { return field.root_type_id.empty(); });
        if (needs_markup_owner) {
            markup_nodes_by_id.reserve(request.markup_nodes.size());
            for (const auto& node : request.markup_nodes)
                markup_nodes_by_id.try_emplace(node.id, std::addressof(node));
            varnode_types_by_index.reserve(request.varnode_types.size());
        }
        std::unordered_multimap<std::size_t, const core::SourceMaterializationFunctionFieldTokenCandidate*>
            markup_fields_by_start;
        markup_fields_by_start.reserve(request.markup_fields.size());
        for (const auto& variable : request.variables) {
            if (variable.token.empty() || variable.type_id.empty() ||
                !std::ranges::all_of(variable.token, identifier_character))
                return std::unexpected(
                    core::Error{core::DiagnosticCode::invalid_argument,
                                "Function member-map variables require identifier and type identities",
                                {}});
            if (!account_candidate_bytes(variable.token.size(), variable.type_id.size()))
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Function member-map candidate text exceeds its byte budget",
                                                   {}});
            by_name.try_emplace(variable.token, std::addressof(variable));
        }
        if (needs_markup_owner) {
            for (const auto& candidate : request.varnode_types) {
                if (candidate.type_id.empty() || !account_candidate_bytes(candidate.type_id.size(), 0U))
                    return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                       "Function member-map varnode types exceed their identity budget",
                                                       {}});
                const auto [entry, inserted] =
                    varnode_types_by_index.try_emplace(candidate.create_index, std::addressof(candidate));
                if (!inserted && entry->second->type_id != candidate.type_id)
                    return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                       "Function member-map varnode type identities are ambiguous",
                                                       {}});
            }
        }
        for (const auto& field : request.markup_fields) {
            if (field.name.empty() || field.start_offset >= field.end_offset ||
                field.end_offset > request.source.size() ||
                field.end_offset - field.start_offset != field.name.size() ||
                request.source.substr(field.start_offset, field.name.size()) != field.name)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Function member-map markup fields require an exact source token",
                                                   {}});
            if (!account_candidate_bytes(field.name.size(), field.root_type_id.size()))
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Function member-map candidate text exceeds its byte budget",
                                                   {}});
            markup_fields_by_start.emplace(field.start_offset, std::addressof(field));
        }
        const auto root_type_for_markup = [&](const core::SourceMaterializationFunctionFieldTokenCandidate& field) {
            if (!field.root_type_id.empty())
                return std::string_view{field.root_type_id};
            std::array<std::uint64_t, maximum_type_depth> visited{};
            std::size_t visited_count{};
            auto current = markup_nodes_by_id.find(field.markup_node_id);
            for (std::size_t depth{}; current != markup_nodes_by_id.end() && depth < request.maximum_type_depth;
                 ++depth) {
                const auto node_id = current->second->id;
                if (std::ranges::find(std::span{visited}.first(visited_count), node_id) !=
                    std::span{visited}.first(visited_count).end())
                    return std::string_view{};
                visited[visited_count++] = node_id;
                if (current->second->varnode_ref) {
                    const auto typed = varnode_types_by_index.find(*current->second->varnode_ref);
                    if (typed != varnode_types_by_index.end())
                        return std::string_view{typed->second->type_id};
                }
                if (!current->second->parent_id)
                    break;
                current = markup_nodes_by_id.find(*current->second->parent_id);
            }
            return std::string_view{};
        };

        const auto find_field = [&](std::string_view root_type_id, std::string_view field_name,
                                    std::optional<std::int64_t> field_offset)
            -> std::optional<core::SourceMaterializationFunctionFieldMapping> {
            std::array<std::string_view, maximum_type_depth> visited{};
            std::size_t visited_count{};
            auto current_type_id = root_type_id;
            for (std::size_t depth{}; !current_type_id.empty() && depth < request.maximum_type_depth; ++depth) {
                for (std::size_t index{}; index < visited_count; ++index)
                    if (visited[index] == current_type_id)
                        return std::nullopt;
                visited[visited_count++] = current_type_id;
                const auto* type = request.find_type(current_type_id);
                if (type == nullptr)
                    return std::nullopt;
                if (type->kind == core::DataTypeKind::structure || type->kind == core::DataTypeKind::union_type) {
                    if (field_offset && (*field_offset < 0 || static_cast<std::uint64_t>(*field_offset) >
                                                                  std::numeric_limits<std::uint32_t>::max()))
                        return std::nullopt;
                    const auto field = std::ranges::find_if(type->fields, [&](const auto& candidate) {
                        return candidate.name == field_name &&
                               (!field_offset || candidate.offset == static_cast<std::uint32_t>(*field_offset));
                    });
                    if (field == type->fields.end())
                        return std::nullopt;
                    return core::SourceMaterializationFunctionFieldMapping{
                        .entity_id = field->id,
                        .name = field->name,
                        .type_id = field->type_id,
                        .owner_type_id = type->id,
                    };
                }
                if (type->kind != core::DataTypeKind::pointer && type->kind != core::DataTypeKind::array &&
                    type->kind != core::DataTypeKind::typedef_type)
                    return std::nullopt;
                current_type_id = type->element_type;
            }
            return std::nullopt;
        };

        const auto skip_layout_and_comments = [&](std::size_t offset) {
            while (offset < request.source.size()) {
                if (std::isspace(static_cast<unsigned char>(request.source[offset])) != 0) {
                    ++offset;
                    continue;
                }
                if (request.source.substr(offset).starts_with("//")) {
                    const auto newline = request.source.find('\n', offset + 2U);
                    offset = newline == std::string_view::npos ? request.source.size() : newline + 1U;
                    continue;
                }
                if (request.source.substr(offset).starts_with("/*")) {
                    const auto close = request.source.find("*/", offset + 2U);
                    offset = close == std::string_view::npos ? request.source.size() : close + 2U;
                    continue;
                }
                break;
            }
            return offset;
        };

        std::vector<core::SourceMaterializationFunctionFieldMapping> result;
        result.reserve(
            std::min(request.maximum_output_entries, request.markup_fields.size() + request.variables.size() * 2U));
        std::size_t output_bytes{};
        const auto append = [&](core::SourceMaterializationFunctionFieldMapping mapping) {
            const auto emitted_bytes =
                mapping.entity_id.size() + mapping.name.size() + mapping.type_id.size() + mapping.owner_type_id.size();
            if (result.size() >= request.maximum_output_entries ||
                emitted_bytes > request.maximum_output_bytes - output_bytes)
                return false;
            output_bytes += emitted_bytes;
            result.push_back(std::move(mapping));
            return true;
        };
        const auto output_limit = [] {
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function member-map output exceeds its configured budget",
                                               "Map a smaller function or raise the explicit mapping budget"});
        };

        /// Maps native field markup only when the source lexer reaches that exact code token.
        /// @param start Start offset of one identifier token in ordinary code (comments and literals are skipped).
        /// @param name Exact token text at that offset.
        /// @return False if the configured output budget was exhausted.
        const auto append_markup_fields_at = [&](std::size_t start, std::string_view name) {
            const auto [first, last] = markup_fields_by_start.equal_range(start);
            for (auto candidate = first; candidate != last; ++candidate) {
                const auto& field = *candidate->second;
                if (field.name != name)
                    continue;
                if (auto mapping = find_field(root_type_for_markup(field), field.name, field.field_offset)) {
                    mapping->range = {field.start_offset, field.end_offset};
                    if (!append(std::move(*mapping)))
                        return false;
                }
            }
            return true;
        };

        const auto raw_prefixes = std::array<std::string_view, 5>{"u8R\"", "uR\"", "UR\"", "LR\"", "R\""};
        std::string_view previous_code_token;
        for (std::size_t offset = request.search_start; offset < request.source.size();) {
            const auto remainder = request.source.substr(offset);
            bool skipped_raw_literal{};
            for (const auto prefix : raw_prefixes) {
                if (!remainder.starts_with(prefix))
                    continue;
                const auto quote = offset + prefix.size() - 1U;
                const auto open = request.source.find('(', quote + 1U);
                if (open == std::string_view::npos || open - quote > 17U)
                    continue;
                const auto delimiter = request.source.substr(quote + 1U, open - quote - 1U);
                if (std::ranges::any_of(delimiter, [](char value) {
                        return std::isspace(static_cast<unsigned char>(value)) != 0 || value == '(' || value == ')' ||
                               value == '\\';
                    }))
                    continue;
                std::string closing{")"};
                closing.append(delimiter);
                closing.push_back('"');
                const auto close = request.source.find(closing, open + 1U);
                offset = close == std::string_view::npos ? request.source.size() : close + closing.size();
                previous_code_token = "<literal>";
                skipped_raw_literal = true;
                break;
            }
            if (skipped_raw_literal)
                continue;
            const char current = request.source[offset];
            const char next = offset + 1U < request.source.size() ? request.source[offset + 1U] : '\0';
            if (current == '/' && next == '/') {
                const auto newline = request.source.find('\n', offset + 2U);
                offset = newline == std::string_view::npos ? request.source.size() : newline + 1U;
                continue;
            }
            if (current == '/' && next == '*') {
                const auto close = request.source.find("*/", offset + 2U);
                offset = close == std::string_view::npos ? request.source.size() : close + 2U;
                continue;
            }
            if (current == '"' || current == '\'') {
                const char quote = current;
                bool escaped{};
                previous_code_token = "<literal>";
                ++offset;
                while (offset < request.source.size()) {
                    const char value = request.source[offset++];
                    if (escaped) {
                        escaped = false;
                    } else if (value == '\\') {
                        escaped = true;
                    } else if (value == quote) {
                        break;
                    }
                }
                continue;
            }
            if (!identifier_character(current) || std::isdigit(static_cast<unsigned char>(current)) != 0) {
                if (current == '-' && next == '>') {
                    previous_code_token = "->";
                    offset += 2U;
                } else {
                    previous_code_token = request.source.substr(offset, 1U);
                    ++offset;
                }
                continue;
            }
            const auto variable_start = offset;
            while (offset < request.source.size() && identifier_character(request.source[offset]))
                ++offset;
            const auto variable_end = offset;
            const auto variable = by_name.find(request.source.substr(variable_start, variable_end - variable_start));
            if (variable == by_name.end()) {
                if ((previous_code_token == "." || previous_code_token == "->") &&
                    !append_markup_fields_at(variable_start,
                                             request.source.substr(variable_start, variable_end - variable_start)))
                    return output_limit();
                previous_code_token = request.source.substr(variable_start, variable_end - variable_start);
                continue;
            }
            auto access = skip_layout_and_comments(variable_end);
            if (access >= request.source.size()) {
                previous_code_token = request.source.substr(variable_start, variable_end - variable_start);
                continue;
            }
            if (request.source[access] == '-') {
                if (access + 1U >= request.source.size() || request.source[access + 1U] != '>') {
                    previous_code_token = request.source.substr(variable_start, variable_end - variable_start);
                    continue;
                }
                access += 2U;
            } else if (request.source[access] == '.') {
                ++access;
            } else {
                previous_code_token = request.source.substr(variable_start, variable_end - variable_start);
                continue;
            }
            access = skip_layout_and_comments(access);
            if (access >= request.source.size() || !identifier_character(request.source[access]) ||
                std::isdigit(static_cast<unsigned char>(request.source[access])) != 0) {
                previous_code_token = request.source.substr(variable_start, variable_end - variable_start);
                continue;
            }
            const auto field_start = access;
            while (access < request.source.size() && identifier_character(request.source[access]))
                ++access;
            const auto field_name = request.source.substr(field_start, access - field_start);
            if (!append_markup_fields_at(field_start, field_name))
                return output_limit();
            if (auto mapping = find_field(variable->second->type_id, field_name, std::nullopt)) {
                mapping->range = {field_start, access};
                if (!append(std::move(*mapping)))
                    return output_limit();
            }
            previous_code_token = field_name;
            offset = access;
        }
        return result;
    }

    /// Maps type declarations, fields, enum values, and type-use tokens in one rendered header.
    /// @param source Exact UTF-8 header text for the supplied generation.
    /// @param types Canonical types represented by the header and its bounded include closure.
    /// @param context File identity, generation, and map-size budget.
    /// @return Typed mappings whose columns count UTF-8 bytes, or an error if the request is invalid or oversized.
    [[nodiscard]] static core::Result<std::vector<core::SourceMapEntry>>
    map_type_file(std::string_view source, std::span<const core::DataTypeDescriptor> types,
                  const core::SourceMaterializationSourceMapContext& context) {
        if (const auto error = validate_context(context))
            return std::unexpected(*error);
        if (source.size() > context.maximum_source_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Source-map input exceeds its byte budget",
                                               "Map a smaller generated file or raise the explicit source budget"});

        const auto lines = split_lines(source);
        std::unordered_map<std::string, const core::DataTypeDescriptor*, TransparentStringHash, TransparentStringEqual>
            by_id;
        by_id.reserve(types.size());
        for (const auto& type : types)
            by_id.try_emplace(type.id, std::addressof(type));

        std::vector<core::SourceMapEntry> entries;
        const auto saturated_add = [](std::size_t left, std::size_t right) {
            return right > std::numeric_limits<std::size_t>::max() - left
                       ? std::numeric_limits<std::size_t>::max()
                       : left + right;
        };
        const auto saturated_multiply = [](std::size_t value, std::size_t factor) {
            return value > std::numeric_limits<std::size_t>::max() / factor
                       ? std::numeric_limits<std::size_t>::max()
                       : value * factor;
        };
        // Reserve for each declaration and its optional type comment, plus all known child facets and comments.
        std::size_t expected_entries = saturated_add(types.size(), types.size());
        for (const auto& type : types) {
            auto additional = saturated_multiply(type.fields.size(), 4U);
            additional = saturated_add(additional, saturated_multiply(type.enum_values.size(), 3U));
            additional = saturated_add(
                additional,
                type.function_signature ? saturated_multiply(type.function_signature->parameters.size(), 3U) : 0U);
            expected_entries = saturated_add(expected_entries, additional);
        }
        entries.reserve(std::min(context.maximum_entries, expected_entries));
        bool exceeded = false;
        const auto append = [&](core::SourceMapEntry entry) {
            if (entries.size() >= context.maximum_entries) {
                exceeded = true;
                return;
            }
            entries.push_back(std::move(entry));
        };
        const auto single_line_comment = [](std::string_view value) {
            std::string result{value};
            for (auto& character : result)
                if (character == '\r' || character == '\n')
                    character = ' ';
            return result;
        };
        const auto find_comment_value = [&](std::size_t line_index,
                                            std::string_view comment) -> std::optional<core::SourceMapEntry> {
            if (line_index >= lines.size())
                return std::nullopt;
            const auto line = lines[line_index];
            const auto comment_marker = line.find("//");
            if (comment_marker == std::string_view::npos)
                return std::nullopt;
            const auto rendered_comment = comment.empty() ? std::string{"No comment"} : single_line_comment(comment);
            if (rendered_comment.empty() || rendered_comment.size() > line.size())
                return std::nullopt;
            const auto start = line.size() - rendered_comment.size();
            if (start < comment_marker + 2U || line.substr(start) != rendered_comment)
                return std::nullopt;
            return core::SourceMapEntry{.start_line = static_cast<std::uint32_t>(line_index),
                                        .start_column = static_cast<std::uint32_t>(start),
                                        .end_line = static_cast<std::uint32_t>(line_index),
                                        .end_column = static_cast<std::uint32_t>(line.size())};
        };
        const auto find_labeled_comment_value = [&](std::size_t start_line, std::size_t end_line,
                                                    std::string_view prefix,
                                                    std::string_view comment) -> std::optional<core::SourceMapEntry> {
            end_line = std::min(end_line, lines.size());
            for (auto line_index = start_line; line_index < end_line; ++line_index) {
                if (!lines[line_index].starts_with(prefix))
                    continue;
                if (auto range = find_comment_value(line_index, comment))
                    return range;
            }
            return std::nullopt;
        };

        std::unordered_map<std::string, std::pair<std::size_t, std::size_t>> sections;
        sections.reserve(types.size());
        for (std::size_t line_index{}; line_index < lines.size(); ++line_index) {
            const auto id = marker_identity(lines[line_index], type_marker_prefix, marker_suffix);
            if (!id)
                continue;
            const auto next = next_entity_marker(lines, line_index + 1U);
            sections.try_emplace(*id, std::pair{line_index, next});
        }

        // Pair each emitted namespace prefix with its current canonical path. Only types with a section in this file
        // contribute, so referenced types from another header cannot create false namespace declaration mappings.
        std::unordered_map<std::string, std::string, TransparentStringHash, TransparentStringEqual>
            current_paths_by_emitted_prefix;
        current_paths_by_emitted_prefix.reserve(types.size() * 2U);
        for (const auto& type : types) {
            if (type.namespace_name.empty() || !sections.contains(type.id))
                continue;
            const auto current_path = context.current_namespace_path
                                          ? context.current_namespace_path(type.namespace_name)
                                          : type.namespace_name;
            const auto emitted_path = context.source_namespace_name
                                          ? context.source_namespace_name(type.namespace_name)
                                          : TypeRendering::source_namespace_name(current_path);
            const auto current_parts = split_namespace_components(current_path);
            const auto emitted_parts = split_namespace_components(emitted_path);
            if (current_parts.size() != emitted_parts.size())
                continue;
            std::string current_prefix;
            std::string emitted_prefix;
            for (std::size_t index{}; index < current_parts.size(); ++index) {
                if (!current_prefix.empty()) {
                    current_prefix += "::";
                    emitted_prefix += "::";
                }
                current_prefix += current_parts[index];
                emitted_prefix += emitted_parts[index];
                current_paths_by_emitted_prefix.insert_or_assign(emitted_prefix, current_prefix);
            }
        }

        // Forward declarations precede their owning type markers. Index their emitted namespace/name once so each
        // declaration line can map in constant expected time without searching the complete type set repeatedly.
        std::unordered_map<std::string, const core::DataTypeDescriptor*, TransparentStringHash, TransparentStringEqual>
            forward_declarations_by_emitted_name;
        forward_declarations_by_emitted_name.reserve(types.size());
        for (const auto& type : types) {
            if (type.kind != core::DataTypeKind::structure && type.kind != core::DataTypeKind::union_type &&
                type.kind != core::DataTypeKind::enumeration)
                continue;
            const auto emitted_namespace = context.source_namespace_name
                                               ? context.source_namespace_name(type.namespace_name)
                                               : TypeRendering::source_namespace_name(type.namespace_name);
            const auto emitted_name = TypeRendering::source_name(type, context.source_type_name);
            const auto key = emitted_namespace.empty() ? emitted_name : emitted_namespace + "::" + emitted_name;
            forward_declarations_by_emitted_name.try_emplace(key, std::addressof(type));
        }
        /** Holds the canonical spelling and token location needed to map one generated forward declaration. */
        struct ParsedForwardDeclaration {
            core::DataTypeKind kind; ///< Declaration family used to reject same-name types of another kind.
            std::string_view name; ///< Identifier view into the current source line; no token copy is retained.
            std::size_t name_column; ///< Zero-based identifier column within that source line.
        };
        // Accept only the declaration forms emitted by the type projector; tracking nested namespaces separately
        // keeps this parser small and prevents unrelated declarations from acquiring a type identity.
        const auto parse_forward_declaration = [](std::string_view line) -> std::optional<ParsedForwardDeclaration> {
            const auto comment = line.find("//");
            auto code = line.substr(0U, comment);
            const auto first = code.find_first_not_of(" \t\r");
            if (first == std::string_view::npos)
                return std::nullopt;
            code.remove_prefix(first);

            core::DataTypeKind kind{};
            std::string_view prefix;
            if (code.starts_with("struct ")) {
                kind = core::DataTypeKind::structure;
                prefix = "struct ";
            } else if (code.starts_with("union ")) {
                kind = core::DataTypeKind::union_type;
                prefix = "union ";
            } else if (code.starts_with("enum class ")) {
                kind = core::DataTypeKind::enumeration;
                prefix = "enum class ";
            } else {
                return std::nullopt;
            }

            auto name_start = prefix.size();
            while (name_start < code.size() && (code[name_start] == ' ' || code[name_start] == '\t'))
                ++name_start;
            if (name_start >= code.size())
                return std::nullopt;
            const auto identifier_start = [](char character) {
                const auto value = static_cast<unsigned char>(character);
                return std::isalpha(value) != 0 || character == '_';
            };
            const auto identifier_character = [&](char character) {
                const auto value = static_cast<unsigned char>(character);
                return std::isalnum(value) != 0 || character == '_';
            };
            if (!identifier_start(code[name_start]))
                return std::nullopt;
            auto name_end = name_start + 1U;
            while (name_end < code.size() && identifier_character(code[name_end]))
                ++name_end;
            const auto name = code.substr(name_start, name_end - name_start);
            auto suffix = code.substr(name_end);
            const auto suffix_first = suffix.find_first_not_of(" \t\r");
            suffix = suffix_first == std::string_view::npos ? std::string_view{} : suffix.substr(suffix_first);
            const auto suffix_last = suffix.find_last_not_of(" \t\r");
            if (suffix_last != std::string_view::npos)
                suffix = suffix.substr(0U, suffix_last + 1U);
            if (kind == core::DataTypeKind::enumeration) {
                if (!suffix.starts_with(':') || suffix.size() < 3U || suffix.back() != ';' ||
                    suffix.substr(1U, suffix.size() - 2U).find_first_not_of(" \t\r") == std::string_view::npos)
                    return std::nullopt;
            } else if (suffix != ";") {
                return std::nullopt;
            }
            return ParsedForwardDeclaration{kind, name, first + name_start};
        };

        std::vector<std::string> open_namespaces;
        for (std::size_t line_index{}; line_index < lines.size(); ++line_index) {
            const auto line = lines[line_index];
            const auto comment = line.find("//");
            const auto code = line.substr(0U, comment);
            const auto declaration = code.find("namespace ");
            if (declaration != std::string_view::npos) {
                const auto name_start = declaration + std::string_view{"namespace "}.size();
                const auto brace = code.find('{', name_start);
                if (brace != std::string_view::npos) {
                    auto name_end = brace;
                    while (name_end > name_start && (code[name_end - 1U] == ' ' || code[name_end - 1U] == '\t'))
                        --name_end;
                    auto name_begin = name_start;
                    while (name_begin < name_end && (code[name_begin] == ' ' || code[name_begin] == '\t'))
                        ++name_begin;
                    const auto component = code.substr(name_begin, name_end - name_begin);
                    if (!component.empty() && component.find("::") == std::string_view::npos) {
                        open_namespaces.emplace_back(component);
                        std::string emitted_prefix;
                        for (const auto& opened : open_namespaces) {
                            if (!emitted_prefix.empty())
                                emitted_prefix += "::";
                            emitted_prefix += opened;
                        }
                        if (const auto mapped = current_paths_by_emitted_prefix.find(emitted_prefix);
                            mapped != current_paths_by_emitted_prefix.end()) {
                            const auto current_path = mapped->second;
                            auto range = core::SourceMapEntry{
                                .start_line = static_cast<std::uint32_t>(line_index),
                                .start_column = static_cast<std::uint32_t>(name_begin),
                                .end_line = static_cast<std::uint32_t>(line_index),
                                .end_column = static_cast<std::uint32_t>(name_end)};
                            auto entry = make_entry(context, current_path,
                                                    core::SourceMaterializationEntityKind::name_space,
                                                    core::SourceMaterializationRangeRole::declaration, range, {},
                                                    std::string{component}, "name");
                            entry.namespace_path = current_path;
                            if (context.namespace_id_by_current_path) {
                                if (const auto namespace_id = context.namespace_id_by_current_path(current_path)) {
                                    entry.namespace_id = *namespace_id;
                                    entry.entity_id = namespace_id->value();
                                }
                            }
                            append(std::move(entry));
                        }
                    }
                }
            }

            if (const auto forward = parse_forward_declaration(line)) {
                std::string emitted_namespace;
                for (const auto& component : open_namespaces) {
                    if (!emitted_namespace.empty())
                        emitted_namespace += "::";
                    emitted_namespace += component;
                }
                const auto key = emitted_namespace.empty()
                                     ? std::string{forward->name}
                                     : emitted_namespace + "::" + std::string{forward->name};
                if (const auto found = forward_declarations_by_emitted_name.find(key);
                    found != forward_declarations_by_emitted_name.end() && found->second->kind == forward->kind) {
                    const auto& type = *found->second;
                    const auto name_end = forward->name_column + forward->name.size();
                    const auto range = core::SourceMapEntry{
                        .start_line = static_cast<std::uint32_t>(line_index),
                        .start_column = static_cast<std::uint32_t>(forward->name_column),
                        .end_line = static_cast<std::uint32_t>(line_index),
                        .end_column = static_cast<std::uint32_t>(name_end)};
                    append(make_entry(context, type.id, core::SourceMaterializationEntityKind::data_type,
                                      core::SourceMaterializationRangeRole::declaration, range, {}, type.name, "name"));
                }
            }

            const auto namespace_close = line.find("// namespace ");
            if (namespace_close != std::string_view::npos) {
                auto close_begin = namespace_close + std::string_view{"// namespace "}.size();
                while (close_begin < line.size() && (line[close_begin] == ' ' || line[close_begin] == '\t'))
                    ++close_begin;
                auto close_end = line.find_first_of(" \t\r", close_begin);
                if (close_end == std::string_view::npos)
                    close_end = line.size();
                if (!open_namespaces.empty() &&
                    std::string_view{open_namespaces.back()} == line.substr(close_begin, close_end - close_begin))
                    open_namespaces.pop_back();
            }
        }

        for (const auto& type : types) {
            if (exceeded)
                break;
            if (type.kind == core::DataTypeKind::pointer || type.kind == core::DataTypeKind::array)
                continue;
            const auto section = sections.find(type.id);
            if (section == sections.end())
                continue;
            const auto [marker_line, section_end] = section->second;
            const auto emitted_type_name = TypeRendering::source_name(type, context.source_type_name);
            if (!type.comment.empty() && marker_line > 0U) {
                const auto comment_line = lines[marker_line - 1U];
                if (comment_line.starts_with("// "))
                    if (const auto range = find_comment_value(marker_line - 1U, type.comment)) {
                        auto entry = make_entry(context, type.id, core::SourceMaterializationEntityKind::data_type,
                                                core::SourceMaterializationRangeRole::declaration, *range, type.id,
                                                type.name, "comment");
                        entry.comment_value = type.comment;
                        append(std::move(entry));
                    }
            }
            const auto emitted_fields = emitted_field_names(type);
            std::unordered_set<std::string, TransparentStringHash, TransparentStringEqual> wanted_tokens;
            wanted_tokens.reserve(1U + emitted_fields.size() + type.enum_values.size() +
                                  (type.function_signature ? type.function_signature->parameters.size() : 0U));
            std::unordered_set<std::string, TransparentStringHash, TransparentStringEqual> member_tokens;
            member_tokens.reserve(emitted_fields.size());
            wanted_tokens.emplace(emitted_type_name);
            for (const auto& [unused_id, emitted_name] : emitted_fields) {
                static_cast<void>(unused_id);
                wanted_tokens.emplace(emitted_name);
                member_tokens.emplace(emitted_name);
            }
            for (const auto& value : type.enum_values)
                if (!value.name.empty())
                    wanted_tokens.emplace(TypeRendering::source_identifier(value.name));
            if (type.function_signature)
                for (const auto& parameter : type.function_signature->parameters)
                    if (!parameter.name.empty())
                        wanted_tokens.emplace(TypeRendering::source_identifier(parameter.name));
            const auto token_positions =
                index_tokens(lines, wanted_tokens, member_tokens, marker_line + 1U, section_end);
            const auto find_indexed_token = [&](std::string_view token) -> std::optional<core::SourceMapEntry> {
                const auto found = token_positions.find(token);
                return found == token_positions.end() ? std::nullopt
                                                      : std::optional<core::SourceMapEntry>{found->second};
            };
            const auto declaration = find_indexed_token(emitted_type_name);
            if (declaration) {
                append(make_entry(context, type.id, core::SourceMaterializationEntityKind::data_type,
                                  core::SourceMaterializationRangeRole::declaration, *declaration, {}, type.name,
                                  "name"));
            }
            if (exceeded)
                break;

            std::unordered_set<std::string> mapped_signature_parameter_names;
            if (type.kind == core::DataTypeKind::typedef_type && declaration) {
                const auto entry_count_before_alias_target = entries.size();
                const auto alias_target = append_type_use(lines, by_id, context, type.element_type, type.id,
                                                          marker_line + 1U, section_end, append);
                if (alias_target && entries.size() > entry_count_before_alias_target)
                    entries.back().edit_target = "type";
            } else if (type.kind == core::DataTypeKind::function_definition && declaration && type.function_signature) {
                const auto declaration_line = declaration->start_line;
                const auto line = lines[declaration_line];
                auto cursor = static_cast<std::size_t>(declaration->end_column);
                const auto return_range = find_type_use(lines, by_id, context, type.function_signature->return_type,
                                                        declaration_line, cursor);
                if (return_range) {
                    append(make_type_use_entry(context, by_id, type.function_signature->return_type, type.id,
                                               *return_range, {}));
                    cursor = return_range->end_column;
                }
                for (const auto& parameter : type.function_signature->parameters) {
                    if (exceeded)
                        break;
                    const auto parameter_name = TypeRendering::source_identifier(parameter.name);
                    const auto parameter_position = TypeRendering::find_identifier(line, parameter_name, cursor);
                    if (!parameter_position)
                        continue;
                    const auto range =
                        find_type_use(lines, by_id, context, parameter.type_id, declaration_line, cursor);
                    if (range && range->end_column <= *parameter_position) {
                        auto entry =
                            make_type_use_entry(context, by_id, parameter.type_id, type.id, *range, parameter.id);
                        entry.edit_target = "type";
                        append(std::move(entry));
                    }
                    append(make_entry(context, parameter.id, core::SourceMaterializationEntityKind::type_parameter,
                                      core::SourceMaterializationRangeRole::declaration,
                                      core::SourceMapEntry{.start_line = static_cast<std::uint32_t>(declaration_line),
                                                           .start_column = static_cast<std::uint32_t>(*parameter_position),
                                                           .end_line = static_cast<std::uint32_t>(declaration_line),
                                                           .end_column = static_cast<std::uint32_t>(
                                                               *parameter_position + parameter_name.size())},
                                      type.id, parameter.name, "name"));
                    mapped_signature_parameter_names.emplace(parameter.id);
                    cursor = *parameter_position + parameter_name.size();
                }
            }

            for (const auto& field : type.fields) {
                if (exceeded)
                    break;
                const auto emitted_name = emitted_fields.find(field.id);
                if (emitted_name == emitted_fields.end())
                    continue;
                const auto field_range = find_indexed_token(emitted_name->second);
                if (!field_range)
                    continue;
                append(make_entry(context, field.id, core::SourceMaterializationEntityKind::field,
                                  core::SourceMaterializationRangeRole::field_name, *field_range, type.id, field.name,
                                  "name"));
                entries.back().referenced_type_id = field.type_id;
                if (exceeded)
                    break;

                if (const auto comment_range = find_comment_value(field_range->start_line, field.comment)) {
                    auto entry = make_entry(context, field.id, core::SourceMaterializationEntityKind::field,
                                            core::SourceMaterializationRangeRole::field_name, *comment_range, type.id,
                                            field.name, "comment");
                    entry.comment_value = field.comment;
                    append(std::move(entry));
                }
                if (exceeded)
                    break;

                if (field.bit_size != 0U) {
                    const auto width_range =
                        find_bit_width(lines[field_range->start_line], *field_range, field.bit_size);
                    if (width_range) {
                        auto bit_size = make_entry(context, field.id, core::SourceMaterializationEntityKind::field,
                                                   core::SourceMaterializationRangeRole::field_name, *width_range,
                                                   type.id, field.name, "bit-size");
                        bit_size.numeric_value = static_cast<std::int64_t>(field.bit_size);
                        append(std::move(bit_size));
                    }
                }

                const auto field_type =
                    find_type_use(lines, by_id, context, field.type_id, field_range->start_line, 0U);
                if (field_type && field_type->end_column <= field_range->start_column) {
                    auto entry = make_type_use_entry(context, by_id, field.type_id, type.id, *field_type, field.id);
                    entry.edit_target = "type";
                    append(std::move(entry));
                }
            }

            for (const auto& value : type.enum_values) {
                if (exceeded)
                    break;
                const auto name_range = find_indexed_token(TypeRendering::source_identifier(value.name));
                if (!name_range)
                    continue;
                append(make_entry(context, value.id, core::SourceMaterializationEntityKind::enum_value,
                                  core::SourceMaterializationRangeRole::enum_value, *name_range, type.id,
                                  value.name, "name"));
                if (exceeded)
                    break;
                const auto literal_range = find_enum_value_literal(lines, *name_range, value.value);
                if (!literal_range)
                    continue;
                auto value_entry = make_entry(context, value.id, core::SourceMaterializationEntityKind::enum_value,
                                              core::SourceMaterializationRangeRole::enum_value, *literal_range,
                                              type.id, value.name, "value");
                value_entry.numeric_value = value.value;
                append(std::move(value_entry));
                if (exceeded)
                    break;
                if (const auto comment_range = find_comment_value(name_range->start_line, value.comment)) {
                    auto comment_entry = make_entry(context, value.id,
                                                    core::SourceMaterializationEntityKind::enum_value,
                                                    core::SourceMaterializationRangeRole::enum_value, *comment_range,
                                                    type.id, value.name, "comment");
                    comment_entry.comment_value = value.comment;
                    append(std::move(comment_entry));
                }
            }
            if (type.function_signature) {
                auto parameter_comment_cursor = marker_line + 1U;
                for (const auto& parameter : type.function_signature->parameters) {
                    if (exceeded)
                        break;
                    const auto parameter_comment_prefix =
                        "// Parameter " + single_line_comment(parameter.name) + ": ";
                    if (const auto comment_range = find_labeled_comment_value(
                            parameter_comment_cursor, section_end, parameter_comment_prefix, parameter.comment)) {
                        auto comment_entry = make_entry(context, parameter.id,
                                                        core::SourceMaterializationEntityKind::type_parameter,
                                                        core::SourceMaterializationRangeRole::declaration,
                                                        *comment_range, type.id, parameter.name, "comment");
                        comment_entry.comment_value = parameter.comment;
                        append(std::move(comment_entry));
                        parameter_comment_cursor = static_cast<std::size_t>(comment_range->start_line) + 1U;
                    }
                    if (exceeded)
                        break;
                    if (mapped_signature_parameter_names.contains(parameter.id))
                        continue;
                    const auto parameter_range = find_indexed_token(TypeRendering::source_identifier(parameter.name));
                    if (parameter_range)
                        append(make_entry(context, parameter.id, core::SourceMaterializationEntityKind::type_parameter,
                                          core::SourceMaterializationRangeRole::declaration, *parameter_range, type.id,
                                          parameter.name, "name"));
                }
            }
        }
        if (exceeded)
            return std::unexpected(
                core::Error{core::DiagnosticCode::invalid_argument, "Source-map entry budget exceeded",
                            "Request a smaller generated-file page or raise the explicit map budget"});
        return entries;
    }

    /// Maps each emitted declaration prefix for one canonical namespace in a bounded generated file.
    /// @param request Exact generated bytes, current and emitted namespace paths, and file mapping context.
    /// @return Namespace name ranges, including repeated declarations of a prefix in the same file.
    [[nodiscard]] static core::Result<std::vector<core::SourceMapEntry>>
    map_namespace_declarations(const core::SourceMaterializationNamespaceMapRequest& request) {
        if (const auto error = validate_context(request.context))
            return std::unexpected(*error);
        if (request.source.size() > request.context.maximum_source_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Source-map input exceeds its byte budget",
                                               "Map a smaller generated file or raise the explicit source budget"});

        const auto current_parts = split_namespace_components(request.current_namespace_path);
        const auto emitted_parts = split_namespace_components(request.emitted_namespace_path);
        std::vector<core::SourceMapEntry> entries;
        if (current_parts.empty() || current_parts.size() != emitted_parts.size())
            return entries;
        const auto lines = split_lines(request.source);
        std::vector<std::string> open_namespaces;
        open_namespaces.reserve(emitted_parts.size());
        for (std::size_t line_index{}; line_index < lines.size(); ++line_index) {
            const auto line = lines[line_index];
            const auto comment = line.find("//");
            const auto code = line.substr(0U, comment);
            const auto declaration = code.find("namespace ");
            if (declaration != std::string_view::npos) {
                const auto name_start = declaration + std::string_view{"namespace "}.size();
                const auto brace = code.find('{', name_start);
                if (brace != std::string_view::npos) {
                    auto name_end = brace;
                    while (name_end > name_start && (code[name_end - 1U] == ' ' || code[name_end - 1U] == '\t'))
                        --name_end;
                    auto name_begin = name_start;
                    while (name_begin < name_end && (code[name_begin] == ' ' || code[name_begin] == '\t'))
                        ++name_begin;
                    auto component_start = name_begin;
                    while (component_start < name_end) {
                        auto component_end = code.find("::", component_start);
                        if (component_end == std::string_view::npos || component_end > name_end)
                            component_end = name_end;
                        const auto component = code.substr(component_start, component_end - component_start);
                        if (component.empty())
                            break;
                        open_namespaces.emplace_back(component);
                        const auto depth = open_namespaces.size();
                        const bool matches_emitted_prefix =
                            depth <= emitted_parts.size() &&
                            std::ranges::equal(open_namespaces,
                                               std::span<const std::string_view>{emitted_parts}.first(depth));
                        if (matches_emitted_prefix) {
                            std::string current_prefix;
                            for (std::size_t index{}; index < depth; ++index) {
                                if (!current_prefix.empty())
                                    current_prefix += "::";
                                current_prefix.append(current_parts[index]);
                            }
                            if (entries.size() >= request.context.maximum_entries)
                                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                                   "Source-map entry budget exceeded",
                                                                   "Request a smaller generated-file page or raise the explicit map budget"});
                            const auto range = core::SourceMapEntry{
                                .start_line = static_cast<std::uint32_t>(line_index),
                                .start_column = static_cast<std::uint32_t>(component_start),
                                .end_line = static_cast<std::uint32_t>(line_index),
                                .end_column = static_cast<std::uint32_t>(component_end),
                            };
                            auto entry = make_entry(request.context, current_prefix,
                                                    core::SourceMaterializationEntityKind::name_space,
                                                    core::SourceMaterializationRangeRole::declaration, range, {},
                                                    std::string{component}, "name");
                            entry.namespace_path = std::move(current_prefix);
                            if (request.context.namespace_id_by_current_path) {
                                if (const auto namespace_id =
                                        request.context.namespace_id_by_current_path(entry.namespace_path)) {
                                    entry.namespace_id = *namespace_id;
                                    entry.entity_id = namespace_id->value();
                                }
                            }
                            entries.push_back(std::move(entry));
                        }
                        if (component_end == name_end)
                            break;
                        component_start = component_end + 2U;
                    }
                }
            }

            const auto namespace_close = line.find("// namespace ");
            if (namespace_close != std::string_view::npos) {
                auto close_begin = namespace_close + std::string_view{"// namespace "}.size();
                while (close_begin < line.size() && (line[close_begin] == ' ' || line[close_begin] == '\t'))
                    ++close_begin;
                auto close_end = line.find_first_of(" \t\r", close_begin);
                if (close_end == std::string_view::npos)
                    close_end = line.size();
                if (!open_namespaces.empty() &&
                    std::string_view{open_namespaces.back()} == line.substr(close_begin, close_end - close_begin))
                    open_namespaces.pop_back();
            }
        }
        return entries;
    }

    /// Maps namespace wrappers for several canonical paths in one bounded pass over the generated file.
    [[nodiscard]] static core::Result<std::vector<core::SourceMapEntry>>
    map_namespace_declarations_batch(const core::SourceMaterializationNamespaceBatchMapRequest& request) {
        if (const auto error = validate_context(request.context))
            return std::unexpected(*error);
        if (request.source.size() > request.context.maximum_source_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Source-map input exceeds its byte budget",
                                               "Map a smaller generated file or raise the explicit source budget"});
        constexpr std::size_t maximum_namespace_targets{4096U};
        if (request.targets.size() > maximum_namespace_targets)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Namespace source-map target set exceeds its 4,096-path bound",
                                               "Map fewer generated namespace paths in one request"});

        std::unordered_map<std::string, const core::SourceMaterializationNamespaceMapTarget*> targets_by_emitted_path;
        targets_by_emitted_path.reserve(request.targets.size());
        std::unordered_set<std::string> ambiguous_emitted_paths;
        for (const auto& target : request.targets) {
            if (target.current_namespace_path.empty() || target.current_namespace_path.size() > 4096U ||
                target.emitted_namespace_path.empty() || target.emitted_namespace_path.size() > 4096U ||
                target.namespace_id.empty())
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Namespace source-map target is invalid", {}});
            const auto [found, inserted] = targets_by_emitted_path.try_emplace(target.emitted_namespace_path,
                                                                               std::addressof(target));
            if (!inserted &&
                (found->second->current_namespace_path != target.current_namespace_path ||
                 found->second->namespace_id != target.namespace_id))
                ambiguous_emitted_paths.emplace(target.emitted_namespace_path);
        }
        for (const auto& ambiguous : ambiguous_emitted_paths)
            targets_by_emitted_path.erase(ambiguous);

        std::vector<core::SourceMapEntry> entries;
        std::vector<std::string> open_namespaces;
        open_namespaces.reserve(32U);
        std::size_t line_start{};
        std::uint64_t line_index{};
        while (line_start <= request.source.size()) {
            const auto line_end = request.source.find('\n', line_start);
            const auto line = request.source.substr(
                line_start, line_end == std::string_view::npos ? std::string_view::npos : line_end - line_start);
            const auto comment = line.find("//");
            const auto code = line.substr(0U, comment);
            const auto declaration = code.find("namespace ");
            if (declaration != std::string_view::npos && line_index <= std::numeric_limits<std::uint32_t>::max()) {
                const auto name_start = declaration + std::string_view{"namespace "}.size();
                const auto brace = code.find('{', name_start);
                if (brace != std::string_view::npos) {
                    auto name_end = brace;
                    while (name_end > name_start && (code[name_end - 1U] == ' ' || code[name_end - 1U] == '\t'))
                        --name_end;
                    auto component_start = name_start;
                    while (component_start < name_end) {
                        while (component_start < name_end && (code[component_start] == ' ' || code[component_start] == '\t'))
                            ++component_start;
                        auto component_end = code.find("::", component_start);
                        if (component_end == std::string_view::npos || component_end > name_end)
                            component_end = name_end;
                        auto trimmed_end = component_end;
                        while (trimmed_end > component_start &&
                               (code[trimmed_end - 1U] == ' ' || code[trimmed_end - 1U] == '\t'))
                            --trimmed_end;
                        const auto component = code.substr(component_start, trimmed_end - component_start);
                        if (component.empty())
                            break;
                        open_namespaces.emplace_back(component);

                        std::string emitted_prefix;
                        for (const auto& opened : open_namespaces) {
                            if (!emitted_prefix.empty())
                                emitted_prefix += "::";
                            emitted_prefix += opened;
                        }
                        if (const auto target = targets_by_emitted_path.find(emitted_prefix);
                            target != targets_by_emitted_path.end()) {
                            if (entries.size() >= request.context.maximum_entries)
                                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                                   "Source-map entry budget exceeded",
                                                                   "Map a smaller generated file or raise the explicit map budget"});
                            const auto range = core::SourceMapEntry{
                                .start_line = static_cast<std::uint32_t>(line_index),
                                .start_column = static_cast<std::uint32_t>(component_start),
                                .end_line = static_cast<std::uint32_t>(line_index),
                                .end_column = static_cast<std::uint32_t>(trimmed_end),
                            };
                            auto entry = make_entry(
                                request.context, target->second->namespace_id.value(),
                                core::SourceMaterializationEntityKind::name_space,
                                core::SourceMaterializationRangeRole::declaration, range, {}, std::string{component},
                                "name");
                            entry.namespace_path = target->second->current_namespace_path;
                            entry.namespace_id = target->second->namespace_id;
                            entries.push_back(std::move(entry));
                        }
                        if (component_end == name_end)
                            break;
                        component_start = component_end + 2U;
                    }
                }
            }

            const auto namespace_close = line.find("// namespace ");
            if (namespace_close != std::string_view::npos) {
                auto close_begin = namespace_close + std::string_view{"// namespace "}.size();
                while (close_begin < line.size() && (line[close_begin] == ' ' || line[close_begin] == '\t'))
                    ++close_begin;
                auto close_end = line.find_first_of(" \t\r", close_begin);
                if (close_end == std::string_view::npos)
                    close_end = line.size();
                if (!open_namespaces.empty() &&
                    std::string_view{open_namespaces.back()} == line.substr(close_begin, close_end - close_begin))
                    open_namespaces.pop_back();
            }

            if (line_end == std::string_view::npos)
                break;
            line_start = line_end + 1U;
            ++line_index;
        }
        return entries;
    }

    /// Maps stable global declaration markers in one rendered header.
    /// @param source Exact UTF-8 header text for the supplied generation.
    /// @param globals Canonical symbols assigned to this physical file.
    /// @param context File identity, generation, and map-size budget.
    /// @return Typed global declaration ranges or an error if the request is invalid or oversized.
    [[nodiscard]] static core::Result<std::vector<core::SourceMapEntry>>
    map_global_file(std::string_view source, std::span<const core::GeneratedGlobalSymbol> globals,
                    const core::SourceMaterializationSourceMapContext& context) {
        if (const auto error = validate_context(context))
            return std::unexpected(*error);
        if (source.size() > context.maximum_source_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Source-map input exceeds its byte budget",
                                               "Map a smaller generated file or raise the explicit source budget"});
        const auto lines = split_lines(source);
        std::unordered_map<std::string, std::size_t> marker_lines;
        marker_lines.reserve(globals.size());
        for (std::size_t line_index{}; line_index < lines.size(); ++line_index)
            if (const auto id = marker_identity(lines[line_index], global_marker_prefix, marker_suffix))
                marker_lines.try_emplace(*id, line_index);
        std::vector<core::SourceMapEntry> entries;
        entries.reserve(std::min(context.maximum_entries, globals.size()));
        for (const auto& global : globals) {
            const auto marker_line = marker_lines.find(global.id);
            if (marker_line == marker_lines.end())
                continue;
            const auto marker_index = marker_line->second;
            const auto emitted_name = TypeRendering::source_global_identifier(global.name, global.id);
            const auto range =
                find_token(lines, emitted_name, marker_index + 1U, next_entity_marker(lines, marker_index + 1U));
            if (!range)
                continue;
            if (entries.size() >= context.maximum_entries)
                return std::unexpected(
                    core::Error{core::DiagnosticCode::invalid_argument, "Source-map entry budget exceeded",
                                "Request a smaller generated-file page or raise the explicit map budget"});
            entries.push_back(make_entry(context, global.id, core::SourceMaterializationEntityKind::global,
                                         core::SourceMaterializationRangeRole::declaration, *range, {}, global.name,
                                         "name"));
        }
        return entries;
    }

    /// Maps declarations carrying service-owned function identity markers in one generated header.
    /// @param source Exact UTF-8 header text for the supplied generation.
    /// @param functions Canonical functions assigned to the header.
    /// @param context File identity, generation, and map-size budget.
    /// @return Typed function declaration ranges, or an error if the request exceeds its bounds.
    [[nodiscard]] static core::Result<std::vector<core::SourceMapEntry>>
    map_function_header(std::string_view source, std::span<const core::FunctionSnapshot> functions,
                        const core::SourceMaterializationSourceMapContext& context) {
        if (const auto error = validate_context(context))
            return std::unexpected(*error);
        if (source.size() > context.maximum_source_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Source-map input exceeds its byte budget",
                                               "Map a smaller generated file or raise the explicit source budget"});
        const auto lines = split_lines(source);
        std::unordered_map<std::string, std::size_t> marker_lines;
        marker_lines.reserve(functions.size());
        for (std::size_t line_index{}; line_index < lines.size(); ++line_index)
            if (const auto id = marker_identity(lines[line_index], function_marker_prefix, marker_suffix))
                marker_lines.try_emplace(*id, line_index);
        std::vector<core::SourceMapEntry> entries;
        entries.reserve(std::min(context.maximum_entries, functions.size()));
        for (const auto& function : functions) {
            const auto marker = marker_lines.find(function.key.entity.value());
            if (marker == marker_lines.end())
                continue;
            const auto member_function = function.signature && function.signature->this_call;
            const auto emitted_name = TypeRendering::source_function_declaration_name(
                function.name, function.namespace_name, member_function, context.source_namespace_name);
            const auto range = find_function_declaration_name(
                lines, emitted_name, marker->second + 1U, next_entity_marker(lines, marker->second + 1U),
                member_function);
            if (!range)
                continue;
            if (entries.size() >= context.maximum_entries)
                return std::unexpected(
                    core::Error{core::DiagnosticCode::invalid_argument, "Source-map entry budget exceeded",
                                "Request a smaller generated-file page or raise the explicit map budget"});
            entries.push_back(
                make_entry(context, function.key.entity.value(), core::SourceMaterializationEntityKind::function,
                           core::SourceMaterializationRangeRole::declaration, *range, {}, function.name, "prototype"));
        }
        return entries;
    }

    /// Maps one emitted function declaration, including its prototype, signature type uses, parameter names, and
    /// editable function/parameter comments. This is shared by standalone headers and implementation source maps.
    /// `comment_signature` can preserve original comment labels when type IDs are reconstructed from emitted text.
    /// `include_prototype` and `include_comments` let a caller add only signature-token maps to an existing artifact.
    [[nodiscard]] static core::Result<std::vector<core::SourceMapEntry>>
    map_function_declaration(std::string_view source, const core::FunctionSnapshot& function,
                             const std::optional<core::FunctionSignature>& signature,
                             std::span<const core::DataTypeDescriptor> types,
                             const core::SourceMaterializationSourceMapContext& context, std::size_t search_start = 0U,
                             const core::FunctionSignature* comment_signature = nullptr, bool include_prototype = true,
                             bool include_comments = true) {
        if (const auto error = validate_context(context))
            return std::unexpected(*error);
        if (source.size() > context.maximum_source_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Source-map input exceeds its byte budget",
                                               "Map a smaller generated file or raise the explicit source budget"});

        std::unordered_map<std::string, const core::DataTypeDescriptor*, TransparentStringHash, TransparentStringEqual>
            types_by_id;
        types_by_id.reserve(types.size());
        for (const auto& type : types)
            types_by_id.try_emplace(type.id, std::addressof(type));

        const auto source_position = [source](std::size_t offset) {
            offset = std::min(offset, source.size());
            const auto line_start = source.rfind('\n', offset);
            const auto line = static_cast<std::uint32_t>(std::count(source.begin(), source.begin() + offset, '\n'));
            const auto column = offset - (line_start == std::string_view::npos ? 0U : line_start + 1U);
            return std::pair{line, static_cast<std::uint32_t>(column)};
        };
        const auto range_at = [&](std::size_t start, std::size_t end) {
            const auto [start_line, start_column] = source_position(start);
            const auto [end_line, end_column] = source_position(end);
            return core::SourceMapEntry{
                .start_line = start_line, .start_column = start_column, .end_line = end_line, .end_column = end_column};
        };
        std::vector<core::SourceMapEntry> entries;
        entries.reserve(std::min(context.maximum_entries, 4U + (signature ? signature->parameters.size() * 2U : 0U)));
        const auto append = [&](core::SourceMapEntry entry) {
            if (entries.size() >= context.maximum_entries)
                return false;
            entries.push_back(std::move(entry));
            return true;
        };
        const auto append_entity = [&](std::string entity_id, core::SourceMaterializationEntityKind kind,
                                       core::SourceMaterializationRangeRole role, std::size_t start, std::size_t end,
                                       std::string owner_id, std::string related_id, std::string referenced_type_id,
                                       std::string name, std::string edit_target, std::string comment = {}) {
            auto entry = make_entry(context, std::move(entity_id), kind, role, range_at(start, end),
                                    std::move(owner_id), std::move(name), std::move(edit_target));
            entry.related_entity_id = std::move(related_id);
            entry.referenced_type_id = std::move(referenced_type_id);
            entry.comment_value = std::move(comment);
            return append(std::move(entry));
        };
        const auto append_comment = [&](std::string line, std::string entity_id,
                                        core::SourceMaterializationEntityKind kind, std::string name,
                                        std::string comment, std::size_t& cursor) {
            for (auto& character : line)
                if (character == '\r' || character == '\n')
                    character = ' ';
            const auto offset = source.find(line, cursor);
            if (offset == std::string_view::npos)
                return true;
            cursor = offset + line.size();
            return append_entity(std::move(entity_id), kind, core::SourceMaterializationRangeRole::declaration, offset,
                                 offset + line.size(), function.key.entity.value(), {}, {}, std::move(name), "comment",
                                 std::move(comment));
        };

        const auto function_id = function.key.entity.value();
        const auto* comments = comment_signature != nullptr ? comment_signature
                               : signature                  ? std::addressof(*signature)
                                                            : nullptr;
        if (include_comments && comments != nullptr) {
            std::size_t comment_cursor{};
            if (!comments->comment.empty() && !append_comment("// Function comment: " + comments->comment, function_id,
                                                              core::SourceMaterializationEntityKind::function,
                                                              function.name, comments->comment, comment_cursor))
                return std::unexpected(
                    core::Error{core::DiagnosticCode::invalid_argument, "Source-map entry budget exceeded", {}});
            for (std::size_t index{}; index < comments->parameters.size(); ++index) {
                const auto& parameter = comments->parameters[index];
                if (parameter.comment.empty())
                    continue;
                const auto parameter_id = function_id + ".parameter." + std::to_string(index);
                if (!append_comment("// Parameter comment (" + parameter.name + "): " + parameter.comment, parameter_id,
                                    core::SourceMaterializationEntityKind::function_parameter, parameter.name,
                                    parameter.comment, comment_cursor))
                    return std::unexpected(
                        core::Error{core::DiagnosticCode::invalid_argument, "Source-map entry budget exceeded", {}});
            }
        }

        const auto member_function =
            signature ? signature->this_call : function.signature && function.signature->this_call;
        const auto emitted_name = TypeRendering::source_function_declaration_name(
            function.name, function.namespace_name, member_function, context.source_namespace_name);
        const auto is_identifier_character = [](char character) {
            const auto value = static_cast<unsigned char>(character);
            return std::isalnum(value) || character == '_';
        };
        const auto find_declaration_name = [&](std::string_view token) {
            for (auto candidate = source.find(token, search_start); candidate != std::string_view::npos;
                 candidate = source.find(token, candidate + 1U)) {
                const auto end = candidate + token.size();
                if ((candidate > 0U && is_identifier_character(token.front()) &&
                 is_identifier_character(source[candidate - 1U])) ||
                    (end < source.size() && is_identifier_character(token.back()) &&
                 is_identifier_character(source[end])))
                    continue;
                const auto open = source.find_first_not_of(" \t\r\n", end);
                if (open == std::string_view::npos || source[open] != '(')
                    continue;
                const auto line_start = source.rfind('\n', candidate);
                const auto line_begin = line_start == std::string_view::npos ? 0U : line_start + 1U;
                const auto first = source.substr(line_begin, candidate - line_begin).find_first_not_of(" \t\r");
                if (first != std::string_view::npos) {
                    const auto prefix = source.substr(line_begin + first, candidate - line_begin - first);
                    if (prefix.starts_with("//") || prefix.starts_with("*") || prefix.starts_with("#"))
                        continue;
                }
                return candidate;
            }
            return std::string_view::npos;
        };
        auto name_offset = find_declaration_name(emitted_name);
        auto mapped_name_size = emitted_name.size();
        if (name_offset == std::string_view::npos && member_function) {
            const auto separator = emitted_name.rfind("::");
            if (separator != std::string_view::npos) {
                const auto unqualified_name = std::string_view{emitted_name}.substr(separator + 2U);
                name_offset = find_declaration_name(unqualified_name);
                mapped_name_size = unqualified_name.size();
            }
        }
        if (name_offset == std::string_view::npos)
            return entries;

        if (include_prototype &&
            !append_entity(function_id, core::SourceMaterializationEntityKind::function,
                           core::SourceMaterializationRangeRole::declaration, name_offset,
                           name_offset + mapped_name_size, {}, {}, {}, function.name, "prototype"))
            return std::unexpected(
                core::Error{core::DiagnosticCode::invalid_argument, "Source-map entry budget exceeded", {}});

        const auto open = source.find_first_not_of(" \t\r\n", name_offset + mapped_name_size);
        std::size_t close = std::string_view::npos;
        std::size_t parenthesis_depth{};
        for (auto cursor = open; cursor < source.size(); ++cursor) {
            if (source[cursor] == '(')
                ++parenthesis_depth;
            else if (source[cursor] == ')' && parenthesis_depth != 0U && --parenthesis_depth == 0U) {
                close = cursor;
                break;
            }
        }
        if (open == std::string_view::npos || close == std::string_view::npos)
            return entries;
        const auto line_start = source.rfind('\n', name_offset);
        const auto declaration_start = line_start == std::string_view::npos ? 0U : line_start + 1U;
        const auto declaration_end = source.find_first_of(";{", close + 1U);
        if (include_prototype && declaration_end != std::string_view::npos && declaration_start < declaration_end &&
            !append_entity(function_id, core::SourceMaterializationEntityKind::function,
                           core::SourceMaterializationRangeRole::declaration, declaration_start, declaration_end, {},
                           {}, {}, function.name, "prototype"))
            return std::unexpected(
                core::Error{core::DiagnosticCode::invalid_argument, "Source-map entry budget exceeded", {}});

        if (signature) {
            const auto declaration_prefix = source.substr(declaration_start, name_offset - declaration_start);
            static constexpr std::array<std::string_view, 5> rendered_conventions{"__cdecl", "__stdcall", "__fastcall",
                                                                                  "__thiscall", "__vectorcall"};
            const auto source_convention = std::string_view{signature->calling_convention.name};
            const auto find_last_convention = [&](std::string_view token) -> std::optional<std::size_t> {
                if (token.empty())
                    return std::nullopt;
                std::optional<std::size_t> matched_offset;
                for (auto offset = declaration_prefix.find(token); offset != std::string_view::npos;
                     offset = declaration_prefix.find(token, offset + 1U)) {
                    const auto end = offset + token.size();
                    const bool identifier_before =
                        offset != 0U && is_identifier_character(declaration_prefix[offset - 1U]);
                    const bool identifier_after =
                        end < declaration_prefix.size() && is_identifier_character(declaration_prefix[end]);
                    if (!identifier_before && !identifier_after)
                        matched_offset = offset;
                }
                return matched_offset;
            };
            const bool infer_convention_from_source = source_convention.empty() || source_convention == "unknown" ||
                                                      source_convention == "default" ||
                                                      source_convention == "windows-x64";
            std::string convention;
            if (infer_convention_from_source) {
                // The renderer recovers a known convention from source text when prototype metadata is unspecified.
                // Choose the final convention token so a function-pointer return type cannot shadow the function's.
                std::optional<std::size_t> matched_offset;
                std::size_t matched_size{};
                for (const auto candidate : rendered_conventions) {
                    const auto offset = find_last_convention(candidate);
                    if (offset && (!matched_offset || *offset > *matched_offset)) {
                        matched_offset = *offset;
                        matched_size = candidate.size();
                    }
                }
                if (matched_offset && !append_entity(function_id, core::SourceMaterializationEntityKind::function,
                                                     core::SourceMaterializationRangeRole::declaration,
                                                     declaration_start + *matched_offset,
                                                     declaration_start + *matched_offset + matched_size, {}, {}, {},
                                                     function.name, "calling-convention"))
                    return std::unexpected(
                        core::Error{core::DiagnosticCode::invalid_argument, "Source-map entry budget exceeded", {}});
            } else {
                if (source_convention.starts_with("__")) {
                    convention = source_convention;
                } else if (source_convention == "cdecl" || source_convention == "stdcall" ||
                           source_convention == "fastcall" || source_convention == "thiscall" ||
                           source_convention == "vectorcall") {
                    // text_builder emits common unprefixed ABI aliases with the C++ `__` prefix.
                    convention = "__" + std::string{source_convention};
                }
                if (const auto matched_offset = find_last_convention(convention)) {
                    if (!append_entity(function_id, core::SourceMaterializationEntityKind::function,
                                       core::SourceMaterializationRangeRole::declaration,
                                       declaration_start + *matched_offset,
                                       declaration_start + *matched_offset + convention.size(), {}, {}, {},
                                       function.name, "calling-convention"))
                        return std::unexpected(core::Error{
                            core::DiagnosticCode::invalid_argument, "Source-map entry budget exceeded", {}});
                }
            }
        }

        if (!signature)
            return entries;
        const auto type_token = [&](std::string_view type_id) -> std::optional<std::string> {
            if (type_id == "type.void")
                return "void_t";
            std::set<std::string, std::less<>> visited;
            auto found = types_by_id.find(std::string{type_id});
            while (found != types_by_id.end() && visited.emplace(found->first).second &&
                   (found->second->kind == core::DataTypeKind::pointer ||
                    found->second->kind == core::DataTypeKind::array)) {
                found = types_by_id.find(found->second->element_type);
            }
            if (found == types_by_id.end())
                return std::nullopt;
            return TypeRendering::source_name(*found->second, context.source_type_name);
        };
        const auto append_type_token = [&](std::string_view type_id, std::string_view owner_id,
                                           std::string_view related_id, std::string_view symbol_name,
                                           std::string_view search_text, std::size_t search_base) {
            const auto token = type_token(type_id);
            if (!token)
                return true;
            // `search_text` is a declaration-local view; `search_base` is only
            // the offset used to translate its match back to the complete file.
            const auto position = TypeRendering::find_identifier(search_text, *token);
            if (!position)
                return true;
            const auto leaf_start = search_base + *position;
            const auto qualified_start = TypeRendering::qualified_source_name_start(source, leaf_start);
            return append_entity(std::string{type_id}, core::SourceMaterializationEntityKind::data_type,
                                 core::SourceMaterializationRangeRole::use, qualified_start,
                                 leaf_start + token->size(), std::string{owner_id},
                                 std::string{related_id}, std::string{type_id},
                                 symbol_name.empty() ? *token : std::string{symbol_name}, "type");
        };
        const auto return_type = type_token(signature->return_type.value());
        if (return_type) {
            const auto declaration_prefix = source.substr(declaration_start, name_offset - declaration_start);
            if (!append_type_token(signature->return_type.value(), function_id, {}, *return_type, declaration_prefix,
                                   declaration_start))
                return std::unexpected(
                    core::Error{core::DiagnosticCode::invalid_argument, "Source-map entry budget exceeded", {}});
        }

        auto segment_start = open + 1U;
        for (std::size_t index{}; index < signature->parameters.size() && segment_start < close; ++index) {
            const auto& parameter = signature->parameters[index];
            std::size_t segment_end = close;
            std::size_t nested_parentheses{};
            std::size_t nested_brackets{};
            std::size_t nested_angles{};
            for (auto cursor = segment_start; cursor < close; ++cursor) {
                switch (source[cursor]) {
                    case '(':
                        ++nested_parentheses;
                        break;
                    case ')':
                        if (nested_parentheses != 0U)
                            --nested_parentheses;
                        break;
                    case '[':
                        ++nested_brackets;
                        break;
                    case ']':
                        if (nested_brackets != 0U)
                            --nested_brackets;
                        break;
                    case '<':
                        ++nested_angles;
                        break;
                    case '>':
                        if (nested_angles != 0U)
                            --nested_angles;
                        break;
                    case ',':
                        if (nested_parentheses == 0U && nested_brackets == 0U && nested_angles == 0U)
                            segment_end = cursor;
                        break;
                    default:
                        break;
                }
                if (segment_end != close)
                    break;
            }
            const auto segment = source.substr(segment_start, segment_end - segment_start);
            const auto parameter_name = TypeRendering::source_identifier(parameter.name);
            const auto name_position = TypeRendering::find_identifier(segment, parameter_name);
            const auto parameter_id = function_id + ".parameter." + std::to_string(index);
            if (name_position &&
                !append_entity(parameter_id, core::SourceMaterializationEntityKind::function_parameter,
                               core::SourceMaterializationRangeRole::declaration, segment_start + *name_position,
                               segment_start + *name_position + parameter_name.size(), function_id, {},
                               parameter.type.value(), parameter.name, {}))
                return std::unexpected(
                    core::Error{core::DiagnosticCode::invalid_argument, "Source-map entry budget exceeded", {}});
            if (name_position) {
                const auto before_name = segment.substr(0U, *name_position);
                if (!append_type_token(parameter.type.value(), function_id, parameter_id, parameter.name, before_name,
                                       segment_start))
                    return std::unexpected(
                        core::Error{core::DiagnosticCode::invalid_argument, "Source-map entry budget exceeded", {}});
            }
            segment_start = segment_end + 1U;
        }
        return entries;
    }

    /// Maps standalone member lines to their composed-file line positions after includes and namespace wrappers
    /// are lifted or removed by the generated-file renderer.
    /// @param source Exact standalone header or implementation text used to produce the member source map.
    /// @param header Whether header-only `#pragma once` lines are removed during composition.
    /// @param strip_namespace Whether the named namespace's opening and closing wrapper lines are removed.
    /// @param name_space Namespace whose wrapper is removed when strip_namespace is true.
    /// @return One zero-based composed-file line for each source line. Caller adds the member's file offset.
    [[nodiscard]] static std::vector<std::uint32_t> map_composed_member_source_lines(std::string_view source,
                                                                                     bool header, bool strip_namespace,
                                                                                     std::string_view name_space) {
        std::set<std::string, std::less<>> namespace_lines;
        const auto add_wrapper_lines = [&](std::string_view wrapper) {
            std::istringstream lines{std::string{wrapper}};
            std::string line;
            while (std::getline(lines, line)) {
                if (!line.empty() && line.back() == '\r')
                    line.pop_back();
                if (!line.empty())
                    namespace_lines.emplace(std::move(line));
            }
        };
        if (strip_namespace && !name_space.empty()) {
            add_wrapper_lines(TypeRendering::open_source_namespace(name_space));
            add_wrapper_lines(TypeRendering::close_source_namespace(name_space));
        }
        std::vector<std::uint32_t> line_map;
        std::istringstream lines{std::string{source}};
        std::string line;
        std::uint32_t emitted_line{};
        while (std::getline(lines, line)) {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            const auto first = line.find_first_not_of(" \t");
            const auto trimmed = first == std::string::npos ? std::string_view{} : std::string_view{line}.substr(first);
            const bool include = trimmed.starts_with("#include");
            const bool pragma = header && trimmed.starts_with("#pragma once");
            const bool namespace_wrapper = strip_namespace && namespace_lines.contains(line);
            line_map.push_back(emitted_line);
            if (!include && !pragma && !namespace_wrapper && emitted_line < std::numeric_limits<std::uint32_t>::max())
                ++emitted_line;
        }
        return line_map;
    }

    /// Aligns standalone source coordinates with a bounded copy of the bytes currently published on disk.
    /// @param source Exact artifact bytes that produced the existing source-map ranges.
    /// @param document Exact published file bytes, which may have coalesced includes or omitted stale lines.
    /// @param maximum_bytes Maximum bytes accepted from either source buffer.
    /// @param maximum_lines Maximum line count retained for either bounded buffer.
    /// @return Monotonic zero-based document line for every standalone source line.
    [[nodiscard]] static core::Result<std::vector<std::uint32_t>> map_document_source_lines(std::string_view source,
                                                                                            std::string_view document,
                                                                                            std::size_t maximum_bytes,
                                                                                            std::size_t maximum_lines) {
        if (maximum_bytes == 0U || maximum_lines == 0U || source.size() > maximum_bytes ||
            document.size() > maximum_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Source line-alignment input exceeds its configured byte budget",
                                               {}});
        const auto source_lines = split_lines(source);
        const auto document_lines = split_lines(document);
        if (source_lines.size() > maximum_lines || document_lines.size() > maximum_lines ||
            document_lines.size() > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Source line-alignment input exceeds its configured line budget",
                                               {}});

        constexpr std::size_t lookahead_lines = 32U;
        std::vector<std::uint32_t> line_map(source_lines.size());
        std::size_t source_line{};
        std::size_t document_line{};
        const auto blank_line = [](std::string_view line) {
            return line.find_first_not_of(" \t") == std::string_view::npos;
        };
        while (source_line < source_lines.size()) {
            if (document_lines.empty()) {
                line_map[source_line++] = 0U;
                continue;
            }
            if (document_line >= document_lines.size()) {
                line_map[source_line++] = static_cast<std::uint32_t>(document_lines.size() - 1U);
                continue;
            }
            if (source_lines[source_line] == document_lines[document_line]) {
                line_map[source_line++] = static_cast<std::uint32_t>(document_line++);
                continue;
            }

            const bool source_blank = blank_line(source_lines[source_line]);
            const bool document_blank = blank_line(document_lines[document_line]);
            if (source_blank || document_blank) {
                // Empty lines are weak alignment points: do not let one jump across generated entity markers
                // to a repeated blank line near the end of the document and collapse every later range there.
                if (source_blank && document_blank)
                    line_map[source_line++] = static_cast<std::uint32_t>(document_line++);
                else if (source_blank)
                    line_map[source_line++] = static_cast<std::uint32_t>(document_line);
                else
                    ++document_line;
                continue;
            }

            const auto document_end = std::min(document_lines.size(), document_line + lookahead_lines + 1U);
            auto matching_document_line = document_end;
            for (auto candidate = document_line + 1U; candidate < document_end; ++candidate)
                if (source_lines[source_line] == document_lines[candidate]) {
                    matching_document_line = candidate;
                    break;
                }
            const auto source_end = std::min(source_lines.size(), source_line + lookahead_lines + 1U);
            auto matching_source_line = source_end;
            for (auto candidate = source_line + 1U; candidate < source_end; ++candidate)
                if (document_lines[document_line] == source_lines[candidate]) {
                    matching_source_line = candidate;
                    break;
                }

            const auto extra_document_lines = matching_document_line - document_line;
            const auto omitted_source_lines = matching_source_line - source_line;
            if (matching_document_line != document_end &&
                (matching_source_line == source_end || extra_document_lines <= omitted_source_lines)) {
                document_line = matching_document_line;
                continue;
            }
            // A grouped file may absorb an artifact include into its shared header. Do not let that omitted include
            // consume the next generated function marker; later source lines still need to align with the member body.
            if (source_lines[source_line].starts_with("#include") && matching_document_line == document_end) {
                line_map[source_line++] = static_cast<std::uint32_t>(document_line);
                continue;
            }
            // Function/type/global markers are generated structure, not fallback alignment targets for changed text.
            // A declaration whose spelling changed during composition must map after its marker, not onto the marker.
            if (document_lines[document_line].starts_with(entity_marker_start)) {
                ++document_line;
                continue;
            }
            if (matching_source_line != source_end) {
                line_map[source_line++] = static_cast<std::uint32_t>(document_line);
                continue;
            }
            line_map[source_line++] = static_cast<std::uint32_t>(document_line++);
        }
        return line_map;
    }

private:
    [[nodiscard]] static std::unexpected<core::Error> output_limit() {
        return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                           "Function source-map output exceeds its configured entry budget",
                                           {}});
    }

    [[nodiscard]] static std::unexpected<core::Error> search_limit() {
        return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                           "Function source-map search exceeds its configured work budget",
                                           "Map fewer markup nodes or raise the explicit search budget"});
    }

    static constexpr std::string_view type_marker_prefix{"// <recode-type id=\""};
    static constexpr std::string_view global_marker_prefix{"// <recode-global id=\""};
    static constexpr std::string_view function_marker_prefix{"// <recode-function id=\""};
    static constexpr std::string_view marker_suffix{"\">"};
    static constexpr std::string_view entity_marker_start{"// <recode-"};

    /// Permits string-view lookup without allocating one temporary string for every generated identifier.
    struct TransparentStringHash final {
        using is_transparent = void;
        [[nodiscard]] std::size_t operator()(std::string_view value) const noexcept {
            return std::hash<std::string_view>{}(value);
        }
    };

    /// Permits heterogeneous equality for owned lookup keys and borrowed source-token views.
    struct TransparentStringEqual final {
        using is_transparent = void;
        [[nodiscard]] bool operator()(std::string_view left, std::string_view right) const noexcept {
            return left == right;
        }
    };

    /// Rejects inputs that cannot be tied to a stable managed file identity.
    [[nodiscard]] static std::optional<core::Error>
    validate_context(const core::SourceMaterializationSourceMapContext& context) {
        if (context.file_id.empty() || context.relative_path.empty() || context.relative_path.front() == '/' ||
            context.relative_path.front() == '\\' || context.relative_path.find('\\') != std::string::npos ||
            (context.relative_path.size() >= 2U && context.relative_path[1] == ':'))
            return core::Error{
                core::DiagnosticCode::invalid_argument, "Source-map file identity or relative path is invalid", {}};
        for (std::size_t start{}; start <= context.relative_path.size();) {
            const auto end = context.relative_path.find('/', start);
            const auto segment = std::string_view{context.relative_path}.substr(
                start, end == std::string::npos ? std::string_view::npos : end - start);
            if (segment.empty() || segment == "." || segment == "..")
                return core::Error{
                    core::DiagnosticCode::invalid_argument, "Source-map relative path contains an invalid segment", {}};
            if (end == std::string::npos)
                break;
            start = end + 1U;
        }
        if (context.maximum_source_bytes == 0U)
            return core::Error{core::DiagnosticCode::invalid_argument, "Source-map byte budget must be positive", {}};
        if (context.maximum_entries == 0U)
            return core::Error{core::DiagnosticCode::invalid_argument, "Source-map entry budget must be positive", {}};
        return std::nullopt;
    }

    [[nodiscard]] static std::vector<std::string_view> split_lines(std::string_view source) {
        std::vector<std::string_view> lines;
        for (std::size_t cursor{}; cursor <= source.size();) {
            const auto end = source.find('\n', cursor);
            auto line = source.substr(cursor, end == std::string_view::npos ? std::string_view::npos : end - cursor);
            if (!line.empty() && line.back() == '\r')
                line.remove_suffix(1U);
            lines.push_back(line);
            if (end == std::string_view::npos)
                break;
            cursor = end + 1U;
        }
        return lines;
    }

    /// Splits a rendered namespace path into its identifier components.
    [[nodiscard]] static std::vector<std::string_view> split_namespace_components(std::string_view path) {
        std::vector<std::string_view> components;
        std::size_t begin{};
        while (begin < path.size()) {
            const auto separator = path.find("::", begin);
            const auto end = separator == std::string_view::npos ? path.size() : separator;
            if (end == begin)
                return {};
            components.push_back(path.substr(begin, end - begin));
            if (separator == std::string_view::npos)
                break;
            begin = separator + 2U;
        }
        return components;
    }

    [[nodiscard]] static std::optional<std::string> marker_identity(std::string_view line, std::string_view prefix,
                                                                    std::string_view suffix) {
        const auto start = line.find(prefix);
        if (start == std::string_view::npos)
            return std::nullopt;
        const auto id_start = start + prefix.size();
        const auto end = line.find(suffix, id_start);
        if (end == std::string_view::npos || end == id_start)
            return std::nullopt;
        return std::string{line.substr(id_start, end - id_start)};
    }

    [[nodiscard]] static bool is_entity_marker(std::string_view line) noexcept {
        return line.find(entity_marker_start) != std::string_view::npos;
    }

    [[nodiscard]] static std::size_t next_entity_marker(std::span<const std::string_view> lines,
                                                        std::size_t start) noexcept {
        for (auto index = start; index < lines.size(); ++index)
            if (is_entity_marker(lines[index]))
                return index;
        return lines.size();
    }

    [[nodiscard]] static core::SourceMapEntry
    make_entry(const core::SourceMaterializationSourceMapContext& context, std::string entity_id,
               core::SourceMaterializationEntityKind entity_kind, core::SourceMaterializationRangeRole role,
               const core::SourceMapEntry& range, std::string owner_id, std::string name, std::string edit_target) {
        return core::SourceMapEntry{.file_id = context.file_id,
                                    .relative_path = context.relative_path,
                                    .entity_id = std::move(entity_id),
                                    .entity_kind = entity_kind,
                                    .role = role,
                                    .owner_id = std::move(owner_id),
                                    .edit_target = std::move(edit_target),
                                    .name = std::move(name),
                                    .start_line = range.start_line,
                                    .start_column = range.start_column,
                                    .end_line = range.end_line,
                                    .end_column = range.end_column,
                                    .column_encoding = core::SourceMaterializationColumnEncoding::utf8_byte,
                                    .file_generation = context.file_generation};
    }

    [[nodiscard]] static std::optional<core::SourceMapEntry>
    find_token(std::span<const std::string_view> lines, std::string_view token, std::size_t start, std::size_t end) {
        end = std::min(end, lines.size());
        for (auto line_index = start; line_index < end; ++line_index) {
            const auto comment = lines[line_index].find("//");
            const auto code = lines[line_index].substr(0U, comment);
            if (const auto position = TypeRendering::find_identifier(code, token))
                return core::SourceMapEntry{.start_line = static_cast<std::uint32_t>(line_index),
                                            .start_column = static_cast<std::uint32_t>(*position),
                                            .end_line = static_cast<std::uint32_t>(line_index),
                                            .end_column = static_cast<std::uint32_t>(*position + token.size())};
        }
        return std::nullopt;
    }

    /// Finds a function's declaration name, accepting its leaf spelling when the renderer places a method inside
    /// its namespace instead of emitting a qualified name.
    [[nodiscard]] static std::optional<core::SourceMapEntry>
    find_function_declaration_name(std::span<const std::string_view> lines, std::string_view emitted_name,
                                   std::size_t start, std::size_t end, bool member_function) {
        const auto is_identifier_character = [](char character) {
            const auto value = static_cast<unsigned char>(character);
            return std::isalnum(value) != 0 || character == '_';
        };
        const auto find = [&](std::string_view token) -> std::optional<core::SourceMapEntry> {
            end = std::min(end, lines.size());
            for (auto line_index = start; line_index < end; ++line_index) {
                const auto comment = lines[line_index].find("//");
                const auto code = lines[line_index].substr(0U, comment);
                for (auto position = code.find(token); position != std::string_view::npos;
                     position = code.find(token, position + 1U)) {
                    const auto token_end = position + token.size();
                    if ((position > 0U && is_identifier_character(token.front()) &&
                         is_identifier_character(code[position - 1U])) ||
                        (token_end < code.size() && is_identifier_character(token.back()) &&
                         is_identifier_character(code[token_end])))
                        continue;
                    auto call_open = token_end;
                    while (call_open < code.size() &&
                           std::isspace(static_cast<unsigned char>(code[call_open])) != 0)
                        ++call_open;
                    if (call_open >= code.size() || code[call_open] != '(')
                        continue;
                    return core::SourceMapEntry{.start_line = static_cast<std::uint32_t>(line_index),
                                                .start_column = static_cast<std::uint32_t>(position),
                                                .end_line = static_cast<std::uint32_t>(line_index),
                                                .end_column = static_cast<std::uint32_t>(token_end)};
                }
            }
            return std::nullopt;
        };
        if (const auto qualified = find(emitted_name))
            return qualified;
        if (!member_function)
            return std::nullopt;
        const auto separator = emitted_name.rfind("::");
        return separator == std::string_view::npos ? std::nullopt : find(emitted_name.substr(separator + 2U));
    }

    [[nodiscard]] static std::unordered_map<std::string, core::SourceMapEntry, TransparentStringHash,
                                            TransparentStringEqual>
    index_tokens(std::span<const std::string_view> lines,
                 const std::unordered_set<std::string, TransparentStringHash, TransparentStringEqual>& wanted,
                 const std::unordered_set<std::string, TransparentStringHash, TransparentStringEqual>& member_tokens,
                 std::size_t start, std::size_t end) {
        std::unordered_map<std::string, core::SourceMapEntry, TransparentStringHash, TransparentStringEqual> positions;
        positions.reserve(wanted.size());
        end = std::min(end, lines.size());
        for (auto line_index = start; line_index < end; ++line_index) {
            const auto comment = lines[line_index].find("//");
            const auto code = lines[line_index].substr(0U, comment);
            std::size_t cursor{};
            while (cursor < code.size()) {
                const auto identifier = [](char value) {
                    const auto character = static_cast<unsigned char>(value);
                    return std::isalnum(character) != 0 || value == '_';
                };
                while (cursor < code.size() && !identifier(code[cursor]))
                    ++cursor;
                const auto token_start = cursor;
                while (cursor < code.size() && identifier(code[cursor]))
                    ++cursor;
                if (token_start == cursor)
                    continue;
                const auto token = code.substr(token_start, cursor - token_start);
                if (!wanted.contains(token) || positions.contains(token))
                    continue;
                if (member_tokens.contains(token)) {
                    const auto tail = code.substr(cursor);
                    if (tail.find(';') == std::string_view::npos && tail.find(':') == std::string_view::npos)
                        continue;
                }
                positions.emplace(std::string{token},
                                  core::SourceMapEntry{.start_line = static_cast<std::uint32_t>(line_index),
                                                       .start_column = static_cast<std::uint32_t>(token_start),
                                                       .end_line = static_cast<std::uint32_t>(line_index),
                                                       .end_column = static_cast<std::uint32_t>(cursor)});
            }
        }
        return positions;
    }

    [[nodiscard]] static std::optional<core::SourceMapEntry>
    find_bit_width(std::string_view line, const core::SourceMapEntry& field, std::uint32_t bit_size) {
        const auto colon = line.find(':', field.end_column);
        if (colon == std::string_view::npos)
            return std::nullopt;
        const auto start = line.find_first_not_of(" \t", colon + 1U);
        if (start == std::string_view::npos)
            return std::nullopt;
        auto end = start;
        while (end < line.size() && line[end] >= '0' && line[end] <= '9')
            ++end;
        if (line.substr(start, end - start) != std::to_string(bit_size))
            return std::nullopt;
        return core::SourceMapEntry{.start_line = field.start_line,
                                    .start_column = static_cast<std::uint32_t>(start),
                                    .end_line = field.start_line,
                                    .end_column = static_cast<std::uint32_t>(end)};
    }

    /// Finds the exact decimal initializer emitted after one mapped enum member name.
    [[nodiscard]] static std::optional<core::SourceMapEntry>
    find_enum_value_literal(std::span<const std::string_view> lines, const core::SourceMapEntry& name,
                            std::int64_t value) {
        if (name.start_line >= lines.size())
            return std::nullopt;
        const auto line = lines[name.start_line];
        const auto comment = line.find("//");
        const auto code = line.substr(0U, comment);
        const auto equals = code.find('=', name.end_column);
        if (equals == std::string_view::npos)
            return std::nullopt;
        const auto start = code.find_first_not_of(" \t", equals + 1U);
        if (start == std::string_view::npos)
            return std::nullopt;
        const auto literal = std::to_string(value);
        if (code.substr(start, literal.size()) != literal)
            return std::nullopt;
        const auto end = start + literal.size();
        if (end < code.size()) {
            const auto next = static_cast<unsigned char>(code[end]);
            if (std::isalnum(next) != 0 || next == '_')
                return std::nullopt;
        }
        return core::SourceMapEntry{.start_line = name.start_line,
                                    .start_column = static_cast<std::uint32_t>(start),
                                    .end_line = name.start_line,
                                    .end_column = static_cast<std::uint32_t>(end)};
    }

    [[nodiscard]] static std::unordered_map<std::string, std::string>
    emitted_field_names(const core::DataTypeDescriptor& type) {
        std::vector<const core::DataTypeField*> ordered;
        ordered.reserve(type.fields.size());
        for (const auto& field : type.fields)
            ordered.push_back(std::addressof(field));
        std::ranges::stable_sort(ordered, [](const auto* left, const auto* right) {
            return left->offset < right->offset || (left->offset == right->offset && left->ordinal < right->ordinal);
        });
        std::unordered_set<std::string> occupied;
        occupied.reserve(ordered.size());
        std::unordered_map<std::string, std::string> names;
        names.reserve(ordered.size());
        for (const auto* field : ordered) {
            const auto base_name = TypeRendering::source_identifier(field->name);
            auto emitted_name = base_name;
            std::size_t suffix{};
            while (!occupied.insert(emitted_name).second)
                emitted_name =
                    base_name + "_recode_field_" + std::to_string(field->ordinal) + "_" + std::to_string(++suffix);
            names.emplace(field->id, std::move(emitted_name));
        }
        return names;
    }

    [[nodiscard]] static const core::DataTypeDescriptor*
    find_type(const std::unordered_map<std::string, const core::DataTypeDescriptor*, TransparentStringHash,
                                       TransparentStringEqual>& by_id,
              std::string_view id) {
        const auto found = by_id.find(id);
        return found == by_id.end() ? nullptr : found->second;
    }

    [[nodiscard]] static std::optional<core::SourceMapEntry>
    find_type_use(std::span<const std::string_view> lines,
                  const std::unordered_map<std::string, const core::DataTypeDescriptor*, TransparentStringHash,
                                           TransparentStringEqual>& by_id,
                  const core::SourceMaterializationSourceMapContext& context, std::string_view type_id,
                  std::size_t line_index, std::size_t cursor) {
        std::unordered_set<std::string> visited;
        auto* type = find_type(by_id, type_id);
        while (type && (type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array) &&
               visited.insert(type->id).second)
            type = find_type(by_id, type->element_type);
        if (!type || line_index >= lines.size())
            return std::nullopt;
        const auto name = TypeRendering::source_name(*type, context.source_type_name);
        const auto position = TypeRendering::find_identifier(lines[line_index], name, cursor);
        if (!position)
            return std::nullopt;
        const auto qualified_start = TypeRendering::qualified_source_name_start(lines[line_index], *position);
        return core::SourceMapEntry{.start_line = static_cast<std::uint32_t>(line_index),
                                    .start_column = static_cast<std::uint32_t>(qualified_start),
                                    .end_line = static_cast<std::uint32_t>(line_index),
                                    .end_column = static_cast<std::uint32_t>(*position + name.size())};
    }

    template <typename Append>
    static bool append_type_use(std::span<const std::string_view> lines,
                                const std::unordered_map<std::string, const core::DataTypeDescriptor*,
                                                         TransparentStringHash, TransparentStringEqual>& by_id,
                                const core::SourceMaterializationSourceMapContext& context, std::string_view type_id,
                                std::string_view owner_id, std::size_t start, std::size_t end, Append&& append) {
        for (auto line_index = start; line_index < std::min(end, lines.size()); ++line_index) {
            const auto range = find_type_use(lines, by_id, context, type_id, line_index, 0U);
            if (!range)
                continue;
            append(make_type_use_entry(context, by_id, type_id, owner_id, *range, {}));
            return true;
        }
        return false;
    }

    [[nodiscard]] static core::SourceMapEntry
    make_type_use_entry(const core::SourceMaterializationSourceMapContext& context,
                        const std::unordered_map<std::string, const core::DataTypeDescriptor*, TransparentStringHash,
                                                 TransparentStringEqual>& by_id,
                        std::string_view type_id, std::string_view owner_id, const core::SourceMapEntry& range,
                        std::string_view child_id) {
        std::unordered_set<std::string> visited;
        auto* type = find_type(by_id, type_id);
        while (type && (type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array) &&
               visited.insert(type->id).second)
            type = find_type(by_id, type->element_type);
        auto entry = make_entry(context, type ? type->id : std::string{type_id},
                                core::SourceMaterializationEntityKind::data_type,
                                core::SourceMaterializationRangeRole::field_type, range, std::string{owner_id},
                                type ? type->name : std::string{}, "type");
        entry.referenced_type_id = std::string{type_id};
        entry.related_entity_id = std::string{child_id};
        return entry;
    }
};

} // namespace recode::services::source_materialization
