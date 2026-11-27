// Module purpose: Maps native function markup, resolved local/parameter symbols, and member accesses to bounded source ranges.
// These algorithms consume caller-resolved provenance and type lookups; project access and RPC DTO shaping stay in runtime.
export module recode.services.source_materialization.function_source_map_builder;

import recode.core;
import recode.services.source_materialization.source_text_rewriter;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// Builds exact function-level source mappings from bounded source and provenance inputs.
class FunctionSourceMapBuilder final {
public:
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
        std::set<std::uint64_t> coverage_instruction_addresses;
        const auto is_control_flow_operation = [](const core::DecompilationPcodeOperationProvenance& operation) {
            const auto opcode = static_cast<core::PcodeOpcode>(operation.opcode_value);
            return operation.opcode == "BRANCH" || operation.opcode == "CBRANCH" || operation.opcode == "BRANCHIND" ||
                   operation.opcode == "RETURN" || opcode == core::PcodeOpcode::branch ||
                   opcode == core::PcodeOpcode::cbranch || opcode == core::PcodeOpcode::branch_ind ||
                   opcode == core::PcodeOpcode::return_op;
        };
        // One bounded per-address flag map serves both conditional-select classification and exact-operation tie-breaks.
        constexpr std::uint8_t has_control_flow_operation = 1U;
        constexpr std::uint8_t has_data_operation = 2U;
        constexpr std::uint8_t has_cbranch_operation = 4U;
        constexpr std::uint8_t has_copy_operation = 8U;
        constexpr std::uint8_t has_conditional_move_operation = 16U;
        std::map<std::uint64_t, std::uint8_t> operation_flags_by_address;
        for (const auto& mapping : request.debug_instruction_mappings)
            if (mapping.kind == core::DecompilationDebugMappingKind::coverage)
                coverage_instruction_addresses.emplace(mapping.address);
        for (const auto& operation : request.pcode_provenance) {
            auto& flags = operation_flags_by_address[operation.address];
            flags |= is_control_flow_operation(operation) ? has_control_flow_operation : has_data_operation;
            if (operation.opcode_value == static_cast<std::uint32_t>(core::PcodeOpcode::cbranch))
                flags |= has_cbranch_operation;
            if (operation.opcode_value == static_cast<std::uint32_t>(core::PcodeOpcode::copy))
                flags |= has_copy_operation;
        }
        for (auto& [address, flags] : operation_flags_by_address) {
            if ((flags & (has_cbranch_operation | has_copy_operation)) ==
                (has_cbranch_operation | has_copy_operation))
                flags |= has_conditional_move_operation;
        }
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
                    if (instruction->mnemonic.starts_with("CMOV")) {
                        operation_flags_by_address[address] |= has_conditional_move_operation;
                        if (preceding_comparison) {
                            if (output_entry_count() >= request.maximum_output_entries)
                                return output_limit();
                            result.branch_condition_addresses.try_emplace(address, *preceding_comparison);
                        }
                    }
                    if (instruction->mnemonic == "CMP" || instruction->mnemonic == "TEST" ||
                        instruction->mnemonic == "TST")
                        preceding_comparison = address;
                    ++instruction;
                }
            }
        }
        const auto is_conditional_move_address = [&](std::uint64_t address) {
            const auto flags = operation_flags_by_address.find(address);
            return flags != operation_flags_by_address.end() &&
                   (flags->second & has_conditional_move_operation) != 0U;
        };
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
            const auto comparison_for_condition = [&](std::uint32_t condition_varnode, std::string_view address_space,
                                                      std::uint64_t before_address, std::uint64_t before_sequence)
                -> std::optional<std::uint64_t> {
                std::set<std::uint32_t> visited_varnodes;
                auto current = condition_varnode;
                for (std::size_t depth{}; depth < 16U && visited_varnodes.emplace(current).second; ++depth) {
                    const auto definition = definitions.find(current);
                    if (definition == definitions.end())
                        return std::nullopt;
                    const auto* operation = definition->second;
                    if (operation->address_space != address_space || operation->address > before_address ||
                        (operation->address == before_address && operation->sequence >= before_sequence))
                        return std::nullopt;
                    if (is_comparison(operation->opcode_value))
                        return operation->address;
                    const auto opcode = static_cast<core::PcodeOpcode>(operation->opcode_value);
                    if ((opcode != core::PcodeOpcode::copy && opcode != core::PcodeOpcode::bool_negate &&
                         opcode != core::PcodeOpcode::int_zext && opcode != core::PcodeOpcode::int_sext &&
                         opcode != core::PcodeOpcode::cast) ||
                        operation->input_varnodes.empty())
                        return std::nullopt;
                    current = operation->input_varnodes.back();
                }
                return std::nullopt;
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
                const auto decoded = std::ranges::lower_bound(
                    request.function_instructions, operation.address, std::ranges::less{},
                    [](const core::Instruction& value) { return value.key.address.offset; });
                const bool decoded_exact = decoded != request.function_instructions.end() &&
                                           decoded->key.address.offset == operation.address;
                const bool decoded_conditional_move = decoded_exact && decoded->mnemonic.starts_with("CMOV");
                const bool has_coverage = coverage_instruction_addresses.contains(operation.address);
                const bool conditional_move =
                    decoded_conditional_move || is_conditional_move_address(operation.address);
                if (conditional_move) {
                    operation_flags_by_address[operation.address] |= has_conditional_move_operation;
                } else if (instruction != request.instruction_provenance.end() &&
                           instruction_key_for(*instruction) == instruction_key) {
                    // A native instruction may own multiple P-code operations (for example, the comparison and
                    // CBRANCH at one address). The exact instruction-to-operation reference is sufficient evidence
                    // for the branch; CMOV groups were already classified separately above.
                    if (std::ranges::find(instruction->pcode_operations, operation.sequence) ==
                            instruction->pcode_operations.end() &&
                        !has_coverage)
                        continue;
                } else {
                    const bool decoded_native_branch =
                        decoded_exact && (decoded->mnemonic.starts_with("J") || decoded->mnemonic.starts_with("B"));
                    if (!decoded_native_branch && !has_coverage)
                        continue;
                }
                const auto comparison_address =
                    comparison_for_condition(operation.input_varnodes.back(), operation.address_space,
                                              operation.address, operation.sequence);
                if (!comparison_address)
                    continue;
                // Some migrated functions retain exact P-code and instruction provenance but no decoded
                // instruction rows. The CBRANCH condition's SSA definition still identifies the comparison address.
                result.branch_condition_addresses.try_emplace(operation.address, *comparison_address);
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

        // When optimized control-flow markup is serialized out of source order, independent token searches can bind
        // different parts of one P-code expression to unrelated repeated identifiers. Re-align only incomplete or
        // out-of-order operation token groups, using their ordered Clang-node provenance within a small source window.
        constexpr std::size_t maximum_operation_markup_tokens = 128U;
        constexpr std::size_t maximum_operation_markup_span = 1024U;
        constexpr std::size_t operation_markup_window_margin = 512U;
        constexpr std::size_t maximum_operation_markup_candidates = 8U;
        for (const auto& operation : request.pcode_provenance) {
            std::vector<std::size_t> token_indices;
            token_indices.reserve(std::min(operation.clang_node_ids.size(), maximum_operation_markup_tokens));
            std::set<std::size_t> seen_node_indices;
            std::size_t resolved_count{};
            std::size_t first_resolved = request.source.size();
            std::size_t last_resolved{};
            std::optional<std::size_t> previous_resolved_start;
            bool out_of_order{};
            for (const auto node_id : operation.clang_node_ids) {
                const auto node_index = node_indices.find(node_id);
                if (node_index == node_indices.end() || !seen_node_indices.emplace(node_index->second).second)
                    continue;
                const auto& node = request.nodes[node_index->second];
                if (node.emitted_text.empty())
                    continue;
                if (token_indices.size() == maximum_operation_markup_tokens) {
                    token_indices.clear();
                    break;
                }
                token_indices.push_back(node_index->second);
                if (const auto& location = resolved_node_locations[node_index->second]) {
                    ++resolved_count;
                    first_resolved = std::min(first_resolved, location->first);
                    last_resolved = std::max(last_resolved, location->second);
                    if (previous_resolved_start && location->first < *previous_resolved_start)
                        out_of_order = true;
                    previous_resolved_start = location->first;
                }
            }
            if (token_indices.size() < 2U || (resolved_count == token_indices.size() && !out_of_order))
                continue;
            if (resolved_count != 0U && last_resolved - first_resolved > maximum_operation_markup_span)
                continue;

            const auto anchor = resolved_count != 0U ? first_resolved : std::min(search_cursor, request.source.size());
            const auto window_start = std::max(
                request.statement_search_start,
                anchor > operation_markup_window_margin ? anchor - operation_markup_window_margin : std::size_t{});
            const auto window_end = std::min(request.source.size(), anchor + maximum_operation_markup_span +
                                                                         operation_markup_window_margin);
            if (window_start >= window_end)
                continue;

            const auto find_node_text = [&](std::size_t index, std::size_t start, std::size_t end) {
                const auto& node = request.nodes[index];
                return node.element == "field" ? find_markup_field_token(node.emitted_text, start, end)
                                                : find_markup_text(node.emitted_text, start, end);
            };
            std::optional<std::vector<core::SourceMaterializationTextRange>> best_ranges;
            std::size_t best_span = maximum_operation_markup_span + 1U;
            auto candidate_start = window_start;
            for (std::size_t candidate_count{}; candidate_count < maximum_operation_markup_candidates;
                 ++candidate_count) {
                const auto [first_match, first_search_exceeded] =
                    find_node_text(token_indices.front(), candidate_start, window_end);
                if (first_search_exceeded)
                    return search_limit();
                if (first_match == std::string_view::npos)
                    break;
                const auto first_end = first_match + request.nodes[token_indices.front()].emitted_text.size();
                candidate_start = first_match + 1U;
                std::vector<core::SourceMaterializationTextRange> ranges;
                ranges.reserve(token_indices.size());
                ranges.emplace_back(first_match, first_end);
                auto token_cursor = first_end;
                bool complete_sequence = true;
                for (std::size_t token_index = 1U; token_index < token_indices.size(); ++token_index) {
                    const auto bounded_end = std::min(window_end, first_match + maximum_operation_markup_span);
                    if (token_cursor >= bounded_end) {
                        complete_sequence = false;
                        break;
                    }
                    const auto [token_match, token_search_exceeded] =
                        find_node_text(token_indices[token_index], token_cursor, bounded_end);
                    if (token_search_exceeded)
                        return search_limit();
                    if (token_match == std::string_view::npos) {
                        complete_sequence = false;
                        break;
                    }
                    token_cursor = token_match + request.nodes[token_indices[token_index]].emitted_text.size();
                    ranges.emplace_back(token_match, token_cursor);
                }
                if (complete_sequence && token_cursor - first_match <= maximum_operation_markup_span &&
                    token_cursor - first_match < best_span) {
                    best_span = token_cursor - first_match;
                    best_ranges = std::move(ranges);
                }
                if (candidate_start >= window_end)
                    break;
            }
            if (!best_ranges)
                continue;

            for (std::size_t token_index{}; token_index < token_indices.size(); ++token_index) {
                const auto node_index = token_indices[token_index];
                const auto& node = request.nodes[node_index];
                const auto range = (*best_ranges)[token_index];
                resolved_node_locations[node_index] = range;
                if (!node.originating_addresses.empty() || node.selectable || node.varnode_ref ||
                    node.primary_operation_ref) {
                    const auto existing_node = result.node_locations.find(node.node_id);
                    if (existing_node == result.node_locations.end() &&
                        output_entry_count() >= request.maximum_output_entries)
                        return output_limit();
                    result.node_locations.insert_or_assign(node.node_id, range);
                }
                for (const auto address : node.originating_addresses) {
                    if (!result.address_locations.contains(address) &&
                        output_entry_count() >= request.maximum_output_entries)
                        return output_limit();
                    result.address_locations.insert_or_assign(address, range);
                }
            }
        }

        statement_ranges.clear();
        for (std::size_t node_index{}; node_index < request.nodes.size(); ++node_index) {
            const auto& node = request.nodes[node_index];
            if (!node.statement_id || !resolved_node_locations[node_index])
                continue;
            const auto range = *resolved_node_locations[node_index];
            const auto statement = statement_ranges.find(*node.statement_id);
            if (statement == statement_ranges.end())
                statement_ranges.emplace(*node.statement_id, range);
            else {
                statement->second.first = std::min(statement->second.first, range.first);
                statement->second.second = std::max(statement->second.second, range.second);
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

        // A source rewrite can change a Clang child token's spelling while leaving its enclosing markup intact.
        // Resolve such a node to its nearest enclosing statement anchor or mapped ancestor. Bound parent traversal
        // independently of input size so malformed/cyclic provenance cannot turn source mapping into an unbounded
        // walk. The nearest mapped ancestor is retained only as a fallback when no statement-level owner exists.
        const auto source_range_for_node_or_ancestor = [&](std::size_t node_index)
            -> std::optional<core::SourceMaterializationTextRange> {
            constexpr std::size_t maximum_parent_depth = 64U;
            std::array<std::uint64_t, maximum_parent_depth> visited{};
            std::size_t visited_count{};
            std::optional<core::SourceMaterializationTextRange> nearest_mapped_ancestor;
            auto current_index = node_index;
            for (std::size_t depth{}; depth < maximum_parent_depth; ++depth) {
                const auto& node = request.nodes[current_index];
                if (visited_count == visited.size() ||
                    std::ranges::find(std::span{visited}.first(visited_count), node.node_id) !=
                        std::span{visited}.first(visited_count).end())
                    break;
                visited[visited_count++] = node.node_id;

                if (node.statement_id)
                    if (const auto statement_range = source_anchor(*node.statement_id))
                        return statement_range;
                if (resolved_node_locations[current_index]) {
                    if (node.element == "statement")
                        return resolved_node_locations[current_index];
                    if (current_index != node_index && !nearest_mapped_ancestor)
                        nearest_mapped_ancestor = resolved_node_locations[current_index];
                }
                if (!node.parent_id)
                    break;
                const auto parent = node_indices.find(*node.parent_id);
                if (parent == node_indices.end())
                    break;
                current_index = parent->second;
            }
            return nearest_mapped_ancestor;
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
            const auto kinds = operation_flags_by_address.find(operation.address);
            const bool address_has_mixed_control_flow =
                kinds != operation_flags_by_address.end() &&
                (kinds->second & (has_control_flow_operation | has_data_operation)) ==
                    (has_control_flow_operation | has_data_operation);
            const bool mixed_control_flow = candidate->second.mixed_control_flow ||
                                            candidate_is_control_flow != candidate->second.control_flow ||
                                            address_has_mixed_control_flow;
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
                if (node_index != node_indices.end())
                    if (const auto enclosing_range = source_range_for_node_or_ancestor(node_index->second))
                        offer_exact_operation_range(*operation->second, *enclosing_range, node.parent_id);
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
            // Some native P-code operations are attached to Clang nodes whose emitted token was changed by a
            // compiler-facing source rewrite, so exact text lookup cannot find that node in the final source. If
            // one of those nodes still identifies its enclosing statement, retain a truthful statement-level
            // source mapping instead of dropping the machine instruction from navigation entirely.
            if (!best_node_index) {
                for (const auto node_id : operation.clang_node_ids) {
                    const auto node_index = node_indices.find(node_id);
                    if (node_index == node_indices.end())
                        continue;
                    const auto& node = request.nodes[node_index->second];
                    if (const auto enclosing_range = source_range_for_node_or_ancestor(node_index->second)) {
                        offer_exact_operation_range(operation, *enclosing_range, node.parent_id);
                        break;
                    }
                }
                continue;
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
                if (branch != request.function_instructions.end() &&
                    branch->key.address.offset == branch_address &&
                    std::next(branch) != request.function_instructions.end()) {
                    const auto& fallthrough = *std::next(branch);
                    if (fallthrough.key.address.space == branch->key.address.space &&
                        fallthrough.key.address.offset > branch_address)
                        fallthrough_address = fallthrough.key.address.offset;
                }
            }
            if (!fallthrough_address) {
                // Decompilation provenance is captured in address order and remains ordered in durable artifacts.
                // Use it as the bounded neighbor index when decoded Listing rows omit this branch or its next
                // instruction, as can happen for partially projected function bodies.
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
        std::map<std::uint64_t, std::vector<std::uint64_t>> branches_by_comparison;
        std::set<std::uint64_t> conditional_move_comparison_addresses;
        for (const auto& [branch_address, comparison_address] : result.branch_condition_addresses)
            if (is_conditional_move_address(branch_address))
                conditional_move_comparison_addresses.emplace(comparison_address);
            else
                branches_by_comparison[comparison_address].emplace_back(branch_address);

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

            // A comparison feeding a machine conditional-move branch is debug coverage for the source condition.
            // The conditional move itself owns the assignment expression; exposing the CMP as a second semantic
            // command would let breakpoint resolution jump from the assignment to an unrelated exact operator token.
            if (conditional_move_comparison_addresses.contains(address)) {
                auto range = token != result.address_locations.end()
                                 ? token->second
                                 : exact_operation != exact_operation_ranges.end()
                                       ? exact_operation->second.range
                                       : debug_statement->second;
                if (const auto condition = fallthrough_condition_ranges.find(address);
                    condition != fallthrough_condition_ranges.end())
                    range = condition->second;
                if (!admit_navigation_entry())
                    return output_limit();
                mapped_source_addresses.emplace(address);
                result.instruction_coverage_mappings.push_back(
                    core::SourceMaterializationFunctionCoverageMapping{.range = range, .address = address});
                continue;
            }
            if (!admit_navigation_entry())
                return output_limit();
            core::SourceMaterializationFunctionInstructionMapping mapping;
            mapping.range =
                token == result.address_locations.end() ? core::SourceMaterializationTextRange{} : token->second;
            mapping.addresses.emplace_back(address);
            mapped_source_addresses.emplace(address);
            const auto preceding = result.branch_condition_addresses.find(address);
            if (preceding != result.branch_condition_addresses.end() && !is_conditional_move_address(address)) {
                if (std::ranges::find(mapping.addresses, preceding->second) == mapping.addresses.end())
                    mapping.addresses.emplace_back(preceding->second);
                mapped_source_addresses.emplace(preceding->second);
            }
            if (!is_conditional_move_address(address)) {
                if (const auto following_branches = branches_by_comparison.find(address);
                    following_branches != branches_by_comparison.end()) {
                    for (const auto branch_address : following_branches->second) {
                        if (std::ranges::find(mapping.addresses, branch_address) == mapping.addresses.end())
                            mapping.addresses.emplace_back(branch_address);
                        mapped_source_addresses.emplace(branch_address);
                    }
                }
            }
            // Keep exact expression mappings for data operations. Branches and their comparison instructions are
            // statement-level control-flow evidence; prefer their shared debug statement anchor when available so
            // a token lookup that drifted to a repeated expression cannot split the condition from the branch.
            const bool prefer_debug_statement =
                debug_statement != debug_statement_ranges.end() &&
                (exact_operation == exact_operation_ranges.end() || exact_operation->second.control_flow ||
                 branch_condition_addresses.contains(address));
            if (const auto fallthrough_condition = fallthrough_condition_ranges.find(address);
                fallthrough_condition != fallthrough_condition_ranges.end() &&
                !is_conditional_move_address(address)) {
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
                const auto condition_range = fallthrough_condition_ranges.find(mapping.address);
                result.instruction_coverage_mappings.push_back(
                    core::SourceMaterializationFunctionCoverageMapping{
                        .range = condition_range == fallthrough_condition_ranges.end() ? *range : condition_range->second,
                        .address = mapping.address});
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
                 candidate.entity_kind != core::SourceMaterializationEntityKind::function &&
                 candidate.entity_kind != core::SourceMaterializationEntityKind::global))
                return std::unexpected(core::Error{
                    core::DiagnosticCode::invalid_argument,
                    "Function symbol-map candidates require a local, parameter, function, or global identity and token",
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
                if (type->kind == core::DataTypeKind::structure ||
                    type->kind == core::DataTypeKind::union_type) {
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
private:
    [[nodiscard]] static std::unexpected<core::Error> output_limit() {
        return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                           "Function source-map output exceeds its configured entry budget", {}});
    }

    [[nodiscard]] static std::unexpected<core::Error> search_limit() {
        return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                           "Function source-map search exceeds its configured work budget",
                                           "Map fewer markup nodes or raise the explicit search budget"});
    }
};

} // namespace recode::services::source_materialization
