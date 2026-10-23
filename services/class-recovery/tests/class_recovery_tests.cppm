// Module purpose: This integration module validates the public semantic-model service through real Global DFG
// graphs. It covers stable model contracts, contextual interprocedural links, exact versus computed flow, packed
// vector lanes, durable snapshots, report snapshots, and telemetry boundaries without feeding source oracles to the
// analyzer.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.tests;

export import recode.service.class_recovery.fixture_oracle;

import std;
import recode.core.bytes;
import recode.core.contracts.class_recovery;
import recode.core.diagnostics;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.global_dfg;
import recode.core.flow;
import recode.core.instruction;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.service.class_recovery;
import recode.service.global_dfg;
import recode.runtime.telemetry;
import recode.test_report_snapshots;
import global_dfg.report_generator;
import global_dfg.test_support;

namespace recode::services::class_recovery::tests {

using namespace recode::core::contracts;
using namespace recode::services::class_recovery::tests::fixture_oracle;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
namespace telemetry = recode::runtime::telemetry;

/// Renders the contract relation category with a stable, readable label for fixture reports.
/// @param kind Typed relation category retained in the immutable semantic model.
/// @return English relation name that preserves the distinction between identity, influence, and type claims.
[[nodiscard]] std::string_view relation_name(SemanticRelationKind kind) {
    switch (kind) {
        case SemanticRelationKind::exact_bits: return "exact bits";
        case SemanticRelationKind::computed_dependency: return "computed dependency";
        case SemanticRelationKind::same_object: return "same object";
        case SemanticRelationKind::may_alias: return "may alias";
        case SemanticRelationKind::subobject: return "subobject";
        case SemanticRelationKind::points_to: return "points to";
        case SemanticRelationKind::same_type: return "same type";
        case SemanticRelationKind::compatible_type: return "compatible type";
        case SemanticRelationKind::semantic_tag: return "semantic tag";
        case SemanticRelationKind::call_argument: return "call argument";
        case SemanticRelationKind::call_return: return "call return";
        case SemanticRelationKind::phi_alternative: return "PHI alternative";
        case SemanticRelationKind::memory_value: return "memory value";
        case SemanticRelationKind::address_expression: return "address expression";
        case SemanticRelationKind::semantic_quantity: return "semantic quantity";
        case SemanticRelationKind::external_callback_capture: return "external callback context capture";
        case SemanticRelationKind::external_callback_event: return "external callback event binding";
    }
    return "unknown relation";
}

/// Compares machine-visible identity for a relation while allowing independent provenance to be unioned.
/// @param left First semantic relation row.
/// @param right Second semantic relation row.
/// @return True when both rows encode the same endpoints, range, context, certainty, and transformation.
template <typename LeftRelation, typename RightRelation>
[[nodiscard]] bool same_relation_identity_for_test(const LeftRelation& left, const RightRelation& right) {
    return left.kind == right.kind && left.source_occurrence == right.source_occurrence &&
           left.destination_occurrence == right.destination_occurrence && left.source_bits == right.source_bits &&
           left.destination_bits == right.destination_bits && left.boundary_occurrence == right.boundary_occurrence &&
           left.context_id == right.context_id && left.strength == right.strength && left.guard == right.guard &&
           left.transformation == right.transformation && left.user_hypothesis_id == right.user_hypothesis_id &&
           left.byte_displacement == right.byte_displacement &&
           left.environment_contract_id == right.environment_contract_id;
}

/// Counts repeated semantic relation identities in small integration fixtures.
/// @param relations Relation rows from the generated immutable model.
/// @return Number of extra rows that duplicate a previously observed semantic identity.
/// @note Integration fixtures keep this quadratic audit deliberately small; production canonicalization is sorted.
[[nodiscard]] std::size_t duplicate_relation_identity_count(const SemanticRelationFactTable& relations) {
    std::size_t duplicates{};
    for (std::size_t index = 0U; index < relations.size(); ++index) {
        const auto current = relations.view(index);
        for (std::size_t previous = 0U; previous < index; ++previous)
            if (same_relation_identity_for_test(relations.view(previous), current)) {
                ++duplicates;
                break;
            }
    }
    return duplicates;
}

/// Compares guard atoms including their exact edge identity and optional masked operands.
/// @param left First contextual comparison atom.
/// @param right Second contextual comparison atom.
/// @return True when both atoms are the same predicate over the same value occurrences and CFG edge.
[[nodiscard]] bool same_guard_atom_for_test(const SemanticGuardPredicate& left,
                                            const SemanticGuardPredicate& right) {
    return left.left_occurrence == right.left_occurrence && left.right_occurrence == right.right_occurrence &&
           left.branch_condition_occurrence == right.branch_condition_occurrence &&
           left.comparison_operation_occurrence == right.comparison_operation_occurrence &&
           left.alternative_group == right.alternative_group && left.controlling_edge == right.controlling_edge &&
           left.predicate == right.predicate && left.strength == right.strength &&
           left.left_width_bits == right.left_width_bits && left.right_width_bits == right.right_width_bits &&
           left.left_operand_mask == right.left_operand_mask && left.right_operand_mask == right.right_operand_mask;
}

/// Counts repeated atoms or complete OR routes inside one model's structured guard contexts.
/// @param contexts Context rows to audit across every local and interprocedural use.
/// @return Number of duplicate atoms/routes that would otherwise inflate the public guard index.
[[nodiscard]] std::size_t duplicate_guard_structure_count(const SemanticContextFactTable& contexts) {
    std::size_t duplicates{};
    for (std::size_t context_index = 0U; context_index < contexts.size(); ++context_index) {
        const auto context = contexts.view(context_index);
        for (std::size_t index = 0U; index < context.typed_predicates.size(); ++index)
            if (std::ranges::any_of(std::span{context.typed_predicates}.first(index), [&](const auto& previous) {
                    return same_guard_atom_for_test(previous, context.typed_predicates[index]);
                }))
                ++duplicates;
        for (std::size_t route_index = 0U; route_index < context.guard_routes.size(); ++route_index) {
            const auto route = context.guard_alternative(route_index);
            for (std::size_t index = 0U; index < route.predicates.size(); ++index)
                if (std::ranges::any_of(std::span{route.predicates}.first(index), [&](const auto& previous) {
                        return same_guard_atom_for_test(previous, route.predicates[index]);
                    }))
                    ++duplicates;
        }
        for (std::size_t index = 0U; index < context.guard_routes.size(); ++index) {
            const auto route = context.guard_alternative(index);
            for (std::size_t previous_index = 0U; previous_index < index; ++previous_index) {
                const auto previous = context.guard_alternative(previous_index);
                if (previous.complete == route.complete && previous.predicates.size() == route.predicates.size() &&
                    std::ranges::equal(previous.predicates, route.predicates, same_guard_atom_for_test)) {
                    ++duplicates;
                    break;
                }
            }
        }
    }
    return duplicates;
}

/// Renders the transformation retained on a relation without treating computed influence as bit identity.
/// @param kind Semantic transformation category recorded by the analyzer or transparent flow.
/// @return Stable English label suitable for Mermaid edges and Markdown tables.
[[nodiscard]] std::string_view transformation_name(SemanticTransformationKind kind) {
    switch (kind) {
        case SemanticTransformationKind::unspecified: return "unspecified";
        case SemanticTransformationKind::exact_identity: return "exact identity";
        case SemanticTransformationKind::extraction: return "extraction";
        case SemanticTransformationKind::composition: return "composition";
        case SemanticTransformationKind::inversion: return "inversion";
        case SemanticTransformationKind::sign_extension: return "sign extension";
        case SemanticTransformationKind::zero_extension: return "zero extension";
        case SemanticTransformationKind::constant_fill: return "constant fill";
        case SemanticTransformationKind::mask: return "mask";
        case SemanticTransformationKind::computed: return "computed";
        case SemanticTransformationKind::memory_load: return "memory load";
        case SemanticTransformationKind::memory_store: return "memory store";
        case SemanticTransformationKind::call_argument: return "call argument transfer";
        case SemanticTransformationKind::call_return: return "call return transfer";
        case SemanticTransformationKind::phi_alternative: return "PHI alternative";
        case SemanticTransformationKind::address_calculation: return "address calculation";
        case SemanticTransformationKind::unresolved: return "unresolved mapping";
    }
    return "unknown transformation";
}

/// Renders every supported low-level guard operator without flattening integer signedness distinctions.
/// @param predicate Effective edge predicate after BOOL_NEGATE and branch polarity are applied.
/// @return Stable operator label intended for predicate and provenance tables.
[[nodiscard]] std::string_view predicate_name(GlobalDfgPredicateOperator predicate) {
    switch (predicate) {
        case GlobalDfgPredicateOperator::equal: return "==";
        case GlobalDfgPredicateOperator::not_equal: return "!=";
        case GlobalDfgPredicateOperator::signed_less: return "< signed";
        case GlobalDfgPredicateOperator::signed_less_equal: return "<= signed";
        case GlobalDfgPredicateOperator::signed_greater: return "> signed";
        case GlobalDfgPredicateOperator::signed_greater_equal: return ">= signed";
        case GlobalDfgPredicateOperator::unsigned_less: return "< unsigned";
        case GlobalDfgPredicateOperator::unsigned_less_equal: return "<= unsigned";
        case GlobalDfgPredicateOperator::unsigned_greater: return "> unsigned";
        case GlobalDfgPredicateOperator::unsigned_greater_equal: return ">= unsigned";
        case GlobalDfgPredicateOperator::nonzero: return "!= 0";
        case GlobalDfgPredicateOperator::zero: return "== 0";
    }
    return "unknown predicate";
}

/// Gives each evidence certainty a readable label instead of leaking its serialized integer into reports.
/// @param strength Confidence category carried by a relation or field observation.
/// @return Stable English word describing the proof category.
[[nodiscard]] std::string_view strength_name(SemanticEvidenceStrength strength) {
    switch (strength) {
        case SemanticEvidenceStrength::must: return "must";
        case SemanticEvidenceStrength::may: return "may";
        case SemanticEvidenceStrength::hypothesis: return "hypothesis";
        case SemanticEvidenceStrength::unknown: return "unknown";
    }
    return "unknown";
}

/// Renders the conservative storage-origin category recorded on an object view.
/// @param kind Contract category describing the supported absolute, TLS, or frame origin.
/// @return Stable label that does not imply a source declaration or heap allocation.
[[nodiscard]] std::string_view semantic_object_origin_kind_name(SemanticObjectOriginKind kind) {
    switch (kind) {
        case SemanticObjectOriginKind::unknown: return "unknown origin";
        case SemanticObjectOriginKind::absolute_storage: return "absolute addressed storage";
        case SemanticObjectOriginKind::thread_local_storage: return "TLS storage template";
        case SemanticObjectOriginKind::stack_frame: return "stack frame activation";
    }
    return "unknown origin";
}

/// Renders one machine-use category without exposing the contract enum's serialized ordinal.
/// @param kind Interpretation category supported by a concrete use or transparent flow.
/// @return Stable English label used by semantic-model report snapshots.
[[nodiscard]] std::string_view semantic_type_kind_name(SemanticTypeKind kind) {
    switch (kind) {
        case SemanticTypeKind::unknown_bits: return "unknown bits";
        case SemanticTypeKind::integer: return "integer";
        case SemanticTypeKind::floating_point: return "floating point";
        case SemanticTypeKind::data_pointer: return "data pointer";
        case SemanticTypeKind::code_pointer: return "code pointer";
        case SemanticTypeKind::vector_value: return "vector value";
        case SemanticTypeKind::aggregate: return "aggregate";
        case SemanticTypeKind::boolean_value: return "boolean";
    }
    return "unknown kind";
}

/// Renders whether one type-use row is a produced alternative or a consumer requirement.
/// @param kind Persisted constraint polarity attached to the machine-supported type fact.
/// @return Stable report label that makes assignment direction visible without source-type claims.
[[nodiscard]] std::string_view semantic_type_bound_name(SemanticTypeBoundKind kind) {
    switch (kind) {
        case SemanticTypeBoundKind::legacy_symmetric: return "legacy symmetric";
        case SemanticTypeBoundKind::lower_alternative: return "lower alternative";
        case SemanticTypeBoundKind::upper_requirement: return "upper requirement";
    }
    return "unknown bound";
}

/// Renders the pointer access effect carried by a typed dereference requirement.
/// @param capability Pointee capability proven by the corresponding memory operation.
/// @return Stable English label; `none` means no read/write conclusion is attached to the type row.
[[nodiscard]] std::string_view semantic_pointer_capability_name(SemanticPointerAccessCapability capability) {
    switch (capability) {
        case SemanticPointerAccessCapability::none: return "none";
        case SemanticPointerAccessCapability::read_pointee: return "read pointee";
        case SemanticPointerAccessCapability::write_pointee: return "write pointee";
    }
    return "unknown capability";
}

/// Renders an absent context sentinel as a dash so reports do not display an unsigned underflow value.
/// @param context_id Dense context handle or the contract's max-value sentinel for no context.
/// @return Context index or `-` when the relation is not context-qualified.
[[nodiscard]] std::string render_context_id(std::uint32_t context_id) {
    if (context_id == std::numeric_limits<std::uint32_t>::max())
        return "-";
    return std::to_string(context_id);
}

/// Formats a half-open bit interval for relation and field reports.
/// @param range Optional source or destination range expressed in least-significant-bit coordinates.
/// @return Bracketed interval or an explicit marker when the mapping has no precise range.
[[nodiscard]] std::string render_bits(const std::optional<SemanticBitRange>& range) {
    if (!range)
        return "unspecified";
    return "[" + std::to_string(range->begin_bit) + "," + std::to_string(range->end_bit) + ")";
}

/// Renders a Mermaid-safe shorthand for a half-open bit range used in relation-edge labels.
/// @param range Optional source or destination bit interval retained exactly in the adjacent evidence table.
/// @return `begin..end` for a known interval or `unspecified` when the mapping has no precise range.
[[nodiscard]] std::string render_mermaid_bits(const std::optional<SemanticBitRange>& range) {
    if (!range)
        return "unspecified";
    // Square brackets are Mermaid flowchart shape tokens when encountered inside an unquoted edge label.
    return std::to_string(range->begin_bit) + ".." + std::to_string(range->end_bit);
}

/// Stores the machine-built fixture paired with a readable source-only oracle for two report renderers.
export struct SemanticReportFunction final {
    /// Exact Low P-code input consumed by Global DFG and class recovery.
    GlobalDfgFunctionInput input;
    /// Immutable graph created from the input without decompiler assistance.
    std::shared_ptr<const GlobalDfgLocalGraph> graph;
    /// Fixture explanation shown in a fenced block and never parsed by the analyzer.
    std::string source_oracle;
    /// Exact static image regions installed while constructing this report fixture.
    std::vector<GlobalDfgMachineDataRegion> machine_data_regions;
    /// Relocation formulas installed alongside the image regions, when present.
    std::vector<GlobalDfgMachineDataRelocation> machine_data_relocations;
};

/// Extracts the exact immutable graphs used by report fixtures without passing explanatory source text to an oracle.
/// @param report_functions Machine inputs and graphs whose source sketches are report-only documentation.
/// @return Function-keyed graph views suitable for independent raw and semantic manifest checks.
export [[nodiscard]] std::vector<fixture_oracle::FixtureOracleFunctionGraph> oracle_function_graphs(
    std::span<const SemanticReportFunction> report_functions) {
    std::vector<fixture_oracle::FixtureOracleFunctionGraph> graphs;
    graphs.reserve(report_functions.size());
    for (const auto& report_function : report_functions)
        graphs.push_back({report_function.input.function.key, report_function.graph});
    return graphs;
}

/// Formats one model occurrence with both its report-local handle and its stable local graph node identity.
/// @param model Immutable model owning the occurrence and function manifest.
/// @param functions Fixture graph inputs used only to supply readable function names.
/// @param occurrence_index Dense occurrence handle to render; invalid handles are reported explicitly.
/// @return Readable occurrence label that distinguishes operation and value namespaces.
[[nodiscard]] std::string semantic_occurrence_label(
    const ProgramSemanticModel& model, std::span<const SemanticReportFunction> functions,
    std::uint32_t occurrence_index) {
    if (occurrence_index >= model.occurrences.size())
        return "invalid occurrence " + std::to_string(occurrence_index);
    const auto& occurrence = model.occurrences[occurrence_index];
    std::string function_label = "F" + std::to_string(occurrence.function_index);
    if (occurrence.function_index < model.functions.size()) {
        const auto& key = model.functions[occurrence.function_index].function;
        const auto fixture_function = std::ranges::find_if(functions, [&](const SemanticReportFunction& item) {
            return item.input.function.key == key;
        });
        if (fixture_function != functions.end())
            function_label = fixture_function->input.function.name;
    }
    const auto node_label = occurrence.kind == SemanticNodeKind::operation
                                ? "op" + std::to_string(occurrence.local_id)
                                : "V" + std::to_string(occurrence.local_id);
    return "O" + std::to_string(occurrence_index) + " (" + function_label + " / " + node_label + ")";
}

/// Keeps arbitrary guard text inside one Markdown table cell, including disjunctions and multiline diagnostics.
/// @param value Raw semantic text inserted into a pipe-delimited table.
/// @return Cell-safe text with structural separators encoded and line breaks shown explicitly.
[[nodiscard]] std::string escape_markdown_table_cell(std::string_view value) {
    std::string escaped;
    escaped.reserve(value.size());
    for (const char character : value) {
        if (character == '|')
            escaped += "&#124;";
        else if (character == '\r')
            continue;
        else if (character == '\n')
            escaped += "<br>";
        else
            escaped.push_back(character);
    }
    return escaped;
}

/// Summarizes direct machine-use interpretations attached to one field's logical content occurrence.
/// @param model Immutable semantic generation containing field content and type-use evidence rows.
/// @param field Observation whose logical content handle selects the evidence; a missing handle remains unknown.
/// @return Sorted, context-qualified candidate uses or an explicit unknown marker when no use is supported.
[[nodiscard]] std::string render_field_content_type_uses(
    const ProgramSemanticModel& model, const SemanticFieldObservation& field) {
    if (!field.content_occurrence)
        return "unknown (no content value)";
    if (*field.content_occurrence >= model.occurrences.size())
        return "unknown (invalid content handle)";

    std::optional<std::uint64_t> logical_width;
    if (field.logical_bits)
        logical_width = field.logical_bits->end_bit - field.logical_bits->begin_bit;
    else if (!field.bit_mappings.empty()) {
        logical_width = 0U;
        for (const auto& mapping : field.bit_mappings)
            *logical_width += mapping.value_bits.end_bit - mapping.value_bits.begin_bit;
    }

    std::vector<std::string> uses;
    for (const auto& evidence : model.type_evidence) {
        if (evidence.subject_occurrence != *field.content_occurrence)
            continue;
        auto label = std::string{semantic_type_kind_name(evidence.kind)} + " (";
        if (logical_width) {
            label += std::to_string(*logical_width) + " logical bits";
            if (evidence.bit_width != 0U && evidence.bit_width != *logical_width)
                label += ", " + std::to_string(evidence.bit_width) + "-bit carrier";
        } else {
            label += evidence.bit_width == 0U ? std::string{"unspecified width"}
                                               : std::to_string(evidence.bit_width) + " bits";
        }
        label += ", " + std::string{strength_name(evidence.strength)};
        if (evidence.context_id < model.contexts.size()) {
            const auto& context = model.contexts[evidence.context_id];
            label += ", C" + std::to_string(evidence.context_id) + ": " + context.predicate;
        }
        label += ")";
        uses.push_back(std::move(label));
    }
    if (uses.empty())
        return "unknown (no typed use)";
    std::ranges::sort(uses);
    uses.erase(std::unique(uses.begin(), uses.end()), uses.end());
    std::string rendered;
    for (const auto& use : uses) {
        if (!rendered.empty())
            rendered += "<br/>";
        rendered += use;
    }
    return rendered;
}

/// Formats one storage slice with explicit space, offset, and byte width for raw-P-code reports.
/// @param storage Machine storage or constant varnode to render.
/// @return Stable textual range that does not rely on inferred source register names.
[[nodiscard]] std::string render_storage(const std::optional<recode::core::StorageLocation>& storage) {
    if (!storage)
        return "-";
    return storage->space.name() + ":0x" + std::format("{:x}", storage->offset) + ":" +
           std::to_string(storage->size);
}

/// Renders full source-independent evidence from a built local graph and its semantic model.
/// @param case_id Stable report identity selected by the owning integration test.
/// @param description Machine behavior and expected analysis boundary under review.
/// @param functions Exact input/graph pairs visible to the automatic analyzer.
/// @param model Value-only result to inspect; no graph pointer is retained inside this model.
/// @param must Machine facts the fixture requires the analyzer to expose.
/// @param may Plausible type/layout projections that must remain explicitly non-proven.
/// @param must_not False claims forbidden by this fixture's negative oracle.
/// @param maximum_detail_rows Maximum rows emitted per model-detail section; larger sections are evenly sampled.
/// @return Deterministic Markdown with raw input, local CFG, model relations, provenance, and uncertainty.
export [[nodiscard]] std::string render_semantic_model_report(
    std::string_view case_id, std::string_view description,
    std::span<const SemanticReportFunction> functions, const ProgramSemanticModel& model,
    std::span<const std::string> must, std::span<const std::string> may,
    std::span<const std::string> must_not,
    std::size_t maximum_detail_rows = std::numeric_limits<std::size_t>::max()) {
    std::ostringstream output;
    /// Samples stable positions across a canonical vector so compact reports retain evidence from both endpoints.
    /// @param item_count Number of records available in the source vector.
    /// @return Ordered source indexes, bounded by the report-specific detail limit.
    const auto sample_indexes = [maximum_detail_rows](std::size_t item_count) {
        std::vector<std::size_t> indexes;
        const auto selected_count = std::min(item_count, maximum_detail_rows);
        indexes.reserve(selected_count);
        if (selected_count == item_count) {
            for (std::size_t index = 0U; index < item_count; ++index)
                indexes.push_back(index);
            return indexes;
        }
        if (selected_count == 0U)
            return indexes;
        if (selected_count == 1U) {
            indexes.push_back(item_count / 2U);
            return indexes;
        }
        for (std::size_t index = 0U; index < selected_count; ++index)
            indexes.push_back(index * (item_count - 1U) / (selected_count - 1U));
        return indexes;
    };
    /// Makes truncation visible whenever an explicitly bounded report omits detailed model records.
    /// @param total Total records in the source collection.
    /// @param rendered Number of source records included in the current section.
    const auto emit_sampling_note = [&](std::size_t total, std::size_t rendered) {
        if (rendered < total)
            output << "\n_Showing " << rendered << " evenly sampled rows out of " << total
                   << "; model counts and test assertions cover the complete result._\n";
    };
    std::uint64_t source_instruction_count{};
    std::uint64_t source_exact_instruction_count{};
    std::uint64_t source_observed_byte_count{};
    std::uint64_t source_body_range_count{};
    for (const auto& function : model.functions) {
        source_instruction_count += function.source_instruction_count;
        source_exact_instruction_count += function.source_exact_instruction_count;
        source_observed_byte_count += function.source_observed_byte_count;
        source_body_range_count += function.source_body_ranges.size();
    }
    output << "# " << case_id << "\n\n" << description << "\n\n";
    output << "## Analysis manifest\n\n"
           << "| Item | Value |\n|---|---|\n"
           << "| Program identity | `" << model.program_identity << "` |\n"
           << "| Model identity | `" << model.model_id << "` |\n"
           << "| Rule set | `" << model.rule_set_version << "` |\n"
           << "| Global DFG target epoch | " << model.target_snapshot_version << " |\n"
           << "| Global DFG machine-data epoch | " << model.machine_data_snapshot_version << " |\n"
           << "| Completeness | " << (model.complete ? "complete" : "partial") << " |\n"
           << "| Functions / operations / values | " << model.statistics.functions_scanned << " / "
           << model.statistics.operations_scanned << " / " << model.statistics.values_scanned << " |\n"
           << "| Memory accesses / transparent queries | " << model.statistics.memory_accesses_scanned << " / "
           << model.statistics.value_flow_queries << " |\n"
           << "| Current memory-state facts | " << model.memory_state_facts.size() << " |\n"
           << "| Call input / return queries | " << model.statistics.call_input_queries << " / "
           << model.statistics.call_output_queries << " |\n"
           << "| Relations / fields / type uses / frontiers | " << model.relations.size() << " / " << model.fields.size()
           << " / " << model.type_evidence.size() << " / " << model.frontiers.size() << " |\n"
           << "| Source instructions / exact encodings / observed bytes | " << source_instruction_count << " / "
           << source_exact_instruction_count << " / " << source_observed_byte_count << " B |\n"
           << "| Source-body ranges / complete function encodings | " << source_body_range_count << " / "
           << std::ranges::count_if(model.functions, [](const SemanticFunctionManifest& function) {
                  return function.source_body_bytes_complete;
              }) << " |\n";
    if (maximum_detail_rows != std::numeric_limits<std::size_t>::max())
        output << "| Detail rows per section | Up to " << maximum_detail_rows
               << "; oversized sections are evenly sampled |\n";
    output << "\n";
    if (model.source_manifest.target_architecture_identity || model.source_manifest.image_set_content_id ||
        !model.source_manifest.modules.empty()) {
        output << "## Provider-supplied source image mapping\n\n"
                  "This section records only source metadata explicitly supplied to the build. Load bases describe "
                  "the current image mapping; function anchors use module-relative entries when available. A whole "
                  "image-set identity is withheld unless the provider also attests that this module list is exhaustive.\n\n"
                  "| Target architecture | Image-set content ID |\n|---|---|\n| `"
               << (model.source_manifest.target_architecture_identity
                       ? escape_markdown_table_cell(*model.source_manifest.target_architecture_identity)
                       : std::string{"unknown"})
               << "` | `"
               << (model.source_manifest.image_set_content_id
                       ? escape_markdown_table_cell(*model.source_manifest.image_set_content_id)
                       : std::string{"unknown"})
               << "` |\n\n"
               << "| Module inventory completeness | Provider attested complete |\n|---|---|\n| "
               << (model.source_manifest.module_mapping_is_complete ? "yes" : "not attested") << " |\n\n";
        if (!model.source_manifest.modules.empty()) {
            output << "| Module identity | Image content ID | Current load base | Mapped size |\n"
                      "|---|---|---:|---:|\n";
            for (const auto& module : model.source_manifest.modules)
                output << "| `" << escape_markdown_table_cell(module.module_identity) << "` | `"
                       << escape_markdown_table_cell(module.image_content_id) << "` | `"
                       << escape_markdown_table_cell(recode::core::format_address(module.load_base)) << "` | "
                       << module.image_size << " B |\n";
            output << "\n| Function entity | Module identity | Entry RVA |\n|---|---|---:|\n";
            for (const auto& function : model.functions)
                if (function.module_identity && function.module_relative_entry)
                    output << "| `" << escape_markdown_table_cell(function.function.entity.value()) << "` | `"
                           << escape_markdown_table_cell(*function.module_identity) << "` | `0x"
                           << std::format("{:x}", *function.module_relative_entry) << "` |\n";
            output << "\n";
        }
    }
    std::vector<std::size_t> source_body_functions;
    for (std::size_t index = 0U; index < model.functions.size(); ++index)
        if (!model.functions[index].source_body_manifest_id.empty())
            source_body_functions.push_back(index);
    if (!source_body_functions.empty()) {
        output << "## Source-body provenance\n\n"
                  "Global DFG captures decoded instruction-byte coverage before releasing input bodies. Reports and "
                  "snapshots retain only digests and address ranges, never raw encodings. A complete-body digest "
                  "exists only when every in-scope instruction has exactly its declared number of bytes. Mapped "
                  "ranges use module RVAs; unmapped ranges retain explicit absolute coordinates.\n\n"
                  "| Function | Exact instructions / total | Observed bytes | Coverage | Complete body digest | Ranges |\n"
                  "|---|---:|---:|---|---|---:|\n";
        const auto sampled_functions = sample_indexes(source_body_functions.size());
        for (const auto selected_index : sampled_functions) {
            const auto& function = model.functions[source_body_functions[selected_index]];
            output << "| `" << escape_markdown_table_cell(function.function.entity.value()) << "` | "
                   << function.source_exact_instruction_count << " / " << function.source_instruction_count << " | "
                   << function.source_observed_byte_count << " B | "
                   << (function.source_body_bytes_complete ? "complete" : "partial") << " | `"
                   << (function.source_body_content_id
                           ? escape_markdown_table_cell(*function.source_body_content_id) : "unavailable")
                   << "` | " << function.source_body_ranges.size() << " |\n";
        }
        emit_sampling_note(source_body_functions.size(), sampled_functions.size());

        std::vector<std::pair<std::size_t, std::size_t>> source_ranges;
        for (const auto function_index : source_body_functions)
            for (std::size_t range_index = 0U;
                 range_index < model.functions[function_index].source_body_ranges.size(); ++range_index)
                source_ranges.emplace_back(function_index, range_index);
        if (!source_ranges.empty()) {
            output << "\n| Function | Mapped start | Byte size | Instructions | Range digest | Stability |\n"
                      "|---|---|---:|---:|---|---|\n";
            const auto sampled_ranges = sample_indexes(source_ranges.size());
            for (const auto selected_index : sampled_ranges) {
                const auto [function_index, range_index] = source_ranges[selected_index];
                const auto& function = model.functions[function_index];
                const auto& range = function.source_body_ranges[range_index];
                const auto start = range.module_identity && range.module_relative_start
                                       ? *range.module_identity + "+0x" +
                                             std::format("{:x}", *range.module_relative_start)
                                       : recode::core::format_address(range.absolute_start);
                output << "| `" << escape_markdown_table_cell(function.function.entity.value()) << "` | `"
                       << escape_markdown_table_cell(start) << "` | " << range.size_bytes << " | "
                       << range.instruction_count << " | `" << escape_markdown_table_cell(range.content_id) << "` | "
                       << (range.stability == SemanticIdentityStability::canonical
                               ? "module-relative" : "absolute fallback") << " |\n";
            }
            emit_sampling_note(source_ranges.size(), sampled_ranges.size());
        }
        output << "\n";
    }
    if (!model.data_manifest.regions.empty() || !model.data_manifest.relocations.empty() ||
        !model.data_manifest.modules.empty()) {
        /// Shortens a typed SHA-256 identity while retaining its category and enough digest characters for comparison.
        /// @param identity Complete versioned digest retained by the semantic model.
        /// @return Category prefix plus the first 16 hexadecimal characters, or `unavailable` for an absent digest.
        const auto short_identity = [](std::string_view identity) {
            if (identity.empty())
                return std::string{"unavailable"};
            const auto suffix = identity.rfind('-');
            if (suffix == std::string_view::npos || identity.size() - suffix - 1U <= 16U)
                return std::string{identity};
            return std::string{identity.substr(0U, suffix + 1U)} +
                   std::string{identity.substr(suffix + 1U, 16U)} + "...";
        };
        /// Formats a data coordinate with its module-relative identity when the complete range was mapped.
        /// @param absolute Current address retained for Global DFG runtime correlation.
        /// @param module Stable source module, absent for an absolute fallback.
        /// @param relative RVA within module, absent for an absolute fallback.
        /// @return Readable source coordinate without implying a mapping that the source manifest did not provide.
        const auto data_location = [](const recode::core::Address& absolute,
                                      const std::optional<std::string>& module,
                                      const std::optional<std::uint64_t>& relative) {
            if (module && relative)
                return *module + "+0x" + std::format("{:x}", *relative);
            return recode::core::format_address(absolute) + " (absolute fallback)";
        };
        output << "## Derived source-data identity\n\n"
                  "Global DFG publishes a digest-only inventory of every mapped machine-data region and loader "
                  "relocation. Exact identities include bytes as loaded; relocation-normalized identities mask only "
                  "relocation slots and include their formulas separately. A complete module digest is reported "
                  "only when mapped ranges cover the entire provider-declared image extent without gaps and its "
                  "relocation equations have stable mapped coordinates. A whole image-set digest also requires a "
                  "known target architecture and stable identities for every module. No source bytes are copied into "
                  "this PSM manifest.\n\n"
               << "| Inventory fact | Value |\n|---|---|\n"
               << "| Global DFG inventory identity | `"
               << escape_markdown_table_cell(short_identity(model.data_manifest.global_dfg_content_id)) << "` |\n"
               << "| Exact known source-data identity | `"
               << escape_markdown_table_cell(short_identity(model.data_manifest.content_id)) << "` |\n"
               << "| Relocation-normalized identity | `"
               << escape_markdown_table_cell(short_identity(model.data_manifest.relocation_normalized_content_id))
               << "` |\n"
               << "| Derived complete image-set identity | `"
               << escape_markdown_table_cell(model.data_manifest.derived_image_set_content_id
                      ? short_identity(*model.data_manifest.derived_image_set_content_id) : "unavailable")
               << "` |\n"
               << "| Known mapped bytes / regions / relocations | " << model.data_manifest.mapped_byte_count << " B / "
               << model.data_manifest.regions.size() << " / " << model.data_manifest.relocations.size() << " |\n"
               << "| All provider-mapped modules fully covered | "
               << (model.data_manifest.all_modules_fully_covered ? "yes" : "no / unknown coverage") << " |\n\n";
        if (!model.data_manifest.modules.empty()) {
            output << "### Module coverage and derived image identities\n\n"
                      "Coverage counts only exact mapped regions. Partial rows retain their known-byte inventory "
                      "identity, but do not claim a whole-image digest.\n\n"
                      "| Module | Known bytes / image size | Regions | Relocations | Coverage | Derived normalized image ID | Identity stability |\n"
                      "|---|---:|---:|---:|---|---|---|\n";
            for (const auto& module : model.data_manifest.modules)
                output << "| `" << escape_markdown_table_cell(module.module_identity) << "` | "
                       << module.covered_byte_count << " / " << module.image_size << " B | " << module.region_count
                       << " | " << module.relocation_count << " | "
                       << (module.complete_image_coverage ? "complete" : "partial") << " | `"
                       << escape_markdown_table_cell(module.relocation_normalized_content_id
                              ? short_identity(*module.relocation_normalized_content_id) : "unavailable")
                       << "` | " << (module.identity_is_module_relative
                               ? "module-relative" : "unresolved or unmapped relocation")
                       << " |\n";
            output << "\n";
        }
        if (!model.data_manifest.regions.empty()) {
            output << "### Mapped source-data ranges\n\n"
                      "| Start | Size | Exact byte digest | Relocation-normalized digest | Permissions | Byte order | Coordinate stability |\n"
                      "|---|---:|---|---|---|---|---|\n";
            for (const auto& region : model.data_manifest.regions) {
                const auto byte_order = !region.memory_big_endian ? "unknown"
                    : (*region.memory_big_endian ? "big-endian" : "little-endian");
                output << "| `"
                       << escape_markdown_table_cell(data_location(region.absolute_start, region.module_identity,
                                                                    region.module_relative_start))
                       << "` | " << region.size_bytes << " B | `"
                       << escape_markdown_table_cell(short_identity(region.content_id)) << "` | `"
                       << escape_markdown_table_cell(short_identity(region.relocation_normalized_content_id)) << "` | "
                       << (region.read_only ? "read-only" : "writable") << ", "
                       << (region.executable ? "executable" : "non-executable") << " | " << byte_order << " | "
                       << (region.stability == SemanticIdentityStability::canonical
                               ? "module-relative" : "absolute fallback") << " |\n";
            }
            output << "\n";
        }
        if (!model.data_manifest.relocations.empty()) {
            const auto relocation_kind_name = [](GlobalDfgRelocationKind kind) {
                switch (kind) {
                    case GlobalDfgRelocationKind::absolute: return "absolute";
                    case GlobalDfgRelocationKind::relative_to_place: return "relative-to-place";
                    case GlobalDfgRelocationKind::image_relative: return "image-relative";
                    case GlobalDfgRelocationKind::unknown: return "unknown formula";
                }
                return "invalid";
            };
            output << "### Loader relocation facts\n\n"
                      "| Place | Width | Formula | Target | Addend |\n|---|---:|---|---|---:|\n";
            for (const auto& relocation : model.data_manifest.relocations) {
                const auto place = data_location(relocation.absolute_place, relocation.place_module_identity,
                                                 relocation.place_module_relative);
                std::string target{"unresolved"};
                if (relocation.absolute_target)
                    target = data_location(*relocation.absolute_target, relocation.target_module_identity,
                                            relocation.target_module_relative);
                output << "| `" << escape_markdown_table_cell(place) << "` | "
                       << static_cast<unsigned>(relocation.width_bytes) << " B | "
                       << relocation_kind_name(relocation.kind) << " | `" << escape_markdown_table_cell(target)
                       << "` | " << relocation.addend << " |\n";
            }
            output << "\n";
        }
    }
    if (!model.external_lifetime_effect_contracts.empty()) {
        output << "## External lifetime-effect contracts\n\n"
                  "These exact-address contracts resolve only whether a target may end an existing object's lifetime. "
                  "They do not describe allocation, memory reads or writes, exceptions, or return values; those "
                  "effects remain governed by their own machine evidence and unknown-effect rules.\n\n"
                  "| Contract | Target entry | May end any existing object lifetime |\n"
                  "|---|---|---|\n";
        for (const auto& contract : model.external_lifetime_effect_contracts)
            output << "| `" << escape_markdown_table_cell(contract.contract_id) << "` | `"
                   << escape_markdown_table_cell(recode::core::format_address(contract.target_entry)) << "` | "
                   << (contract.may_end_any_object_lifetime ? "yes" : "no") << " |\n";
        output << "\n";
    }
    if (!model.external_memory_no_write_contracts.empty()) {
        output << "## External memory no-write contracts\n\n"
                  "These exact-address contracts state only that the named direct target performs no program-memory "
                  "writes. They do not resolve register clobbers, return values, exceptions, object lifetimes, or "
                  "indirect/residual call targets.\n\n"
                  "| Contract | Target entry | Memory writes |\n|---|---|---|\n";
        for (const auto& contract : model.external_memory_no_write_contracts)
            output << "| `" << escape_markdown_table_cell(contract.contract_id) << "` | `"
                   << escape_markdown_table_cell(recode::core::format_address(contract.target_entry)) << "` | none |\n";
        output << "\n";
    }
    std::vector<std::size_t> profiled_functions;
    for (std::size_t index = 0U; index < model.functions.size(); ++index) {
        const auto& function = model.functions[index];
        if (function.calling_convention_profile || function.machine_effect_profile || function.memory_big_endian)
            profiled_functions.push_back(index);
    }
    if (!profiled_functions.empty()) {
        /// Formats one profile storage row without resolving processor names or guessing register aliases.
        /// @param storage Exact byte-addressed storage copied from the source graph profile.
        /// @return Stable address-space, offset, and byte-width label.
        const auto profile_storage_label = [](const recode::core::StorageLocation& storage) {
            return storage.space.name() + ":0x" + std::format("{:x}", storage.offset) + ":" +
                   std::to_string(storage.size);
        };
        /// Renders one slot collection while preserving logical positions and physical value classes.
        /// @param slots ABI register alternatives captured for arguments or return values.
        /// @return Compact list of ordinal, value class, and exact physical storage rows.
        const auto profile_slot_label = [&](std::span<const recode::core::AbiRegisterSlot> slots) {
            std::string rendered;
            for (const auto& slot : slots) {
                if (!rendered.empty())
                    rendered += ", ";
                std::string_view value_class{"unknown"};
                switch (slot.value_class) {
                    case recode::core::AbiValueClass::integer_or_pointer: value_class = "integer/pointer"; break;
                    case recode::core::AbiValueClass::floating_point: value_class = "floating"; break;
                    case recode::core::AbiValueClass::vector: value_class = "vector"; break;
                }
                rendered += std::format("{}:{}@{}", slot.ordinal, value_class,
                                        profile_storage_label(slot.storage));
            }
            return rendered.empty() ? std::string{"none"} : rendered;
        };
        /// Renders an ordered list of preserved or volatile physical ranges.
        /// @param storage_ranges Exact machine ranges classified by the captured call-effect profile.
        /// @return Comma-separated storage labels or `none` when no ranges were supplied.
        const auto profile_storage_list = [&](std::span<const recode::core::StorageLocation> storage_ranges) {
            std::string rendered;
            for (const auto& storage : storage_ranges) {
                if (!rendered.empty())
                    rendered += ", ";
                rendered += profile_storage_label(storage);
            }
            return rendered.empty() ? std::string{"none"} : rendered;
        };
        output << "## Captured per-function machine profiles\n\n"
                  "These are the exact ABI, call-effect, and byte-order facts retained from each source graph. They "
                  "are machine inputs, not inferred source-language prototypes. Storage labels use `space:offset:size` "
                  "in bytes.\n\n"
                  "| Function | Memory byte order | ABI calling convention | Machine call effects |\n"
                  "|---|---|---|---|\n";
        const auto sampled_profiles = sample_indexes(profiled_functions.size());
        for (const auto sample_index : sampled_profiles) {
            const auto& function = model.functions[profiled_functions[sample_index]];
            const auto& key = function.function;
            std::string abi_text{"unknown"};
            if (function.calling_convention_profile) {
                const auto& profile = *function.calling_convention_profile;
                std::string preserved;
                for (const auto& storage : profile.callee_preserved_registers) {
                    if (!preserved.empty())
                        preserved += ", ";
                    preserved += profile_storage_label(storage);
                }
                abi_text = std::format(
                    "{} ({})<br/>arguments: {}<br/>returns: {}<br/>preserved: {}<br/>shadow: {} B; "
                    "first stack argument: +{} B; alignment: {} B; variadic FP mirror: {}",
                    profile.id, profile.compiler_spec_id,
                    profile_slot_label(profile.argument_register_slots),
                    profile_slot_label(profile.return_register_slots),
                    preserved.empty() ? std::string{"none"} : preserved, profile.shadow_space_bytes,
                    profile.first_stack_argument_offset_from_entry_sp, profile.stack_argument_alignment,
                    profile.variadic_float_register_mirror ? "yes" : "no");
            }
            std::string effect_text{"unknown"};
            if (function.machine_effect_profile) {
                const auto& profile = *function.machine_effect_profile;
                std::string write_rules;
                for (const auto& rule : profile.register_write_rules) {
                    if (!write_rules.empty())
                        write_rules += ", ";
                    const auto mode = rule.mode == GlobalDfgRegisterWriteMode::zero_extend_high_bits
                                          ? "zero extend" : "preserve unwritten";
                    write_rules += profile_storage_label(rule.written_storage) + " -> " +
                                   profile_storage_label(rule.full_storage) + " (" + mode + ")";
                }
                effect_text = std::format(
                    "{}; established: {}; return address: {} B; stack pointer: {}; preserved: {}; volatile: {}; "
                    "register writes: {}",
                    profile.id, profile.convention_is_established ? "yes" : "no",
                    profile.return_address_size ? std::to_string(*profile.return_address_size) : "unknown",
                    profile.stack_pointer ? profile_storage_label(*profile.stack_pointer) : "unknown",
                    profile_storage_list(profile.preserved_storage), profile_storage_list(profile.volatile_storage),
                    write_rules.empty() ? std::string{"none"} : write_rules);
            }
            const auto byte_order = function.memory_big_endian
                                        ? (*function.memory_big_endian ? "big-endian" : "little-endian")
                                        : "unknown";
            output << "| `" << escape_markdown_table_cell(key.entity.value()) << "` at `"
                   << escape_markdown_table_cell(recode::core::format_address(key.entry)) << "` | " << byte_order
                   << " | " << escape_markdown_table_cell(abi_text) << " | "
                   << escape_markdown_table_cell(effect_text) << " |\n";
        }
        emit_sampling_note(profiled_functions.size(), sampled_profiles.size());
        output << "\n";
    }
    output << "The source sketches below are independent fixture explanations. Only the raw Low P-code and graph "
              "records supply machine evidence. Stable node IDs are function-content-qualified in the model even "
              "though the report shortens them for readability.\n\n";

    const bool has_machine_image_fixture = std::ranges::any_of(functions, [](const auto& function) {
        return !function.machine_data_regions.empty() || !function.machine_data_relocations.empty();
    });
    if (has_machine_image_fixture) {
        output << "## Machine-image fixture inputs\n\n"
                  "These bytes and relocation formulas were installed in the shared Global DFG image snapshot. "
                  "They are machine evidence used by checked LOAD evaluation; the source sketch does not provide "
                  "their values.\n\n| Fixture owner | Start | Size | Bytes | Permissions | Byte order |\n"
                  "|---|---|---:|---|---|---|\n";
        for (const auto& function : functions) {
            for (const auto& region : function.machine_data_regions) {
                std::string bytes;
                bytes.reserve(region.bytes.size() * 2U);
                for (const auto byte : region.bytes)
                    bytes += std::format("{:02x}", byte);
                const auto byte_order = !region.memory_big_endian ? "unspecified"
                    : (*region.memory_big_endian ? "big-endian" : "little-endian");
                output << "| " << function.input.function.name << " | `"
                       << recode::core::format_address(region.start) << "` | " << region.bytes.size() << " | `"
                       << bytes << "` | " << (region.read_only ? "read-only" : "writable") << ", "
                       << (region.executable ? "executable" : "non-executable") << " | " << byte_order << " |\n";
            }
        }
        bool has_relocations = std::ranges::any_of(functions, [](const auto& function) {
            return !function.machine_data_relocations.empty();
        });
        if (has_relocations) {
            output << "\n| Fixture owner | Relocation place | Width | Formula | Target | Addend |\n"
                      "|---|---|---:|---|---|---:|\n";
            for (const auto& function : functions) {
                for (const auto& relocation : function.machine_data_relocations) {
                    std::string_view formula{"invalid"};
                    switch (relocation.kind) {
                        case GlobalDfgRelocationKind::absolute: formula = "absolute"; break;
                        case GlobalDfgRelocationKind::relative_to_place:
                            formula = "relative-to-place";
                            break;
                        case GlobalDfgRelocationKind::image_relative: formula = "image-relative"; break;
                        case GlobalDfgRelocationKind::unknown: formula = "unknown"; break;
                    }
                    output << "| " << function.input.function.name << " | `"
                           << recode::core::format_address(relocation.place) << "` | "
                           << static_cast<unsigned>(relocation.width_bytes) << " bytes | " << formula << " | ";
                    if (relocation.target)
                        output << "`" << recode::core::format_address(*relocation.target) << "`";
                    else
                        output << "unresolved";
                    output << " | " << relocation.addend << " |\n";
                }
            }
        }
        output << "\n";
    }

    if (!model.machine_data_reads.empty() || !model.indirect_call_targets.empty()) {
        const auto resolution_name = [](SemanticMachineDataReadResolution resolution) {
            switch (resolution) {
                case SemanticMachineDataReadResolution::unresolved: return "unresolved";
                case SemanticMachineDataReadResolution::read_only_bytes: return "read-only bytes";
                case SemanticMachineDataReadResolution::absolute_relocation: return "absolute relocation";
                case SemanticMachineDataReadResolution::relative_to_place_relocation:
                    return "place-relative relocation";
            }
            return "unknown";
        };
        if (model.indirect_call_targets.empty()) {
            // Address and data evaluation also reads image bytes; do not label those routes as CALLIND analysis.
            output << "## Static image reads for address and value resolution\n\n"
                      "These rows show exact machine-image bytes consumed by bounded address/value evaluation. "
                      "Read-only permissions and relocation formulas describe the captured image and do not prove "
                      "runtime immutability.\n\n";
        } else {
            output << "## Indirect-call target discovery and value route\n\n"
                      "This section records bounded local reaching-store and image evidence used to evaluate indirect "
                      "call targets. Read-only permissions and relocation formulas are evidence about the captured "
                      "image, not proof that the runtime memory can never change. Every candidate keeps a residual "
                      "unknown alternative unless the analyzer can prove a closed target set.\n\n"
                      "| CALLIND | Candidate function bodies | Candidate entries | Local flow edges | Residual unknown | "
                      "Expression complete |\n|---|---|---|---:|---|---|\n";
        }
        for (const auto& target : model.indirect_call_targets) {
            if (target.call_occurrence >= model.occurrences.size())
                continue;
            const auto& call = model.occurrences[target.call_occurrence];
            output << "| F" << call.function_index << "/O" << call.local_id << " | ";
            if (target.candidate_function_indexes.empty()) {
                output << "-";
            } else {
                for (std::size_t index = 0; index < target.candidate_function_indexes.size(); ++index) {
                    if (index != 0U)
                        output << ", ";
                    const auto function_index = target.candidate_function_indexes[index];
                    if (function_index < model.functions.size()) {
                        const auto fixture_function = std::ranges::find_if(
                            functions, [&](const SemanticReportFunction& candidate) {
                                return candidate.input.function.key == model.functions[function_index].function;
                            });
                        if (fixture_function != functions.end())
                            output << fixture_function->input.function.name;
                        else
                            output << "F" << function_index;
                    } else {
                        output << "invalid-function-index-" << function_index;
                    }
                }
            }
            output << " | ";
            for (std::size_t index = 0; index < target.candidate_entries.size(); ++index) {
                if (index != 0U)
                    output << ", ";
                output << "`" << recode::core::format_address(target.candidate_entries[index]) << "`";
            }
            if (target.candidate_entries.empty())
                output << "-";
            output << " | " << target.value_flow_edges.size() << " | "
                   << (target.residual_unknown ? "yes" : "no") << " | "
                   << (target.expression_resolution_complete ? "yes" : "no") << " |\n";
        }
        output << (model.indirect_call_targets.empty()
                       ? "\n| Read | Value expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |\n"
                         "|---|---|---|---:|---:|---|---|---|---|\n"
                       : "\n| Read | CALLIND expression | Address | Width | Mapped | Permissions | Relocation | Content digest | Resolution |\n"
                         "|---|---|---|---:|---:|---|---|---|---|\n");
        for (const auto& read : model.machine_data_reads) {
            if (read.load_occurrence >= model.occurrences.size())
                continue;
            const auto& load = model.occurrences[read.load_occurrence];
            output << "| F" << load.function_index << "/O" << load.local_id << " | ";
            bool has_call = false;
            for (const auto& target : model.indirect_call_targets) {
                if (std::ranges::find(target.image_read_indexes,
                                      static_cast<std::uint32_t>(&read - model.machine_data_reads.data())) ==
                    target.image_read_indexes.end())
                    continue;
                if (has_call)
                    output << ", ";
                if (target.call_occurrence < model.occurrences.size()) {
                    const auto& call = model.occurrences[target.call_occurrence];
                    output << "F" << call.function_index << "/O" << call.local_id;
                }
                has_call = true;
            }
            if (!has_call)
                output << (model.indirect_call_targets.empty() ? "bounded local expression" : "-");
            output << " | `" << recode::core::format_address(read.address) << "` | " << read.width_bytes
                   << " bytes | " << read.mapped_byte_count << " / " << read.width_bytes << " bytes | "
                   << (read.read_only ? "read-only" : "not read-only") << ", "
                   << (read.executable ? "executable" : "non-executable") << " | ";
            if (read.relocation_kind) {
                switch (*read.relocation_kind) {
                    case GlobalDfgRelocationKind::absolute: output << "absolute"; break;
                    case GlobalDfgRelocationKind::relative_to_place: output << "relative-to-place"; break;
                    case GlobalDfgRelocationKind::image_relative: output << "image-relative"; break;
                    case GlobalDfgRelocationKind::unknown: output << "unknown formula"; break;
                }
            } else {
                output << "none";
            }
            output << " | ";
            if (read.image_content_id) {
                constexpr std::string_view digest_prefix{"psm-image-read-sha256-v1-"};
                output << "`sha256:" << read.image_content_id->substr(digest_prefix.size(), 12U) << "...`";
            } else {
                output << "-";
            }
            output << " | " << resolution_name(read.resolution) << " |\n";
        }
        if (!model.indirect_call_targets.empty())
            output << "\n```mermaid\nflowchart LR\n";
        for (std::size_t call_index = 0; call_index < model.indirect_call_targets.size(); ++call_index) {
            const auto& target = model.indirect_call_targets[call_index];
            const auto call_id = "STATIC_CALL_" + std::to_string(call_index);
            const auto operation_label = [&](std::uint32_t occurrence_index) {
                if (occurrence_index >= model.occurrences.size())
                    return std::string{"invalid operation occurrence"};
                const auto& occurrence = model.occurrences[occurrence_index];
                if (occurrence.kind != SemanticNodeKind::operation ||
                    occurrence.function_index >= model.functions.size())
                    return std::string{"non-operation occurrence"};
                const auto& manifest = model.functions[occurrence.function_index];
                const auto fixture_function = std::ranges::find_if(
                    functions, [&](const SemanticReportFunction& candidate) {
                        return candidate.input.function.key == manifest.function;
                    });
                if (fixture_function == functions.end())
                    return "F" + std::to_string(occurrence.function_index) + "/O" +
                           std::to_string(occurrence.local_id);
                const auto operation = std::ranges::find(
                    fixture_function->graph->operations, occurrence.local_id, &GlobalDfgOperation::id);
                if (operation == fixture_function->graph->operations.end())
                    return fixture_function->input.function.name + "/O" + std::to_string(occurrence.local_id);
                return fixture_function->input.function.name + "/O" + std::to_string(occurrence.local_id) +
                       " / " + std::string{recode::core::pcode_opcode_name(operation->low_pcode.opcode)};
            };
            std::string call_label = "CALLIND";
            if (target.call_occurrence < model.occurrences.size()) {
                const auto& call = model.occurrences[target.call_occurrence];
                call_label += " F" + std::to_string(call.function_index) + "/O" +
                              std::to_string(call.local_id);
            }
            output << "  " << call_id << "([\"" << call_label << "\"])\n";
            for (const auto& edge : target.value_flow_edges) {
                const auto source_id = "STATIC_FLOW_" + std::to_string(call_index) + "_" +
                                       std::to_string(edge.source_occurrence);
                const auto destination_id = "STATIC_FLOW_" + std::to_string(call_index) + "_" +
                                            std::to_string(edge.destination_occurrence);
                output << "  " << source_id << "[\"" << operation_label(edge.source_occurrence) << "\"]\n"
                       << "  " << destination_id << "[\"" << operation_label(edge.destination_occurrence)
                       << "\"]\n";
                std::string_view flow_kind{"SSA dependency"};
                if (edge.kind == SemanticIndirectCallFlowKind::memory_store_to_load)
                    flow_kind = "reaching STORE to LOAD";
                else if (edge.kind == SemanticIndirectCallFlowKind::target_to_call)
                    flow_kind = "indirect target";
                const bool exact = edge.strength == SemanticEvidenceStrength::must;
                output << "  " << source_id << (exact ? " -->|" : " -.->|") << flow_kind
                       << (exact ? " / must| " : " / may| ") << destination_id << "\n";
            }
            for (std::size_t read_ordinal = 0; read_ordinal < target.image_read_indexes.size(); ++read_ordinal) {
                const auto read_index = target.image_read_indexes[read_ordinal];
                if (read_index >= model.machine_data_reads.size())
                    continue;
                const auto& read = model.machine_data_reads[read_index];
                const auto read_id = "STATIC_READ_" + std::to_string(call_index) + "_" +
                                     std::to_string(read_ordinal);
                const auto read_label = recode::core::format_address(read.address) + " / " +
                    std::to_string(read.width_bytes) + " byte(s) / " +
                    std::string{resolution_name(read.resolution)};
                output << "  " << read_id << "[\"" << read_label << "\"]\n";
                // Reads in this list represent alternatives encountered while evaluating one expression, not a
                // temporal chain. Connect each trace only to its LOAD so the report cannot imply read-to-read flow.
                if (std::ranges::any_of(target.value_flow_edges, [&](const auto& edge) {
                        return edge.source_occurrence == read.load_occurrence ||
                               edge.destination_occurrence == read.load_occurrence;
                    })) {
                    const auto load_id = "STATIC_FLOW_" + std::to_string(call_index) + "_" +
                                         std::to_string(read.load_occurrence);
                    output << "  " << read_id << " -->|image bytes consumed by LOAD| " << load_id << "\n";
                }
            }
            for (std::size_t candidate_index = 0;
                 candidate_index < target.candidate_entries.size(); ++candidate_index) {
                const auto candidate_id = "STATIC_TARGET_" + std::to_string(call_index) + "_" +
                                          std::to_string(candidate_index);
                output << "  " << candidate_id << "([\"" <<
                    recode::core::format_address(target.candidate_entries[candidate_index]) << "\"])\n";
                output << "  " << candidate_id << " --> " << call_id << "\n";
            }
            if (target.residual_unknown) {
                const auto unknown_id = "STATIC_UNKNOWN_" + std::to_string(call_index);
                output << "  " << unknown_id << "([\"residual unknown target\"])\n  " << call_id
                       << " -.-> " << unknown_id << "\n";
            }
        }
        if (!model.indirect_call_targets.empty())
            output << "```\n\n";
    }

    if (!model.virtual_table_metadata.empty()) {
        const auto schema_name = [](SemanticVirtualTableMetadataSchema schema) {
            switch (schema) {
                case SemanticVirtualTableMetadataSchema::unknown: return "unrecognized";
                case SemanticVirtualTableMetadataSchema::itanium_type_info: return "Itanium type_info";
                case SemanticVirtualTableMetadataSchema::msvc_complete_object_locator:
                    return "MSVC x64 Complete Object Locator";
            }
            return "invalid schema";
        };
        /// Prevents binary-derived labels from changing Mermaid node or edge syntax.
        /// @param value Bounded report text derived from a function or encoded type name.
        /// @return A printable label containing only Mermaid-safe alphanumeric punctuation.
        const auto diagram_label = [](std::string_view value) {
            std::string result;
            result.reserve(value.size());
            for (const unsigned char character : value) {
                if ((character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                    (character >= '0' && character <= '9') || character == ' ' || character == '_' ||
                    character == '-' || character == '+' || character == '/' || character == '.' ||
                    character == ':')
                    result.push_back(static_cast<char>(character));
                else
                    result.push_back('_');
            }
            return result;
        };

        output << "## Virtual-table metadata evidence\n\n"
                  "The analyzer probes the pointer-sized slot immediately before an inferred address point. A supported "
                  "record is reported only after its mapped bytes, relocations, schema fields, and bounded encoded "
                  "name pass validation. A mapped unrecognized slot remains unresolved; no row means the preceding "
                  "slot was unmapped, so RTTI presence or absence remains unknown. These facts do not prove source "
                  "class identity, inheritance, or an exhaustive call-target set.\n\n"
                  "| CALLIND occurrence(s) | Address point | table[-1] slot | Metadata record | ABI schema | Resolution | "
                  "Encoded type name | Object offset | MSVC hierarchy attributes | Base count | Unresolved reason |\n"
                  "|---|---|---|---|---|---|---|---:|---:|---:|---|\n";
        for (const auto& fact : model.virtual_table_metadata) {
            for (std::size_t call_index = 0U; call_index < fact.call_occurrences.size(); ++call_index) {
                if (call_index != 0U)
                    output << ", ";
                const auto occurrence = fact.call_occurrences[call_index];
                if (occurrence < model.occurrences.size())
                    output << "F" << model.occurrences[occurrence].function_index << "/O"
                           << model.occurrences[occurrence].local_id;
                else
                    output << "invalid occurrence " << occurrence;
            }
            output << " | ";
            output << static_cast<char>(96) << recode::core::format_address(fact.table_address_point)
                   << static_cast<char>(96) << " | " << static_cast<char>(96)
                   << recode::core::format_address(fact.metadata_slot) << static_cast<char>(96) << " | ";
            if (fact.metadata_record)
                output << static_cast<char>(96) << recode::core::format_address(*fact.metadata_record)
                       << static_cast<char>(96);
            else
                output << "unresolved";
            output << " | " << schema_name(fact.schema) << " | "
                   << (fact.resolution == SemanticVirtualTableMetadataResolution::schema_validated
                           ? "schema validated" : "unresolved; RTTI remains unknown") << " | ";
            if (fact.encoded_type_name) {
                std::string name = *fact.encoded_type_name;
                std::ranges::replace(name, '|', '/');
                std::ranges::replace(name, static_cast<char>(96), '\'');
                output << static_cast<char>(96) << name << static_cast<char>(96);
            } else {
                output << "- (not inferred)";
            }
            output << " | " << (fact.object_offset ? std::to_string(*fact.object_offset) : "-") << " | ";
            if (fact.hierarchy_attributes)
                output << "0x" << std::format("{:x}", *fact.hierarchy_attributes);
            else
                output << "-";
            output << " | " << (fact.base_class_count ? std::to_string(*fact.base_class_count) : "-")
                   << " | " << (fact.unresolved_reason.empty() ? "-" : fact.unresolved_reason) << " |\n";
        }

        output << "\n### Metadata byte and relocation provenance\n\n"
                  "Each digest identifies a bounded read and its permissions/relocations; raw bytes are not retained "
                  "in the semantic model.\n\n| Fact | Read address | Width | Mapped | Permissions | Relocation | "
                  "Resolution | Content digest |\n|---|---|---:|---:|---|---|---|---|\n";
        for (std::size_t fact_index = 0U; fact_index < model.virtual_table_metadata.size(); ++fact_index) {
            const auto& fact = model.virtual_table_metadata[fact_index];
            for (const auto& read : fact.reads) {
                output << "| metadata " << fact_index << " | " << static_cast<char>(96)
                       << recode::core::format_address(read.address) << static_cast<char>(96) << " | "
                       << read.width_bytes << " bytes | " << read.mapped_byte_count << " / "
                       << read.width_bytes << " bytes | " << (read.read_only ? "read-only" : "not read-only")
                       << ", " << (read.executable ? "executable" : "non-executable") << " | ";
                if (read.relocation_kind) {
                    switch (*read.relocation_kind) {
                        case GlobalDfgRelocationKind::absolute: output << "absolute"; break;
                        case GlobalDfgRelocationKind::relative_to_place: output << "relative-to-place"; break;
                        case GlobalDfgRelocationKind::image_relative: output << "image-relative"; break;
                        case GlobalDfgRelocationKind::unknown: output << "unknown formula"; break;
                    }
                } else {
                    output << "none";
                }
                output << " | ";
                switch (read.resolution) {
                    case SemanticMachineDataReadResolution::unresolved:
                        output << "unresolved";
                        break;
                    case SemanticMachineDataReadResolution::read_only_bytes:
                        output << "exact read-only bytes";
                        break;
                    case SemanticMachineDataReadResolution::absolute_relocation:
                        output << "resolved absolute relocation";
                        break;
                    case SemanticMachineDataReadResolution::relative_to_place_relocation:
                        output << "resolved place-relative relocation";
                        break;
                }
                output << " | ";
                if (read.image_content_id) {
                    constexpr std::string_view prefix{"psm-image-read-sha256-v1-"};
                    output << static_cast<char>(96) << "sha256:"
                           << read.image_content_id->substr(prefix.size(), 12U) << "..."
                           << static_cast<char>(96);
                } else {
                    output << "- (read unavailable)";
                }
                output << " |\n";
            }
        }

        output << "\n### Address-point metadata routes\n\n";
        output << std::string(3U, static_cast<char>(96)) << "mermaid\nflowchart LR\n";
        for (std::size_t index = 0U; index < model.virtual_table_metadata.size(); ++index) {
            const auto& fact = model.virtual_table_metadata[index];
            const auto call_id = "META_CALL_" + std::to_string(index);
            const auto point_id = "META_POINT_" + std::to_string(index);
            const auto slot_id = "META_SLOT_" + std::to_string(index);
            std::string call_label{"CALLIND evidence"};
            if (!fact.call_occurrences.empty() &&
                fact.call_occurrences.front() < model.occurrences.size()) {
                const auto occurrence = fact.call_occurrences.front();
                const auto function_index = model.occurrences[occurrence].function_index;
                call_label += " F" + std::to_string(function_index) + "/O" +
                              std::to_string(model.occurrences[occurrence].local_id);
                if (function_index < model.functions.size()) {
                    const auto fixture_function = std::ranges::find_if(
                        functions, [&](const SemanticReportFunction& candidate) {
                            return candidate.input.function.key == model.functions[function_index].function;
                        });
                    if (fixture_function != functions.end())
                        call_label += " " + fixture_function->input.function.name;
                }
            }
            output << "  " << call_id << "([\"" << diagram_label(call_label) << "\"])\n"
                   << "  " << point_id << "([\"address point "
                   << diagram_label(recode::core::format_address(fact.table_address_point)) << "\"])\n"
                   << "  " << slot_id << "[\"table[-1] "
                   << diagram_label(recode::core::format_address(fact.metadata_slot)) << "\"]\n"
                   << "  " << call_id << " -->|indirect target uses table entry| " << point_id << "\n"
                   << "  " << point_id << " -->|preceding metadata slot| " << slot_id << "\n";
            if (fact.metadata_record) {
                const auto record_id = "META_RECORD_" + std::to_string(index);
                output << "  " << record_id << "[\"" << schema_name(fact.schema) << " at "
                       << diagram_label(recode::core::format_address(*fact.metadata_record)) << "\"]\n"
                       << "  " << slot_id << " -->|exact relocation| " << record_id << "\n";
                if (fact.encoded_type_name) {
                    const auto name_id = "META_NAME_" + std::to_string(index);
                    output << "  " << name_id << "([\"encoded class name: "
                           << diagram_label(*fact.encoded_type_name) << "\"])\n"
                           << "  " << record_id << " -->|validated name pointer| " << name_id << "\n";
                }
            } else {
                const auto unknown_id = "META_UNKNOWN_" + std::to_string(index);
                output << "  " << unknown_id << "([\"RTTI remains unknown\"])\n"
                       << "  " << slot_id << " -.->|no supported schema| " << unknown_id << "\n";
            }
        }
        output << std::string(3U, static_cast<char>(96)) << "\n\n";
    }

    for (std::size_t function_index = 0; function_index < functions.size(); ++function_index) {
        const auto& function = functions[function_index];
        const auto& graph = *function.graph;
        output << "## Function " << function.input.function.name << "\n\n"
               << "Entry: `" << recode::core::format_address(function.input.function.key.entry)
               << "`; graph revision: " << graph.graph_version << "; operations: " << graph.operations.size()
               << "; values: " << graph.values.size() << ".\n\n"
               << "### Independent source-model oracle\n\n```c\n" << function.source_oracle << "\n```\n\n"
               << "### Input Low P-code\n\n"
               << "| Address | P-code ordinal | Operation | Output | Inputs |\n"
                  "|---|---:|---|---|---|\n";
        for (const auto& instruction : function.input.instructions) {
            for (std::size_t ordinal = 0; ordinal < instruction.pcode.operations.size(); ++ordinal) {
                const auto& operation = instruction.pcode.operations[ordinal];
                output << "| " << recode::core::format_address(instruction.key.address) << " | " << ordinal
                       << " | " << recode::core::pcode_opcode_name(operation.opcode) << " | "
                       << render_storage(operation.output) << " | ";
                if (operation.inputs.empty())
                    output << "-";
                else
                    for (std::size_t input_index = 0; input_index < operation.inputs.size(); ++input_index) {
                        if (input_index != 0U)
                            output << ", ";
                        output << render_storage(operation.inputs[input_index]);
                    }
                output << " |\n";
            }
        }
        output << "\n### Local CFG\n\n```mermaid\nflowchart TD\n"
               << "  ENTRY_F" << function_index << "([function entry])\n";
        for (const auto& block : graph.blocks)
            output << "  B_F" << function_index << "_" << block.id << "[\"block " << block.id
                   << (block.is_loop_header ? " / loop header\"]\n" : "\"]\n");
        bool has_entry_edge = false;
        for (const auto& edge : graph.cfg_edges) {
            if (edge.source == 0U && edge.destination) {
                has_entry_edge = true;
                output << "  ENTRY_F" << function_index << " -->|entry e" << edge.id << "| B_F"
                       << function_index << "_" << *edge.destination << "\n";
                continue;
            }
            if (edge.destination) {
                output << "  B_F" << function_index << "_" << edge.source << " -->|e" << edge.id << " / "
                       << (edge.guard_expression == "true" ? "unconditional" : "guarded")
                       << (edge.transfer_kind == GlobalDfgControlTransferKind::exceptional ? " / exceptional" : "")
                       << (edge.transfer_kind == GlobalDfgControlTransferKind::non_returning ? " / no return" : "")
                       << "| B_F"
                       << function_index << "_" << *edge.destination << "\n";
            } else if (edge.external_target) {
                // Keep an exact external callee address distinct from a genuinely unresolved CFG successor.
                const auto external_id = "EXT_F" + std::to_string(function_index) + "_E" +
                                         std::to_string(edge.id);
                output << "  " << external_id << "[\"external "
                       << recode::core::format_address(*edge.external_target) << "\"]\n"
                       << "  B_F" << function_index << "_" << edge.source << " -->|e" << edge.id
                       << (edge.transfer_kind == GlobalDfgControlTransferKind::non_returning
                               ? " / non-returning call"
                               : " / external target")
                       << "| " << external_id << "\n";
            } else {
                const auto unknown_id = "UNKNOWN_F" + std::to_string(function_index) + "_E" +
                                        std::to_string(edge.id);
                output << "  " << unknown_id << "([\"unknown successor\"])\n"
                       << "  B_F" << function_index << "_" << edge.source << " -->|e" << edge.id
                       << " / unresolved| " << unknown_id << "\n";
            }
        }
        if (!has_entry_edge && graph.cfg_edges.empty() && !graph.blocks.empty())
            output << "  ENTRY_F" << function_index << " -.->|entry unavailable in CFG evidence| B_F"
                   << function_index << "_" << graph.blocks.front().id << "\n";
        output << "```\n\n| Edge | Source | Destination | Guard | Back edge |\n"
                  "|---:|---:|---:|---|---|\n";
        // External destinations retain their concrete address so derived no-return exits remain auditable in text.
        for (const auto& edge : graph.cfg_edges)
            output << "| " << edge.id << " | " << (edge.source == 0U ? "entry" : std::to_string(edge.source)) << " | "
                   << (edge.destination ? std::to_string(*edge.destination)
                                        : edge.external_target ? recode::core::format_address(*edge.external_target)
                                                               : "unresolved")
                   << " | `"
                   << edge.guard_expression << "` | " << (edge.is_back_edge ? "yes" : "no") << " |\n";
        output << "\n### Memory observations\n\n"
                  "| Access | Operation | Width | Kind | Normalized offset | Unknown effect |\n"
                  "|---:|---:|---:|---|---:|---|\n";
        for (const auto& access : graph.memory_accesses)
            output << "| " << access.id << " | " << access.operation << " | " << access.size_bytes << " bytes | "
                   << (access.is_write ? "write" : "read") << " | "
                   << (access.normalized_offset ? std::to_string(*access.normalized_offset) : "unknown") << " | "
                   << (access.has_unknown_effect ? "yes" : "no") << " |\n";
        output << "\n";
    }

    output << "## Exact value groups\n\n"
              "Exact groups contain only full-width bit identities; computed arithmetic remains a relation and does "
              "not become bit equality.\n\n| Group | Members |\n|---:|---|\n";
    const auto exact_group_indexes = sample_indexes(model.exact_value_groups.size());
    for (const auto index : exact_group_indexes) {
        const auto& group = model.exact_value_groups[index];
        output << "| " << group.id << " | ";
        const auto members = semantic_exact_value_group_members(model, group);
        for (std::size_t index = 0; index < members.size(); ++index) {
            if (index != 0U)
                output << ", ";
            output << "O" << members[index] << " (F"
                   << model.occurrences[members[index]].function_index << "/"
                   << (model.occurrences[members[index]].kind == SemanticNodeKind::operation ? "op" : "V")
                   << model.occurrences[members[index]].local_id << ")";
        }
        output << " |\n";
    }
    emit_sampling_note(model.exact_value_groups.size(), exact_group_indexes.size());
    output << "\n## Semantic quantity domains\n\n| Domain | Members | Rules |\n|---:|---|---|\n";
    const auto domain_indexes = sample_indexes(model.semantic_domains.size());
    for (const auto index : domain_indexes) {
        const auto& domain = model.semantic_domains[index];
        output << "| " << domain.id << " | ";
        const auto members = semantic_domain_members(model, domain);
        for (std::size_t index = 0; index < members.size(); ++index) {
            if (index != 0U)
                output << ", ";
            output << "O" << members[index];
        }
        output << " | ";
        const auto rules = semantic_domain_rule_kinds(model, domain);
        for (std::size_t index = 0; index < rules.size(); ++index) {
            if (index != 0U)
                output << ", ";
            output << "`" << semantic_domain_rule_name(rules[index]) << "`";
        }
        output << " |\n";
    }
    emit_sampling_note(model.semantic_domains.size(), domain_indexes.size());
    output << "\n## Recovered field observations\n\n"
              "Content interpretations are machine-use candidates attached to the field's logical value. They do not "
              "claim a source declaration; packed lane rows refer to the exact value reached by composing bit ranges "
              "through extraction and insertion operations. The physical contiguous interval remains available for "
              "existing consumers; an explicit mapping adds the logical value coordinates whenever they differ. "
              "Projected rows are contextual index views of an existing "
              "memory observation, not additional LOAD or STORE instructions.\n\n"
              "| Owner | Byte offset | Physical width | Bit mapping (value -> memory) | Index terms | Access | Content type use(s) | Guard | Strength | Projection provenance |\n"
              "|---:|---:|---:|---|---|---|---|---|---|---|\n";
    std::vector<std::uint32_t> ordered_fields(model.fields.size());
    std::iota(ordered_fields.begin(), ordered_fields.end(), 0U);
    // Stable range order lets reviewers compare one access as a readable low-to-high bit layout.
    std::ranges::stable_sort(ordered_fields, [&](std::uint32_t left_index, std::uint32_t right_index) {
        const auto left = model.fields.view(left_index);
        const auto right = model.fields.view(right_index);
        const auto left_begin = left.logical_bits ? left.logical_bits->begin_bit : 0U;
        const auto left_end = left.logical_bits ? left.logical_bits->end_bit : 0U;
        const auto right_begin = right.logical_bits ? right.logical_bits->begin_bit : 0U;
        const auto right_end = right.logical_bits ? right.logical_bits->end_bit : 0U;
        const auto left_prefix = std::tuple{left.owner_group, left.byte_offset, left.is_write,
                                            left.logical_bits.has_value(), left_begin, left_end};
        const auto right_prefix = std::tuple{right.owner_group, right.byte_offset, right.is_write,
                                             right.logical_bits.has_value(), right_begin, right_end};
        if (left_prefix != right_prefix)
            return left_prefix < right_prefix;
        const auto mapping_less = [](const auto& left_mapping, const auto& right_mapping) {
            return left_mapping < right_mapping;
        };
        if (std::ranges::lexicographical_compare(left.bit_mappings, right.bit_mappings, mapping_less))
            return true;
        if (std::ranges::lexicographical_compare(right.bit_mappings, left.bit_mappings, mapping_less))
            return false;
        return left.operation_occurrence < right.operation_occurrence;
    });
    const auto field_indexes = sample_indexes(ordered_fields.size());
    for (const auto index : field_indexes) {
        const auto field = model.fields.get(ordered_fields[index]);
        output << "| G" << field.owner_group << " | " << field.byte_offset << " | " << field.access_width_bytes
               << " bytes | ";
        if (!field.bit_mappings.empty()) {
            for (std::size_t mapping_index = 0U; mapping_index < field.bit_mappings.size(); ++mapping_index) {
                if (mapping_index != 0U)
                    output << "; ";
                const auto& mapping = field.bit_mappings[mapping_index];
                output << "value[" << mapping.value_bits.begin_bit << "," << mapping.value_bits.end_bit
                       << ") -> memory[" << mapping.memory_bits.begin_bit << ","
                       << mapping.memory_bits.end_bit << ")";
            }
        } else if (field.logical_bits)
            output << "memory[" << field.logical_bits->begin_bit << "," << field.logical_bits->end_bit << ")";
        else
            output << "whole access";
        output << " | ";
        for (std::size_t index = 0; index < field.address_terms.size(); ++index) {
            if (index != 0U)
                output << " + ";
            output << "O" << field.address_terms[index].index_occurrence << " * "
                   << field.address_terms[index].stride_bytes;
        }
        output << " | " << (field.is_write ? "write" : "read") << " | "
               << escape_markdown_table_cell(render_field_content_type_uses(model, field)) << " | `"
               << escape_markdown_table_cell(field.guard) << "` | "
               << strength_name(field.strength)
               << (field.user_hypothesis_id.empty()
                       ? ""
                       : " / client hypothesis `" + escape_markdown_table_cell(field.user_hypothesis_id) + "`")
               << " | ";
        if (field.projection_source_field && field.projection_call_occurrence &&
            field.projection_actual_occurrence && field.projection_byte_displacement) {
            output << "prior row #" << *field.projection_source_field << " / original machine field ";
            auto original_source_index = *field.projection_source_field;
            while (original_source_index < model.fields.size() &&
                   model.fields[original_source_index].projection_source_field &&
                   *model.fields[original_source_index].projection_source_field < original_source_index)
                original_source_index = *model.fields[original_source_index].projection_source_field;
            if (original_source_index < model.fields.size()) {
                const auto& original_source = model.fields[original_source_index];
                output << "#" << original_source_index << " / source guard context ";
                if (original_source.context_id == std::numeric_limits<std::uint32_t>::max())
                    output << "any";
                else
                    output << "C" << original_source.context_id;
                output << " `" << escape_markdown_table_cell(original_source.guard) << "`";
            } else {
                output << "invalid field provenance chain";
            }
            output << " via call O"
                   << model.occurrences[*field.projection_call_occurrence].local_id << " / actual O"
                   << model.occurrences[*field.projection_actual_occurrence].local_id << " / delta "
                   << *field.projection_byte_displacement;
        } else {
            output << "machine observation";
        }
        output << " |\n";
    }
    emit_sampling_note(ordered_fields.size(), field_indexes.size());
    output << "\n## Observed layout-shape candidates\n\n"
              "Shapes deduplicate identical machine-observed slot signatures for downstream analysis. Their member "
              "object groups remain distinct: matching offsets, widths, packed ranges, strides, and use categories do "
              "not prove nominal type identity, allocation identity, or a complete source declaration.\n\n"
              "| Shape | Member object views | Slots | All members free of known frontiers | Observed slots | "
              "Supporting field rows |\n"
              "|---:|---|---:|---|---|---|\n";
    const auto shape_indexes = sample_indexes(model.observed_layout_shapes.size());
    for (const auto index : shape_indexes) {
        const auto& shape = model.observed_layout_shapes[index];
        output << "| S" << shape.id << " | ";
        for (std::size_t member_index = 0U; member_index < shape.object_groups.size(); ++member_index) {
            if (member_index != 0U)
                output << ", ";
            output << "G" << shape.object_groups[member_index];
        }
        output << " | " << shape.fields.size() << " | "
               << (shape.all_member_groups_complete ? "yes" : "no") << " | ";
        for (std::size_t field_index = 0U; field_index < shape.fields.size(); ++field_index) {
            if (field_index != 0U)
                output << "<br>";
            const auto& field = shape.fields[field_index];
            const auto magnitude = field.byte_offset < 0
                                       ? static_cast<std::uint64_t>(-(field.byte_offset + 1)) + 1U
                                       : static_cast<std::uint64_t>(field.byte_offset);
            output << (field.byte_offset < 0 ? "-0x" : "+0x") << std::format("{:x}", magnitude) << "/"
                   << field.access_width_bytes << "B";
            if (!field.bit_mappings.empty()) {
                output << (field.bit_mappings.size() == 1U ? " map{" : " scatter{");
                for (std::size_t mapping_index = 0U; mapping_index < field.bit_mappings.size(); ++mapping_index) {
                    if (mapping_index != 0U)
                        output << ";";
                    const auto& mapping = field.bit_mappings[mapping_index];
                    output << "V[" << mapping.value_bits.begin_bit << "," << mapping.value_bits.end_bit
                           << ")->M[" << mapping.memory_bits.begin_bit << "," << mapping.memory_bits.end_bit
                           << ")";
                }
                output << "}";
            } else if (field.logical_bits)
                output << " memory[" << field.logical_bits->begin_bit << "," << field.logical_bits->end_bit << ")";
            if (!field.index_strides.empty()) {
                output << " strides{";
                for (std::size_t stride_index = 0U; stride_index < field.index_strides.size(); ++stride_index) {
                    if (stride_index != 0U)
                        output << ",";
                    output << field.index_strides[stride_index];
                }
                output << "}";
            }
            output << " / " << (field.read_observed ? "R" : "") << (field.write_observed ? "W" : "");
            if (!field.value_kinds.empty()) {
                output << " / ";
                for (std::size_t kind_index = 0U; kind_index < field.value_kinds.size(); ++kind_index) {
                    if (kind_index != 0U)
                        output << ", ";
                    output << semantic_type_kind_name(field.value_kinds[kind_index]);
                }
            }
        }
        output << " | ";
        for (std::size_t support_index = 0U; support_index < shape.support_field_indexes.size(); ++support_index) {
            if (support_index != 0U)
                output << ", ";
            output << "F" << shape.support_field_indexes[support_index];
        }
        output << " |\n";
    }
    if (model.observed_layout_shapes.empty())
        output << "| - | No observed-layout signatures | 0 | - | - | - |\n";
    emit_sampling_note(model.observed_layout_shapes.size(), shape_indexes.size());
    output << "\n## Object origin evidence\n\n"
              "Origins identify the machine-supported storage region for each candidate view. An absolute address "
              "does not prove the extent or source name of an aggregate; an explicit TLS space describes a "
              "per-thread template; a stack-frame origin is scoped to one function activation and is not a heap "
              "object. Unknown origins remain explicit.\n\n"
              "| Object view | Origin | Address | Function activation scope | Strength |\n"
              "|---:|---|---|---|---|\n";
    const auto object_origin_indexes = sample_indexes(model.object_groups.size());
    for (const auto index : object_origin_indexes) {
        const auto& group = model.object_groups[index];
        output << "| G" << group.id << " | ";
        if (!group.origin) {
            output << "unknown origin | - | - | unknown |\n";
            continue;
        }
        output << semantic_object_origin_kind_name(group.origin->kind) << " | ";
        if (group.origin->address) {
            output << escape_markdown_table_cell(group.origin->address->space.name()) << ":0x"
                   << std::format("{:x}", group.origin->address->offset);
        } else {
            output << "-";
        }
        output << " | ";
        if (group.origin->function_scope && *group.origin->function_scope < model.functions.size()) {
            const auto scope = *group.origin->function_scope;
            const auto& key = model.functions[scope].function;
            const auto fixture_function = std::ranges::find_if(functions, [&](const SemanticReportFunction& item) {
                return item.input.function.key == key;
            });
            output << "F" << scope;
            if (fixture_function != functions.end())
                output << " / " << escape_markdown_table_cell(fixture_function->input.function.name);
        } else {
            output << "-";
        }
        output << " | " << strength_name(group.origin->strength) << " |\n";
    }
    if (model.object_groups.empty())
        output << "| - | No candidate object views | - | - | - |\n";
    emit_sampling_note(model.object_groups.size(), object_origin_indexes.size());
    if (std::ranges::any_of(model.object_groups, &SemanticObjectGroup::stack_activation_ambiguous)) {
        output << "\n## Recursive stack activation uncertainty\n\n"
                  "A function-relative stack view in a recursive call component does not identify one runtime frame. "
                  "Its observed fields remain useful layout evidence, but equal relative offsets across accesses do "
                  "not prove exact alias or disjointness without an activation identity.\n\n"
                  "| Object view | Function scope | Observed fields | Alias certainty |\n"
                  "|---:|---|---:|---|\n";
        for (const auto index : object_origin_indexes) {
            const auto& group = model.object_groups[index];
            if (!group.stack_activation_ambiguous)
                continue;
            output << "| G" << group.id << " | ";
            if (group.origin && group.origin->function_scope &&
                *group.origin->function_scope < model.functions.size()) {
                const auto scope = *group.origin->function_scope;
                const auto& key = model.functions[scope].function;
                const auto fixture_function = std::ranges::find_if(functions, [&](const SemanticReportFunction& item) {
                    return item.input.function.key == key;
                });
                output << "F" << scope;
                if (fixture_function != functions.end())
                    output << " / " << escape_markdown_table_cell(fixture_function->input.function.name);
            } else {
                output << "unknown function";
            }
            output << " | " << group.field_indexes.size() << " | MAY / activation unresolved |\n";
        }
        emit_sampling_note(std::ranges::count_if(
                               model.object_groups, &SemanticObjectGroup::stack_activation_ambiguous),
                           std::ranges::count_if(object_origin_indexes, [&](std::size_t index) {
                               return model.object_groups[index].stack_activation_ambiguous;
                           }));
    }
    output << "\n## Current memory state at access points\n\n"
              "Each row describes bytes immediately before the selected field access. Branch predicates in the context "
              "column retain historical reachability; the reaching STORE alternatives separately identify the "
              "memory epoch and value currently present. A complete row means every modeled path is accounted for "
              "by its listed alternatives or by a proved common constant; each alternative preserves its own "
              "provenance and route.\n\n"
              "| Owner | State range | Before access | Current state | Reaching STORE epoch | Context | Complete |\n"
              "|---:|---|---|---|---|---|---|\n";
    const auto memory_state_indexes = sample_indexes(model.memory_state_facts.size());
    for (const auto index : memory_state_indexes) {
        const auto& fact = model.memory_state_facts[index];
        output << "| G" << fact.owner_group << " | +0x" << std::format("{:x}", fact.byte_offset)
               << " / " << fact.access_width_bytes << " bytes | `"
               << escape_markdown_table_cell(semantic_occurrence_label(
                      model, functions, fact.access_operation_occurrence))
               << "` | ";
        const bool has_one_common_constant = !fact.alternatives.empty() &&
            fact.alternatives.front().constant_value &&
            std::ranges::all_of(fact.alternatives, [&](const SemanticMemoryStateAlternative& alternative) {
                return alternative.constant_value == fact.alternatives.front().constant_value;
            });
        if (fact.complete && fact.strength == SemanticEvidenceStrength::must && has_one_common_constant) {
            output << "must value `0x" << std::format("{:x}", *fact.alternatives.front().constant_value) << "`";
        } else {
            // A complete must fact can still have distinct guarded values; its alternatives below carry the exact
            // values, so the summary must not silently select the first branch as the joined result.
            output << (fact.complete ? "complete alternatives" : "partial alternatives");
        }
        output << " | ";
        for (std::size_t alternative_index = 0; alternative_index < fact.alternatives.size(); ++alternative_index) {
            if (alternative_index != 0U)
                output << "<br>";
            const auto& alternative = fact.alternatives[alternative_index];
            for (std::size_t source_index = 0U; source_index < alternative.sources.size(); ++source_index) {
                if (source_index != 0U)
                    output << "<br>";
                const auto& source = alternative.sources[source_index];
                output << "`" << escape_markdown_table_cell(semantic_occurrence_label(
                                   model, functions, source.source_operation_occurrence))
                       << "` = `" << escape_markdown_table_cell(semantic_occurrence_label(
                                       model, functions, source.value_occurrence)) << "`";
                if (!source.context_ids.empty()) {
                    output << " / contexts ";
                    for (std::size_t context_index = 0U; context_index < source.context_ids.size(); ++context_index) {
                        if (context_index != 0U)
                            output << ", ";
                        output << "C" << source.context_ids[context_index];
                    }
                }
                if (!fact.logical_bits && fact.bit_mappings.empty() && !source.source_bit_mappings.empty()) {
                    output << " / ";
                    for (std::size_t mapping_index = 0U;
                         mapping_index < source.source_bit_mappings.size(); ++mapping_index) {
                        if (mapping_index != 0U)
                            output << ", ";
                        const auto& mapping = source.source_bit_mappings[mapping_index];
                        output << "source bits [" << mapping.source_value_bits.begin_bit << ","
                               << mapping.source_value_bits.end_bit << ") &rarr; memory bits ["
                               << mapping.memory_bits.begin_bit << "," << mapping.memory_bits.end_bit << ")";
                    }
                }
            }
            if (alternative.constant_value)
                output << " (`0x" << std::format("{:x}", *alternative.constant_value) << "`)";
            output << " / " << strength_name(alternative.strength) << " / guard `"
                   << escape_markdown_table_cell(alternative.guard) << "`";
        }
        output << " | ";
        if (fact.context_id < model.contexts.size())
            output << "C" << fact.context_id << " / `"
                   << escape_markdown_table_cell(model.contexts[fact.context_id].predicate) << "`";
        else
            output << "-";
        output << " | " << (fact.complete ? "yes" : "no") << " |\n";
    }
    if (model.memory_state_facts.empty())
        output << "| - | No exact current-state fact was established | - | - | - | - | - |\n";
    emit_sampling_note(model.memory_state_facts.size(), memory_state_indexes.size());
    const bool has_packed_memory_state = std::ranges::any_of(
        model.memory_state_facts, [](const SemanticMemoryStateFact& fact) {
            return fact.logical_bits.has_value() || !fact.bit_mappings.empty();
        });
    if (has_packed_memory_state) {
        output << "\n## Packed current-memory bit routes\n\n"
                  "Each source row intersects selected field bits with that STORE's exact value-to-memory bit maps. "
                  "The STORE operand may itself be a computed read-modify-write result; this table identifies only "
                  "which bits that operand supplies to memory and does not relabel its producer as a copy. A complete "
                  "alternative can contain several source rows that jointly cover one memory container.\n\n"
                  "| Object byte offset | Selected field mapping | Access | Reaching STORE | Stored value | "
                  "STORE value bits to container bits | Guard | Complete |\n"
                  "|---:|---|---|---|---|---|---|---|\n";
        for (const auto& fact : model.memory_state_facts) {
            if (!fact.logical_bits && fact.bit_mappings.empty())
                continue;
            std::string selected_mapping;
            if (fact.logical_bits)
                selected_mapping = "container [" + std::to_string(fact.logical_bits->begin_bit) + "," +
                                   std::to_string(fact.logical_bits->end_bit) + ")";
            for (const auto& mapping : fact.bit_mappings) {
                if (!selected_mapping.empty())
                    selected_mapping += "<br>";
                selected_mapping += "value [" + std::to_string(mapping.value_bits.begin_bit) + "," +
                                    std::to_string(mapping.value_bits.end_bit) + ") &rarr; memory [" +
                                    std::to_string(mapping.memory_bits.begin_bit) + "," +
                                    std::to_string(mapping.memory_bits.end_bit) + ")";
            }
            for (const auto& alternative : fact.alternatives) {
                for (const auto& source : alternative.sources) {
                    output << "| +0x" << std::format("{:x}", fact.byte_offset) << " / "
                           << fact.access_width_bytes << " bytes | " << selected_mapping << " | `"
                           << escape_markdown_table_cell(semantic_occurrence_label(
                                  model, functions, fact.access_operation_occurrence))
                           << "` | `"
                           << escape_markdown_table_cell(semantic_occurrence_label(
                                  model, functions, source.source_operation_occurrence))
                           << "` | `"
                           << escape_markdown_table_cell(semantic_occurrence_label(
                                  model, functions, source.value_occurrence))
                           << "` | ";
                    if (source.source_bit_mappings.empty()) {
                        output << "unresolved";
                    } else {
                        for (std::size_t map_index = 0U;
                             map_index < source.source_bit_mappings.size(); ++map_index) {
                            if (map_index != 0U)
                                output << "<br>";
                            const auto& mapping = source.source_bit_mappings[map_index];
                            output << "value [" << mapping.source_value_bits.begin_bit << ","
                                   << mapping.source_value_bits.end_bit << ") &rarr; container ["
                                   << mapping.memory_bits.begin_bit << "," << mapping.memory_bits.end_bit << ")";
                        }
                    }
                    output << " | `" << escape_markdown_table_cell(alternative.guard) << "` | "
                           << (fact.complete ? "yes" : "no") << " |\n";
                }
            }
        }
    }
    const bool has_memory_invocation_routes = std::ranges::any_of(
        model.memory_state_facts, [](const SemanticMemoryStateFact& fact) {
            return std::ranges::any_of(fact.alternatives, [](const SemanticMemoryStateAlternative& alternative) {
                return !alternative.invocation_routes.empty();
            });
        });
    if (has_memory_invocation_routes) {
        output << "\n## Interprocedural current-memory routes\n\n"
                  "Each route starts at the field access and follows exact call-argument/address substitutions toward the "
                  "STORE that established the current bytes. Caller guards remain attached to their own call "
                  "hops. The caller-context column exposes the local CFG predicates and edge evidence for that call "
                  "operation; follow its C# in the Typed guard atoms table below. A guard-field proof links a typed "
                  "predicate operand to a caller field only when the field owner's caller-side root has storage equal "
                  "to the route's exact caller memory base. A materialized full-width ABI argument row is optional "
                  "corroboration, because transit-only routes can retain the exact base substitution without such a "
                  "row. Resolver value history remains in "
                  "the adjacent guard cell. It stays distinct from the "
                  "callee STORE and later access contexts. An incomplete row is a "
                  "retained frontier, not an unconditional binding.\n\n"
                  "| Access | Reaching STORE | Call hop | Invocation guard | Typed caller CFG context | Guard field-to-object proof | "
                  "Memory binding evidence | Hop complete | Route complete |\n"
                  "|---|---|---|---|---|---|---|---|---|\n";
        // Use raw ABI storage coordinates so transit-only argument ports remain understandable without SSA nodes.
        const auto storage_binding_label = [](const recode::core::StorageLocation& storage) {
            return storage.space.name() + ":0x" + std::format("{:x}", storage.offset) + ":" +
                   std::to_string(storage.size);
        };
        const auto memory_source_labels = [&](const SemanticMemoryStateAlternative& alternative) {
            std::string labels;
            for (std::size_t source_index = 0U; source_index < alternative.sources.size(); ++source_index) {
                if (source_index != 0U)
                    labels += "<br>";
                labels += semantic_occurrence_label(
                    model, functions, alternative.sources[source_index].source_operation_occurrence);
            }
            return labels.empty() ? std::string{"unresolved source"} : labels;
        };
        for (const auto& fact : model.memory_state_facts) {
            for (const auto& alternative : fact.alternatives) {
                for (const auto& route : alternative.invocation_routes) {
                    output << "| `"
                           << escape_markdown_table_cell(semantic_occurrence_label(
                                  model, functions, fact.access_operation_occurrence))
                           << "` | `"
                           << escape_markdown_table_cell(memory_source_labels(alternative))
                           << "` | `";
                    if (route.call_occurrence)
                        output << escape_markdown_table_cell(semantic_occurrence_label(
                            model, functions, *route.call_occurrence));
                    else
                        output << "unmapped callsite";
                    output << "` | `" << escape_markdown_table_cell(route.guard) << "` | ";
                    if (route.caller_context_id && *route.caller_context_id < model.contexts.size())
                        output << "C" << *route.caller_context_id << " / `"
                               << escape_markdown_table_cell(
                                      model.contexts[*route.caller_context_id].predicate) << "`";
                    else
                        output << "unresolved";
                    output << " | ";
                    if (route.caller_guard_field_bindings.empty()) {
                        output << "-";
                    } else {
                        for (std::size_t binding_index = 0U;
                             binding_index < route.caller_guard_field_bindings.size(); ++binding_index) {
                            if (binding_index != 0U)
                                output << "<br>";
                            const auto& binding = route.caller_guard_field_bindings[binding_index];
                            if (binding.field_observation_index >= model.fields.size()) {
                                output << "invalid field proof";
                                continue;
                            }
                            const auto& field = model.fields[binding.field_observation_index];
                            output << "A" << binding.guard_alternative_index << ".P" << binding.predicate_index
                                   << (binding.is_left_operand ? " left" : " right") << ": G" << field.owner_group
                                   << " +0x" << std::format("{:x}", field.byte_offset) << "/"
                                   << field.access_width_bytes << "B via object root O"
                                   << binding.object_base_root_occurrence;
                            if (binding.object_argument_relation_index)
                                output << " / argument relation R" << *binding.object_argument_relation_index;
                        }
                    }
                    output << " | ";
                    bool emitted_binding = false;
                    if (route.caller_memory_base && route.callee_memory_base) {
                        output << "memory base `"
                               << escape_markdown_table_cell(storage_binding_label(*route.caller_memory_base))
                               << "` + " << (route.caller_memory_offset
                                                  ? std::format("{:+#x}", *route.caller_memory_offset) : "unknown")
                               << " &rarr; `"
                               << escape_markdown_table_cell(storage_binding_label(*route.callee_memory_base))
                               << "` + " << (route.callee_memory_offset
                                                  ? std::format("{:+#x}", *route.callee_memory_offset) : "unknown")
                               << " (same exact address)";
                        emitted_binding = true;
                    }
                    for (const auto relation_index : route.argument_relation_indexes) {
                        if (emitted_binding)
                            output << "<br>";
                        if (relation_index >= model.relations.size()) {
                            output << "invalid relation index";
                            emitted_binding = true;
                            continue;
                        }
                        const auto& relation = model.relations[relation_index];
                        output << "R" << relation_index << ": `"
                               << escape_markdown_table_cell(semantic_occurrence_label(
                                      model, functions, relation.source_occurrence))
                               << "` &rarr; `"
                               << escape_markdown_table_cell(semantic_occurrence_label(
                                      model, functions, relation.destination_occurrence))
                               << "` / " << strength_name(relation.strength);
                        emitted_binding = true;
                    }
                    if (!emitted_binding) {
                        if (route.binding_complete &&
                            !(route.caller_memory_base && route.callee_memory_base) &&
                            route.argument_relation_indexes.empty())
                            output << "not required: exact leaf callee has no memory writes";
                        else
                            output << "no exact call-argument binding";
                    }
                    output << " | " << (route.binding_complete ? "yes" : "no") << " | "
                           << (alternative.invocation_routes_complete ? "yes" : "no") << " |\n";
                }
            }
        }
    }
    output << "\n## Type-use evidence\n\n"
              "Each row records a machine-supported interpretation constraint. Lower alternatives follow value "
              "transfers; upper requirements flow backward to producers. Legacy rows retain their historical "
              "symmetric interpretation. Pointer rows constrain the address value; a pointee capability names an "
              "observed read or write and its absence does not prove the opposite capability is forbidden. "
              "Context and provenance keep conditional or interprocedural uses separate.\n\n"
              "| Subject occurrence | Use | Width | Bound | Pointee capability | Strength | Context | Provenance occurrence |\n"
              "|---|---|---:|---|---|---|---|---|\n";
    const auto type_evidence_indexes = sample_indexes(model.type_evidence.size());
    for (const auto index : type_evidence_indexes) {
        const auto& evidence = model.type_evidence[index];
        output << "| `"
               << escape_markdown_table_cell(
                      semantic_occurrence_label(model, functions, evidence.subject_occurrence))
               << "` | "
               << semantic_type_kind_name(evidence.kind) << " | "
               << (evidence.bit_width == 0U ? "unspecified" : std::to_string(evidence.bit_width) + " bits")
               << " | " << semantic_type_bound_name(evidence.bound_kind)
               << " | " << semantic_pointer_capability_name(evidence.pointer_capability)
               << " | " << strength_name(evidence.strength) << " | ";
        if (evidence.context_id < model.contexts.size())
            output << "C" << evidence.context_id << " / `"
                   << escape_markdown_table_cell(model.contexts[evidence.context_id].predicate) << "`";
        else
            output << "-";
        output << " | `"
               << escape_markdown_table_cell(
                      semantic_occurrence_label(model, functions, evidence.provenance_occurrence))
               << "` |\n";
    }
    if (model.type_evidence.empty())
        output << "| - | No typed machine-use evidence | - | - | - | unknown | - | - |\n";
    emit_sampling_note(model.type_evidence.size(), type_evidence_indexes.size());
    // Index incoming calls once so long projection chains do not rescan the whole relation table for each view.
    std::map<std::uint32_t, std::vector<std::uint32_t>> incoming_call_relation_indexes;
    for (std::uint32_t relation_index = 0U; relation_index < model.relations.size(); ++relation_index) {
        const auto& relation = model.relations[relation_index];
        if ((relation.kind == SemanticRelationKind::call_argument ||
             relation.kind == SemanticRelationKind::call_return) &&
            relation.destination_occurrence < model.occurrences.size() &&
            relation.context_id < model.contexts.size())
            incoming_call_relation_indexes[relation.destination_occurrence].push_back(relation_index);
    }
    std::map<std::tuple<std::uint32_t, std::uint32_t, std::uint32_t>, std::uint32_t>
        projected_field_by_parent_call_context;
    for (std::uint32_t field_index = 0U; field_index < model.fields.size(); ++field_index) {
        const auto& field = model.fields[field_index];
        if (field.projection_source_field && field.projection_call_occurrence &&
            *field.projection_source_field < field_index)
            projected_field_by_parent_call_context.try_emplace(
                {*field.projection_source_field, *field.projection_call_occurrence, field.context_id}, field_index);
    }
    std::vector<std::pair<std::uint32_t, std::uint32_t>> contextual_field_bindings;
    for (std::uint32_t field_index = 0U; field_index < model.fields.size(); ++field_index) {
        const auto& field = model.fields[field_index];
        if (field.owner_group >= model.object_groups.size())
            continue;
        const auto& owner = model.object_groups[field.owner_group];
        for (const auto root_occurrence : owner.root_occurrences) {
            const auto incoming = incoming_call_relation_indexes.find(root_occurrence);
            if (incoming == incoming_call_relation_indexes.end())
                continue;
            for (const auto relation_index : incoming->second)
                contextual_field_bindings.emplace_back(field_index, relation_index);
        }
    }
    std::ranges::sort(contextual_field_bindings);
    contextual_field_bindings.erase(
        std::unique(contextual_field_bindings.begin(), contextual_field_bindings.end()),
        contextual_field_bindings.end());
    if (!contextual_field_bindings.empty()) {
        // Keep each invocation boundary visible beside its optional rebased view; a transitive view names both the
        // immediate prior row and the original machine operation instead of implying that each hop is a new access.
        output << "\n## Invocation-context field views\n\n"
                  "Each exact constant or normalized affine receiver route, including zero adjustment, can expose a caller-relative "
                  "view of a callee field. A view may continue through several call boundaries; each row represents "
                  "one callsite, retains its immediate source row, and ultimately points to the same original machine "
                  "operation. Caller invocation context and the original field guard are printed separately because "
                  "their predicates belong to different function scopes. Projected certainty never exceeds either "
                  "supporting route. Affine rows retain each symbolic index occurrence and byte stride; they describe "
                  "coordinates and never imply exact-copy or same-object identity. Opaque or ambiguous receiver routes "
                  "remain unprojected.\n\n"
                  "| Source field row and object view | Caller field row and view | Call binding | Invocation context |\n"
                  "|---|---|---|---|\n";
        const auto function_name = [&](std::uint32_t function_index) {
            if (function_index >= model.functions.size())
                return std::string{"unknown function"};
            const auto input = std::ranges::find_if(functions, [&](const SemanticReportFunction& candidate) {
                return candidate.input.function.key == model.functions[function_index].function;
            });
            return input == functions.end() ? std::string{"function F"} + std::to_string(function_index)
                                            : input->input.function.name;
        };
        const auto binding_indexes = sample_indexes(contextual_field_bindings.size());
        for (const auto binding_index : binding_indexes) {
            const auto& [field_index, relation_index] = contextual_field_bindings[binding_index];
            const auto& field = model.fields[field_index];
            const auto& relation = model.relations[relation_index];
            const auto& operation = model.occurrences[field.operation_occurrence];
            const auto& source = model.occurrences[relation.source_occurrence];
            const auto& destination = model.occurrences[relation.destination_occurrence];
            const auto& context = model.contexts[relation.context_id];
            const auto signed_offset_text = [](std::int64_t offset) {
                const auto magnitude = offset < 0
                                           ? static_cast<std::uint64_t>(-(offset + 1)) + 1U
                                           : static_cast<std::uint64_t>(offset);
                return (offset < 0 ? std::string{"-0x"} : std::string{"+0x"}) +
                       std::format("{:x}", magnitude);
            };
            const auto affine_terms_text = [&](const SemanticFieldObservation& observation) {
                if (observation.address_terms.empty())
                    return std::string{"constant address"};
                std::string result{"index terms: "};
                for (std::size_t term_index = 0U; term_index < observation.address_terms.size(); ++term_index) {
                    if (term_index != 0U)
                        result += " + ";
                    const auto& term = observation.address_terms[term_index];
                    // A semantic occurrence alone is hard to interpret in a report; resolve its local value storage
                    // through the exact report graph so readers see an ABI name such as RDX beside the model handle.
                    std::string index_label = semantic_occurrence_label(model, functions, term.index_occurrence);
                    if (term.index_occurrence < model.occurrences.size()) {
                        const auto& index_occurrence = model.occurrences[term.index_occurrence];
                        if (index_occurrence.kind == SemanticNodeKind::value &&
                            index_occurrence.function_index < model.functions.size()) {
                            const auto& key = model.functions[index_occurrence.function_index].function;
                            const auto graph_function = std::ranges::find_if(functions, [&](const auto& candidate) {
                                return candidate.input.function.key == key;
                            });
                            if (graph_function != functions.end() && graph_function->graph) {
                                const auto index_value = std::ranges::find(
                                    graph_function->graph->values, index_occurrence.local_id, &GlobalDfgValue::id);
                                if (index_value != graph_function->graph->values.end() && index_value->storage) {
                                    static const auto register_names =
                                        recode::services::global_dfg::tests::microsoft_x64_report_register_names();
                                    index_label = recode::services::global_dfg::report::read_storage_text(
                                                      *index_value->storage, register_names) +
                                                  " (" + index_label + ")";
                                }
                            }
                        }
                    }
                    result += index_label + " * " + signed_offset_text(term.stride_bytes) + " bytes";
                }
                return result;
            };
            const auto projected_field = relation.boundary_occurrence
                ? projected_field_by_parent_call_context.find(
                      {field_index, *relation.boundary_occurrence, relation.context_id})
                : projected_field_by_parent_call_context.end();
            std::string caller_view{"—"};
            if (projected_field != projected_field_by_parent_call_context.end() &&
                projected_field->second < model.fields.size() &&
                model.fields[projected_field->second].owner_group < model.object_groups.size()) {
                const auto& projected = model.fields[projected_field->second];
                const auto& caller_owner = model.object_groups[projected.owner_group];
                const auto caller_function = caller_owner.root_occurrences.empty()
                    ? source.function_index
                    : model.occurrences[caller_owner.root_occurrences.front()].function_index;
                const auto displacement = projected.projection_byte_displacement
                    ? signed_offset_text(*projected.projection_byte_displacement)
                    : std::string{"unknown"};
                caller_view = "field #" + std::to_string(projected_field->second) + " / " +
                              function_name(caller_function) + " / G" +
                              std::to_string(projected.owner_group) + " " +
                              signed_offset_text(projected.byte_offset) + " / " +
                              std::to_string(projected.access_width_bytes) + " bytes (delta " +
                              displacement + ", " +
                              std::string{strength_name(projected.strength)} + "; " +
                              affine_terms_text(projected) + ")";
            }
            output << "| field #" << field_index << " / ";
            if (field.projection_source_field)
                output << "immediate parent #" << *field.projection_source_field << " / ";
            else
                output << "local observation / ";
            output << function_name(destination.function_index) << " / G" << field.owner_group << " "
                   << signed_offset_text(field.byte_offset) << " / " << field.access_width_bytes
                   << " bytes / operation " << function_name(operation.function_index) << " O" << operation.local_id
                   << " / " << affine_terms_text(field) << " / original guard ";
            auto original_source_index = field_index;
            while (original_source_index < model.fields.size() &&
                   model.fields[original_source_index].projection_source_field &&
                   *model.fields[original_source_index].projection_source_field < original_source_index)
                original_source_index = *model.fields[original_source_index].projection_source_field;
            if (original_source_index < model.fields.size()) {
                const auto& original_source = model.fields[original_source_index];
                if (original_source.context_id == std::numeric_limits<std::uint32_t>::max())
                    output << "any";
                else
                    output << "C" << original_source.context_id;
                output << " `" << escape_markdown_table_cell(original_source.guard) << "`";
            } else {
                output << "unknown";
            }
            output << " | " << caller_view << " | "
                   << function_name(source.function_index) << " O"
                   << source.local_id << " -> " << function_name(destination.function_index) << " O"
                   << destination.local_id << " | C" << context.id << " / "
                   << function_name(context.function_index) << " / `" << context.predicate << "` |\n";
        }
        emit_sampling_note(contextual_field_bindings.size(), binding_indexes.size());
    }
    output << "\n## Typed guard atoms\n\n"
              "Path rows are disjunctive alternatives and atoms inside one path are conjunctive. Atoms retain value "
              "occurrences and exact local CFG edges; an incomplete path is not a proof of exhaustive whole-program "
              "type alternatives.\n\n"
              "| Context | Path | Path complete | Function scope | Subject | Alternative group | CFG edge | Predicate | "
              "Left value (bits) | Right value (bits) | Compare op | Certainty |\n"
              "|---:|---:|---|---:|---:|---:|---:|---|---|---|---:|---|\n";
    std::size_t typed_guard_count = 0U;
    const auto context_indexes = sample_indexes(model.contexts.size());
    for (const auto context_index : context_indexes) {
        const auto& context = model.contexts[context_index];
        const auto emit_predicate = [&](const SemanticGuardPredicate& predicate,
                                        std::string_view path, std::string_view path_complete) {
            ++typed_guard_count;
            output << "| C" << context.id << " | " << path << " | " << path_complete << " | F";
            if (context.function_index == std::numeric_limits<std::uint32_t>::max())
                output << "?";
            else
                output << context.function_index;
            output << " | ";
            if (context.subject_occurrence)
                output << "O" << *context.subject_occurrence;
            else
                output << "-";
            output << " | B" << predicate.alternative_group << " | e" << predicate.controlling_edge << " | `"
                   << predicate_name(predicate.predicate) << "` | O" << predicate.left_occurrence << " ("
                   << predicate.left_width_bits << ")";
            if (predicate.left_operand_mask)
                output << " & 0x" << std::format("{:x}", *predicate.left_operand_mask);
            output << " | ";
            if (predicate.right_occurrence)
                output << "O" << *predicate.right_occurrence << " (" << predicate.right_width_bits << ")";
            else
                output << "-";
            if (predicate.right_operand_mask)
                output << " & 0x" << std::format("{:x}", *predicate.right_operand_mask);
            output << " | ";
            if (predicate.comparison_operation_occurrence)
                output << "O" << *predicate.comparison_operation_occurrence;
            else
                output << "-";
            output << " | " << strength_name(predicate.strength) << " |\n";
        };
        const auto emit_empty_path = [&](std::string_view path, std::string_view path_complete) {
            ++typed_guard_count;
            output << "| C" << context.id << " | " << path << " | " << path_complete << " | F";
            if (context.function_index == std::numeric_limits<std::uint32_t>::max())
                output << "?";
            else
                output << context.function_index;
            output << " | ";
            if (context.subject_occurrence)
                output << "O" << *context.subject_occurrence;
            else
                output << "-";
            output << " | - | - | No typed atoms | - | - | - | - |\n";
        };
        if (!context.guard_alternatives.empty()) {
            for (std::size_t route_index = 0U; route_index < context.guard_alternatives.size(); ++route_index) {
                const auto& route = context.guard_alternatives[route_index];
                const auto path = std::to_string(route_index);
                const auto complete = route.complete ? "yes" : "partial";
                if (route.predicates.empty() && (!route.complete || context.predicate != "true"))
                    emit_empty_path(path, complete);
                for (const auto& predicate : route.predicates)
                    emit_predicate(predicate, path, complete);
            }
        } else {
            // Older durable schemas retain only a flattened atom list, so do not invent path grouping on reload.
            for (const auto& predicate : context.typed_predicates)
                emit_predicate(predicate, "-", "legacy");
        }
    }
    if (typed_guard_count == 0U)
        output << "| - | - | - | - | - | - | - | No typed edge atoms | - | - | - | unknown |\n";
    emit_sampling_note(model.contexts.size(), context_indexes.size());
    output << "\n## Context-qualified relation graph\n\n"
              "Relation direction follows source-to-dependent data flow. Exact ranges remain in source-to-destination "
              "coordinates; computed transforms are never shown as copies. Solid edges represent must-exact bit or "
              "constant-address or byte-relative view mappings, while dashed edges represent computed or less certain "
              "relations. Range labels use begin..end shorthand for half-open bit intervals.\n\n";
    /// Shows exact pointer arithmetic on its relation edge while leaving type and allocation conclusions open.
    const auto render_byte_displacement = [](std::optional<std::int64_t> displacement) {
        if (!displacement)
            return std::string{};
        return std::string{" / delta "} + (*displacement >= 0 ? "+" : "") +
               std::to_string(*displacement) + " bytes";
    };
    /// Names the machine boundary so parallel observations of one value pair remain distinguishable in the graph.
    const auto render_relation_boundary = [](std::optional<std::uint32_t> boundary) {
        return boundary ? std::string{"O"} + std::to_string(*boundary) : std::string{"none"};
    };
    std::set<std::uint32_t> relation_nodes;
    const auto relation_indexes = sample_indexes(model.relations.size());
    if (relation_indexes.size() < model.relations.size())
        output << "The diagram and following table show " << relation_indexes.size() << " evenly sampled relations "
               << "out of " << model.relations.size() << "; all relations remain included in the manifest counts "
               << "and assertions.\n\n";
    output << "```mermaid\nflowchart LR\n";
    for (const auto index : relation_indexes) {
        const auto& relation = model.relations[index];
        relation_nodes.insert(relation.source_occurrence);
        relation_nodes.insert(relation.destination_occurrence);
    }
    for (const auto occurrence : relation_nodes) {
        const auto& item = model.occurrences[occurrence];
        output << "  O" << occurrence << "[\"F" << item.function_index << " / "
               << (item.kind == SemanticNodeKind::operation ? "op" : "V") << item.local_id << "\"]\n";
    }
    for (const auto index : relation_indexes) {
        const auto& relation = model.relations[index];
        output << "  O" << relation.source_occurrence
               << ((relation.kind == SemanticRelationKind::exact_bits &&
                    relation.strength == SemanticEvidenceStrength::must) ||
                           ((relation.kind == SemanticRelationKind::address_expression ||
                             relation.kind == SemanticRelationKind::subobject) &&
                            relation.byte_displacement.has_value() &&
                            relation.strength == SemanticEvidenceStrength::must)
                       ? " -->|" : " -.->|")
               << relation_name(relation.kind) << render_byte_displacement(relation.byte_displacement)
               << " / " << transformation_name(relation.transformation)
               << " / " << render_mermaid_bits(relation.source_bits) << " to "
               << render_mermaid_bits(relation.destination_bits) << " / c" << render_context_id(relation.context_id)
               << " / boundary " << render_relation_boundary(relation.boundary_occurrence)
               << "| O"
               << relation.destination_occurrence << "\n";
    }
    const bool has_environment_contract = std::ranges::any_of(relation_indexes, [&](std::size_t index) {
        return !model.relations[index].environment_contract_id.empty();
    });
    output << "```\n\n| Relation | Transformation | From | Source bits | To | Destination bits | Context | Guard | Strength | Boundary";
    if (has_environment_contract)
        output << " | Environment contract";
    output << " |\n|---|---|---:|---|---:|---|---:|---|---|---:|";
    if (has_environment_contract)
        output << "---|";
    output << "\n";
    for (const auto index : relation_indexes) {
        const auto& relation = model.relations[index];
        output << "| " << relation_name(relation.kind)
               << render_byte_displacement(relation.byte_displacement) << " | "
               << transformation_name(relation.transformation) << " | O" << relation.source_occurrence
               << " | " << render_bits(relation.source_bits) << " | O" << relation.destination_occurrence
               << " | " << render_bits(relation.destination_bits) << " | "
               << render_context_id(relation.context_id) << " | `"
               << relation.guard << "` | " << strength_name(relation.strength)
               << (relation.user_hypothesis_id.empty()
                       ? ""
                       : " / client hypothesis `" + escape_markdown_table_cell(relation.user_hypothesis_id) + "`")
               << " | "
               << (relation.boundary_occurrence ? std::to_string(*relation.boundary_occurrence) : "-");
        if (has_environment_contract)
            output << " | " << (relation.environment_contract_id.empty()
                                     ? "-"
                                     : "`" + escape_markdown_table_cell(relation.environment_contract_id) + "`");
        output << " |\n";
    }

    output << "\n## Independent machine oracle\n\n### MUST\n\n";
    if (must.empty())
        output << "- No positive assertion supplied.\n";
    for (const auto& row : must)
        output << "- " << row << "\n";
    output << "\n### MAY\n\n";
    if (may.empty())
        output << "- No candidate projection expected.\n";
    for (const auto& row : may)
        output << "- " << row << "\n";
    output << "\n### MUST NOT\n\n";
    if (must_not.empty())
        output << "- No negative assertion supplied.\n";
    for (const auto& row : must_not)
        output << "- " << row << "\n";
    output << "\n## Unresolved frontiers\n\n";
    if (model.frontiers.empty())
        output << "No unresolved frontiers were returned.\n";
    else {
        // Resolve durable occurrence handles back to the machine function and node kind so a frontier is actionable.
        const auto render_frontier_source = [&](std::uint32_t occurrence_index) {
            if (occurrence_index >= model.occurrences.size())
                return std::string{"occurrence#"} + std::to_string(occurrence_index);
            const auto& occurrence = model.occurrences[occurrence_index];
            if (occurrence.function_index >= model.functions.size())
                return std::string{"occurrence#"} + std::to_string(occurrence_index);
            const auto& manifest = model.functions[occurrence.function_index];
            const auto source_function = std::ranges::find_if(functions, [&](const SemanticReportFunction& candidate) {
                return candidate.input.function.key == manifest.function;
            });
            const auto function_name = source_function == functions.end()
                                           ? "function#" + std::to_string(occurrence.function_index)
                                           : source_function->input.function.name;
            const auto node_prefix = occurrence.kind == SemanticNodeKind::operation
                                         ? "O"
                                         : occurrence.kind == SemanticNodeKind::value ? "V" : "M";
            return function_name + "/" + node_prefix + std::to_string(occurrence.local_id);
        };
        const auto frontier_indexes = sample_indexes(model.frontiers.size());
        for (const auto index : frontier_indexes) {
            const auto& frontier = model.frontiers[index];
            output << "- **" << frontier.reason << "**"
                   << (frontier.occurrence ? " at `" + render_frontier_source(*frontier.occurrence) + "`" : "")
                   << (frontier.object_group ? " / G" + std::to_string(*frontier.object_group) : "")
                   << (frontier.context_id != std::numeric_limits<std::uint32_t>::max()
                           ? " / context C" + std::to_string(frontier.context_id)
                           : "")
                   << (frontier.bit_range ? " / bits " + render_bits(frontier.bit_range) : "")
                   << ": " << frontier.explanation << "\n";
        }
        emit_sampling_note(model.frontiers.size(), frontier_indexes.size());
    }
    return output.str();
}

/// Writes and compares the applied-model report and the established raw Global DFG report for one fixture.
/// @param global_dfg Service used to derive the graphs and render cross-function traversal evidence.
/// @param report_name Stable basename shared by the two report artifacts.
/// @param description Behavior asserted by the fixture independent of its source sketch.
/// @param functions Machine inputs and their exact immutable graph revisions.
/// @param model Published value-only semantic model under review.
/// @param must Positive machine-truth expectations.
/// @param may Conservative candidate expectations.
/// @param must_not False claims forbidden by this fixture.
/// @param value_flow_origins Transparent bit-range origins to include in the raw DFG report.
/// @param traversal_origins Explicit raw graph slice roots; empty selects a deterministic fixture root.
/// @param dfg_observations Bounded raw Global DFG query outcomes to explain in the report.
/// @param semantic_report_row_limit Maximum detail rows per semantic section; oversized sections are sampled.
/// @param value_flow_policy Optional dependency switches for the paired transparent traversal diagrams.
/// @param trim_global_report_terminal_blank_line Removes one renderer-added final blank line from the raw DFG report.
/// @param additional_semantic_markdown Optional reviewed semantic-model section appended after the standard report.
/// @return No value; records report I/O or complete-text snapshot differences in the active GoogleTest case.
export void verify_semantic_reports(
    const recode::core::contracts::IGlobalDataFlowService& global_dfg, std::string report_name,
    std::string description, const std::vector<SemanticReportFunction>& functions,
    const ProgramSemanticModel& model, std::vector<std::string> must,
    std::vector<std::string> may, std::vector<std::string> must_not,
    std::vector<GlobalDfgValueFlowOrigin> value_flow_origins = {},
    std::vector<GlobalDfgSliceOrigin> traversal_origins = {},
    std::vector<std::string> dfg_observations = {},
    std::size_t semantic_report_row_limit = std::numeric_limits<std::size_t>::max(),
    GlobalDfgValueFlowPolicy value_flow_policy = {}, bool trim_global_report_terminal_blank_line = false,
    std::string additional_semantic_markdown = {}) {
    std::vector<recode::services::global_dfg::report::GlobalDfgReportFunction> dfg_functions;
    std::vector<recode::services::global_dfg::report::GlobalDfgCallInputReportObservation> call_input_observations;
    dfg_functions.reserve(functions.size());
    const auto known_register_names =
        recode::services::global_dfg::tests::microsoft_x64_report_register_names();
    auto analysis_target_overlay = std::make_shared<GlobalDfgQueryAnalysisTargetOverlay>();
    analysis_target_overlay->session_identity = model.model_id;
    analysis_target_overlay->source_target_snapshot_version = model.target_snapshot_version;
    analysis_target_overlay->epoch = 1U;
    for (const auto& function : functions) {
        dfg_functions.push_back({function.input, function.graph, known_register_names, function.source_oracle,
                                 function.machine_data_regions, function.machine_data_relocations});
    }
    // Reconstruct the report's immutable session view from the persisted target facts so its call graph and
    // traversal diagrams explain the same candidate edges that the semantic model records.
    for (const auto& target_fact : model.indirect_call_targets) {
        ASSERT_LT(target_fact.call_occurrence, model.occurrences.size());
        const auto& occurrence = model.occurrences[target_fact.call_occurrence];
        ASSERT_EQ(occurrence.kind, SemanticNodeKind::operation);
        ASSERT_LT(occurrence.function_index, model.functions.size());
        const auto& caller_key = model.functions[occurrence.function_index].function;
        const auto caller = std::ranges::find_if(functions, [&](const SemanticReportFunction& candidate) {
            return candidate.input.function.key == caller_key;
        });
        if (caller == functions.end())
            continue;
        // A report may intentionally show only a subset of the model; target rows outside that subset do not add
        // visible call-graph edges and therefore need not be reconstructed into this artifact's query view.
        const auto call = std::ranges::find(caller->graph->call_boundaries, occurrence.local_id,
                                            &GlobalDfgCallBoundary::operation);
        ASSERT_NE(call, caller->graph->call_boundaries.end())
            << "A durable CALLIND occurrence must map back to one exact local call boundary.";
        GlobalDfgAnalysisCallTargetFact overlay_fact;
        overlay_fact.call_site = call->id;
        overlay_fact.candidate_entries = target_fact.candidate_entries;
        overlay_fact.residual_unknown = target_fact.residual_unknown;
        for (const auto function_index : target_fact.candidate_function_indexes) {
            ASSERT_LT(function_index, model.functions.size());
            overlay_fact.candidates.push_back(model.functions[function_index].function);
        }
        std::ranges::sort(overlay_fact.candidates, [](const auto& left, const auto& right) {
            return left.entry == right.entry ? left.entity.value() < right.entity.value()
                                             : left.entry < right.entry;
        });
        overlay_fact.candidates.erase(std::unique(overlay_fact.candidates.begin(), overlay_fact.candidates.end()),
                                      overlay_fact.candidates.end());
        analysis_target_overlay->facts_by_call_site.insert_or_assign(call->id, std::move(overlay_fact));
    }
    GlobalDfgQueryPolicy semantic_query_policy;
    semantic_query_policy.expected_target_snapshot_version = model.target_snapshot_version;
    semantic_query_policy.analysis_target_overlay = analysis_target_overlay;
    if (!model.external_memory_no_write_contracts.empty()) {
        // The raw paired report must execute under the same exact external memory facts as the semantic build.
        auto memory_overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>();
        memory_overlay->session_identity = model.model_id;
        memory_overlay->source_target_snapshot_version = model.target_snapshot_version;
        memory_overlay->epoch = 1U;
        for (const auto& contract : model.external_memory_no_write_contracts)
            memory_overlay->no_write_call_targets.push_back(contract.target_entry);
        semantic_query_policy.memory_region_overlay = std::move(memory_overlay);
    }
    for (const auto& caller : functions) {
        for (const auto& call : caller.graph->call_boundaries) {
            auto call_query_policy = semantic_query_policy;
            call_query_policy.expected_graph_version = caller.graph->graph_version;
            const auto call_snapshot = global_dfg.get_call_site_snapshot(call.id, call_query_policy);
            EXPECT_TRUE(call_snapshot) << (call_snapshot ? "" : call_snapshot.error().message);
            if (!call_snapshot)
                continue;
            std::vector<const SemanticReportFunction*> callees;
            for (const auto& target : call_snapshot->targets.functions) {
                const auto callee = std::ranges::find_if(functions, [&](const SemanticReportFunction& candidate) {
                    return candidate.input.function.key == target;
                });
                if (callee != functions.end())
                    callees.push_back(&*callee);
            }
            if (callees.empty() && call.direct_target) {
                const auto callee = std::ranges::find_if(functions, [&](const SemanticReportFunction& candidate) {
                    return candidate.input.function.key.entry.offset == *call.direct_target &&
                           candidate.input.function.key.entry.space == caller.input.function.key.entry.space;
                });
                if (callee != functions.end())
                    callees.push_back(&*callee);
            }
            for (const auto* callee : callees) {
                const auto abi_profile = callee->graph->calling_convention_profile;
                if (!abi_profile) {
                    // A raw entry read is not a parameter unless the callee's machine ABI identifies that slice.
                    continue;
                }
                auto policy = semantic_query_policy;
                policy.expected_graph_version = caller.graph->graph_version;
                policy.expected_target_snapshot_version = call_snapshot->target_snapshot_version;

                // Render only local entry reads that overlap a declared ABI register slot; this keeps scratch and
                // stack-pointer state out of the report's formal-argument list.
                std::vector<StorageLocation> reported_register_slices;
                for (const auto& read : callee->graph->local_input_reads) {
                    const bool is_register_argument = std::ranges::any_of(
                        abi_profile->argument_register_slots, [&](const auto& slot) {
                            return slot.storage.space == read.storage.space && slot.storage.size != 0U &&
                                   read.storage.size != 0U &&
                                   slot.storage.offset <= std::numeric_limits<std::uint64_t>::max() -
                                                              slot.storage.size &&
                                   read.storage.offset <= std::numeric_limits<std::uint64_t>::max() -
                                                              read.storage.size &&
                                   slot.storage.offset < read.storage.offset + read.storage.size &&
                                   read.storage.offset < slot.storage.offset + slot.storage.size;
                        });
                    if (!is_register_argument ||
                        std::ranges::find(reported_register_slices, read.storage) != reported_register_slices.end())
                        continue;
                    reported_register_slices.push_back(read.storage);
                    const auto resolved = global_dfg.resolve_call_input(
                        call.id, GlobalDfgLocation{read.storage, false, {}}, policy);
                    EXPECT_TRUE(resolved) << (resolved ? "" : resolved.error().message);
                    if (resolved)
                        call_input_observations.push_back({
                            call.id, callee->input.function.name,
                            GlobalDfgLocation{read.storage, false, {}},
                            *resolved, std::nullopt});
                }

                // The caller's stack slot is queried at each real callee LOAD, because Low P-code does not turn
                // stack memory into a local-entry SSA value. The operation reference preserves that distinction.
                const auto stack_pointer = callee->graph->effect_profile
                    ? callee->graph->effect_profile->stack_pointer : std::nullopt;
                if (!stack_pointer)
                    continue;
                for (const auto& access : callee->graph->memory_accesses) {
                    if (access.is_write || !access.content_value || !access.normalized_base ||
                        *access.normalized_base != *stack_pointer || !access.normalized_offset ||
                        *access.normalized_offset < static_cast<std::int64_t>(
                            abi_profile->first_stack_argument_offset_from_entry_sp))
                        continue;
                    const StorageLocation stack_slot{
                        "stack", static_cast<std::uint64_t>(*access.normalized_offset), access.size_bytes};
                    const auto resolved = global_dfg.resolve_call_input(
                        call.id, GlobalDfgLocation{stack_slot, false, {}}, policy);
                    EXPECT_TRUE(resolved) << (resolved ? "" : resolved.error().message);
                    if (!resolved)
                        continue;
                    call_input_observations.push_back({
                        call.id, callee->input.function.name,
                        GlobalDfgLocation{stack_slot, false, {}}, *resolved,
                        recode::core::contracts::GlobalDfgNodeRef{
                            callee->input.function.key, callee->graph->graph_version, access.operation, true}});
                }
            }
        }
    }
    const recode::services::global_dfg::report::GlobalDfgReportRoots dfg_roots{
        std::filesystem::path{RECODE_CLASS_RECOVERY_REPORT_PATH} / "global_dfg",
        std::filesystem::path{RECODE_CLASS_RECOVERY_GOLDEN_REPORT_PATH} / "global_dfg"};
    recode::services::global_dfg::report::verify_function_report(
        global_dfg, report_name, description, std::move(dfg_functions), std::move(dfg_observations), false, {},
        std::move(call_input_observations), std::move(traversal_origins), trim_global_report_terminal_blank_line,
        std::move(value_flow_origins), dfg_roots, semantic_query_policy, value_flow_policy);

    auto semantic_report = render_semantic_model_report(report_name, description, functions, model,
                                                        must, may, must_not,
                                                        semantic_report_row_limit);
    if (!additional_semantic_markdown.empty()) {
        semantic_report += "\n";
        semantic_report += additional_semantic_markdown;
    }
    const auto generated_path = std::filesystem::path{RECODE_CLASS_RECOVERY_REPORT_PATH} /
                                "semantic_model" / (report_name + ".md");
    const auto golden_path = std::filesystem::path{RECODE_CLASS_RECOVERY_GOLDEN_REPORT_PATH} /
                             "semantic_model" / (report_name + ".md");
    const auto comparison = recode::tests::report_snapshots::verify_or_rewrite(
        generated_path, golden_path, semantic_report);
    EXPECT_TRUE(comparison.success) << comparison.message;
}

/// Finds one graph value by exact storage identity and category for independent fixture assertions.
/// @param graph Immutable local graph built from the test's Low P-code input.
/// @param kind Value category expected at the selected machine slice.
/// @param storage Exact storage range including address space and byte width.
/// @return Matching value pointer or null when the graph does not contain that local state.
[[nodiscard]] const GlobalDfgValue* find_graph_value(const GlobalDfgLocalGraph& graph,
                                                      GlobalDfgValueKind kind,
                                                      const StorageLocation& storage) {
    const auto found = std::ranges::find_if(graph.values, [&](const GlobalDfgValue& value) {
        return value.kind == kind && value.storage == storage;
    });
    return found == graph.values.end() ? nullptr : &*found;
}

/// Finds one exact Low P-code definition so fixture assertions can identify its semantic output independently.
/// @param graph Immutable local graph produced from the fixture's raw operations.
/// @param opcode Machine operation kind required by the scenario.
/// @param output Optional exact output storage used to distinguish repeated operations of one opcode.
/// @return Matching operation pointer, or null when the requested machine fact is absent.
[[nodiscard]] const GlobalDfgOperation* find_graph_operation(
    const GlobalDfgLocalGraph& graph, recode::core::PcodeOpcode opcode,
    const std::optional<StorageLocation>& output = std::nullopt) {
    const auto found = std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == opcode &&
               (!output || operation.low_pcode.output == output);
    });
    return found == graph.operations.end() ? nullptr : &*found;
}

/// Finds the SSA value written by one exact operation without assuming value and operation IDs share a namespace.
/// @param graph Immutable graph containing both node-kind-indexed identity tables.
/// @param operation Stable graph-local operation ID selected by the caller.
/// @return Output value ID, or no value for a no-output operation or missing definition.
[[nodiscard]] std::optional<GlobalDfgId> find_operation_output(
    const GlobalDfgLocalGraph& graph, GlobalDfgId operation) {
    const auto found = std::ranges::find_if(graph.values, [&](const GlobalDfgValue& value) {
        return value.defining_operation == operation;
    });
    if (found == graph.values.end())
        return std::nullopt;
    return found->id;
}

/// Maps one function-local graph identity to its compact model occurrence handle.
/// @param model Immutable semantic model that owns the occurrence table.
/// @param function Function identity whose body content qualifies the local ID.
/// @param kind Value/operation namespace for the graph-local ID.
/// @param local_id Stable ID assigned by the matched local Global DFG body.
/// @return Dense occurrence index or no value when the node was not indexed.
[[nodiscard]] std::optional<std::uint32_t> find_model_occurrence(
    const ProgramSemanticModel& model, const recode::core::FunctionKey& function,
    SemanticNodeKind kind, GlobalDfgId local_id) {
    const auto manifest = std::ranges::find_if(model.functions, [&](const SemanticFunctionManifest& item) {
        return item.function == function;
    });
    if (manifest == model.functions.end())
        return std::nullopt;
    const auto function_index = static_cast<std::uint32_t>(manifest - model.functions.begin());
    const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& item) {
        return item.function_index == function_index && item.kind == kind && item.local_id == local_id;
    });
    if (occurrence == model.occurrences.end())
        return std::nullopt;
    return static_cast<std::uint32_t>(occurrence - model.occurrences.begin());
}

/// Builds a one-function arithmetic fixture with a proven COPY and a distinct incremented result.
/// @param entry Function address used to keep independent test graphs from sharing identities.
/// @param increment Constant update applied by the arithmetic operation; changing it creates a new body identity.
/// @return Function graph input whose source bits and computed quantity update are separate P-code operations.
[[nodiscard]] GlobalDfgFunctionInput arithmetic_fixture(std::uint64_t entry, std::uint64_t increment = 1U) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    const auto copied = storage("unique", entry + 0x100U, 4U);
    const auto incremented = storage("unique", entry + 0x104U, 4U);
    auto input = function_input("counter_update", "ram", entry, {
        instruction("counter_update", recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::copy, copied, {storage("register", 0x10U, 4U)}),
            operation(recode::core::PcodeOpcode::int_add, incremented,
                      {copied, storage("const", increment, 4U)}),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0U, 4U), {incremented}),
        }, return_flow()),
    });
    return input;
}

/// Builds a guarded field reader whose payload block contains an opaque call between two reads of one pointer.
/// @param entry Function address used to keep independently built fixture graphs content-distinct.
/// @return Low P-code function with a tag branch, a call-delimited lifetime epoch, and a repeated guarded field read.
[[nodiscard]] GlobalDfgFunctionInput cfg_projection_lifetime_fixture(std::uint64_t entry) {
    using recode::services::global_dfg::tests::conditional_flow;
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::one_operation_instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    const auto function_name = std::string{"cfg_projection_release"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto receiver_alias = storage("unique", entry + 0x128U, 8U);
    const auto tag_address = storage("unique", entry + 0x100U, 8U);
    const auto tag_value = storage("unique", entry + 0x108U, 4U);
    const auto condition = storage("unique", entry + 0x10cU, 1U);
    const auto payload_address = storage("unique", entry + 0x110U, 8U);
    const auto payload_value = storage("unique", entry + 0x118U, 4U);
    const auto copied_payload = storage("unique", entry + 0x120U, 4U);
    const auto payload_after_call_address = storage("unique", entry + 0x130U, 8U);
    const auto payload_after_call_value = storage("unique", entry + 0x138U, 4U);
    return function_input(function_name, "ram", entry, {
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::copy, receiver_alias, {receiver}),
            operation(PcodeOpcode::int_add, tag_address, {receiver_alias, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, tag_value,
                      {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
            operation(PcodeOpcode::int_equal, condition, {tag_value, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 3U, 8U), condition}),
        }, conditional_flow("ram", entry + 3U)),
        one_operation_instruction(function_name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry + 3U}, {
            operation(PcodeOpcode::int_add, payload_address, {receiver_alias, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, payload_value,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
        }),
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry + 4U}, {
            operation(PcodeOpcode::call, std::nullopt, {storage("const", entry + 0x800U, 8U)}),
            operation(PcodeOpcode::copy, copied_payload, {payload_value}),
        }),
        instruction(function_name, Address{AddressSpaceId{"ram"}, entry + 5U}, {
            operation(PcodeOpcode::int_add, payload_after_call_address,
                      {receiver_alias, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, payload_after_call_value,
                      {storage("const", 1U, 8U), payload_after_call_address}, memory_space("ram")),
        }),
        one_operation_instruction(function_name, "ram", entry + 6U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds one function that reads and writes fixed image addresses through explicit RAM-space P-code operands.
/// @param load_base Process-specific base of the mapped image; code and data move by the same relocation delta.
/// @return Low P-code fixture with two static ranges whose module-relative identities should survive ASLR.
[[nodiscard]] GlobalDfgFunctionInput mapped_static_access_fixture(std::uint64_t load_base) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    constexpr std::uint64_t function_rva = 0x1000U;
    constexpr std::uint64_t source_rva = 0x4000U;
    constexpr std::uint64_t destination_rva = 0x5000U;
    const auto name = std::string{"mapped_static_access"};
    const auto entry = load_base + function_rva;
    const auto loaded = storage("unique", entry + 0x100U, 8U);
    return function_input(name, "ram", entry, {
        instruction(name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::load, loaded,
                      {storage("const", 1U, 8U), storage("const", load_base + source_rva, 8U)},
                      memory_space("ram")),
            operation(recode::core::PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), storage("const", load_base + destination_rva, 8U), loaded},
                      memory_space("ram")),
            operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Builds one direct caller whose call target remains an absolute address when the provider supplied no module map.
/// @param entry Process-specific caller entry address used to compare function-relative body fingerprints.
/// @param callee_entry Absolute target address embedded in the direct CALL operand.
/// @return Small Low P-code caller ending in a normal return after the call boundary.
[[nodiscard]] GlobalDfgFunctionInput direct_call_identity_fixture(std::uint64_t entry,
                                                                  std::uint64_t callee_entry) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    const auto name = std::string{"direct_call_identity"};
    return function_input(name, "ram", entry, {
        instruction(name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)}),
            operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Builds an unconditional tail-transfer whose destination is deliberately outside the retained caller body.
/// @param entry Process-specific caller entry used to compare otherwise equivalent bodies.
/// @param target Absolute transfer destination that is not represented by a local graph instruction.
/// @return One Low P-code BRANCH and a matching explicit external control-flow description.
[[nodiscard]] GlobalDfgFunctionInput external_branch_identity_fixture(std::uint64_t entry, std::uint64_t target) {
    using recode::services::global_dfg::tests::branch_flow;
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::storage;
    const auto name = std::string{"external_branch_identity"};
    return function_input(name, "ram", entry, {
        instruction(name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::branch, std::nullopt, {storage("const", target, 8U)}),
        }, branch_flow("ram", target)),
    });
}

/// Builds one pointer-field reader whose access operation can anchor a reversible layout hypothesis.
/// @param function_name Stable local function identity used in source and durable node references.
/// @param entry Unique code address that separates function content and Low-P-code temporary identities.
/// @param machine_offset Byte displacement present in the actual INT_ADD and LOAD address path.
/// @return Machine-only function input containing exactly one four-byte receiver-relative field read.
[[nodiscard]] GlobalDfgFunctionInput user_hypothesis_reader(
    std::string function_name, std::uint64_t entry, std::uint64_t machine_offset) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    const auto address = storage("unique", entry + 0x100U, 8U);
    const auto contents = storage("unique", entry + 0x108U, 4U);
    return function_input(function_name, "ram", entry, {
        instruction(function_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::int_add, address,
                      {storage("register", 0x08U, 8U), storage("const", machine_offset, 8U)}),
            operation(recode::core::PcodeOpcode::load, contents,
                      {storage("const", 1U, 8U), address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0U, 4U), {contents}),
            operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Builds three absolute memory reads whose physical spans are equal, partially overlapping, and disjoint.
/// @param entry Unique function address that scopes Low-P-code operation and temporary identities.
/// @return Machine-only body reading four bytes at 0xA100, four overlapping bytes at 0xA102, and four disjoint
///         bytes at 0xA108 in the same address space.
/// @post The model can compare independent static-root groups by their exact address-space-qualified coordinates.
[[nodiscard]] GlobalDfgFunctionInput absolute_memory_alias_fixture(std::uint64_t entry) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    const std::string name{"absolute_memory_alias_fixture"};
    const auto first = storage("unique", entry + 0x100U, 4U);
    const auto second = storage("unique", entry + 0x104U, 4U);
    const auto third = storage("unique", entry + 0x108U, 4U);
    const auto sum = storage("unique", entry + 0x10cU, 4U);
    return function_input(name, "ram", entry, {
        instruction(name, recode::core::Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::load, first,
                      {storage("const", 1U, 8U), storage("const", 0xa100U, 8U)}, memory_space("ram")),
            operation(PcodeOpcode::load, second,
                      {storage("const", 1U, 8U), storage("const", 0xa102U, 8U)}, memory_space("ram")),
            operation(PcodeOpcode::load, third,
                      {storage("const", 1U, 8U), storage("const", 0xa108U, 8U)}, memory_space("ram")),
            operation(PcodeOpcode::int_add, sum, {first, second}),
            operation(PcodeOpcode::int_add, storage("register", 0U, 4U), {sum, third}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("register", 0U, 4U)}),
        }, return_flow()),
    });
}

/// Builds a guarded object-field reader from raw P-code so two equal-looking predicates can be scoped by function.
/// @param function_name Stable source identity for the fixture function.
/// @param entry Distinct function address used to prevent cross-function context identity collisions.
/// @return Machine-only body that reads tag +0x08, branches on tag == 1, then reads payload +0x10.
[[nodiscard]] GlobalDfgFunctionInput typed_guard_field_fixture(std::string function_name, std::uint64_t entry) {
    using recode::services::global_dfg::tests::conditional_flow;
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    const auto receiver = storage("register", 0x08U, 8U);
    const auto tag_address = storage("unique", entry + 0x100U, 8U);
    const auto tag_value = storage("unique", entry + 0x108U, 4U);
    const auto condition = storage("unique", entry + 0x10cU, 1U);
    const auto payload_address = storage("unique", entry + 0x110U, 8U);
    const auto payload_value = storage("unique", entry + 0x118U, 4U);
    auto input = function_input(function_name, "ram", entry, {
        instruction(function_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::int_add, tag_address,
                      {receiver, storage("const", 0x08U, 8U)}),
            operation(recode::core::PcodeOpcode::load, tag_value,
                      {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::int_equal, condition,
                      {tag_value, storage("const", 1U, 4U)}),
            operation(recode::core::PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 3U, 8U), condition}),
        }, conditional_flow("ram", entry + 3U)),
        recode::services::global_dfg::tests::one_operation_instruction(
            function_name, "ram", entry + 1U,
            operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
            return_flow()),
        instruction(function_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry + 3U}, {
            operation(recode::core::PcodeOpcode::int_add, payload_address,
                      {receiver, storage("const", 0x10U, 8U)}),
            operation(recode::core::PcodeOpcode::load, payload_value,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0U, 4U), {payload_value}),
            operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    return input;
}

/// Builds an ordering-guarded field reader while selecting whether the payload lies on the taken or fallthrough edge.
/// @param function_name Stable local function name for the raw fixture.
/// @param entry Stable function address used by its Low P-code and unique-space temporaries.
/// @param comparison Signed or unsigned integer comparison preserved as a typed predicate.
/// @param comparison_constant Constant compared with the loaded field.
/// @param payload_on_taken_edge True when the field read is controlled by the encoded branch target.
/// @return Machine-only body whose payload access retains the effective ordered comparison and edge polarity.
[[nodiscard]] GlobalDfgFunctionInput typed_ordering_guard_fixture(
    std::string function_name, std::uint64_t entry, recode::core::PcodeOpcode comparison,
    std::uint64_t comparison_constant, bool payload_on_taken_edge) {
    using recode::services::global_dfg::tests::conditional_flow;
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    const auto receiver = storage("register", 0x08U, 8U);
    const auto discriminator_address = storage("unique", entry + 0x100U, 8U);
    const auto discriminator_value = storage("unique", entry + 0x108U, 4U);
    const auto condition = storage("unique", entry + 0x10cU, 1U);
    const auto payload_address = storage("unique", entry + 0x110U, 8U);
    const auto payload_value = storage("unique", entry + 0x118U, 4U);
    const auto branch_target = entry + 3U;
    const auto return_address = payload_on_taken_edge ? entry + 1U : entry + 3U;
    const auto payload_block = payload_on_taken_edge ? entry + 3U : entry + 1U;
    return function_input(function_name, "ram", entry, {
        instruction(function_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::int_add, discriminator_address,
                      {receiver, storage("const", 0x08U, 8U)}),
            operation(recode::core::PcodeOpcode::load, discriminator_value,
                      {storage("const", 1U, 8U), discriminator_address}, memory_space("ram")),
            operation(comparison, condition,
                      {discriminator_value, storage("const", comparison_constant, 4U)}),
            operation(recode::core::PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", branch_target, 8U), condition}),
        }, conditional_flow("ram", branch_target)),
        recode::services::global_dfg::tests::one_operation_instruction(
            function_name, "ram", return_address,
            operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
            return_flow()),
        instruction(function_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, payload_block}, {
            operation(recode::core::PcodeOpcode::int_add, payload_address,
                      {receiver, storage("const", 0x10U, 8U)}),
            operation(recode::core::PcodeOpcode::load, payload_value,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0U, 4U), {payload_value}),
            operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Builds a packed-discriminator reader whose branch compares only the masked low bits of a field.
/// @param entry Stable function entry used to distinguish the fixture's local SSA identities.
/// @return Machine-only P-code for `((object->flags & 0x0f) & 0x0c) == 0x08` guarding a payload field read.
[[nodiscard]] GlobalDfgFunctionInput typed_mask_guard_fixture(std::uint64_t entry) {
    using recode::services::global_dfg::tests::conditional_flow;
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    const std::string function_name{"typed_mask_guard"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto flags_address = storage("unique", entry + 0x100U, 8U);
    const auto flags_value = storage("unique", entry + 0x108U, 4U);
    const auto first_masked_flags = storage("unique", entry + 0x10cU, 4U);
    const auto masked_flags = storage("unique", entry + 0x110U, 4U);
    const auto condition = storage("unique", entry + 0x114U, 1U);
    const auto payload_address = storage("unique", entry + 0x120U, 8U);
    const auto payload_value = storage("unique", entry + 0x128U, 4U);
    return function_input(function_name, "ram", entry, {
        instruction(function_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::int_add, flags_address,
                      {receiver, storage("const", 0x08U, 8U)}),
            operation(recode::core::PcodeOpcode::load, flags_value,
                      {storage("const", 1U, 8U), flags_address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::int_and, first_masked_flags,
                      {flags_value, storage("const", 0x0fU, 4U)}),
            operation(recode::core::PcodeOpcode::int_and, masked_flags,
                      {first_masked_flags, storage("const", 0x0cU, 4U)}),
            operation(recode::core::PcodeOpcode::int_equal, condition,
                      {masked_flags, storage("const", 0x08U, 4U)}),
            operation(recode::core::PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 6U, 8U), condition}),
        }, conditional_flow("ram", entry + 6U)),
        recode::services::global_dfg::tests::one_operation_instruction(
            function_name, "ram", entry + 1U,
            operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
            return_flow()),
        instruction(function_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry + 6U}, {
            operation(recode::core::PcodeOpcode::int_add, payload_address,
                      {receiver, storage("const", 0x10U, 8U)}),
            operation(recode::core::PcodeOpcode::load, payload_value,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0U, 4U), {payload_value}),
            operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Builds a guarded caller and a callee that overwrites the same object's discriminator bytes.
/// @param caller_entry Stable code address used to scope caller operations and temporary storage.
/// @param relay_entry Direct relay address embedded in the caller's Low P-code CALL.
/// @param callee_entry Direct writer address embedded in the relay's Low P-code CALL.
/// @param profile Established ABI mapping that binds caller RDI to callee RCX; the fixture separately marks RDI
///        preserved in the caller's machine-effect profile.
/// @return Caller, relay, and callee bodies whose later payload read is reachable under a two-hop invocation route
///         after the writer's STORE changes the current tag value.
/// @pre All inputs use the same machine profile and both direct call targets are installed before semantic discovery.
/// @post The incoming object path, callee write, and caller field read have independent operation identities.
[[nodiscard]] std::tuple<GlobalDfgFunctionInput, GlobalDfgFunctionInput, GlobalDfgFunctionInput>
guarded_callee_memory_state_fixture(
    std::uint64_t caller_entry, std::uint64_t relay_entry, std::uint64_t callee_entry,
    const recode::core::AbiCallingConventionProfile& profile) {
    using recode::services::global_dfg::tests::conditional_flow;
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    const std::string caller_name{"guarded_memory_state_caller"};
    const std::string relay_name{"guarded_memory_state_relay"};
    const std::string callee_name{"guarded_memory_state_writer"};
    const auto object = storage("register", 0x38U, 8U);
    const auto discriminator_address = storage("unique", caller_entry + 0x100U, 8U);
    const auto discriminator = storage("unique", caller_entry + 0x108U, 4U);
    const auto condition = storage("unique", caller_entry + 0x10cU, 1U);
    const auto payload_address = storage("unique", caller_entry + 0x110U, 8U);
    const auto payload = storage("unique", caller_entry + 0x118U, 4U);
    auto caller = function_input(caller_name, "ram", caller_entry, {
        instruction(caller_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, caller_entry}, {
            operation(recode::core::PcodeOpcode::copy, storage("register", 0x08U, 8U), {object}),
            operation(recode::core::PcodeOpcode::int_add, discriminator_address,
                      {object, storage("const", 4U, 8U)}),
            operation(recode::core::PcodeOpcode::load, discriminator,
                      {storage("const", 1U, 8U), discriminator_address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::int_equal, condition,
                      {discriminator, storage("const", 1U, 4U)}),
            operation(recode::core::PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", caller_entry + 4U, 8U), condition}),
        }, conditional_flow("ram", caller_entry + 4U)),
        recode::services::global_dfg::tests::one_operation_instruction(
            caller_name, "ram", caller_entry + 1U,
            operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
            return_flow()),
        recode::services::global_dfg::tests::one_operation_instruction(
            caller_name, "ram", caller_entry + 4U,
            operation(recode::core::PcodeOpcode::call, std::nullopt, {storage("const", relay_entry, 8U)}),
            recode::core::FlowInfo{recode::core::FlowKind::call,
                                   recode::core::Address{recode::core::AddressSpaceId{"ram"}, relay_entry},
                                   std::nullopt, true, false}),
        instruction(caller_name,
                    recode::core::Address{recode::core::AddressSpaceId{"ram"}, caller_entry + 5U}, {
            operation(recode::core::PcodeOpcode::int_add, payload_address,
                      {object, storage("const", 0x10U, 8U)}),
            operation(recode::core::PcodeOpcode::load, payload,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0U, 4U), {payload}),
            operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    auto relay = function_input(relay_name, "ram", relay_entry, {
        recode::services::global_dfg::tests::one_operation_instruction(
            relay_name, "ram", relay_entry,
            operation(recode::core::PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)}),
            recode::core::FlowInfo{recode::core::FlowKind::call,
                                   recode::core::Address{recode::core::AddressSpaceId{"ram"}, callee_entry},
                                   std::nullopt, true, false}),
        recode::services::global_dfg::tests::one_operation_instruction(
            relay_name, "ram", relay_entry + 1U,
            operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
            return_flow()),
    });
    auto callee = function_input(callee_name, "ram", callee_entry, {
        instruction(callee_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, callee_entry}, {
            operation(recode::core::PcodeOpcode::int_add, storage("unique", callee_entry + 0x100U, 8U),
                      {storage("register", 0x08U, 8U), storage("const", 4U, 8U)}),
            operation(recode::core::PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), storage("unique", callee_entry + 0x100U, 8U),
                       storage("const", 2U, 4U)}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    caller.calling_convention_profile = profile;
    relay.calling_convention_profile = profile;
    callee.calling_convention_profile = profile;
    recode::core::contracts::GlobalDfgMachineEffectProfile caller_effect_profile;
    caller_effect_profile.id = "test.msvc_x64.rdi_preserved.v1";
    caller_effect_profile.return_address_size = 8U;
    caller_effect_profile.stack_pointer = storage("register", 0x20U, 8U);
    caller_effect_profile.preserved_storage = {object};
    caller_effect_profile.volatile_storage = {
        storage("register", 0x00U, 8U), storage("register", 0x08U, 8U),
        storage("register", 0x10U, 8U), storage("register", 0x40U, 8U),
        storage("register", 0x48U, 8U)};
    caller_effect_profile.convention_is_established = true;
    caller.effect_profile = std::move(caller_effect_profile);
    return {std::move(caller), std::move(relay), std::move(callee)};
}

/// Builds a packet parser whose two opcode alternatives read overlapping payload bytes at different widths.
/// @param entry Stable function entry used to scope instruction addresses and unique-space temporaries.
/// @return Machine-only Low P-code where opcode 5 guards a four-byte read and opcode 6 guards an eight-byte read.
/// @pre RCX is the only object-base input and the two CBRANCH targets are represented by exact local flow facts.
/// @post Both payload reads retain the same byte offset but remain separate memory operations and guard routes.
[[nodiscard]] GlobalDfgFunctionInput packet_overlay_fixture(std::uint64_t entry) {
    using recode::services::global_dfg::tests::conditional_flow;
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::one_operation_instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    const std::string function_name{"s1_8_packet_overlay"};
    const auto bytes = storage("register", 0x08U, 8U);
    const auto opcode_address = storage("unique", entry + 0x100U, 8U);
    const auto opcode_value = storage("unique", entry + 0x108U, 2U);
    const auto opcode_is_five = storage("unique", entry + 0x10aU, 1U);
    const auto opcode_is_six = storage("unique", entry + 0x10bU, 1U);
    const auto payload32_address = storage("unique", entry + 0x110U, 8U);
    const auto payload32_value = storage("unique", entry + 0x118U, 4U);
    const auto payload64_address = storage("unique", entry + 0x120U, 8U);
    const auto payload64_value = storage("unique", entry + 0x128U, 8U);
    const auto opcode_five_target = entry + 0x10U;
    const auto opcode_six_target = entry + 0x20U;

    return function_input(function_name, "ram", entry, {
        instruction(function_name, recode::core::Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, opcode_address, {bytes, storage("const", 2U, 8U)}),
            operation(PcodeOpcode::load, opcode_value,
                      {storage("const", 1U, 8U), opcode_address}, memory_space("ram")),
            operation(PcodeOpcode::int_equal, opcode_is_five,
                      {opcode_value, storage("const", 5U, 2U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", opcode_five_target, 8U), opcode_is_five}),
        }, conditional_flow("ram", opcode_five_target)),
        instruction(function_name, recode::core::Address{AddressSpaceId{"ram"}, entry + 1U}, {
            operation(PcodeOpcode::int_equal, opcode_is_six,
                      {opcode_value, storage("const", 6U, 2U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", opcode_six_target, 8U), opcode_is_six}),
        }, conditional_flow("ram", opcode_six_target)),
        one_operation_instruction(function_name, "ram", entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(function_name, recode::core::Address{AddressSpaceId{"ram"}, opcode_five_target}, {
            operation(PcodeOpcode::int_add, payload32_address, {bytes, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, payload32_value,
                      {storage("const", 1U, 8U), payload32_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 4U), {payload32_value}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
        instruction(function_name, recode::core::Address{AddressSpaceId{"ram"}, opcode_six_target}, {
            operation(PcodeOpcode::int_add, payload64_address, {bytes, storage("const", 4U, 8U)}),
            operation(PcodeOpcode::load, payload64_value,
                      {storage("const", 1U, 8U), payload64_address}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {payload64_value}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Builds direct embedded and pointer-referenced float reads from one transform-owner argument.
/// @param entry Stable function entry used to scope instruction and temporary identities.
/// @return Low P-code body with embedded `owner+0x1c`, pointer-slot `owner+0x28`, and pointee `child+0x14` reads.
/// @pre RCX is modeled as the owner pointer; the +0x28 LOAD result is the only base of the pointee path.
/// @post The embedded and pointee accesses retain distinct address roots despite matching the same field width.
[[nodiscard]] GlobalDfgFunctionInput embedded_pointer_reader_fixture(std::uint64_t entry) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    const std::string function_name{"s1_9_embedded_pointer_reader"};
    const auto owner = storage("register", 0x08U, 8U);
    const auto inline_base = storage("unique", entry + 0x100U, 8U);
    const auto inline_word = storage("unique", entry + 0x108U, 8U);
    const auto inline_address = storage("unique", entry + 0x110U, 8U);
    const auto inline_value = storage("unique", entry + 0x118U, 4U);
    const auto pointer_slot_address = storage("unique", entry + 0x120U, 8U);
    const auto child_pointer = storage("unique", entry + 0x128U, 8U);
    const auto child_word = storage("unique", entry + 0x130U, 8U);
    const auto child_address = storage("unique", entry + 0x138U, 8U);
    const auto child_value = storage("unique", entry + 0x140U, 4U);
    const auto combined = storage("unique", entry + 0x148U, 4U);

    return function_input(function_name, "ram", entry, {
        instruction(function_name, recode::core::Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, inline_base, {owner, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::int_add, inline_word, {inline_base, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::int_add, inline_address, {inline_word, storage("const", 0x04U, 8U)}),
            operation(PcodeOpcode::load, inline_value,
                      {storage("const", 1U, 8U), inline_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, pointer_slot_address,
                      {owner, storage("const", 0x28U, 8U)}),
            operation(PcodeOpcode::load, child_pointer,
                      {storage("const", 1U, 8U), pointer_slot_address}, memory_space("ram")),
            operation(PcodeOpcode::int_add, child_word,
                      {child_pointer, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::int_add, child_address, {child_word, storage("const", 0x04U, 8U)}),
            operation(PcodeOpcode::load, child_value,
                      {storage("const", 1U, 8U), child_address}, memory_space("ram")),
            operation(PcodeOpcode::float_add, combined, {inline_value, child_value}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Builds a wrapper that passes the embedded Transform view as a direct call's first ABI argument.
/// @param entry Stable wrapper entry used to scope its Low-P-code identities.
/// @param callee_entry Exact transform-reader entry encoded in the direct CALL.
/// @return Machine-only wrapper whose actual receiver is computed as the original argument plus eight bytes.
/// @pre The caller and target use the Microsoft x64 test calling convention.
/// @post The call argument remains the adjusted pointer value, not an exact copy of the original owner pointer.
[[nodiscard]] GlobalDfgFunctionInput embedded_call_wrapper_fixture(std::uint64_t entry,
                                                                   std::uint64_t callee_entry) {
    using recode::core::FlowInfo;
    using recode::core::FlowKind;
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::one_operation_instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    const std::string function_name{"s1_9_call_embedded_transform"};
    const auto owner = storage("register", 0x08U, 8U);
    const auto adjusted = storage("unique", entry + 0x100U, 8U);
    FlowInfo call_flow;
    call_flow.kind = FlowKind::call;
    call_flow.target = recode::core::Address{AddressSpaceId{"ram"}, callee_entry};
    call_flow.has_fallthrough = true;

    return function_input(function_name, "ram", entry, {
        one_operation_instruction(function_name, "ram", entry,
            operation(PcodeOpcode::int_add, adjusted, {owner, storage("const", 0x08U, 8U)})),
        one_operation_instruction(function_name, "ram", entry + 1U,
            operation(PcodeOpcode::copy, storage("register", 0x08U, 8U), {adjusted})),
        one_operation_instruction(function_name, "ram", entry + 2U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)}),
            std::move(call_flow)),
        one_operation_instruction(function_name, "ram", entry + 3U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds a callee that dereferences one float field from its RCX Transform view.
/// @param entry Stable callee entry used to scope formal and temporary identities.
/// @return Low-P-code body with a distinct formal pointer root and a four-byte read at offset +0x10.
/// @pre A caller may bind RCX to any pointer view; the callee does not know its enclosing allocation.
/// @post The local field offset remains relative to the callee's own entry pointer for later callsite projection.
[[nodiscard]] GlobalDfgFunctionInput transform_reader_fixture(std::uint64_t entry) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    const std::string function_name{"s1_9_transform_reader"};
    const auto transform = storage("register", 0x08U, 8U);
    const auto field_address = storage("unique", entry + 0x100U, 8U);
    const auto field_value = storage("unique", entry + 0x108U, 4U);
    const auto consumed = storage("unique", entry + 0x110U, 4U);
    return function_input(function_name, "ram", entry, {
        instruction(function_name, recode::core::Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, field_address, {transform, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(PcodeOpcode::float_add, consumed, {field_value, field_value}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Builds a thunk-like receiver adjustment followed by an access through the adjusted pointer.
/// @param entry Stable function entry used to allocate local unique-space identities.
/// @param receiver_delta Signed byte displacement added to the incoming object pointer.
/// @return Machine-only body where the final field offset is receiver_delta plus 0x20.
[[nodiscard]] GlobalDfgFunctionInput adjusted_subobject_fixture(std::uint64_t entry,
                                                                 std::int64_t receiver_delta) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    const std::string function_name{"m14_adjusted_receiver_reader"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto adjusted_receiver = storage("unique", entry + 0x100U, 8U);
    const auto field_address = storage("unique", entry + 0x108U, 8U);
    const auto field_value = storage("unique", entry + 0x110U, 4U);
    return function_input(function_name, "ram", entry, {
        instruction(function_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::int_add, adjusted_receiver,
                      {receiver, storage("const", static_cast<std::uint64_t>(receiver_delta), 8U)}),
            operation(recode::core::PcodeOpcode::int_add, field_address,
                      {adjusted_receiver, storage("const", 0x20U, 8U)}),
            operation(recode::core::PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0U, 4U), {field_value}),
            operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Builds an ABI adjustor thunk whose receiver is rebased before it is passed to a separate base implementation.
/// @param entry Stable entry address of the thunk body.
/// @param callee_entry Direct target address of the base implementation.
/// @param receiver_delta Signed constant adjustment applied to the incoming RCX receiver.
/// @param profile Established Windows x64 argument and return register mapping shared by both functions.
/// @return Low P-code function input preserving the adjustment and the explicit direct call boundary.
[[nodiscard]] GlobalDfgFunctionInput interprocedural_adjustor_thunk_fixture(
    std::uint64_t entry, std::uint64_t callee_entry, std::int64_t receiver_delta,
    const recode::core::AbiCallingConventionProfile& profile) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    const std::string function_name{"m14_adjustor_thunk"};
    auto input = function_input(function_name, "ram", entry, {
        instruction(function_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::int_add, storage("unique", entry + 0x100U, 8U),
                      {storage("register", 0x08U, 8U),
                       storage("const", static_cast<std::uint64_t>(receiver_delta), 8U)}),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("unique", entry + 0x100U, 8U)}),
            operation(recode::core::PcodeOpcode::call, std::nullopt,
                      {storage("const", callee_entry, 8U)}),
            operation(recode::core::PcodeOpcode::return_op, std::nullopt,
                      {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a base-method body that dereferences RCX at a stable positive field offset.
/// @param entry Stable entry address used to qualify local P-code identities.
/// @param profile Established Windows x64 argument and return register mapping used by call binding.
/// @return Low P-code function input with an exact +0x20 field access through the receiver formal.
[[nodiscard]] GlobalDfgFunctionInput adjusted_base_method_fixture(
    std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    const std::string function_name{"m14_adjusted_base_method"};
    auto input = function_input(function_name, "ram", entry, {
        instruction(function_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::int_add, storage("unique", entry + 0x100U, 8U),
                      {storage("register", 0x08U, 8U), storage("const", 0x20U, 8U)}),
            operation(recode::core::PcodeOpcode::load, storage("unique", entry + 0x108U, 4U),
                      {storage("const", 1U, 8U), storage("unique", entry + 0x100U, 8U)},
                      memory_space("ram")),
            operation(recode::core::PcodeOpcode::return_op, std::nullopt,
                      {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a reader that reaches one field through either a direct guard or a nested fallthrough guard.
/// @param entry Stable function entry used to distinguish every local SSA identity in the fixture.
/// @return Machine-only P-code whose payload read has `(first == 1) OR (first != 1 AND second == 2)` paths.
[[nodiscard]] GlobalDfgFunctionInput typed_guard_disjunction_fixture(std::uint64_t entry) {
    using recode::services::global_dfg::tests::conditional_flow;
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    const auto receiver = storage("register", 0x08U, 8U);
    const auto first_address = storage("unique", entry + 0x100U, 8U);
    const auto first_value = storage("unique", entry + 0x108U, 4U);
    const auto first_condition = storage("unique", entry + 0x10cU, 1U);
    const auto second_address = storage("unique", entry + 0x110U, 8U);
    const auto second_value = storage("unique", entry + 0x118U, 4U);
    const auto second_condition = storage("unique", entry + 0x11cU, 1U);
    const auto payload_address = storage("unique", entry + 0x120U, 8U);
    const auto payload_value = storage("unique", entry + 0x128U, 4U);
    const auto payload_entry = entry + 6U;

    // The first branch either accepts the payload immediately or falls through to a second independent guard.
    return function_input("typed_guard_disjunction", "ram", entry, {
        instruction("typed_guard_disjunction", recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::int_add, first_address,
                      {receiver, storage("const", 0x08U, 8U)}),
            operation(recode::core::PcodeOpcode::load, first_value,
                      {storage("const", 1U, 8U), first_address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::int_equal, first_condition,
                      {first_value, storage("const", 1U, 4U)}),
            operation(recode::core::PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", payload_entry, 8U), first_condition}),
        }, conditional_flow("ram", payload_entry)),
        instruction("typed_guard_disjunction", recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry + 1U}, {
            operation(recode::core::PcodeOpcode::int_add, second_address,
                      {receiver, storage("const", 0x0cU, 8U)}),
            operation(recode::core::PcodeOpcode::load, second_value,
                      {storage("const", 1U, 8U), second_address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::int_equal, second_condition,
                      {second_value, storage("const", 2U, 4U)}),
            operation(recode::core::PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", payload_entry, 8U), second_condition}),
        }, conditional_flow("ram", payload_entry)),
        recode::services::global_dfg::tests::one_operation_instruction(
            "typed_guard_disjunction", "ram", entry + 2U,
            operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
            return_flow()),
        instruction("typed_guard_disjunction",
                    recode::core::Address{recode::core::AddressSpaceId{"ram"}, payload_entry}, {
            operation(recode::core::PcodeOpcode::int_add, payload_address,
                      {receiver, storage("const", 0x10U, 8U)}),
            operation(recode::core::PcodeOpcode::load, payload_value,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0U, 4U), {payload_value}),
            operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Removes one JSON property value while preserving valid commas and nested container structure.
/// @param document Compact JSON text whose property is to be erased.
/// @param property_name Unescaped key name, without surrounding quotes.
/// @return True when every matching property was removed; false when the text does not contain valid value bounds.
[[nodiscard]] bool erase_json_property(std::string& document, std::string_view property_name) {
    const auto key = std::string{"\""} + std::string{property_name} + "\":";
    for (auto property = document.find(key); property != std::string::npos; property = document.find(key, property)) {
        const auto value_start = document.find_first_not_of(" \t\r\n", property + key.size());
        if (value_start == std::string::npos)
            return false;
        std::size_t value_end = value_start;
        const auto first = document[value_start];
        if (first == '[' || first == '{') {
            std::vector<char> closing;
            bool in_string{};
            bool escaped{};
            for (std::size_t cursor = value_start; cursor < document.size(); ++cursor) {
                const auto character = document[cursor];
                if (in_string) {
                    if (escaped)
                        escaped = false;
                    else if (character == '\\')
                        escaped = true;
                    else if (character == '"')
                        in_string = false;
                    continue;
                }
                if (character == '"')
                    in_string = true;
                else if (character == '[')
                    closing.push_back(']');
                else if (character == '{')
                    closing.push_back('}');
                else if (character == ']' || character == '}') {
                    if (closing.empty() || closing.back() != character)
                        return false;
                    closing.pop_back();
                    if (closing.empty()) {
                        value_end = cursor + 1U;
                        break;
                    }
                }
            }
            if (value_end == value_start)
                return false;
        } else if (first == '"') {
            bool escaped{};
            for (std::size_t cursor = value_start + 1U; cursor < document.size(); ++cursor) {
                const auto character = document[cursor];
                if (escaped)
                    escaped = false;
                else if (character == '\\')
                    escaped = true;
                else if (character == '"') {
                    value_end = cursor + 1U;
                    break;
                }
            }
            if (value_end == value_start)
                return false;
        } else {
            value_end = document.find_first_of(",}", value_start);
            if (value_end == std::string::npos)
                return false;
        }
        auto erase_begin = property;
        auto erase_end = value_end;
        if (erase_end < document.size() && document[erase_end] == ',')
            ++erase_end;
        else if (erase_begin != 0U && document[erase_begin - 1U] == ',')
            --erase_begin;
        document.erase(erase_begin, erase_end - erase_begin);
        property = erase_begin;
    }
    return true;
}

/// Replaces one root-level JSON array with an empty array without confusing nested arrays or escaped strings.
/// @param document Compact JSON snapshot that owns the array property.
/// @param property_name Exact array property name, without JSON quotes.
/// @return True when exactly one syntactically bounded array property was replaced.
[[nodiscard]] bool empty_json_array_property(std::string& document, std::string_view property_name) {
    const auto key = std::string{"\""} + std::string{property_name} + "\":";
    const auto property = document.find(key);
    if (property == std::string::npos || document.find(key, property + key.size()) != std::string::npos)
        return false;
    const auto array_start = document.find_first_not_of(" \t\r\n", property + key.size());
    if (array_start == std::string::npos || document[array_start] != '[')
        return false;
    std::vector<char> closing;
    bool in_string{};
    bool escaped{};
    for (std::size_t cursor = array_start; cursor < document.size(); ++cursor) {
        const auto character = document[cursor];
        if (in_string) {
            if (escaped)
                escaped = false;
            else if (character == '\\')
                escaped = true;
            else if (character == '"')
                in_string = false;
            continue;
        }
        if (character == '"')
            in_string = true;
        else if (character == '[')
            closing.push_back(']');
        else if (character == '{')
            closing.push_back('}');
        else if (character == ']' || character == '}') {
            if (closing.empty() || closing.back() != character)
                return false;
            closing.pop_back();
            if (closing.empty()) {
                document.replace(array_start, cursor - array_start + 1U, "[]");
                return true;
            }
        }
    }
    return false;
}

/// Clears optional observed-layout shape handles when a newer snapshot is downgraded to a schema without coordinate maps.
/// @param document Compact JSON snapshot with object-group shape references.
/// @param property_name Exact scalar/null property name, without JSON quotes.
/// @return True when no shape references exist or every matching scalar/null value was replaced safely.
[[nodiscard]] bool clear_json_scalar_property(std::string& document, std::string_view property_name) {
    const auto key = std::string{"\""} + std::string{property_name} + "\":";
    bool found_any{};
    for (auto property = document.find(key); property != std::string::npos; property = document.find(key, property)) {
        found_any = true;
        const auto value_start = document.find_first_not_of(" \t\r\n", property + key.size());
        if (value_start == std::string::npos)
            return false;
        auto value_end = value_start;
        while (value_end < document.size() && document[value_end] != ',' && document[value_end] != '}')
            ++value_end;
        if (value_end == value_start)
            return false;
        document.replace(value_start, value_end - value_start, "null");
        property = value_start + 4U;
    }
    // Empty models and unprojected fixtures have no object shape handles to clear; absence is already compatible with
    // the older schema and must not make an otherwise valid migration fixture fail.
    return true;
}

/// Removes schema-v32 value-to-memory mappings to recreate the schema-v31 compatibility boundary.
/// @param snapshot Deterministic schema-v46 JSON emitted by the current encoder, or an older snapshot passed through
///        by a chained migration helper. This fixture only downgrades models with no memory-state facts or queued work.
/// @return Schema-v31 bytes without fabricated bit-coordinate mappings or address offsets, or no value for malformed metadata.
export [[nodiscard]] std::optional<std::string> schema_v31_snapshot_from_v32(std::string snapshot) {
    constexpr std::string_view schema_v46_marker{"\"schema\":46"};
    if (const auto current_schema = snapshot.find(schema_v46_marker); current_schema != std::string::npos) {
        // Schema v46 adds producer grouping. The v45 fixture must retain only the old union and mark its grouping lost.
        if (!erase_json_property(snapshot, "support_bundles") ||
            !erase_json_property(snapshot, "support_bundles_complete"))
            return std::nullopt;
        const auto marker_after_erasure = snapshot.find(schema_v46_marker);
        if (marker_after_erasure == std::string::npos)
            return std::nullopt;
        snapshot.replace(marker_after_erasure, schema_v46_marker.size(), "\"schema\":45");
    }
    constexpr std::string_view schema_v45_marker{"\"schema\":45"};
    if (const auto current_schema = snapshot.find(schema_v45_marker); current_schema != std::string::npos) {
        // This legacy fixture has no queued work, so removing the cursor-format layer is lossless.
        if (snapshot.find("\"pending_dependencies\":[]") == std::string::npos)
            return std::nullopt;
        // Remove properties in serialized key order because the fixture eraser only scans forward after each removal.
        if (!erase_json_property(snapshot, "pending_use_observation_drain_restores_completeness") ||
            !erase_json_property(snapshot, "pending_use_observation_relation_index"))
            return std::nullopt;
        // The compact JSON object orders keys lexicographically, so removing pending fields shifts the schema marker.
        const auto marker_after_erasure = snapshot.find(schema_v45_marker);
        if (marker_after_erasure == std::string::npos)
            return std::nullopt;
        snapshot.replace(marker_after_erasure, schema_v45_marker.size(), "\"schema\":41");
    }
    constexpr std::string_view schema_v41_marker{"\"schema\":41"};
    if (const auto current_schema = snapshot.find(schema_v41_marker); current_schema != std::string::npos) {
        // The legacy migration fixture has no memory-state facts, so the new source-fragment array needs no lossy
        // conversion before the older schema and rule-set downgrade chain begins.
        if (snapshot.find("\"memory_state_facts\":[]") == std::string::npos)
            return std::nullopt;
        // Schema v41's dependency queue is empty in this legacy fixture; remove the new fields before relabeling v40.
        if (!erase_json_property(snapshot, "pending_dependencies") ||
            !erase_json_property(snapshot, "pending_dependency_session_identity") ||
            !erase_json_property(snapshot, "pending_dependency_drain_restores_completeness"))
            return std::nullopt;
        const auto marker_after_erasure = snapshot.find(schema_v41_marker);
        if (marker_after_erasure == std::string::npos)
            return std::nullopt;
        snapshot.replace(marker_after_erasure, schema_v41_marker.size(), "\"schema\":40");
    }
    constexpr std::string_view schema_v40_marker{"\"schema\":40"};
    if (const auto current_schema = snapshot.find(schema_v40_marker); current_schema != std::string::npos) {
        if (snapshot.find("\"memory_state_facts\":[]") == std::string::npos)
            return std::nullopt;
        snapshot.replace(current_schema, schema_v40_marker.size(), "\"schema\":39");
    }
    constexpr std::string_view schema_v39_marker{"\"schema\":39"};
    if (const auto current_schema = snapshot.find(schema_v39_marker); current_schema != std::string::npos) {
        // Schema v39 adds caller guard-field bindings; the empty-state migration fixture has no route rows to strip.
        if (snapshot.find("\"memory_state_facts\":[]") == std::string::npos)
            return std::nullopt;
        snapshot.replace(current_schema, schema_v39_marker.size(), "\"schema\":38");
    }
    constexpr std::string_view schema_v38_marker{"\"schema\":38"};
    if (snapshot.find(schema_v38_marker) != std::string::npos) {
        // Schema v38 records recursive stack-activation ambiguity on object views; old snapshots conservatively omit it.
        if (!erase_json_property(snapshot, "stack_activation_ambiguous"))
            return std::nullopt;
        // Removing object-view properties can shift the root schema field, so locate it again before rewriting.
        const auto current_schema = snapshot.find(schema_v38_marker);
        if (current_schema == std::string::npos)
            return std::nullopt;
        snapshot.replace(current_schema, schema_v38_marker.size(), "\"schema\":37");
    }
    constexpr std::string_view schema_v37_marker{"\"schema\":37"};
    if (const auto current_schema = snapshot.find(schema_v37_marker); current_schema != std::string::npos) {
        // Schema v37 adds typed invocation caller contexts; this migration fixture has no memory-state routes.
        if (snapshot.find("\"memory_state_facts\":[]") == std::string::npos)
            return std::nullopt;
        snapshot.replace(current_schema, schema_v37_marker.size(), "\"schema\":36");
    }
    constexpr std::string_view schema_v36_marker{"\"schema\":36"};
    if (const auto current_schema = snapshot.find(schema_v36_marker); current_schema != std::string::npos) {
        // Schema v36 adds invocation address offsets; an empty memory-state table has no routes to strip.
        if (snapshot.find("\"memory_state_facts\":[]") == std::string::npos)
            return std::nullopt;
        snapshot.replace(current_schema, schema_v36_marker.size(), "\"schema\":35");
    }
    constexpr std::string_view schema_v35_marker{"\"schema\":35"};
    if (const auto current_schema = snapshot.find(schema_v35_marker); current_schema != std::string::npos) {
        // Schema v35 can only be relabeled as v34 when its new memory-state bit maps are absent.
        if (snapshot.find("\"memory_state_facts\":[]") == std::string::npos)
            return std::nullopt;
        snapshot.replace(current_schema, schema_v35_marker.size(), "\"schema\":34");
    }
    constexpr std::string_view schema_v34_marker{"\"schema\":34"};
    if (const auto current_schema = snapshot.find(schema_v34_marker); current_schema != std::string::npos) {
        // This migration fixture intentionally has no memory-state rows, so neither v33 STORE contexts nor v34
        // invocation routes contribute to its canonical model identity.
        if (snapshot.find("\"memory_state_facts\":[]") == std::string::npos)
            return std::nullopt;
        snapshot.replace(current_schema, schema_v34_marker.size(), "\"schema\":33");
    }
    constexpr std::string_view schema_v33_marker{"\"schema\":33"};
    if (const auto current_schema = snapshot.find(schema_v33_marker); current_schema != std::string::npos) {
        // Schema v33 added typed STORE contexts, so only an empty state table can be relabelled as v32.
        if (snapshot.find("\"memory_state_facts\":[]") == std::string::npos)
            return std::nullopt;
        snapshot.replace(current_schema, schema_v33_marker.size(), "\"schema\":32");
    }
    constexpr std::string_view schema_marker{"\"schema\":32"};
    if (snapshot.find(schema_marker) == std::string::npos)
        return snapshot;
    if (!erase_json_property(snapshot, "bit_mappings") ||
        !empty_json_array_property(snapshot, "observed_layout_shapes") ||
        !clear_json_scalar_property(snapshot, "observed_layout_shape"))
        return std::nullopt;
    constexpr std::string_view current_rules_marker{
        "\"rule_set_version\":\"program-semantic-model.rules.v22\""};
    constexpr std::string_view newest_rules_marker{
        "\"rule_set_version\":\"program-semantic-model.rules.v23\""};
    constexpr std::string_view latest_rules_marker{
        "\"rule_set_version\":\"program-semantic-model.rules.v24\""};
    constexpr std::string_view latest_rules_marker_v25{
        "\"rule_set_version\":\"program-semantic-model.rules.v25\""};
    constexpr std::string_view latest_rules_marker_v26{
        "\"rule_set_version\":\"program-semantic-model.rules.v26\""};
    constexpr std::string_view latest_rules_marker_v27{
        "\"rule_set_version\":\"program-semantic-model.rules.v27\""};
    constexpr std::string_view latest_rules_marker_v28{
        "\"rule_set_version\":\"program-semantic-model.rules.v28\""};
    // Rule v28 changes one memory alternative from a singular STORE source to a fragment set. This fixture has no
    // memory-state rows, so it can safely exercise the historical chain after restoring its v27 identity vocabulary.
    if (const auto rules_marker = snapshot.find(latest_rules_marker_v28); rules_marker != std::string::npos)
        snapshot.replace(rules_marker, latest_rules_marker_v28.size(),
                         "\"rule_set_version\":\"program-semantic-model.rules.v27\"");
    // Rule v27 changes caller-guard projection semantics, while v28 changes memory-state source shape. Downgrade each
    // vocabulary independently from the schema so this fixture reaches its historical schema-v31 boundary.
    if (const auto rules_marker = snapshot.find(latest_rules_marker_v27); rules_marker != std::string::npos)
        snapshot.replace(rules_marker, latest_rules_marker_v27.size(),
                         "\"rule_set_version\":\"program-semantic-model.rules.v26\"");
    if (const auto rules_marker = snapshot.find(latest_rules_marker_v26); rules_marker != std::string::npos)
        snapshot.replace(rules_marker, latest_rules_marker_v26.size(),
                         "\"rule_set_version\":\"program-semantic-model.rules.v25\"");
    if (const auto rules_marker = snapshot.find(latest_rules_marker_v25); rules_marker != std::string::npos)
        snapshot.replace(rules_marker, latest_rules_marker_v25.size(),
                         "\"rule_set_version\":\"program-semantic-model.rules.v24\"");
    if (const auto rules_marker = snapshot.find(latest_rules_marker); rules_marker != std::string::npos)
        snapshot.replace(rules_marker, latest_rules_marker.size(),
                         "\"rule_set_version\":\"program-semantic-model.rules.v23\"");
    if (const auto rules_marker = snapshot.find(newest_rules_marker); rules_marker != std::string::npos)
        snapshot.replace(rules_marker, newest_rules_marker.size(),
                         "\"rule_set_version\":\"program-semantic-model.rules.v22\"");
    if (const auto rules_marker = snapshot.find(current_rules_marker); rules_marker != std::string::npos)
        snapshot.replace(rules_marker, current_rules_marker.size(),
                         "\"rule_set_version\":\"program-semantic-model.rules.v21\"");
    else
        return std::nullopt;
    const auto marker = snapshot.find(schema_marker);
    snapshot.replace(marker, schema_marker.size(), "\"schema\":31");
    return snapshot;
}

/// Removes schema-v31 pointee-capability metadata to recreate the schema-v30 compatibility boundary.
/// @param snapshot Deterministic schema-v32 JSON emitted by the current semantic snapshot encoder, or an older
///        snapshot passed through by a chained migration helper.
/// @return Schema-v30 bytes with directional bounds but no fabricated pointer capabilities.
export [[nodiscard]] std::optional<std::string> schema_v30_snapshot_from_v31(std::string snapshot) {
    auto schema_v31 = schema_v31_snapshot_from_v32(std::move(snapshot));
    if (!schema_v31)
        return std::nullopt;
    snapshot = std::move(*schema_v31);
    constexpr std::string_view schema_marker{"\"schema\":31"};
    if (snapshot.find(schema_marker) == std::string::npos)
        return snapshot;
    if (!erase_json_property(snapshot, "pointer_capability"))
        return std::nullopt;
    constexpr std::string_view current_rules_marker{
        "\"rule_set_version\":\"program-semantic-model.rules.v21\""};
    if (const auto rules_marker = snapshot.find(current_rules_marker); rules_marker != std::string::npos)
        snapshot.replace(rules_marker, current_rules_marker.size(),
                         "\"rule_set_version\":\"program-semantic-model.rules.v20\"");
    else
        return std::nullopt;
    const auto marker = snapshot.find(schema_marker);
    snapshot.replace(marker, schema_marker.size(), "\"schema\":30");
    return snapshot;
}

/// Removes schema-v30 type-bound metadata to recreate the schema-v29 compatibility boundary.
/// @param snapshot Deterministic schema-v31 JSON emitted by the current semantic snapshot encoder, or an older
///        snapshot passed through by a chained migration helper.
/// @return Schema-v29 bytes with historical symmetric type observations, or no value for a malformed v30 payload.
export [[nodiscard]] std::optional<std::string> schema_v29_snapshot_from_v30(std::string snapshot) {
    auto schema_v30 = schema_v30_snapshot_from_v31(std::move(snapshot));
    if (!schema_v30)
        return std::nullopt;
    snapshot = std::move(*schema_v30);
    constexpr std::string_view schema_marker{"\"schema\":30"};
    if (snapshot.find(schema_marker) == std::string::npos)
        return snapshot;
    if (!erase_json_property(snapshot, "bound"))
        return std::nullopt;
    constexpr std::string_view current_rules_marker{
        "\"rule_set_version\":\"program-semantic-model.rules.v20\""};
    if (const auto rules_marker = snapshot.find(current_rules_marker); rules_marker != std::string::npos)
        snapshot.replace(rules_marker, current_rules_marker.size(),
                         "\"rule_set_version\":\"program-semantic-model.rules.v19\"");
    else
        return std::nullopt;
    const auto marker = snapshot.find(schema_marker);
    snapshot.replace(marker, schema_marker.size(), "\"schema\":29");
    return snapshot;
}

/// Removes schema-v29 region coordinates to recreate the schema-v28 compatibility boundary.
/// @param snapshot Deterministic schema-v30-or-older JSON emitted by the semantic snapshot encoder.
/// @return Schema-v28 bytes with no fabricated byte coordinates, or no value for a malformed v29-or-newer payload.
export [[nodiscard]] std::optional<std::string> schema_v28_snapshot_from_v29(std::string snapshot) {
    auto schema_v29 = schema_v29_snapshot_from_v30(std::move(snapshot));
    if (!schema_v29)
        return std::nullopt;
    snapshot = std::move(*schema_v29);
    constexpr std::string_view schema_marker{"\"schema\":29"};
    if (snapshot.find(schema_marker) == std::string::npos)
        return snapshot;
    if (!erase_json_property(snapshot, "region_displacement"))
        return std::nullopt;
    constexpr std::string_view current_rules_marker{
        "\"rule_set_version\":\"program-semantic-model.rules.v19\""};
    constexpr std::string_view previous_rules_marker{
        "\"rule_set_version\":\"program-semantic-model.rules.v18\""};
    auto rules_marker = snapshot.find(current_rules_marker);
    auto source_rules_marker = current_rules_marker;
    if (rules_marker == std::string::npos) {
        rules_marker = snapshot.find(previous_rules_marker);
        source_rules_marker = previous_rules_marker;
    }
    if (rules_marker == std::string::npos)
        return std::nullopt;
    snapshot.replace(rules_marker, source_rules_marker.size(),
                     "\"rule_set_version\":\"program-semantic-model.rules.v17\"");
    const auto marker = snapshot.find(schema_marker);
    snapshot.replace(marker, schema_marker.size(), "\"schema\":28");
    return snapshot;
}

/// Removes the schema-v28 region and pointer-flow tables to recreate the schema-v27 compatibility boundary.
/// @param snapshot Deterministic schema-v28-or-newer JSON emitted by the current semantic snapshot encoder, or an
///        older snapshot passed through by a chained migration helper.
/// @return Schema-v27 bytes with no fabricated abstract-memory facts, or no value for a malformed v28 payload.
export [[nodiscard]] std::optional<std::string> schema_v27_snapshot_from_v28(std::string snapshot) {
    auto schema_v28 = schema_v28_snapshot_from_v29(std::move(snapshot));
    if (!schema_v28)
        return std::nullopt;
    snapshot = std::move(*schema_v28);
    constexpr std::string_view schema_marker{"\"schema\":28"};
    if (snapshot.find(schema_marker) == std::string::npos)
        return snapshot;
    if (!erase_json_property(snapshot, "abstract_regions") ||
        !erase_json_property(snapshot, "abstract_region") ||
        !erase_json_property(snapshot, "lifetime_epoch") ||
        !erase_json_property(snapshot, "points_to_facts") ||
        !erase_json_property(snapshot, "escape_facts"))
        return std::nullopt;
    const auto rules_marker = snapshot.find("\"rule_set_version\":\"program-semantic-model.rules.v17\"");
    if (rules_marker == std::string::npos)
        return std::nullopt;
    snapshot.replace(rules_marker,
                     std::string_view{"\"rule_set_version\":\"program-semantic-model.rules.v17\""}.size(),
                     "\"rule_set_version\":\"program-semantic-model.rules.v16\"");
    const auto marker = snapshot.find(schema_marker);
    snapshot.replace(marker, schema_marker.size(), "\"schema\":27");
    return snapshot;
}

/// Removes the schema-v27 use-role table to recreate the schema-v26 compatibility boundary.
/// @param snapshot Deterministic schema-v27-or-newer JSON emitted by the current semantic snapshot encoder.
/// @return Schema-v26 bytes with no fabricated use-role observations, or no value for a malformed newer payload.
export [[nodiscard]] std::optional<std::string> schema_v26_snapshot_from_v27(std::string snapshot) {
    auto schema_v27 = schema_v27_snapshot_from_v28(std::move(snapshot));
    if (!schema_v27)
        return std::nullopt;
    snapshot = std::move(*schema_v27);
    constexpr std::string_view schema_marker{"\"schema\":27"};
    if (snapshot.find(schema_marker) == std::string::npos)
        return snapshot;
    if (!erase_json_property(snapshot, "use_observations"))
        return std::nullopt;
    const auto rules_marker = snapshot.find("\"rule_set_version\":\"program-semantic-model.rules.v16\"");
    if (rules_marker == std::string::npos)
        return std::nullopt;
    snapshot.replace(rules_marker,
                     std::string_view{"\"rule_set_version\":\"program-semantic-model.rules.v16\""}.size(),
                     "\"rule_set_version\":\"program-semantic-model.rules.v15\"");
    const auto marker = snapshot.find(schema_marker);
    snapshot.replace(marker, schema_marker.size(), "\"schema\":26");
    return snapshot;
}

/// Removes the schema-v26 exhaustive-module attestation to recreate the schema-v25 migration boundary.
/// @param snapshot Deterministic schema-v26 or newer JSON emitted by the current semantic snapshot encoder.
/// @return Schema-v25 bytes with the newer completeness claim removed, or no value when the source is stale.
export [[nodiscard]] std::optional<std::string> schema_v25_snapshot_from_v26(std::string snapshot) {
    auto schema_v26 = schema_v26_snapshot_from_v27(std::move(snapshot));
    if (!schema_v26)
        return std::nullopt;
    snapshot = std::move(*schema_v26);
    constexpr std::string_view schema_marker{"\"schema\":26"};
    if (snapshot.find(schema_marker) == std::string::npos ||
        !erase_json_property(snapshot, "module_mapping_is_complete"))
        return std::nullopt;
    const auto manifest_version = snapshot.find("\"manifest_version\":3");
    if (manifest_version != std::string::npos)
        snapshot.replace(manifest_version, std::string_view{"\"manifest_version\":3"}.size(),
                         "\"manifest_version\":2");
    const auto marker = snapshot.find(schema_marker);
    snapshot.replace(marker, schema_marker.size(), "\"schema\":25");
    return snapshot;
}

/// Removes the schema-v25 callback provenance field to recreate the immediately preceding schema-v24 contract.
/// @param snapshot Deterministic schema-v25 through schema-v27 JSON emitted by the current semantic snapshot encoder.
/// @return Schema-v24 bytes when no callback relation requires the new field, or no value when unsafe to downgrade.
export [[nodiscard]] std::optional<std::string> schema_v24_snapshot_from_v25(std::string snapshot) {
    auto schema_v26 = schema_v26_snapshot_from_v27(std::move(snapshot));
    if (!schema_v26)
        return std::nullopt;
    snapshot = std::move(*schema_v26);
    if (snapshot.find("\"schema\":26") != std::string::npos) {
        auto schema_v25 = schema_v25_snapshot_from_v26(std::move(snapshot));
        if (!schema_v25)
            return std::nullopt;
        snapshot = std::move(*schema_v25);
    }
    constexpr std::string_view schema_marker{"\"schema\":25"};
    if (snapshot.find(schema_marker) == std::string::npos)
        return std::nullopt;

    // Schema 24 has no place to retain a provider callback-contract identity, so refuse to erase nonempty IDs.
    const std::string property_key{"\"environment_contract_id\":"};
    for (auto property = snapshot.find(property_key); property != std::string::npos;
         property = snapshot.find(property_key, property + property_key.size())) {
        const auto value = snapshot.find_first_not_of(" \t\r\n", property + property_key.size());
        if (value == std::string::npos || value + 1U >= snapshot.size() || snapshot[value] != '"' ||
            snapshot[value + 1U] != '"')
            return std::nullopt;
    }
    if (!erase_json_property(snapshot, "environment_contract_id"))
        return std::nullopt;
    const auto marker = snapshot.find(schema_marker);
    snapshot.replace(marker, schema_marker.size(), "\"schema\":24");
    return snapshot;
}

/// Removes optional table-metadata evidence to reproduce the schema-v23 persistence boundary.
/// @param snapshot Deterministic schema-v24 or callback-free schema-v25 JSON emitted by the production encoder.
/// @return Schema-v23 bytes with all earlier machine facts retained, or no value when conversion is unsafe.
export [[nodiscard]] std::optional<std::string> schema_v23_snapshot_from_v24(std::string snapshot) {
    auto schema_v26 = schema_v26_snapshot_from_v27(std::move(snapshot));
    if (!schema_v26)
        return std::nullopt;
    snapshot = std::move(*schema_v26);
    if (snapshot.find("\"schema\":26") != std::string::npos ||
        snapshot.find("\"schema\":25") != std::string::npos) {
        auto schema_v24 = schema_v24_snapshot_from_v25(std::move(snapshot));
        if (!schema_v24)
            return std::nullopt;
        snapshot = std::move(*schema_v24);
    }
    if (snapshot.find("\"schema\":24") == std::string::npos ||
        !erase_json_property(snapshot, "virtual_table_metadata"))
        return std::nullopt;
    const auto marker = snapshot.find("\"schema\":24");
    if (marker == std::string::npos)
        return std::nullopt;
    snapshot.replace(marker, std::string_view{"\"schema\":24"}.size(), "\"schema\":23");
    return snapshot;
}

/// Downgrades image-set provenance to the schema-v22 data-manifest contract.
/// @param snapshot Deterministic schema-v23, schema-v24, or callback-free current schema-v25 JSON.
/// @return Schema-v22 bytes with the image-set field removed and its data contract marked version one.
export [[nodiscard]] std::optional<std::string> schema_v22_snapshot_from_v23(std::string snapshot);

/// Removes current image-set/data provenance and schema-v21 body provenance before reproducing schema-v20.
/// @param snapshot Deterministic schema-v23 JSON emitted by the production semantic snapshot encoder.
/// @return Schema-v20 bytes with durable node/edge/storage identities retained, or no value when stale.
export [[nodiscard]] std::optional<std::string> schema_v20_snapshot_from_v21(std::string snapshot) {
    auto schema_v26 = schema_v26_snapshot_from_v27(std::move(snapshot));
    if (!schema_v26)
        return std::nullopt;
    snapshot = std::move(*schema_v26);
    if (snapshot.find("\"schema\":26") != std::string::npos ||
        snapshot.find("\"schema\":25") != std::string::npos ||
        snapshot.find("\"schema\":24") != std::string::npos ||
        snapshot.find("\"schema\":23") != std::string::npos) {
        auto schema_v22 = schema_v22_snapshot_from_v23(std::move(snapshot));
        if (!schema_v22)
            return std::nullopt;
        snapshot = std::move(*schema_v22);
    }
    if (snapshot.find("\"schema\":22") != std::string::npos) {
        if (!erase_json_property(snapshot, "data_manifest"))
            return std::nullopt;
        const auto marker = snapshot.find("\"schema\":22");
        if (marker == std::string::npos)
            return std::nullopt;
        snapshot.replace(marker, std::string_view{"\"schema\":22"}.size(), "\"schema\":21");
    }
    if (snapshot.find("\"schema\":21") == std::string::npos ||
        !erase_json_property(snapshot, "source_body_manifest_id") ||
        !erase_json_property(snapshot, "source_body_content_id") ||
        !erase_json_property(snapshot, "source_instruction_count") ||
        !erase_json_property(snapshot, "source_exact_instruction_count") ||
        !erase_json_property(snapshot, "source_observed_byte_count") ||
        !erase_json_property(snapshot, "source_body_bytes_complete") ||
        !erase_json_property(snapshot, "source_body_ranges"))
        return std::nullopt;
    const auto marker = snapshot.find("\"schema\":21");
    if (marker == std::string::npos)
        return std::nullopt;
    snapshot.replace(marker, std::string_view{"\"schema\":21"}.size(), "\"schema\":20");
    return snapshot;
}

/// Removes schema-v22 source-data provenance to expose the schema-v21 source-body compatibility boundary.
/// @param snapshot Deterministic schema-v22 through schema-v25 JSON emitted by the production encoder.
/// @return Schema-v21 bytes with all source-body facts retained, or no value when the source shape is stale.
export [[nodiscard]] std::optional<std::string> schema_v21_snapshot_from_v22(std::string snapshot) {
    auto schema_v26 = schema_v26_snapshot_from_v27(std::move(snapshot));
    if (!schema_v26)
        return std::nullopt;
    snapshot = std::move(*schema_v26);
    if (snapshot.find("\"schema\":26") != std::string::npos ||
        snapshot.find("\"schema\":25") != std::string::npos ||
        snapshot.find("\"schema\":24") != std::string::npos ||
        snapshot.find("\"schema\":23") != std::string::npos) {
        auto schema_v22 = schema_v22_snapshot_from_v23(std::move(snapshot));
        if (!schema_v22)
            return std::nullopt;
        snapshot = std::move(*schema_v22);
    }
    if (snapshot.find("\"schema\":22") == std::string::npos || !erase_json_property(snapshot, "data_manifest"))
        return std::nullopt;
    const auto marker = snapshot.find("\"schema\":22");
    if (marker == std::string::npos)
        return std::nullopt;
    snapshot.replace(marker, std::string_view{"\"schema\":22"}.size(), "\"schema\":21");
    return snapshot;
}

/// Downgrades image-set provenance to the schema-v22 data-manifest contract.
/// @param snapshot Deterministic schema-v23, schema-v24, or callback-free schema-v25 JSON from the encoder.
/// @return Schema-v22 bytes with the image-set field removed and its data contract marked version one.
export [[nodiscard]] std::optional<std::string> schema_v22_snapshot_from_v23(std::string snapshot) {
    auto schema_v26 = schema_v26_snapshot_from_v27(std::move(snapshot));
    if (!schema_v26)
        return std::nullopt;
    snapshot = std::move(*schema_v26);
    if (snapshot.find("\"schema\":26") != std::string::npos ||
        snapshot.find("\"schema\":25") != std::string::npos ||
        snapshot.find("\"schema\":24") != std::string::npos) {
        auto schema_v23 = schema_v23_snapshot_from_v24(std::move(snapshot));
        if (!schema_v23)
            return std::nullopt;
        snapshot = std::move(*schema_v23);
    }
    if (snapshot.find("\"schema\":23") == std::string::npos ||
        !erase_json_property(snapshot, "derived_image_set_content_id"))
        return std::nullopt;
    const auto manifest_version = snapshot.find("\"manifest_version\":2");
    const auto schema = snapshot.find("\"schema\":23");
    if (manifest_version == std::string::npos || schema == std::string::npos)
        return std::nullopt;
    snapshot.replace(manifest_version, std::string_view{"\"manifest_version\":2"}.size(),
                     "\"manifest_version\":1");
    const auto downgraded_schema = snapshot.find("\"schema\":23");
    snapshot.replace(downgraded_schema, std::string_view{"\"schema\":23"}.size(), "\"schema\":22");
    return snapshot;
}

/// Removes durable node/edge/storage identity directories to reproduce the schema-v19 compatibility boundary.
/// @param snapshot Deterministic schema-v20 JSON emitted by the production semantic snapshot encoder, or current
/// schema-v21 through schema-v25 bytes whose newer provenance rows are first removed by the downgrade helpers.
/// @return Schema-v19 bytes with module mappings retained and new identity fields removed, or no value when stale.
export [[nodiscard]] std::optional<std::string> schema_v19_snapshot_from_v20(std::string snapshot) {
    auto schema_v26 = schema_v26_snapshot_from_v27(std::move(snapshot));
    if (!schema_v26)
        return std::nullopt;
    snapshot = std::move(*schema_v26);
    if (snapshot.find("\"schema\":26") != std::string::npos ||
        snapshot.find("\"schema\":25") != std::string::npos ||
        snapshot.find("\"schema\":24") != std::string::npos ||
        snapshot.find("\"schema\":23") != std::string::npos ||
        snapshot.find("\"schema\":22") != std::string::npos ||
        snapshot.find("\"schema\":21") != std::string::npos) {
        auto schema_v20 = schema_v20_snapshot_from_v21(std::move(snapshot));
        if (!schema_v20)
            return std::nullopt;
        snapshot = std::move(*schema_v20);
    }
    if (snapshot.find("\"schema\":20") == std::string::npos ||
        !erase_json_property(snapshot, "cfg_edge_identities") ||
        !erase_json_property(snapshot, "global_storage_identities") ||
        !erase_json_property(snapshot, "anchor_material") ||
        !erase_json_property(snapshot, "stable_anchor") ||
        !erase_json_property(snapshot, "canonical_identity") ||
        !erase_json_property(snapshot, "stability"))
        return std::nullopt;
    const auto marker = snapshot.find("\"schema\":20");
    if (marker == std::string::npos)
        return std::nullopt;
    snapshot.replace(marker, std::string_view{"\"schema\":20"}.size(), "\"schema\":19");
    return snapshot;
}

/// Removes module-relative source mappings before converting schema v19 to schema v18.
/// @param snapshot Deterministic schema-v19 JSON emitted by the production semantic snapshot encoder.
/// @return Schema-v18 bytes with all earlier fields retained, or no value when the source shape is stale.
export [[nodiscard]] std::optional<std::string> schema_v18_snapshot_from_v19(std::string snapshot) {
    auto schema_v26 = schema_v26_snapshot_from_v27(std::move(snapshot));
    if (!schema_v26)
        return std::nullopt;
    snapshot = std::move(*schema_v26);
    if (snapshot.find("\"schema\":26") != std::string::npos ||
        snapshot.find("\"schema\":25") != std::string::npos ||
        snapshot.find("\"schema\":24") != std::string::npos ||
        snapshot.find("\"schema\":23") != std::string::npos ||
        snapshot.find("\"schema\":22") != std::string::npos ||
        snapshot.find("\"schema\":21") != std::string::npos ||
        snapshot.find("\"schema\":20") != std::string::npos) {
        auto schema_v19 = schema_v19_snapshot_from_v20(std::move(snapshot));
        if (!schema_v19)
            return std::nullopt;
        snapshot = std::move(*schema_v19);
    }
    if (snapshot.find("\"schema\":19") == std::string::npos ||
        !erase_json_property(snapshot, "source_manifest") ||
        !erase_json_property(snapshot, "module_identity") ||
        !erase_json_property(snapshot, "module_relative_entry"))
        return std::nullopt;
    const auto marker = snapshot.find("\"schema\":19");
    if (marker == std::string::npos)
        return std::nullopt;
    snapshot.replace(marker, std::string_view{"\"schema\":19"}.size(), "\"schema\":18");
    return snapshot;
}

/// Removes typed function profiles to construct the immediately preceding schema-v17 boundary.
/// @param snapshot Deterministic schema-v19 JSON emitted by the production semantic snapshot encoder.
/// @return Schema-v17 bytes with all pre-v18 fields retained, or no value when the source shape is stale.
export [[nodiscard]] std::optional<std::string> schema_v17_snapshot_from_v18(std::string snapshot) {
    auto schema_v26 = schema_v26_snapshot_from_v27(std::move(snapshot));
    if (!schema_v26)
        return std::nullopt;
    snapshot = std::move(*schema_v26);
    if (snapshot.find("\"schema\":26") != std::string::npos ||
        snapshot.find("\"schema\":25") != std::string::npos ||
        snapshot.find("\"schema\":24") != std::string::npos ||
        snapshot.find("\"schema\":23") != std::string::npos ||
        snapshot.find("\"schema\":22") != std::string::npos ||
        snapshot.find("\"schema\":21") != std::string::npos ||
        snapshot.find("\"schema\":20") != std::string::npos ||
        snapshot.find("\"schema\":19") != std::string::npos) {
        auto schema_v18 = schema_v18_snapshot_from_v19(std::move(snapshot));
        if (!schema_v18)
            return std::nullopt;
        snapshot = std::move(*schema_v18);
    }
    if (snapshot.find("\"schema\":18") == std::string::npos ||
        !erase_json_property(snapshot, "calling_convention_profile") ||
        !erase_json_property(snapshot, "machine_effect_profile") ||
        !erase_json_property(snapshot, "memory_big_endian"))
        return std::nullopt;
    const auto marker = snapshot.find("\"schema\":18");
    if (marker == std::string::npos)
        return std::nullopt;
    snapshot.replace(marker, std::string_view{"\"schema\":18"}.size(), "\"schema\":17");
    return snapshot;
}

/// Removes machine-data content identities to construct the immediately preceding schema-v16 boundary.
/// @param snapshot Deterministic schema-v19 JSON emitted by the production semantic snapshot encoder.
/// @return Schema-v16 bytes with all prior fields retained, or no value when the source shape is stale.
export [[nodiscard]] std::optional<std::string> schema_v16_snapshot_from_v17(std::string snapshot) {
    auto schema_v26 = schema_v26_snapshot_from_v27(std::move(snapshot));
    if (!schema_v26)
        return std::nullopt;
    snapshot = std::move(*schema_v26);
    if (snapshot.find("\"schema\":26") != std::string::npos ||
        snapshot.find("\"schema\":25") != std::string::npos ||
        snapshot.find("\"schema\":24") != std::string::npos ||
        snapshot.find("\"schema\":23") != std::string::npos ||
        snapshot.find("\"schema\":22") != std::string::npos ||
        snapshot.find("\"schema\":21") != std::string::npos ||
        snapshot.find("\"schema\":20") != std::string::npos ||
        snapshot.find("\"schema\":19") != std::string::npos ||
        snapshot.find("\"schema\":18") != std::string::npos) {
        auto schema_v17 = schema_v17_snapshot_from_v18(std::move(snapshot));
        if (!schema_v17)
            return std::nullopt;
        snapshot = std::move(*schema_v17);
    }
    if (snapshot.find("\"schema\":17") == std::string::npos ||
        !erase_json_property(snapshot, "image_content_id"))
        return std::nullopt;
    const auto marker = snapshot.find("\"schema\":17");
    if (marker == std::string::npos)
        return std::nullopt;
    snapshot.replace(marker, std::string_view{"\"schema\":17"}.size(), "\"schema\":16");
    return snapshot;
}
/// Removes the schema-v16 build-policy field to construct the schema-v15 compatibility boundary.
/// @param snapshot Deterministic schema-v17 JSON emitted by the production semantic snapshot encoder.
/// @return Schema-v15 bytes with all older semantic facts retained, or no value if conversion is unsafe.
export [[nodiscard]] std::optional<std::string> schema_v15_snapshot_from_v17(std::string snapshot) {
    auto schema_v16 = schema_v16_snapshot_from_v17(std::move(snapshot));
    if (!schema_v16 || !erase_json_property(*schema_v16, "build_policy_manifest"))
        return std::nullopt;
    const auto marker = schema_v16->find("\"schema\":16");
    if (marker == std::string::npos)
        return std::nullopt;
    schema_v16->replace(marker, std::string_view{"\"schema\":16"}.size(), "\"schema\":15");
    return schema_v16;
}

/// Downgrades the current memory-state schema to v13, whose object views carried origins but no point-state facts.
/// @param snapshot Deterministic schema-v17 JSON emitted by the production semantic snapshot encoder.
/// @return Compatible schema-v13 bytes without memory-state facts, or no value if the source schema is stale.
export [[nodiscard]] std::optional<std::string> schema_v13_snapshot_from_v17(std::string snapshot) {
    auto schema_v16 = schema_v16_snapshot_from_v17(std::move(snapshot));
    if (!schema_v16 || !erase_json_property(*schema_v16, "build_policy_manifest") ||
        !erase_json_property(*schema_v16, "external_lifetime_effect_contracts") ||
        !erase_json_property(*schema_v16, "memory_state_facts"))
        return std::nullopt;
    const auto marker = schema_v16->find("\"schema\":16");
    if (marker == std::string::npos)
        return std::nullopt;
    schema_v16->replace(marker, std::string_view{"\"schema\":16"}.size(), "\"schema\":13");
    return schema_v16;
}

/// Downgrades the current schema to v12, whose object views carried no origin or memory-state facts.
/// @param snapshot Deterministic schema-v17 JSON emitted by the production semantic snapshot encoder.
/// @return Compatible schema-v12 bytes without v13/v14 facts, or no value if the source schema is stale.
export [[nodiscard]] std::optional<std::string> schema_v12_snapshot_from_v17(std::string snapshot) {
    auto schema_v13 = schema_v13_snapshot_from_v17(std::move(snapshot));
    if (!schema_v13 || !erase_json_property(*schema_v13, "origin"))
        return std::nullopt;
    const auto marker = schema_v13->find("\"schema\":13");
    if (marker == std::string::npos)
        return std::nullopt;
    schema_v13->replace(marker, std::string_view{"\"schema\":13"}.size(), "\"schema\":12");
    return schema_v13;
}

/// Produces a valid schema-v7 snapshot by removing fields introduced after that compatibility boundary.
/// @param snapshot Deterministic schema-v17 JSON emitted by the production semantic snapshot encoder.
/// @return A compatible schema-v7 JSON value, or no value if the current encoding shape changed unexpectedly.
[[nodiscard]] std::optional<std::string> schema_v7_snapshot_from_v17(std::string snapshot) {
    const auto schema_v12 = schema_v12_snapshot_from_v17(std::move(snapshot));
    if (!schema_v12)
        return std::nullopt;
    snapshot = *schema_v12;
    const auto schema_marker = snapshot.find("\"schema\":12");
    if (schema_marker == std::string::npos)
        return std::nullopt;

    // Schemas 9-11 add masks, signed displacements, and projected-field provenance; remove these properties without
    // disturbing commas or surrounding rows so the downgraded fixture is valid at its declared schema.
    for (const auto* property_name : {"left_operand_mask", "right_operand_mask", "byte_displacement",
                                      "projection_source_field", "projection_call_occurrence",
                                      "projection_actual_occurrence", "projection_byte_displacement",
                                      "observed_layout_shape"}) {
        const auto property_text = std::string{"\""} + property_name + "\":";
        for (auto property = snapshot.find(property_text); property != std::string::npos;
             property = snapshot.find(property_text, property)) {
            const auto colon = snapshot.find(':', property);
            if (colon == std::string::npos)
                return std::nullopt;
            const auto value_start = snapshot.find_first_not_of(" \t\r\n", colon + 1U);
            if (value_start == std::string::npos)
                return std::nullopt;
            auto value_end = value_start;
            while (value_end < snapshot.size() && snapshot[value_end] != ',' && snapshot[value_end] != '}')
                ++value_end;
            if (value_end == value_start)
                return std::nullopt;
            auto erase_begin = property;
            auto erase_end = value_end;
            if (erase_end < snapshot.size() && snapshot[erase_end] == ',')
                ++erase_end;
            else if (erase_begin != 0U && snapshot[erase_begin - 1U] == ',')
                --erase_begin;
            snapshot.erase(erase_begin, erase_end - erase_begin);
            property = erase_begin;
        }
    }

    // Route formulas are the schema-v8 addition. Remove the complete JSON array with string-aware bracket matching
    // so the legacy fixture contains no future property and remains valid even when a route has nested arrays.
    for (const auto* property_name : {"guard_alternatives", "observed_layout_shapes"}) {
      const auto property_text = std::string{"\""} + property_name + "\":";
      for (auto property = snapshot.find(property_text); property != std::string::npos;
           property = snapshot.find(property_text, property)) {
        const auto colon = snapshot.find(':', property);
        if (colon == std::string::npos)
            return std::nullopt;
        const auto array_start = snapshot.find_first_not_of(" \t\r\n", colon + 1U);
        if (array_start == std::string::npos || snapshot[array_start] != '[')
            return std::nullopt;
        std::size_t depth{};
        bool in_string{};
        bool escaped{};
        std::size_t array_end = std::string::npos;
        for (std::size_t cursor = array_start; cursor < snapshot.size(); ++cursor) {
            const auto character = snapshot[cursor];
            if (in_string) {
                if (escaped)
                    escaped = false;
                else if (character == '\\')
                    escaped = true;
                else if (character == '"')
                    in_string = false;
                continue;
            }
            if (character == '"')
                in_string = true;
            else if (character == '[')
                ++depth;
            else if (character == ']' && --depth == 0U) {
                array_end = cursor;
                break;
            }
        }
        if (array_end == std::string::npos)
            return std::nullopt;
        auto erase_begin = property;
        auto erase_end = array_end + 1U;
        if (erase_begin != 0U && snapshot[erase_begin - 1U] == ',')
            --erase_begin;
        else if (erase_end < snapshot.size() && snapshot[erase_end] == ',')
            ++erase_end;
        snapshot.erase(erase_begin, erase_end - erase_begin);
        property = erase_begin;
      }
    }

    const auto updated_schema_marker = snapshot.find("\"schema\":12");
    if (updated_schema_marker == std::string::npos)
        return std::nullopt;
    snapshot.replace(updated_schema_marker, std::string_view{"\"schema\":12"}.size(), "\"schema\":7");
    return snapshot;
}

/// Downgrades a current snapshot to schema v10 while preserving all facts that schema v10 understood.
/// @param snapshot Deterministic schema-v17 JSON emitted by the production encoder.
/// @return Valid schema-v10 JSON with schema-v11/v12 additions removed, or no value on shape mismatch.
[[nodiscard]] std::optional<std::string> schema_v10_snapshot_from_v17(std::string snapshot) {
    const auto schema_v12 = schema_v12_snapshot_from_v17(std::move(snapshot));
    if (!schema_v12)
        return std::nullopt;
    snapshot = *schema_v12;
    const auto schema_marker = snapshot.find("\"schema\":12");
    if (schema_marker == std::string::npos)
        return std::nullopt;
    for (const auto* property_name : {"projection_source_field", "projection_call_occurrence",
                                      "projection_actual_occurrence",
                                      "projection_byte_displacement", "observed_layout_shape"}) {
        const auto property_text = std::string{"\""} + property_name + "\":";
        for (auto property = snapshot.find(property_text); property != std::string::npos;
             property = snapshot.find(property_text, property)) {
            const auto colon = snapshot.find(':', property);
            if (colon == std::string::npos)
                return std::nullopt;
            const auto value_start = snapshot.find_first_not_of(" \t\r\n", colon + 1U);
            if (value_start == std::string::npos)
                return std::nullopt;
            auto value_end = value_start;
            while (value_end < snapshot.size() && snapshot[value_end] != ',' && snapshot[value_end] != '}')
                ++value_end;
            if (value_end == value_start)
                return std::nullopt;
            auto erase_begin = property;
            auto erase_end = value_end;
            if (erase_end < snapshot.size() && snapshot[erase_end] == ',')
                ++erase_end;
            else if (erase_begin != 0U && snapshot[erase_begin - 1U] == ',')
                --erase_begin;
            snapshot.erase(erase_begin, erase_end - erase_begin);
            property = erase_begin;
        }
    }
    if (!erase_json_property(snapshot, "observed_layout_shapes"))
        return std::nullopt;
    const auto updated_schema_marker = snapshot.find("\"schema\":12");
    if (updated_schema_marker == std::string::npos)
        return std::nullopt;
    snapshot.replace(updated_schema_marker, std::string_view{"\"schema\":12"}.size(), "\"schema\":10");
    return snapshot;
}

/// Produces a schema-v11 snapshot by removing only the v12 observed-layout shape tables and object references.
/// @param snapshot Deterministic schema-v17 JSON emitted by the production semantic snapshot encoder.
/// @return Valid schema-v11 JSON retaining all earlier projections, or no value when the encoding shape changed.
[[nodiscard]] std::optional<std::string> schema_v11_snapshot_from_v17(std::string snapshot) {
    const auto schema_v12 = schema_v12_snapshot_from_v17(std::move(snapshot));
    if (!schema_v12)
        return std::nullopt;
    snapshot = *schema_v12;
    const auto schema_marker = snapshot.find("\"schema\":12");
    if (schema_marker == std::string::npos || !erase_json_property(snapshot, "observed_layout_shapes"))
        return std::nullopt;
    const auto object_properties_removed = [&] {
        for (auto property = snapshot.find("\"observed_layout_shape\":"); property != std::string::npos;) {
            const auto colon = snapshot.find(':', property);
            if (colon == std::string::npos)
                return false;
            const auto value_begin = snapshot.find_first_not_of(" \t\r\n", colon + 1U);
            if (value_begin == std::string::npos)
                return false;
            const auto value_end = snapshot[value_begin] == 'n'
                                       ? value_begin + 4U
                                       : snapshot.find_first_not_of("0123456789", value_begin);
            if (value_end == std::string::npos || value_end == value_begin)
                return false;
            auto erase_begin = property;
            auto erase_end = value_end;
            if (erase_end < snapshot.size() && snapshot[erase_end] == ',')
                ++erase_end;
            else if (erase_begin != 0U && snapshot[erase_begin - 1U] == ',')
                --erase_begin;
            snapshot.erase(erase_begin, erase_end - erase_begin);
            property = snapshot.find("\"observed_layout_shape\":", erase_begin);
        }
        return true;
    }();
    if (!object_properties_removed)
        return std::nullopt;
    const auto updated_schema_marker = snapshot.find("\"schema\":12");
    if (updated_schema_marker == std::string::npos)
        return std::nullopt;
    snapshot.replace(updated_schema_marker, std::string_view{"\"schema\":12"}.size(), "\"schema\":11");
    return snapshot;
}

/// Builds the mandatory XMM lane scenario using a 16-byte memory container and a separate destination span.
/// @param entry Function address used for stable fixture provenance.
/// @return Low P-code input that extracts lane Db, computes a float multiply, inserts it, and stores 16 bytes.
[[nodiscard]] GlobalDfgFunctionInput xmm_lane_fixture(std::uint64_t entry) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    const auto receiver = storage("register", 0x08U, 8U);
    const auto source_address = storage("unique", entry + 0x10U, 8U);
    const auto loaded = storage("register", 0x100U, 16U);
    const auto lane = storage("unique", entry + 0x40U, 4U);
    const auto doubled = storage("unique", entry + 0x44U, 4U);
    const auto recomposed = storage("register", 0x108U, 16U);
    const auto destination_address = storage("unique", entry + 0x60U, 8U);
    auto input = function_input("xmm_lane_round_trip", "ram", entry, {
        instruction("xmm_lane_round_trip",
                    recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::int_add, source_address,
                      {receiver, storage("const", 0x20U, 8U)}),
            operation(recode::core::PcodeOpcode::load, loaded,
                      {storage("const", 1U, 8U), source_address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::subpiece, lane,
                      {loaded, storage("const", 4U, 4U)}),
            operation(recode::core::PcodeOpcode::float_mult, doubled,
                      {lane, storage("const", 0x40000000U, 4U)}),
            operation(recode::core::PcodeOpcode::insert, recomposed,
                      {loaded, doubled, storage("const", 32U, 4U), storage("const", 32U, 4U)}),
            operation(recode::core::PcodeOpcode::int_add, destination_address,
                      {receiver, storage("const", 0x40U, 8U)}),
            operation(recode::core::PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), destination_address, recomposed}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0U, 4U), {doubled}),
        }, return_flow()),
    });
    return input;
}

/// Builds one pass-through callee whose only returned machine value is the incoming RCX slice.
/// @param entry Absolute function entry referenced by the direct CALL fixture.
/// @param profile Established Windows x64 register, argument, return, and clobber facts.
/// @return Portable Low P-code function input with a single exact RCX-to-RAX copy.
[[nodiscard]] GlobalDfgFunctionInput pass_through_callee(
    std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    auto input = function_input("pass_through_callee", "ram", entry, {
        instruction("pass_through_callee",
                    recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::copy, storage("register", 0U, 8U),
                      {storage("register", 0x08U, 8U)}),
        }, return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a scalar helper whose result is the incoming RCX value plus one, returned through RAX.
/// @param entry Absolute function entry referenced by direct-call instructions.
/// @param profile Windows x64 argument and return locations used to bind RCX to RAX.
/// @return Machine-only Low P-code that performs one computed scalar update and returns it.
[[nodiscard]] GlobalDfgFunctionInput scalar_increment_callee(
    std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    auto input = function_input("scalar_increment_callee", "ram", entry, {
        instruction("scalar_increment_callee",
                    recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::int_add, storage("register", 0U, 8U),
                      {storage("register", 0x08U, 8U), storage("const", 1U, 8U)}),
        }, return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds two calls to one scalar helper with different constants and distinct RAX consumers.
/// @param entry Caller function entry used to derive stable local operation identities.
/// @param callee_entry Direct target address embedded in both CALL operations.
/// @param profile Windows x64 calling convention used by the caller and callee.
/// @return Low P-code caller with no artificial callee copies and two separate result destinations.
[[nodiscard]] GlobalDfgFunctionInput repeated_scalar_callsite_caller(
    std::uint64_t entry, std::uint64_t callee_entry,
    const recode::core::AbiCallingConventionProfile& profile) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    const auto target = storage("const", callee_entry, 8U);
    auto input = function_input("repeated_scalar_callsite_caller", "ram", entry, {
        instruction("repeated_scalar_callsite_caller",
                    recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("const", 0x111U, 8U)}),
            operation(recode::core::PcodeOpcode::call, std::nullopt, {target}),
            operation(recode::core::PcodeOpcode::copy, storage("unique", entry + 0x100U, 8U),
                      {storage("register", 0U, 8U)}),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("const", 0x222U, 8U)}),
            operation(recode::core::PcodeOpcode::call, std::nullopt, {target}),
            operation(recode::core::PcodeOpcode::copy, storage("unique", entry + 0x108U, 8U),
                      {storage("register", 0U, 8U)}),
        }, return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds a pointer-returning callee that reads one field before returning the receiver unchanged.
/// @param entry Absolute function entry referenced by the caller's direct-call operation.
/// @param profile Windows x64 argument/return profile used to identify RCX and RAX boundaries.
/// @return Low P-code function input proving the incoming value is used as an object address and returned.
[[nodiscard]] GlobalDfgFunctionInput pointer_touching_callee(
    std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    const auto address = storage("unique", entry + 0x100U, 8U);
    const auto loaded = storage("unique", entry + 0x108U, 4U);
    auto input = function_input("pointer_touching_callee", "ram", entry, {
        instruction("pointer_touching_callee",
                    recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::int_add, address,
                      {storage("register", 0x08U, 8U), storage("const", 0x10U, 8U)}),
            operation(recode::core::PcodeOpcode::load, loaded,
                      {storage("const", 1U, 8U), address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0U, 8U),
                      {storage("register", 0x08U, 8U)}),
        }, return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Builds two calls to the same callee with independently prepared RCX values and separate continuations.
/// @param entry Caller entry address used by the immutable callsite identities.
/// @param callee_entry Direct target address embedded in each raw CALL operation.
/// @param profile Established Windows x64 machine calling convention for both call boundaries.
/// @return Caller body retaining two distinct ABI input/output states and both return consumers.
[[nodiscard]] GlobalDfgFunctionInput repeated_callsite_caller(
    std::uint64_t entry, std::uint64_t callee_entry,
    const recode::core::AbiCallingConventionProfile& profile) {
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    const auto target = storage("const", callee_entry, 8U);
    auto input = function_input("repeated_callsite_caller", "ram", entry, {
        instruction("repeated_callsite_caller",
                    recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry}, {
            operation(recode::core::PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("register", 0x10U, 8U)}),
            operation(recode::core::PcodeOpcode::call, std::nullopt, {target}),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0x18U, 8U),
                      {storage("register", 0U, 8U)}),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0x08U, 8U),
                      {storage("register", 0x40U, 8U)}),
            operation(recode::core::PcodeOpcode::call, std::nullopt, {target}),
            operation(recode::core::PcodeOpcode::copy, storage("register", 0x48U, 8U),
                      {storage("register", 0U, 8U)}),
        }, return_flow()),
    });
    input.calling_convention_profile = profile;
    return input;
}

/// Confirms that a build over an empty but valid DFG corpus yields a complete, queryable generation.
/// This guards the automatic-discovery contract from requiring caller-selected roots or a non-empty program.
TEST(ClassRecoveryServiceTest, BuildsAndRoundTripsAnEmptyProgram) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();

    const auto model = service->build(*global_dfg, "empty-program-v1");
    ASSERT_TRUE(model);
    ASSERT_NE(*model, nullptr);
    EXPECT_TRUE((*model)->complete);
    EXPECT_EQ((*model)->program_identity, "empty-program-v1");
    EXPECT_TRUE((*model)->functions.empty());
    EXPECT_TRUE((*model)->occurrences.empty());
    EXPECT_TRUE((*model)->frontiers.empty());

    const auto encoded = service->encode_snapshot(**model);
    ASSERT_TRUE(encoded);
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded);
    EXPECT_EQ((*decoded)->model_id, (*model)->model_id);
    EXPECT_EQ((*decoded)->program_identity, (*model)->program_identity);
    EXPECT_TRUE((*decoded)->complete);
    EXPECT_EQ((*decoded)->statistics.pointer_propagation_depth, 0U);

    // Older durable models called this pointer-transfer metric fixed-point rounds; keep them readable after the
    // contract corrects the name without pretending their stored count came from a global solver.
    auto legacy_schema = *encoded;
    const auto schema_v12 = schema_v12_snapshot_from_v17(std::move(legacy_schema));
    ASSERT_TRUE(schema_v12);
    legacy_schema = *schema_v12;
    // Legacy snapshots must not retain v44 continuation metadata after their schema is downgraded.
    EXPECT_EQ(legacy_schema.find("\"pending_use_observation_relation_index\""), std::string::npos);
    EXPECT_EQ(legacy_schema.find("\"pending_use_observation_drain_restores_completeness\""),
              std::string::npos);
    const auto schema_marker = legacy_schema.find("\"schema\":12");
    ASSERT_NE(schema_marker, std::string::npos);
    legacy_schema.replace(schema_marker, std::string_view{"\"schema\":12"}.size(), "\"schema\":4");
    const auto metric_marker = legacy_schema.find("\"pointer_propagation_depth\"");
    ASSERT_NE(metric_marker, std::string::npos);
    legacy_schema.replace(metric_marker, std::string_view{"\"pointer_propagation_depth\""}.size(),
                          "\"fixed_point_rounds\"");
    const auto migrated = service->decode_snapshot(legacy_schema);
    ASSERT_TRUE(migrated);
    EXPECT_EQ((*migrated)->statistics.pointer_propagation_depth, 0U);
}

/// Checks exact, partial, and disjoint memory-range answers across independently rooted global accesses.
/// Direct Low P-code constants provide address evidence, while separate root groups ensure the query compares
/// address coordinates instead of assuming different object-view IDs cannot alias.
TEST(ClassRecoveryMemoryAliasTest, ClassifiesAbsoluteRangesAndMapsOverlappingBits) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x7b800U;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(absolute_memory_alias_fixture(entry));
    ASSERT_TRUE(graph) << graph.error().message;
    const auto unknown_left_graph = global_dfg->build_function(
        user_hypothesis_reader("alias_unknown_left", entry + 0x100U, 0x10U));
    ASSERT_TRUE(unknown_left_graph) << unknown_left_graph.error().message;
    const auto unknown_right_graph = global_dfg->build_function(
        user_hypothesis_reader("alias_unknown_right", entry + 0x200U, 0x20U));
    ASSERT_TRUE(unknown_right_graph) << unknown_right_graph.error().message;
    const auto model = service->build(*global_dfg, "absolute-memory-alias-query-v1");
    ASSERT_TRUE(model) << model.error().message;

    /// Finds the access group grounded at one exact RAM address and returns its unique field row.
    /// @param address Exact absolute address used by the fixture's LOAD.
    /// @return Field index for the matching access, or no value if the builder did not preserve that root.
    const auto field_at = [&](std::uint64_t address) -> std::optional<std::uint32_t> {
        for (std::uint32_t index = 0U; index < (*model)->fields.size(); ++index) {
            const auto& field = (*model)->fields[index];
            if (field.owner_group >= (*model)->object_groups.size())
                continue;
            const auto& group = (*model)->object_groups[field.owner_group];
            if (group.origin && group.origin->address && group.origin->address->space == AddressSpaceId{"ram"} &&
                group.origin->address->offset == address)
                return index;
        }
        return std::nullopt;
    };
    /// Finds one function-local access whose owner base is an unresolved incoming pointer.
    /// @param function_entry Function address that scopes the reader's local field row.
    /// @return Matching field index, or no value if the fixture unexpectedly acquired a concrete origin.
    const auto unknown_field_at = [&](std::uint64_t function_entry) -> std::optional<std::uint32_t> {
        for (std::uint32_t index = 0U; index < (*model)->fields.size(); ++index) {
            const auto& field = (*model)->fields[index];
            if (field.owner_group >= (*model)->object_groups.size())
                continue;
            const auto& group = (*model)->object_groups[field.owner_group];
            if ((!group.origin || group.origin->kind == SemanticObjectOriginKind::unknown) &&
                field.operation_occurrence < (*model)->occurrences.size()) {
                const auto function_index = (*model)->occurrences[field.operation_occurrence].function_index;
                if (function_index < (*model)->functions.size() &&
                    (*model)->functions[function_index].function.entry.offset == function_entry)
                    return index;
            }
        }
        return std::nullopt;
    };
    const auto first = field_at(0xa100U);
    const auto second = field_at(0xa102U);
    const auto disjoint = field_at(0xa108U);
    const auto unknown_left = unknown_field_at(entry + 0x100U);
    const auto unknown_right = unknown_field_at(entry + 0x200U);
    ASSERT_TRUE(first);
    ASSERT_TRUE(second);
    ASSERT_TRUE(disjoint);
    ASSERT_TRUE(unknown_left);
    ASSERT_TRUE(unknown_right);

    const auto exact = service->query_memory_alias(**model, *first, *first);
    ASSERT_TRUE(exact) << exact.error().message;
    EXPECT_EQ(exact->kind, SemanticMemoryAliasKind::must_alias);
    EXPECT_EQ(exact->overlap_bits,
              (SemanticMemoryBitMapping{0U, 32U, 0U, 32U}));
    EXPECT_TRUE(exact->complete);

    const auto partial = service->query_memory_alias(**model, *first, *second);
    ASSERT_TRUE(partial) << partial.error().message;
    EXPECT_EQ(partial->kind, SemanticMemoryAliasKind::must_overlap);
    EXPECT_EQ(partial->overlap_bits,
              (SemanticMemoryBitMapping{16U, 32U, 0U, 16U}));
    EXPECT_TRUE(partial->complete);

    const auto no_alias = service->query_memory_alias(**model, *first, *disjoint);
    ASSERT_TRUE(no_alias) << no_alias.error().message;
    EXPECT_EQ(no_alias->kind, SemanticMemoryAliasKind::no_alias);
    EXPECT_FALSE(no_alias->overlap_bits);
    EXPECT_TRUE(no_alias->complete);

    const auto unresolved = service->query_memory_alias(**model, *unknown_left, *unknown_right);
    ASSERT_TRUE(unresolved) << unresolved.error().message;
    EXPECT_EQ(unresolved->kind, SemanticMemoryAliasKind::unknown)
        << "Different incoming register values do not prove that their pointed-to memory is disjoint.";
    EXPECT_FALSE(unresolved->complete);
    EXPECT_FALSE(unresolved->overlap_bits);

    const auto invalid = service->query_memory_alias(**model, *first,
                                                      std::numeric_limits<std::uint32_t>::max());
    EXPECT_FALSE(invalid);
    EXPECT_EQ(invalid.error().code, recode::core::DiagnosticCode::invalid_argument);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_memory_alias" && span.outcome == "ok" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.memory_alias_complete" &&
                          std::holds_alternative<bool>(attribute.value) && std::get<bool>(attribute.value);
               });
    })) << "Alias queries expose their bounded classification and exactness through spans.";
}

/// Verifies both snapshot boundaries reject a missing rule-set identity instead of persisting an unreadable model.
/// Rule versions name the vocabulary that produced derived facts and are mandatory for reproducible model identity.
TEST(ClassRecoverySnapshotTest, RejectsSnapshotsWithoutRuleSetIdentity) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto model = service->build(*global_dfg, "rule-set-snapshot-validation-v1");
    ASSERT_TRUE(model) << model.error().message;

    auto model_without_rule_set = **model;
    model_without_rule_set.rule_set_version.clear();
    EXPECT_FALSE(service->encode_snapshot(model_without_rule_set))
        << "The writer must not produce a snapshot that its own reader rejects for missing rule provenance.";

    const auto encoded = service->encode_snapshot(**model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_EQ((*decoded)->rule_set_version, (*model)->rule_set_version);

    auto encoded_without_rule_set = *encoded;
    const auto rule_set_field = encoded_without_rule_set.find(
        "\"rule_set_version\":\"program-semantic-model.rules.v28\"");
    ASSERT_NE(rule_set_field, std::string::npos) << "The current snapshot must serialize its rule vocabulary.";
    encoded_without_rule_set.replace(
        rule_set_field, std::string_view{"\"rule_set_version\":\"program-semantic-model.rules.v28\""}.size(),
        "\"rule_set_version\":\"\"");
    EXPECT_FALSE(service->decode_snapshot(encoded_without_rule_set))
        << "A snapshot with no declared rule-set version cannot safely identify its derived facts.";
}

/// Confirms that malformed build requests fail with a typed diagnostic rather than publishing an invalid model.
/// This protects callers from mistaking missing corpus identity for a valid empty analysis.
TEST(ClassRecoveryServiceTest, RejectsMissingProgramIdentity) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();

    const auto model = service->build(*global_dfg, "");
    ASSERT_FALSE(model);
    EXPECT_EQ(model.error().code, recode::core::DiagnosticCode::invalid_argument);
}

/// Rejects conflicting trusted external summaries before graph inventory or analysis begins.
/// Exact target uniqueness prevents input order from selecting one of two contradictory lifetime statements.
TEST(ClassRecoveryServiceTest, RejectsDuplicateExternalLifetimeEffectTargets) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    ClassRecoveryBuildPolicy policy;
    policy.external_lifetime_effect_contracts = {
        SemanticExternalLifetimeEffectContract{
            "external.deallocator.no-end.v1",
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0xf15000U}, false},
        SemanticExternalLifetimeEffectContract{
            "external.deallocator.may-end.v1",
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0xf15000U}, true}};

    const auto model = service->build(*global_dfg, "duplicate-external-effect-contracts-v1", policy);
    ASSERT_FALSE(model);
    EXPECT_EQ(model.error().code, recode::core::DiagnosticCode::invalid_argument);
    EXPECT_NE(model.error().message.find("unique IDs, exact addresses"), std::string::npos);
}

/// Verifies client SameType and field-layout hypotheses are reversible projections over immutable machine facts.
/// Stable graph references remain valid, hypotheses stay explicitly non-proven, and removing the complete input set
/// restores the original model identity and field table instead of retaining generated projection rows.
TEST(ClassRecoveryHypothesisTest, ReplacesAndRemovesSameTypeAndFieldLayoutHypotheses) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t left_entry = 0x7b000U;
    constexpr std::uint64_t right_entry = 0x7b100U;
    auto left = user_hypothesis_reader("hypothesis_left_reader", left_entry, 0x08U);
    auto right = user_hypothesis_reader("hypothesis_right_reader", right_entry, 0x10U);
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto left_graph = global_dfg->build_function(left);
    const auto right_graph = global_dfg->build_function(right);
    ASSERT_TRUE(left_graph) << left_graph.error().message;
    ASSERT_TRUE(right_graph) << right_graph.error().message;
    const auto baseline = service->build(*global_dfg, "client-hypothesis-replacement-v1");
    ASSERT_TRUE(baseline) << baseline.error().message;
    ASSERT_EQ((*baseline)->fields.size(), 2U);

    const auto receiver_storage = StorageLocation{"register", 0x08U, 8U};
    const auto* left_receiver = find_graph_value(**left_graph, GlobalDfgValueKind::local_entry, receiver_storage);
    const auto* right_receiver = find_graph_value(**right_graph, GlobalDfgValueKind::local_entry, receiver_storage);
    ASSERT_NE(left_receiver, nullptr);
    ASSERT_NE(right_receiver, nullptr);
    const auto left_receiver_occurrence = find_model_occurrence(
        **baseline, left.function.key, SemanticNodeKind::value, left_receiver->id);
    const auto right_receiver_occurrence = find_model_occurrence(
        **baseline, right.function.key, SemanticNodeKind::value, right_receiver->id);
    ASSERT_TRUE(left_receiver_occurrence);
    ASSERT_TRUE(right_receiver_occurrence);
    const auto left_receiver_ref = stable_node_reference(**baseline, *left_receiver_occurrence);
    const auto right_receiver_ref = stable_node_reference(**baseline, *right_receiver_occurrence);
    ASSERT_TRUE(left_receiver_ref);
    ASSERT_TRUE(right_receiver_ref);

    const auto left_machine_field = std::ranges::find_if((*baseline)->fields, [&](const auto& field) {
        return field.operation_occurrence < (*baseline)->occurrences.size() &&
               (*baseline)->functions[(*baseline)->occurrences[field.operation_occurrence].function_index].function ==
                   left.function.key;
    });
    ASSERT_NE(left_machine_field, (*baseline)->fields.end());
    const auto access_ref = stable_node_reference(**baseline, left_machine_field->operation_occurrence);
    ASSERT_TRUE(access_ref);

    SemanticUserHypothesis same_type;
    same_type.id = "reviewed-owner-type-equivalence";
    same_type.kind = SemanticUserHypothesisKind::same_type;
    same_type.subject = *left_receiver_ref;
    same_type.related_value = *right_receiver_ref;
    SemanticUserHypothesis field_layout;
    field_layout.id = "reviewed-left-field-offset";
    field_layout.kind = SemanticUserHypothesisKind::field_layout;
    field_layout.subject = *access_ref;
    field_layout.field_byte_offset = 0x28;
    const std::array hypotheses{same_type, field_layout};

    const auto applied = service->apply_user_hypotheses(**baseline, hypotheses);
    ASSERT_TRUE(applied) << applied.error().message;
    EXPECT_NE((*applied)->model_id, (*baseline)->model_id);
    EXPECT_EQ((*baseline)->fields.size(), 2U)
        << "Applying a client interpretation must leave the machine-only model immutable.";
    ASSERT_EQ((*applied)->fields.size(), 3U);
    const auto proposed_field = std::ranges::find_if((*applied)->fields, [](const auto& field) {
        return field.user_hypothesis_id == "reviewed-left-field-offset";
    });
    ASSERT_NE(proposed_field, (*applied)->fields.end());
    EXPECT_EQ(proposed_field->byte_offset, 0x28);
    EXPECT_EQ(proposed_field->access_width_bytes, 4U)
        << "The hypothesis changes the interpretation offset but keeps the observed physical access width.";
    EXPECT_EQ(proposed_field->strength, SemanticEvidenceStrength::hypothesis);
    EXPECT_EQ(proposed_field->owner_group, left_machine_field->owner_group);
    EXPECT_TRUE(std::ranges::any_of((*applied)->fields, [&](const auto& field) {
        return field.operation_occurrence == left_machine_field->operation_occurrence &&
               field.byte_offset == 0x08U && field.user_hypothesis_id.empty();
    })) << "The raw +0x08 machine observation remains alongside the +0x28 client proposal.";

    const auto proposed_relation = std::ranges::find_if((*applied)->relations, [](const auto& relation) {
        return relation.user_hypothesis_id == "reviewed-owner-type-equivalence";
    });
    ASSERT_NE(proposed_relation, (*applied)->relations.end());
    EXPECT_EQ(proposed_relation->kind, SemanticRelationKind::same_type);
    EXPECT_EQ(proposed_relation->strength, SemanticEvidenceStrength::hypothesis);
    EXPECT_EQ(proposed_relation->source_occurrence,
              std::min(*left_receiver_occurrence, *right_receiver_occurrence));
    EXPECT_EQ(proposed_relation->destination_occurrence,
              std::max(*left_receiver_occurrence, *right_receiver_occurrence));
    const auto group_view = service->get_group(**applied, proposed_field->owner_group);
    ASSERT_TRUE(group_view) << group_view.error().message;
    EXPECT_EQ(group_view->fields.total_count, 2U)
        << "The object-group projection exposes the proposed layout without replacing its source observation.";

    const auto encoded = service->encode_snapshot(**applied);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":46"), std::string::npos);
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_EQ((*decoded)->model_id, (*applied)->model_id);
    EXPECT_TRUE(std::ranges::any_of((*decoded)->fields, [](const auto& field) {
        return field.user_hypothesis_id == "reviewed-left-field-offset" &&
               field.strength == SemanticEvidenceStrength::hypothesis;
    }));
    EXPECT_TRUE(std::ranges::any_of((*decoded)->relations, [](const auto& relation) {
        return relation.user_hypothesis_id == "reviewed-owner-type-equivalence";
    }));

    auto reverse_order = hypotheses;
    std::ranges::reverse(reverse_order);
    const auto reordered = service->apply_user_hypotheses(**baseline, reverse_order);
    ASSERT_TRUE(reordered) << reordered.error().message;
    EXPECT_EQ((*reordered)->model_id, (*applied)->model_id)
        << "The active set is canonicalized by hypothesis identity, not caller iteration order.";

    const auto removed = service->apply_user_hypotheses(
        **applied, std::span<const SemanticUserHypothesis>{});
    ASSERT_TRUE(removed) << removed.error().message;
    EXPECT_EQ((*removed)->model_id, (*baseline)->model_id);
    EXPECT_EQ((*removed)->fields.size(), 2U);
    EXPECT_FALSE(std::ranges::any_of((*removed)->relations, [](const auto& relation) {
        return !relation.user_hypothesis_id.empty();
    }));
    EXPECT_TRUE(service->find_node_views(**removed, *left_receiver_ref))
        << "Removing projections must not stale a machine node reference.";

    auto stale_reference = *left_receiver_ref;
    stale_reference.function_content_id += "-stale";
    const SemanticUserHypothesis stale_hypothesis{
        "stale-owner-type", SemanticUserHypothesisKind::same_type, stale_reference, *right_receiver_ref};
    EXPECT_FALSE(service->apply_user_hypotheses(**baseline,
                                                std::span<const SemanticUserHypothesis>{&stale_hypothesis, 1U}));

    const std::vector<SemanticReportFunction> report_functions{
        {left, *left_graph,
         "struct LeftOwner { unsigned int observed_0x08; };\n"
         "unsigned int read_left(LeftOwner *p) { return p->observed_0x08; }"},
        {right, *right_graph,
         "struct RightOwner { unsigned int observed_0x10; };\n"
         "unsigned int read_right(RightOwner *p) { return p->observed_0x10; }"}};
    verify_semantic_reports(
        *global_dfg, "UserHypothesesAppliedToFieldAndType",
        "A client supplies one tentative SameType relation and one alternate offset for an observed field. The "
        "machine-derived +0x08 access remains intact, the client field proposal is labeled as a hypothesis, and "
        "neither assertion changes the Low P-code graph.",
        report_functions, **applied,
        {"The SameType row is hypothesis-strength and records the explicit client identity.",
         "The field proposal retains the observed four-byte width and points to its source LOAD."},
        {"The reviewed field interpretation proposes owner-relative offset +0x28."},
        {"The client SameType assertion is not promoted to machine-proven type equality.",
         "The +0x28 proposal does not erase or rewrite the machine-observed +0x08 field."});
    verify_semantic_reports(
        *global_dfg, "UserHypothesesRemovedRestoreMachineOnlyModel",
        "The complete client hypothesis set is removed from the immutable projection. The current model returns to "
        "the same canonical content as a machine-only build while both local DFG bodies remain installed.",
        report_functions, **removed,
        {"Only the two machine-observed field accesses remain.",
         "No client SameType relation or field-layout hypothesis remains."},
        {},
        {"Removing a hypothesis does not mutate either source function graph or leave a derived relation behind."});

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.apply_user_hypotheses" &&
               span.outcome == "ok";
    })) << "Client model projections must have a bounded, inspectable telemetry boundary.";
}

/// Verifies structured frontier coordinates survive a durable round trip without flattening guarded bit evidence.
/// The frontier is attached to a real memory field from the guarded fixture so every dense source handle is valid.
TEST(ClassRecoverySnapshotTest, PreservesContextAndBitRangeOnStructuredFrontiers) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    auto input = typed_guard_field_fixture("structured_frontier", 0x7a000U);
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    const auto built = service->build(*global_dfg, "structured-frontier-v1");
    ASSERT_TRUE(built) << built.error().message;
    ASSERT_FALSE((*built)->fields.empty());
    const auto field_iterator = std::ranges::find_if((*built)->fields, [&](const SemanticFieldObservation& field) {
        return field.context_id < (*built)->contexts.size();
    });
    ASSERT_NE(field_iterator, (*built)->fields.end())
        << "The chosen fixture contains a field observation qualified by the tag guard.";
    const auto& field = *field_iterator;

    ProgramSemanticModel staged = **built;
    const auto occurrence = field.content_occurrence.value_or(field.operation_occurrence);
    staged.frontiers.push_back(SemanticFrontier{
        "test_structured_frontier", occurrence, field.owner_group,
        "A guarded observation retains its exact context and selected packed bits.",
        field.context_id, SemanticBitRange{3U, 10U}});
    const auto encoded = service->encode_snapshot(staged);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_FALSE((*decoded)->frontiers.empty());
    const auto& restored = (*decoded)->frontiers.back();
    EXPECT_EQ(restored.occurrence, std::optional<std::uint32_t>{occurrence});
    EXPECT_EQ(restored.object_group, std::optional<std::uint32_t>{field.owner_group});
    EXPECT_EQ(restored.context_id, field.context_id);
    ASSERT_TRUE(restored.bit_range);
    EXPECT_EQ(restored.bit_range->begin_bit, 3U);
    EXPECT_EQ(restored.bit_range->end_bit, 10U);

    auto prior_schema_result = schema_v12_snapshot_from_v17(*encoded);
    ASSERT_TRUE(prior_schema_result);
    auto prior_schema = *prior_schema_result;
    const auto schema_marker = prior_schema.find("\"schema\":12");
    ASSERT_NE(schema_marker, std::string::npos);
    prior_schema.replace(schema_marker, std::string_view{"\"schema\":12"}.size(), "\"schema\":5");
    const auto migrated = service->decode_snapshot(prior_schema);
    ASSERT_TRUE(migrated) << migrated.error().message;
    ASSERT_FALSE((*migrated)->frontiers.empty());
    EXPECT_EQ((*migrated)->frontiers.back().context_id, std::numeric_limits<std::uint32_t>::max());
    EXPECT_FALSE((*migrated)->frontiers.back().bit_range)
        << "Schema v5 never stored structured frontier coordinates.";

    ProgramSemanticModel invalid_context = staged;
    invalid_context.frontiers.back().context_id =
        static_cast<std::uint32_t>(invalid_context.contexts.size());
    EXPECT_FALSE(service->encode_snapshot(invalid_context))
        << "A frontier must not point outside the generation's context table.";
    ProgramSemanticModel invalid_range = staged;
    invalid_range.frontiers.back().bit_range = SemanticBitRange{10U, 3U};
    EXPECT_FALSE(service->encode_snapshot(invalid_range))
        << "A frontier range must use a non-empty half-open bit interval.";

    const auto build_span = std::ranges::find(spans.spans(), "class_recovery.build", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end());
    const auto frontier_coordinate_attribute = std::ranges::find(
        build_span->attributes, "class_recovery.frontier_coordinate_count", &telemetry::Field::key);
    ASSERT_NE(frontier_coordinate_attribute, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(frontier_coordinate_attribute->value));
    EXPECT_EQ(std::get<std::int64_t>(frontier_coordinate_attribute->value), 0)
        << "This complete field fixture has no unresolved coordinates to count.";
}

/// Verifies the model identity follows equivalent semantic content instead of process-local image revision numbers.
/// Two isolated services receive the same function bodies in different orders and identical mapped bytes at different
/// inventory revisions; content identity must ignore the process-local revision while retaining source-data identity.
TEST(ClassRecoveryIdentityTest, EquivalentModelsIgnoreUnrelatedMachineDataRevisionCounters) {
    auto first_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto second_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto first_input = arithmetic_fixture(0x80f000U);
    const auto second_input = arithmetic_fixture(0x80f100U);

    const auto first_graph = first_global_dfg->build_function(first_input);
    const auto second_graph = first_global_dfg->build_function(second_input);
    const auto reordered_second_graph = second_global_dfg->build_function(second_input);
    const auto reordered_first_graph = second_global_dfg->build_function(first_input);
    ASSERT_TRUE(first_graph) << first_graph.error().message;
    ASSERT_TRUE(second_graph) << second_graph.error().message;
    ASSERT_TRUE(reordered_second_graph) << reordered_second_graph.error().message;
    ASSERT_TRUE(reordered_first_graph) << reordered_first_graph.error().message;

    // Publish identical source bytes at different times so only the process-local inventory revision differs.
    const std::vector<GlobalDfgMachineDataRegion> source_data{
        GlobalDfgMachineDataRegion{
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0x80f800U},
            {0xA5U, 0x5AU}, true, false, false}};
    const auto first_data_revision = first_global_dfg->replace_machine_data(source_data);
    const auto second_data_revision = second_global_dfg->replace_machine_data(source_data);
    ASSERT_TRUE(first_data_revision);
    ASSERT_TRUE(second_data_revision);
    const auto later_second_data_revision = second_global_dfg->replace_machine_data(source_data);
    ASSERT_TRUE(later_second_data_revision);
    EXPECT_NE(first_global_dfg->get_function_inventory_snapshot().machine_data_snapshot_version,
              second_global_dfg->get_function_inventory_snapshot().machine_data_snapshot_version);

    const auto first_model = service->build(*first_global_dfg, "stable-model-content-v1");
    const auto second_model = service->build(*second_global_dfg, "stable-model-content-v1");
    ASSERT_TRUE(first_model) << first_model.error().message;
    ASSERT_TRUE(second_model) << second_model.error().message;
    EXPECT_EQ((*first_model)->functions.front().function_content_id,
              (*second_model)->functions.front().function_content_id);
    EXPECT_EQ((*first_model)->model_id, (*second_model)->model_id)
        << "Inventory insertion order and a process-local image revision are coherence details, not model content.";
}

/// Verifies explicit module mappings make the complete local identity hierarchy independent of an ASLR load base.
/// The fixture exercises branch targets, unique-space temporaries, CFG edges, SSA values, snapshot reload, and stale
/// body rejection so no graph-local allocation detail can leak into a relocated semantic identity. It also proves
/// inventory compaction preserves the exact function/revision validation guard, then releases both that guard and
/// the rich inventory descriptors once the final source comparison succeeds. Caller-owned query overlays remain
/// valid and unchanged after the builder drops its own query-environment references.
TEST(ClassRecoveryIdentityTest, ModuleRelativeFunctionAnchorSurvivesLoadBaseRelocation) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto first_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto second_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t relative_entry = 0x1000U;
    constexpr std::uint64_t image_size = 0x20000U;
    constexpr std::uint64_t first_base = 0x400000U;
    constexpr std::uint64_t second_base = 0x700000U;
    const auto first_graph = first_global_dfg->build_function(
        typed_guard_field_fixture("relocatable_guard", first_base + relative_entry));
    const auto second_graph = second_global_dfg->build_function(
        typed_guard_field_fixture("relocatable_guard", second_base + relative_entry));
    ASSERT_TRUE(first_graph) << first_graph.error().message;
    ASSERT_TRUE(second_graph) << second_graph.error().message;

    // Keep stable module identities/content fixed while changing only process-specific mapping addresses.
    const auto make_source_manifest = [image_size](std::uint64_t load_base) {
        SemanticProgramSourceManifest source;
        source.target_architecture_identity = "x86_64-windows-msvc-v1";
        source.image_set_content_id = "sha256:semantic-fixture-image-set";
        // Deliberately place the later-address module first to exercise provider-order canonicalization.
        source.modules = {
            SemanticModuleImageMapping{
                "secondary-image-instance", "sha256:semantic-fixture-secondary-image",
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, load_base + 0x40000U}, 0x10000U},
            SemanticModuleImageMapping{
                "main-image-instance", "sha256:semantic-fixture-main-image",
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, load_base}, image_size}};
        return source;
    };
    const auto first_source = make_source_manifest(first_base);
    const auto second_source = make_source_manifest(second_base);
    const auto first_inventory_page = first_global_dfg->get_function_inventory_page({});
    const auto second_inventory_page = second_global_dfg->get_function_inventory_page({});
    ASSERT_TRUE(first_inventory_page) << first_inventory_page.error().message;
    ASSERT_TRUE(second_inventory_page) << second_inventory_page.error().message;
    auto first_caller_target_overlay = std::make_shared<GlobalDfgQueryAnalysisTargetOverlay>();
    first_caller_target_overlay->session_identity = "caller-owned-empty-target-overlay";
    first_caller_target_overlay->source_target_snapshot_version = first_inventory_page->target_snapshot_version;
    first_caller_target_overlay->epoch = 1U;
    auto second_caller_target_overlay = std::make_shared<GlobalDfgQueryAnalysisTargetOverlay>();
    second_caller_target_overlay->session_identity = "caller-owned-empty-target-overlay";
    second_caller_target_overlay->source_target_snapshot_version = second_inventory_page->target_snapshot_version;
    second_caller_target_overlay->epoch = 1U;
    auto first_caller_memory_overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>();
    first_caller_memory_overlay->session_identity = "caller-owned-empty-memory-overlay";
    first_caller_memory_overlay->source_target_snapshot_version = first_inventory_page->target_snapshot_version;
    first_caller_memory_overlay->epoch = 1U;
    auto second_caller_memory_overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>();
    second_caller_memory_overlay->session_identity = "caller-owned-empty-memory-overlay";
    second_caller_memory_overlay->source_target_snapshot_version = second_inventory_page->target_snapshot_version;
    second_caller_memory_overlay->epoch = 1U;
    ClassRecoveryBuildPolicy first_build_policy;
    first_build_policy.query.analysis_target_overlay = first_caller_target_overlay;
    first_build_policy.query.memory_region_overlay = first_caller_memory_overlay;
    ClassRecoveryBuildPolicy second_build_policy;
    second_build_policy.query.analysis_target_overlay = second_caller_target_overlay;
    second_build_policy.query.memory_region_overlay = second_caller_memory_overlay;
    const auto first_model = service->build(
        *first_global_dfg, "module-relative-anchor-v1", first_build_policy, first_source);
    const auto second_model = service->build(
        *second_global_dfg, "module-relative-anchor-v1", second_build_policy, second_source);
    ASSERT_TRUE(first_model) << first_model.error().message;
    ASSERT_TRUE(second_model) << second_model.error().message;
    ASSERT_EQ((*first_model)->functions.size(), 1U);
    ASSERT_EQ((*second_model)->functions.size(), 1U);
    EXPECT_EQ(first_build_policy.query.analysis_target_overlay.get(), first_caller_target_overlay.get());
    EXPECT_EQ(first_build_policy.query.memory_region_overlay.get(), first_caller_memory_overlay.get());
    EXPECT_EQ(first_caller_target_overlay->session_identity, "caller-owned-empty-target-overlay");
    EXPECT_EQ(first_caller_memory_overlay->session_identity, "caller-owned-empty-memory-overlay");
    EXPECT_EQ(second_build_policy.query.analysis_target_overlay.get(), second_caller_target_overlay.get());
    EXPECT_EQ(second_build_policy.query.memory_region_overlay.get(), second_caller_memory_overlay.get());
    EXPECT_EQ(second_caller_target_overlay->session_identity, "caller-owned-empty-target-overlay");
    EXPECT_EQ(second_caller_memory_overlay->session_identity, "caller-owned-empty-memory-overlay");
    EXPECT_EQ(first_caller_target_overlay->epoch, 1U);
    EXPECT_EQ(first_caller_memory_overlay->epoch, 1U);
    EXPECT_EQ(second_caller_target_overlay->epoch, 1U);
    EXPECT_EQ(second_caller_memory_overlay->epoch, 1U);
    EXPECT_TRUE(first_caller_target_overlay->facts_by_call_site.empty());
    EXPECT_TRUE(first_caller_memory_overlay->ranges_by_access.empty());
    EXPECT_TRUE(second_caller_target_overlay->facts_by_call_site.empty());
    EXPECT_TRUE(second_caller_memory_overlay->ranges_by_access.empty());

    // The compact handoff must contain every exact unique-space range used by the first graph's P-code.
    std::set<std::pair<std::uint64_t, std::uint64_t>> expected_unique_ranges;
    for (const auto& operation : (*first_graph)->operations) {
        if (operation.low_pcode.output && operation.low_pcode.output->space.name() == "unique")
            expected_unique_ranges.emplace(operation.low_pcode.output->offset, operation.low_pcode.output->size);
        for (const auto& input : operation.low_pcode.inputs)
            if (input.space.name() == "unique")
                expected_unique_ranges.emplace(input.offset, input.size);
    }
    ASSERT_FALSE(expected_unique_ranges.empty()) << "The relocation fixture must exercise unique-space alpha slots.";
    const auto captured_handoff_spans = spans.spans();
    const auto handoff_span = std::ranges::find(
        captured_handoff_spans, "class_recovery.compact_graph_handoff", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(handoff_span, captured_handoff_spans.end());
    const auto unique_slot_count_field = std::ranges::find(
        handoff_span->attributes, "class_recovery.graph_handoff.unique_storage_slot_count", &telemetry::Field::key);
    ASSERT_NE(unique_slot_count_field, handoff_span->attributes.end());
    const auto* unique_slot_count = std::get_if<std::int64_t>(&unique_slot_count_field->value);
    ASSERT_NE(unique_slot_count, nullptr);
    EXPECT_EQ(*unique_slot_count, static_cast<std::int64_t>(expected_unique_ranges.size()));
    const auto unique_slot_capacity_field = std::ranges::find(
        handoff_span->attributes, "class_recovery.graph_handoff.unique_storage_slot_capacity_bytes",
        &telemetry::Field::key);
    ASSERT_NE(unique_slot_capacity_field, handoff_span->attributes.end());
    const auto* unique_slot_capacity = std::get_if<std::int64_t>(&unique_slot_capacity_field->value);
    ASSERT_NE(unique_slot_capacity, nullptr);
    EXPECT_GE(*unique_slot_capacity,
              *unique_slot_count * static_cast<std::int64_t>(
                                       sizeof(std::pair<std::pair<std::uint64_t, std::uint64_t>, std::uint32_t>)))
        << "The measured flat index capacity must cover each unique temporary range row.";
    const auto anchor_lookup_field = std::ranges::find(
        handoff_span->attributes, "class_recovery.graph_handoff.anchor_lookup_strategy", &telemetry::Field::key);
    ASSERT_NE(anchor_lookup_field, handoff_span->attributes.end());
    const auto* anchor_lookup = std::get_if<std::string>(&anchor_lookup_field->value);
    ASSERT_NE(anchor_lookup, nullptr);
    EXPECT_EQ(*anchor_lookup, "sorted_function_work_binary_search");
    const auto inventory_guard_span = std::ranges::find(
        captured_handoff_spans, "class_recovery.compact_inventory_revision_guard",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(inventory_guard_span, captured_handoff_spans.end());
    /// Finds one compaction metric by its stable key so the test does not depend on telemetry attribute order.
    /// @param key Exact metric key emitted for the compact inventory revision guard.
    /// @return Iterator to the metric or the span's end iterator when the service omitted it.
    const auto inventory_guard_metric = [&](std::string_view key) {
        return std::ranges::find(inventory_guard_span->attributes, key, &telemetry::Field::key);
    };
    const auto source_inventory_rows =
        inventory_guard_metric("class_recovery.inventory_revision_guard.source_row_count");
    const auto retained_inventory_rows =
        inventory_guard_metric("class_recovery.inventory_revision_guard.retained_row_count");
    const auto source_inventory_capacity =
        inventory_guard_metric("class_recovery.inventory_revision_guard.source_capacity_bytes");
    const auto retained_guard_capacity =
        inventory_guard_metric("class_recovery.inventory_revision_guard.retained_capacity_bytes");
    const auto reclaimed_inventory_capacity =
        inventory_guard_metric("class_recovery.inventory_revision_guard.reclaimed_row_capacity_bytes");
    const auto remaining_inventory_metadata =
        inventory_guard_metric("class_recovery.inventory_revision_guard.remaining_metadata_count");
    const auto inventory_rows_preserved =
        inventory_guard_metric("class_recovery.inventory_revision_guard.rows_preserved");
    const auto nonempty_continuation_keys =
        inventory_guard_metric("class_recovery.inventory_revision_guard.nonempty_continuation_key_count");
    ASSERT_NE(source_inventory_rows, inventory_guard_span->attributes.end());
    ASSERT_NE(retained_inventory_rows, inventory_guard_span->attributes.end());
    ASSERT_NE(source_inventory_capacity, inventory_guard_span->attributes.end());
    ASSERT_NE(retained_guard_capacity, inventory_guard_span->attributes.end());
    ASSERT_NE(reclaimed_inventory_capacity, inventory_guard_span->attributes.end());
    ASSERT_NE(remaining_inventory_metadata, inventory_guard_span->attributes.end());
    ASSERT_NE(inventory_rows_preserved, inventory_guard_span->attributes.end());
    ASSERT_NE(nonempty_continuation_keys, inventory_guard_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&source_inventory_rows->value), nullptr);
    ASSERT_NE(std::get_if<std::int64_t>(&retained_inventory_rows->value), nullptr);
    ASSERT_NE(std::get_if<std::int64_t>(&source_inventory_capacity->value), nullptr);
    ASSERT_NE(std::get_if<std::int64_t>(&retained_guard_capacity->value), nullptr);
    ASSERT_NE(std::get_if<std::int64_t>(&reclaimed_inventory_capacity->value), nullptr);
    ASSERT_NE(std::get_if<std::int64_t>(&remaining_inventory_metadata->value), nullptr);
    ASSERT_NE(std::get_if<bool>(&inventory_rows_preserved->value), nullptr);
    ASSERT_NE(std::get_if<std::int64_t>(&nonempty_continuation_keys->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&source_inventory_rows->value), 1);
    EXPECT_EQ(*std::get_if<std::int64_t>(&retained_inventory_rows->value), 1);
    EXPECT_GT(*std::get_if<std::int64_t>(&source_inventory_capacity->value),
              *std::get_if<std::int64_t>(&retained_guard_capacity->value));
    EXPECT_GT(*std::get_if<std::int64_t>(&reclaimed_inventory_capacity->value), 0);
    EXPECT_EQ(*std::get_if<std::int64_t>(&remaining_inventory_metadata->value), 0);
    EXPECT_EQ(*std::get_if<std::int64_t>(&nonempty_continuation_keys->value), 1);
    EXPECT_TRUE(*std::get_if<bool>(&inventory_rows_preserved->value));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            log.message != "Compacted source inventory to exact revision guards")
            return false;
        const auto reclaimed_capacity = std::ranges::find(
            log.fields, "reclaimed_row_capacity_bytes", &telemetry::Field::key);
        const auto row_parity = std::ranges::find(log.fields, "rows_preserved", &telemetry::Field::key);
        return reclaimed_capacity != log.fields.end() &&
               std::get_if<std::int64_t>(&reclaimed_capacity->value) != nullptr &&
               *std::get_if<std::int64_t>(&reclaimed_capacity->value) > 0 && row_parity != log.fields.end() &&
               std::get_if<bool>(&row_parity->value) != nullptr && *std::get_if<bool>(&row_parity->value);
    })) << "The lifecycle log must report positive released capacity without dropping source revision rows.";
    const auto validated_inventory_release_span = std::ranges::find(
        captured_handoff_spans, "class_recovery.release_validated_source_inventory",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(validated_inventory_release_span, captured_handoff_spans.end());
    /// Finds a source-inventory release metric without depending on its insertion order in the lifecycle span.
    /// @param key Exact metric key emitted after whole-build revision validation.
    /// @return Iterator to the metric or the span's end iterator when it is absent.
    const auto validated_inventory_metric = [&](std::string_view key) {
        return std::ranges::find(validated_inventory_release_span->attributes, key, &telemetry::Field::key);
    };
    const auto validated_inventory_row_count =
        validated_inventory_metric("class_recovery.validated_inventory_release.row_count");
    const auto validated_inventory_capacity =
        validated_inventory_metric("class_recovery.validated_inventory_release.capacity_bytes");
    const auto validated_inventory_remaining =
        validated_inventory_metric("class_recovery.validated_inventory_release.remaining_row_count");
    const auto validated_inventory_keys = validated_inventory_metric(
        "class_recovery.validated_inventory_release.nonempty_continuation_key_count");
    ASSERT_NE(validated_inventory_row_count, validated_inventory_release_span->attributes.end());
    ASSERT_NE(validated_inventory_capacity, validated_inventory_release_span->attributes.end());
    ASSERT_NE(validated_inventory_remaining, validated_inventory_release_span->attributes.end());
    ASSERT_NE(validated_inventory_keys, validated_inventory_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&validated_inventory_row_count->value), nullptr);
    ASSERT_NE(std::get_if<std::int64_t>(&validated_inventory_capacity->value), nullptr);
    ASSERT_NE(std::get_if<std::int64_t>(&validated_inventory_remaining->value), nullptr);
    ASSERT_NE(std::get_if<std::int64_t>(&validated_inventory_keys->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&validated_inventory_row_count->value), 1);
    EXPECT_GT(*std::get_if<std::int64_t>(&validated_inventory_capacity->value), 0);
    EXPECT_EQ(*std::get_if<std::int64_t>(&validated_inventory_remaining->value), 0);
    EXPECT_EQ(*std::get_if<std::int64_t>(&validated_inventory_keys->value), 1);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            log.message != "Released validated source inventory descriptors")
            return false;
        const auto remaining_rows = std::ranges::find(log.fields, "remaining_row_count", &telemetry::Field::key);
        return remaining_rows != log.fields.end() && std::get_if<std::int64_t>(&remaining_rows->value) != nullptr &&
               *std::get_if<std::int64_t>(&remaining_rows->value) == 0;
    })) << "The final validation snapshot must be released after its comparison completes.";
    const auto inventory_revision_guard_release_span = std::ranges::find(
        captured_handoff_spans, "class_recovery.release_validated_inventory_revision_guard",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(inventory_revision_guard_release_span, captured_handoff_spans.end());
    /// Finds one revision-guard release metric without relying on lifecycle attribute order.
    /// @param key Exact metric key emitted after the ordered source revision comparison.
    /// @return Iterator to the metric or the span's end iterator if the metric was not emitted.
    const auto inventory_revision_guard_release_metric = [&](std::string_view key) {
        return std::ranges::find(inventory_revision_guard_release_span->attributes, key,
                                 &telemetry::Field::key);
    };
    const auto released_revision_guard_rows = inventory_revision_guard_release_metric(
        "class_recovery.inventory_revision_guard_release.row_count");
    const auto revision_guard_capacity = inventory_revision_guard_release_metric(
        "class_recovery.inventory_revision_guard_release.capacity_bytes");
    const auto remaining_revision_guard_rows = inventory_revision_guard_release_metric(
        "class_recovery.inventory_revision_guard_release.remaining_row_count");
    ASSERT_NE(released_revision_guard_rows, inventory_revision_guard_release_span->attributes.end());
    ASSERT_NE(revision_guard_capacity, inventory_revision_guard_release_span->attributes.end());
    ASSERT_NE(remaining_revision_guard_rows, inventory_revision_guard_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&released_revision_guard_rows->value), nullptr);
    ASSERT_NE(std::get_if<std::int64_t>(&revision_guard_capacity->value), nullptr);
    ASSERT_NE(std::get_if<std::int64_t>(&remaining_revision_guard_rows->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&released_revision_guard_rows->value), 1);
    EXPECT_GT(*std::get_if<std::int64_t>(&revision_guard_capacity->value), 0);
    EXPECT_EQ(*std::get_if<std::int64_t>(&remaining_revision_guard_rows->value), 0);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" || log.message != "Released validated inventory revision guards")
            return false;
        const auto remaining_rows = std::ranges::find(log.fields, "remaining_row_count", &telemetry::Field::key);
        return remaining_rows != log.fields.end() && std::get_if<std::int64_t>(&remaining_rows->value) != nullptr &&
               *std::get_if<std::int64_t>(&remaining_rows->value) == 0;
    })) << "The exact revision guard should live only through the final ordered source comparison.";
    const auto query_environment_release_span = std::ranges::find(
        captured_handoff_spans, "class_recovery.release_consumed_query_environment",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(query_environment_release_span, captured_handoff_spans.end());
    /// Finds one query-environment release metric without depending on lifecycle attribute order.
    /// @param key Exact metric key emitted after the final Global DFG memory-state query.
    /// @return Iterator to the metric or the span's end iterator when it is absent.
    const auto query_environment_release_metric = [&](std::string_view key) {
        return std::ranges::find(query_environment_release_span->attributes, key, &telemetry::Field::key);
    };
    const auto query_environment_remaining_handles = query_environment_release_metric(
        "class_recovery.query_environment_release.remaining_build_owned_handle_count");
    const auto query_environment_identity_characters = query_environment_release_metric(
        "class_recovery.query_environment_release.session_identity_character_count");
    const auto caller_target_overlay_supplied = query_environment_release_metric(
        "class_recovery.query_environment_release.caller_target_overlay_supplied");
    const auto caller_memory_overlay_supplied = query_environment_release_metric(
        "class_recovery.query_environment_release.caller_memory_overlay_supplied");
    const auto query_environment_release_boundary = query_environment_release_metric(
        "class_recovery.query_environment_release.release_boundary");
    ASSERT_NE(query_environment_remaining_handles, query_environment_release_span->attributes.end());
    ASSERT_NE(query_environment_identity_characters, query_environment_release_span->attributes.end());
    ASSERT_NE(caller_target_overlay_supplied, query_environment_release_span->attributes.end());
    ASSERT_NE(caller_memory_overlay_supplied, query_environment_release_span->attributes.end());
    ASSERT_NE(query_environment_release_boundary, query_environment_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&query_environment_remaining_handles->value), nullptr);
    ASSERT_NE(std::get_if<std::int64_t>(&query_environment_identity_characters->value), nullptr);
    ASSERT_NE(std::get_if<bool>(&caller_target_overlay_supplied->value), nullptr);
    ASSERT_NE(std::get_if<bool>(&caller_memory_overlay_supplied->value), nullptr);
    ASSERT_NE(std::get_if<std::string>(&query_environment_release_boundary->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&query_environment_remaining_handles->value), 0);
    EXPECT_GT(*std::get_if<std::int64_t>(&query_environment_identity_characters->value), 0);
    EXPECT_TRUE(*std::get_if<bool>(&caller_target_overlay_supplied->value));
    EXPECT_TRUE(*std::get_if<bool>(&caller_memory_overlay_supplied->value));
    EXPECT_EQ(*std::get_if<std::string>(&query_environment_release_boundary->value),
              "last_memory_state_resolver_query");
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            log.message != "Released consumed Global DFG query environment")
            return false;
        const auto remaining_handles = std::ranges::find(
            log.fields, "remaining_build_owned_handle_count", &telemetry::Field::key);
        const auto caller_memory_overlay = std::ranges::find(
            log.fields, "caller_memory_overlay_supplied", &telemetry::Field::key);
        return remaining_handles != log.fields.end() &&
               std::get_if<std::int64_t>(&remaining_handles->value) != nullptr &&
               *std::get_if<std::int64_t>(&remaining_handles->value) == 0 &&
               caller_memory_overlay != log.fields.end() &&
               std::get_if<bool>(&caller_memory_overlay->value) != nullptr &&
               *std::get_if<bool>(&caller_memory_overlay->value);
    })) << "The service must release only its query-environment references and preserve caller-owned overlays.";

    const auto& first_function = (*first_model)->functions.front();
    const auto& second_function = (*second_model)->functions.front();
    EXPECT_EQ(first_function.function_anchor, second_function.function_anchor);
    EXPECT_EQ(first_function.function_anchor_material, second_function.function_anchor_material);
    EXPECT_EQ(first_function.function_content_id, second_function.function_content_id);
    EXPECT_EQ((*first_model)->model_id, (*second_model)->model_id);
    ASSERT_EQ((*first_model)->node_index.size(), (*second_model)->node_index.size());
    for (std::size_t index = 0; index < (*first_model)->node_index.size(); ++index) {
        EXPECT_EQ((*first_model)->node_index[index].stable_anchor,
                  (*second_model)->node_index[index].stable_anchor);
        EXPECT_EQ((*first_model)->node_index[index].canonical_identity,
                  (*second_model)->node_index[index].canonical_identity);
    }
    ASSERT_EQ((*first_model)->cfg_edge_identities.size(), (*second_model)->cfg_edge_identities.size());
    ASSERT_FALSE((*first_model)->cfg_edge_identities.empty())
        << "The branch fixture must exercise persistent exact CFG-edge anchors.";
    for (std::uint32_t index = 0; index < (*first_model)->cfg_edge_identities.size(); ++index) {
        EXPECT_EQ((*first_model)->cfg_edge_identities[index].stable_anchor,
                  (*second_model)->cfg_edge_identities[index].stable_anchor);
        const auto edge_ref = stable_cfg_edge_reference(**first_model, index);
        ASSERT_TRUE(edge_ref) << edge_ref.error().message;
        EXPECT_EQ(resolve_stable_cfg_edge(**second_model, *edge_ref),
                  std::optional<GlobalDfgId>{(*second_model)->cfg_edge_identities[index].local_id});
    }
    const auto first_node_ref = stable_node_reference(**first_model, 0U);
    ASSERT_TRUE(first_node_ref) << first_node_ref.error().message;
    const auto explanation_after_relocation = service->explain(**second_model, *first_node_ref);
    ASSERT_TRUE(explanation_after_relocation) << explanation_after_relocation.error().message;
    EXPECT_TRUE(explanation_after_relocation->source_present)
        << "A stable node anchor must resolve into the relocated graph generation.";
    EXPECT_EQ(first_function.module_identity, std::optional<std::string>{"main-image-instance"});
    EXPECT_EQ(first_function.module_relative_entry, std::optional<std::uint64_t>{relative_entry});
    ASSERT_EQ((*first_model)->source_manifest.modules.size(), 2U);
    EXPECT_EQ((*first_model)->source_manifest.modules.front().module_identity, "main-image-instance")
        << "The output model keeps the canonical module order after ownership transfers from build staging.";
    EXPECT_EQ((*first_model)->source_manifest.target_architecture_identity,
              first_source.target_architecture_identity);
    EXPECT_EQ((*first_model)->source_manifest.image_set_content_id, first_source.image_set_content_id);
    EXPECT_EQ((*first_model)->source_manifest.module_mapping_is_complete,
              first_source.module_mapping_is_complete);
    EXPECT_EQ((*first_model)->source_manifest.modules.front().load_base.offset, first_base);
    EXPECT_EQ((*second_model)->source_manifest.modules.front().load_base.offset, second_base);
    const auto manifest_handoff_span = std::ranges::find(
        spans.spans(), "class_recovery.transfer_source_manifest_to_model", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(manifest_handoff_span, spans.spans().end());
    /// Finds a named metric on the manifest ownership-transfer span without relying on attribute insertion order.
    /// @param key Exact lifecycle attribute identifying one transfer count or parity result.
    /// @return Iterator to the captured attribute, or the span's end iterator when it is absent.
    const auto handoff_metric = [&](std::string_view key) {
        return std::ranges::find(manifest_handoff_span->attributes, key, &telemetry::Field::key);
    };
    const auto transferred_module_count =
        handoff_metric("class_recovery.source_manifest_handoff.module_count");
    const auto durable_module_count =
        handoff_metric("class_recovery.source_manifest_handoff.durable_module_count");
    const auto remaining_staging_module_count =
        handoff_metric("class_recovery.source_manifest_handoff.remaining_staging_module_count");
    const auto module_rows_transferred = handoff_metric("class_recovery.source_manifest_handoff.rows_transferred");
    ASSERT_NE(transferred_module_count, manifest_handoff_span->attributes.end());
    ASSERT_NE(durable_module_count, manifest_handoff_span->attributes.end());
    ASSERT_NE(remaining_staging_module_count, manifest_handoff_span->attributes.end());
    ASSERT_NE(module_rows_transferred, manifest_handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&transferred_module_count->value), nullptr);
    ASSERT_NE(std::get_if<std::int64_t>(&durable_module_count->value), nullptr);
    ASSERT_NE(std::get_if<std::int64_t>(&remaining_staging_module_count->value), nullptr);
    ASSERT_NE(std::get_if<bool>(&module_rows_transferred->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&transferred_module_count->value), 2);
    EXPECT_EQ(*std::get_if<std::int64_t>(&durable_module_count->value), 2);
    EXPECT_EQ(*std::get_if<std::int64_t>(&remaining_staging_module_count->value), 0);
    EXPECT_TRUE(*std::get_if<bool>(&module_rows_transferred->value));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [&](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            log.message != "Transferred canonical source manifest into model")
            return false;
        const auto durable_count = std::ranges::find(log.fields, "durable_module_count", &telemetry::Field::key);
        const auto staging_count = std::ranges::find(
            log.fields, "remaining_staging_module_count", &telemetry::Field::key);
        return durable_count != log.fields.end() && std::get_if<std::int64_t>(&durable_count->value) != nullptr &&
               *std::get_if<std::int64_t>(&durable_count->value) == 2 && staging_count != log.fields.end() &&
               std::get_if<std::int64_t>(&staging_count->value) != nullptr &&
               *std::get_if<std::int64_t>(&staging_count->value) == 0;
    })) << "Structured lifecycle telemetry must agree that module rows live only in the durable model.";
    const auto build_span = std::ranges::find(spans.spans(), "class_recovery.build",
                                              &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end());
    const auto relative_function_count = std::ranges::find(
        build_span->attributes, "class_recovery.module_relative_function_count", &telemetry::Field::key);
    ASSERT_NE(relative_function_count, build_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&relative_function_count->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&relative_function_count->value), 1);

    auto changed_architecture = first_source;
    changed_architecture.target_architecture_identity = "aarch64-linux-gnu-v1";
    const auto architecture_model = service->build(
        *first_global_dfg, "module-relative-anchor-v1", {}, changed_architecture);
    ASSERT_TRUE(architecture_model) << architecture_model.error().message;
    EXPECT_NE((*architecture_model)->functions.front().function_anchor, first_function.function_anchor);
    EXPECT_NE((*architecture_model)->functions.front().function_content_id, first_function.function_content_id);
    EXPECT_NE((*architecture_model)->model_id, (*first_model)->model_id);

    auto changed_image_set = first_source;
    changed_image_set.image_set_content_id = "sha256:changed-complete-image-set";
    const auto image_set_model = service->build(*first_global_dfg, "module-relative-anchor-v1", {}, changed_image_set);
    ASSERT_TRUE(image_set_model) << image_set_model.error().message;
    EXPECT_EQ((*image_set_model)->functions.front().function_anchor, first_function.function_anchor);
    EXPECT_EQ((*image_set_model)->functions.front().function_content_id, first_function.function_content_id);
    EXPECT_NE((*image_set_model)->model_id, (*first_model)->model_id);

    const auto encoded = service->encode_snapshot(**first_model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":46"), std::string::npos);
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_EQ((*decoded)->source_manifest, (*first_model)->source_manifest);
    EXPECT_EQ((*decoded)->functions.front().module_identity, first_function.module_identity);
    EXPECT_EQ((*decoded)->functions.front().module_relative_entry, first_function.module_relative_entry);
    EXPECT_EQ((*decoded)->functions.front().function_anchor_material, first_function.function_anchor_material);
    ASSERT_EQ((*decoded)->node_index.size(), (*first_model)->node_index.size());
    EXPECT_EQ((*decoded)->node_index.front().stable_anchor, (*first_model)->node_index.front().stable_anchor);
    ASSERT_EQ((*decoded)->cfg_edge_identities.size(), (*first_model)->cfg_edge_identities.size());
    const auto reloaded_edge_ref = stable_cfg_edge_reference(**decoded, 0U);
    ASSERT_TRUE(reloaded_edge_ref) << reloaded_edge_ref.error().message;
    EXPECT_EQ(resolve_stable_cfg_edge(**decoded, *reloaded_edge_ref),
              std::optional<GlobalDfgId>{(*decoded)->cfg_edge_identities.front().local_id});
    const std::array<std::string, 0U> no_expected_report_rows{};
    const auto rendered_report = render_semantic_model_report(
        "ModuleRelativeFunctionAnchor", "A relocated module demonstrates RVA function identity.",
        std::span<const SemanticReportFunction>{}, **first_model,
        no_expected_report_rows, no_expected_report_rows, no_expected_report_rows);
    EXPECT_NE(rendered_report.find("Provider-supplied source image mapping"), std::string::npos);
    EXPECT_NE(rendered_report.find("Entry RVA"), std::string::npos);

    auto malformed_model = **first_model;
    malformed_model.source_manifest.modules.front().image_size = 0U;
    const auto malformed_snapshot = service->encode_snapshot(malformed_model);
    EXPECT_FALSE(malformed_snapshot)
        << "Snapshot validation must reject a malformed module address range.";

    auto mismatched_model = **first_model;
    ++*mismatched_model.functions.front().module_relative_entry;
    const auto mismatched_snapshot = service->encode_snapshot(mismatched_model);
    EXPECT_FALSE(mismatched_snapshot)
        << "A function's retained RVA must agree with the module range containing its absolute entry.";

    auto collision_model = **first_model;
    collision_model.node_index.front().canonical_identity += "tampered";
    EXPECT_FALSE(service->encode_snapshot(collision_model))
        << "Snapshots must reject a stable digest whose persisted collision-verification bytes no longer match.";
}

/// Verifies source-byte fingerprints and mapped code ranges survive relocation and detect body-byte changes.
/// The Low P-code stays identical while exact instruction bytes change, so provider-supplied image IDs alone cannot
/// satisfy the identity assertions; a missing encoding must remain partial after snapshot reload.
TEST(ClassRecoveryIdentityTest, CapturesMappedSourceBodyBytesAndCoverage) {
    telemetry::SpanCaptureScope spans;
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t first_base = 0xA00000U;
    constexpr std::uint64_t relocated_base = 0xE00000U;
    constexpr std::uint64_t function_rva = 0x1000U;
    constexpr std::uint64_t image_size = 0x40000U;

    /// Builds one semantic model while varying source bytes independently from the fixture's unchanged Low P-code.
    /// @param load_base Current process mapping of the same source module.
    /// @param first_opcode First instruction byte used to test source-body content invalidation.
    /// @param omit_first_bytes Whether the provider leaves the first instruction encoding unavailable.
    /// @param include_module_mapping Whether the source manifest maps the function into the image.
    /// @return Immutable model with exact or partial source-byte provenance, or null after a recorded test failure.
    const auto build_model = [&](std::uint64_t load_base, std::uint8_t first_opcode, bool omit_first_bytes,
                                 bool include_module_mapping) {
        auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
        auto input = arithmetic_fixture(load_base + function_rva);
        for (std::size_t index = 0U; index < input.instructions.size(); ++index) {
            auto& instruction = input.instructions[index];
            instruction.architecture = "x86_64-source-fixture";
            const auto byte = index == 0U ? first_opcode : static_cast<std::uint8_t>(0x90U + index);
            instruction.bytes = recode::core::Bytes{
                std::vector<std::uint8_t>(instruction.length, byte)};
        }
        if (omit_first_bytes)
            input.instructions.front().bytes = recode::core::Bytes{};
        const auto graph = global_dfg->build_function(input);
        if (!graph) {
            ADD_FAILURE() << graph.error().message;
            return std::shared_ptr<const ProgramSemanticModel>{};
        }
        SemanticProgramSourceManifest source;
        source.target_architecture_identity = "x86_64-windows-msvc-v1";
        source.image_set_content_id = "sha256:provider-image-set-is-not-the-only-source-identity";
        if (include_module_mapping)
            source.modules.push_back(SemanticModuleImageMapping{
                "source-body-image", "sha256:provider-module-id",
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, load_base}, image_size});
        const auto built = service->build(*global_dfg, "source-body-provenance-v1", {}, source);
        if (!built) {
            ADD_FAILURE() << built.error().message;
            return std::shared_ptr<const ProgramSemanticModel>{};
        }
        return *built;
    };

    const auto first = build_model(first_base, 0x90U, false, true);
    const auto relocated = build_model(relocated_base, 0x90U, false, true);
    const auto changed = build_model(first_base, 0xCCU, false, true);
    const auto partial = build_model(first_base, 0x90U, true, true);
    const auto unmapped = build_model(first_base, 0x90U, false, false);
    ASSERT_TRUE(first);
    ASSERT_TRUE(relocated);
    ASSERT_TRUE(changed);
    ASSERT_TRUE(partial);
    ASSERT_TRUE(unmapped);
    ASSERT_EQ(first->functions.size(), 1U);
    ASSERT_EQ(relocated->functions.size(), 1U);

    const auto& first_function = first->functions.front();
    const auto& relocated_function = relocated->functions.front();
    EXPECT_EQ(first_function.source_body_manifest_id, relocated_function.source_body_manifest_id);
    EXPECT_EQ(first_function.source_body_content_id, relocated_function.source_body_content_id);
    EXPECT_EQ(first_function.function_content_id, relocated_function.function_content_id);
    EXPECT_EQ(first->model_id, relocated->model_id);
    ASSERT_EQ(first_function.source_body_ranges.size(), 1U);
    ASSERT_EQ(relocated_function.source_body_ranges.size(), 1U);
    const auto& first_range = first_function.source_body_ranges.front();
    const auto& relocated_range = relocated_function.source_body_ranges.front();
    EXPECT_EQ(first_range.module_identity, std::optional<std::string>{"source-body-image"});
    EXPECT_EQ(first_range.module_relative_start, std::optional<std::uint64_t>{function_rva});
    EXPECT_EQ(first_range.content_id, relocated_range.content_id);
    EXPECT_EQ(first_range.absolute_start.offset, first_base + function_rva);
    EXPECT_EQ(relocated_range.absolute_start.offset, relocated_base + function_rva);
    EXPECT_EQ(first_function.source_instruction_count, 1U);
    EXPECT_TRUE(first_function.source_body_bytes_complete);

    EXPECT_NE(first_function.source_body_manifest_id, changed->functions.front().source_body_manifest_id);
    EXPECT_NE(first_function.source_body_content_id, changed->functions.front().source_body_content_id);
    EXPECT_NE(first_function.function_content_id, changed->functions.front().function_content_id);
    EXPECT_NE(first->model_id, changed->model_id)
        << "A changed source encoding must change provenance even when caller image labels and Low P-code match.";

    const auto& partial_function = partial->functions.front();
    EXPECT_FALSE(partial_function.source_body_bytes_complete);
    EXPECT_FALSE(partial_function.source_body_content_id);
    EXPECT_EQ(partial_function.source_exact_instruction_count, 0U);
    EXPECT_EQ(partial_function.source_body_ranges.size(), 0U);
    EXPECT_NE(partial_function.source_body_manifest_id, first_function.source_body_manifest_id);

    const auto& unmapped_function = unmapped->functions.front();
    ASSERT_EQ(unmapped_function.source_body_ranges.size(), 1U);
    EXPECT_FALSE(unmapped_function.source_body_ranges.front().module_identity);
    EXPECT_FALSE(unmapped_function.source_body_ranges.front().module_relative_start);
    EXPECT_EQ(unmapped_function.source_body_ranges.front().stability, SemanticIdentityStability::absolute_fallback)
        << "A source range without a provider image mapping must retain an explicit absolute fallback.";
    const auto partial_encoded = service->encode_snapshot(*partial);
    ASSERT_TRUE(partial_encoded) << partial_encoded.error().message;
    const auto partial_decoded = service->decode_snapshot(*partial_encoded);
    ASSERT_TRUE(partial_decoded) << partial_decoded.error().message;
    EXPECT_FALSE((*partial_decoded)->functions.front().source_body_bytes_complete);
    EXPECT_FALSE((*partial_decoded)->functions.front().source_body_content_id);

    const auto encoded = service->encode_snapshot(*first);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":46"), std::string::npos);
    const auto schema_v21 = schema_v21_snapshot_from_v22(*encoded);
    ASSERT_TRUE(schema_v21) << "Schema-v21 compatibility must retain source-body facts while dropping only data provenance.";
    const auto decoded_v21 = service->decode_snapshot(*schema_v21);
    ASSERT_TRUE(decoded_v21) << decoded_v21.error().message;
    EXPECT_EQ((*decoded_v21)->functions.front().source_body_content_id, first_function.source_body_content_id);
    EXPECT_TRUE((*decoded_v21)->data_manifest.global_dfg_content_id.empty());
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_EQ((*decoded)->functions.front().source_body_ranges.size(), 1U);
    EXPECT_EQ((*decoded)->functions.front().source_body_content_id, first_function.source_body_content_id);
    EXPECT_EQ((*decoded)->functions.front().source_body_ranges.front(), first_range);
    const auto schema_v20 = schema_v20_snapshot_from_v21(*encoded);
    ASSERT_TRUE(schema_v20) << "The explicit migration fixture must remove all schema-v21 source-body fields.";
    const auto decoded_v20 = service->decode_snapshot(*schema_v20);
    ASSERT_TRUE(decoded_v20) << decoded_v20.error().message;
    EXPECT_TRUE((*decoded_v20)->functions.front().source_body_manifest_id.empty());
    EXPECT_TRUE((*decoded_v20)->functions.front().source_body_ranges.empty());

    auto malformed = *first;
    malformed.functions.front().source_body_ranges.front().module_relative_start = 0U;
    EXPECT_FALSE(service->encode_snapshot(malformed))
        << "Snapshot validation must reject a source range whose retained RVA disagrees with its mapped address.";
    const auto body_span = std::ranges::find(spans.spans(), "class_recovery.build",
                                             &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(body_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(body_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.source_body_complete_function_count" &&
               std::holds_alternative<std::int64_t>(field.value) && std::get<std::int64_t>(field.value) == 1;
    })) << "Build telemetry should report aggregate exact-byte coverage without exposing binary contents.";
}

/// Verifies static global ranges retain module-relative identities across load-base changes and snapshot reload.
/// The fixture uses constant RAM addresses so register- or stack-relative object fields cannot satisfy the assertions.
TEST(ClassRecoveryIdentityTest, MappedGlobalStorageAnchorsSurviveImageRelocation) {
    auto first_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto second_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t image_size = 0x20000U;
    constexpr std::uint64_t first_base = 0x500000U;
    constexpr std::uint64_t second_base = 0x900000U;
    const auto first_input = mapped_static_access_fixture(first_base);
    const auto second_input = mapped_static_access_fixture(second_base);
    const auto first_graph = first_global_dfg->build_function(first_input);
    const auto second_graph = second_global_dfg->build_function(second_input);
    ASSERT_TRUE(first_graph) << first_graph.error().message;
    ASSERT_TRUE(second_graph) << second_graph.error().message;

    // The image identity and content stay fixed while only the process load base changes.
    const auto make_source_manifest = [image_size](std::uint64_t load_base) {
        SemanticProgramSourceManifest source;
        source.target_architecture_identity = "x86_64-windows-msvc-v1";
        source.image_set_content_id = "sha256:mapped-global-storage-fixture";
        source.modules.push_back(SemanticModuleImageMapping{
            "mapped-global-storage-image", "sha256:mapped-global-storage-image",
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, load_base}, image_size});
        return source;
    };
    const auto first_model = service->build(*first_global_dfg, "mapped-global-storage-v1", {},
                                            make_source_manifest(first_base));
    const auto second_model = service->build(*second_global_dfg, "mapped-global-storage-v1", {},
                                             make_source_manifest(second_base));
    ASSERT_TRUE(first_model) << first_model.error().message;
    ASSERT_TRUE(second_model) << second_model.error().message;
    ASSERT_EQ((*first_model)->global_storage_identities.size(), 2U);
    ASSERT_EQ((*second_model)->global_storage_identities.size(), 2U);
    EXPECT_EQ((*first_model)->model_id, (*second_model)->model_id);
    for (std::uint32_t index = 0; index < (*first_model)->global_storage_identities.size(); ++index) {
        const auto& first = (*first_model)->global_storage_identities[index];
        const auto& second = (*second_model)->global_storage_identities[index];
        EXPECT_EQ(first.stable_anchor, second.stable_anchor);
        EXPECT_EQ(first.canonical_identity, second.canonical_identity);
        EXPECT_EQ(first.module_relative_start, second.module_relative_start);
        EXPECT_EQ(first.stability, SemanticIdentityStability::canonical);
        EXPECT_NE(first.absolute_start, second.absolute_start);

        const auto reference = stable_global_storage_reference(**first_model, index);
        ASSERT_TRUE(reference) << reference.error().message;
        EXPECT_EQ(resolve_stable_global_storage(**second_model, *reference), std::optional<std::uint32_t>{index});
    }

    const auto encoded = service->encode_snapshot(**first_model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    const auto reloaded_reference = stable_global_storage_reference(**first_model, 0U);
    ASSERT_TRUE(reloaded_reference) << reloaded_reference.error().message;
    EXPECT_EQ(resolve_stable_global_storage(**decoded, *reloaded_reference), std::optional<std::uint32_t>{0U});

    // Altering the compact descriptor must invalidate its digest instead of silently rebinding to another range.
    auto tampered = *encoded;
    const auto storage_directory = tampered.find("\"global_storage_identities\"");
    ASSERT_NE(storage_directory, std::string::npos);
    const auto descriptor = tampered.find("\"canonical_identity\":\"", storage_directory);
    ASSERT_NE(descriptor, std::string::npos);
    const auto descriptor_value = descriptor + std::string_view{"\"canonical_identity\":\""}.size();
    ASSERT_LT(descriptor_value, tampered.size());
    tampered[descriptor_value] = tampered[descriptor_value] == 'g' ? 'x' : 'g';
    EXPECT_FALSE(service->decode_snapshot(tampered));
}

/// Verifies exact and relocation-normalized source-data identities, module coverage, and snapshot provenance.
/// The same complete module is installed at two bases with different relocation placeholder bytes but identical
/// non-relocation bytes and equivalent module-relative relocation semantics.
TEST(ClassRecoveryIdentityTest, DerivesRelocationNormalizedModuleDataIdentity) {
    telemetry::SpanCaptureScope spans;
    auto first_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto second_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t image_size = 64U;
    constexpr std::uint64_t first_base = 0x8a000U;
    constexpr std::uint64_t second_base = 0x9b000U;
    auto first_input = arithmetic_fixture(first_base + 4U);
    auto second_input = arithmetic_fixture(second_base + 4U);
    const auto first_graph = first_global_dfg->build_function(first_input);
    const auto second_graph = second_global_dfg->build_function(second_input);
    ASSERT_TRUE(first_graph) << first_graph.error().message;
    ASSERT_TRUE(second_graph) << second_graph.error().message;

    std::vector<std::uint8_t> first_bytes(image_size, 0x41U);
    std::vector<std::uint8_t> second_bytes = first_bytes;
    for (std::size_t index = 0U; index < 8U; ++index) {
        first_bytes[16U + index] = static_cast<std::uint8_t>(0x10U + index);
        second_bytes[16U + index] = static_cast<std::uint8_t>(0xa0U + index);
    }
    const auto report_bytes = first_bytes;
    const auto install_image = [](auto& dfg, std::uint64_t base, std::vector<std::uint8_t> bytes) {
        GlobalDfgMachineDataRegion region{
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, base}, std::move(bytes), true, false, false};
        GlobalDfgMachineDataRelocation relocation{
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, base + 16U}, 8U,
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, base + 32U}, 0,
            GlobalDfgRelocationKind::absolute};
        return dfg->replace_machine_data({region}, {relocation});
    };
    const auto first_image_revision = install_image(first_global_dfg, first_base, std::move(first_bytes));
    const auto second_image_revision = install_image(second_global_dfg, second_base, std::move(second_bytes));
    ASSERT_TRUE(first_image_revision);
    ASSERT_TRUE(second_image_revision);

    const auto make_source_manifest = [image_size](std::uint64_t base) {
        SemanticProgramSourceManifest source;
        source.target_architecture_identity = "x86_64-windows-msvc-v1";
        source.image_set_content_id = "sha256:derived-data-identity-fixture";
        source.module_mapping_is_complete = true;
        source.modules.push_back(SemanticModuleImageMapping{
            "derived-data-image", "sha256:provider-image-id",
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, base}, image_size});
        return source;
    };
    const auto first_model = service->build(*first_global_dfg, "derived-data-identity-v1", {},
                                            make_source_manifest(first_base));
    const auto second_model = service->build(*second_global_dfg, "derived-data-identity-v1", {},
                                             make_source_manifest(second_base));
    ASSERT_TRUE(first_model) << first_model.error().message;
    ASSERT_TRUE(second_model) << second_model.error().message;
    const auto& first_data = (*first_model)->data_manifest;
    const auto& second_data = (*second_model)->data_manifest;
    ASSERT_EQ(first_data.manifest_version, 3U);
    ASSERT_EQ(first_data.snapshot_version, *first_image_revision);
    ASSERT_EQ(second_data.snapshot_version, *second_image_revision);
    ASSERT_EQ(first_data.regions.size(), 1U);
    ASSERT_EQ(first_data.relocations.size(), 1U);
    ASSERT_EQ(first_data.modules.size(), 1U);
    EXPECT_EQ(first_data.mapped_byte_count, image_size);
    EXPECT_TRUE(first_data.all_modules_fully_covered);
    EXPECT_TRUE(first_data.modules.front().complete_image_coverage);
    EXPECT_EQ(first_data.modules.front().covered_byte_count, image_size);
    ASSERT_TRUE(first_data.modules.front().relocation_normalized_content_id);
    ASSERT_TRUE(second_data.modules.front().relocation_normalized_content_id);
    EXPECT_EQ(first_data.modules.front().relocation_normalized_content_id,
              second_data.modules.front().relocation_normalized_content_id)
        << "A complete module ID uses RVA-based relocation facts and masks only loader-owned bytes.";
    EXPECT_EQ(first_data.relocation_normalized_content_id, second_data.relocation_normalized_content_id)
        << "The known-source-data identity is independent of load base when every participating address maps.";
    EXPECT_NE(first_data.content_id, second_data.content_id)
        << "The exact loaded-byte identity still records changed relocation placeholder bytes.";
    ASSERT_TRUE(first_data.regions.front().module_relative_start);
    EXPECT_EQ(*first_data.regions.front().module_relative_start, 0U);
    ASSERT_TRUE(first_data.relocations.front().place_module_relative);
    EXPECT_EQ(*first_data.relocations.front().place_module_relative, 16U);
    ASSERT_TRUE(first_data.relocations.front().target_module_relative);
    EXPECT_EQ(*first_data.relocations.front().target_module_relative, 32U);
    EXPECT_TRUE(first_data.modules.front().identity_is_module_relative);
    ASSERT_TRUE(first_data.derived_image_set_content_id);
    EXPECT_EQ(first_data.derived_image_set_content_id, second_data.derived_image_set_content_id);

    const auto encoded = service->encode_snapshot(**first_model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":46"), std::string::npos);
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_EQ((*decoded)->data_manifest, first_data)
        << "Schema-v27 preserves exact digests, normalized IDs, completeness attestation, relocation coordinates, and explicit use roles.";
    const auto schema_v25 = schema_v25_snapshot_from_v26(*encoded);
    ASSERT_TRUE(schema_v25) << "The migration fixture must remove the exhaustive-module attestation.";
    const auto decoded_v25 = service->decode_snapshot(*schema_v25);
    ASSERT_TRUE(decoded_v25) << decoded_v25.error().message;
    EXPECT_FALSE((*decoded_v25)->source_manifest.module_mapping_is_complete)
        << "Legacy snapshots cannot recover provider evidence that was never stored.";
    EXPECT_FALSE((*decoded_v25)->data_manifest.derived_image_set_content_id)
        << "A legacy derived ID is withdrawn because its module list had no completeness attestation.";
    const auto schema_v22 = schema_v22_snapshot_from_v23(*encoded);
    ASSERT_TRUE(schema_v22);
    const auto decoded_v22 = service->decode_snapshot(*schema_v22);
    ASSERT_TRUE(decoded_v22) << decoded_v22.error().message;
    EXPECT_EQ((*decoded_v22)->data_manifest.manifest_version, 1U);
    EXPECT_FALSE((*decoded_v22)->data_manifest.derived_image_set_content_id)
        << "Schema-v22 snapshots migrate without fabricating the later image-set identity.";
    EXPECT_TRUE((*decoded_v22)->model_id.starts_with("psm-model-sha256-v14-"))
        << "The migration recomputes identity using the schema-v22 source-data contract.";
    auto malformed = **first_model;
    malformed.data_manifest.regions.front().module_relative_start = 1U;
    EXPECT_FALSE(service->encode_snapshot(malformed))
        << "Snapshot validation rejects an RVA that disagrees with the exact mapped absolute region.";

    auto partial_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    const auto partial_input = arithmetic_fixture(0xab004U);
    const auto partial_graph = partial_global_dfg->build_function(partial_input);
    ASSERT_TRUE(partial_graph) << partial_graph.error().message;
    ASSERT_TRUE(partial_global_dfg->replace_machine_data({
        GlobalDfgMachineDataRegion{recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0xab008U},
                                   {0x01U, 0x02U, 0x03U, 0x04U}, true, false, false},
        GlobalDfgMachineDataRegion{recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0xac000U},
                                   {0x05U, 0x06U, 0x07U, 0x08U}, true, false, false}}));
    const auto partial_model = service->build(*partial_global_dfg, "derived-data-partial-v1", {},
                                              make_source_manifest(0xab000U));
    ASSERT_TRUE(partial_model) << partial_model.error().message;
    ASSERT_EQ((*partial_model)->data_manifest.modules.size(), 1U);
    EXPECT_FALSE((*partial_model)->data_manifest.all_modules_fully_covered);
    EXPECT_FALSE((*partial_model)->data_manifest.derived_image_set_content_id)
        << "Known fragments and an unmapped fallback cannot form a complete derived image-set identity.";
    EXPECT_FALSE((*partial_model)->data_manifest.modules.front().complete_image_coverage);
    EXPECT_FALSE((*partial_model)->data_manifest.modules.front().relocation_normalized_content_id)
        << "Known fragments cannot be promoted to a whole-module identity when the image has gaps.";
    ASSERT_EQ((*partial_model)->data_manifest.regions.size(), 2U);
    EXPECT_TRUE(std::ranges::any_of((*partial_model)->data_manifest.regions, [](const auto& region) {
        return region.stability == SemanticIdentityStability::absolute_fallback && !region.module_identity;
    })) << "A range outside every provider mapping remains an explicit absolute fallback.";

    std::vector<SemanticReportFunction> partial_report_functions{
        SemanticReportFunction{
            partial_input, *partial_graph, "void inspect_partial_image(void) { /* incomplete mapping fixture */ }",
            {GlobalDfgMachineDataRegion{recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0xab008U},
                                        {0x01U, 0x02U, 0x03U, 0x04U}, true, false, false},
             GlobalDfgMachineDataRegion{recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0xac000U},
                                        {0x05U, 0x06U, 0x07U, 0x08U}, true, false, false}}, {}}};
    verify_semantic_reports(*partial_global_dfg, "PartialSourceDataInventoryKeepsCoverageUnknown",
                            "Keep known image fragments and unmapped fallback bytes visible without inventing a "
                            "whole-module identity.", partial_report_functions, **partial_model,
                            {"The mapped module coverage remains partial and has no derived whole-image ID.",
                             "The out-of-module range is retained with its absolute address fallback."}, {},
                            {"Partial bytes are not presented as a complete image."});

    std::vector<SemanticReportFunction> report_functions{
        SemanticReportFunction{
            first_input, *first_graph, "void inspect_image_data(void) { /* source-data identity fixture */ }",
            {GlobalDfgMachineDataRegion{recode::core::Address{recode::core::AddressSpaceId{"ram"}, first_base},
                                        report_bytes, true, false, false}},
            {GlobalDfgMachineDataRelocation{
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, first_base + 16U}, 8U,
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, first_base + 32U}, 0,
                GlobalDfgRelocationKind::absolute}}}};
    verify_semantic_reports(*first_global_dfg, "DerivedRelocationNormalizedModuleDataIdentity",
                            "Derive exact known-byte identity and a rebase-comparable complete-module identity from "
                            "Global DFG's digest-only machine-data inventory.", report_functions, **first_model,
                            {"The module data range exactly covers all 64 bytes and yields a normalized image ID.",
                             "The absolute relocation place and target are represented as module RVAs."},
                            {"The exact loaded-byte identity retains the placeholder-byte digest."},
                            {"No module-level identity is emitted for a partial range or an unmapped fallback."});

    const auto data_span = std::ranges::find(spans.spans(), "class_recovery.build_machine_data_manifest",
                                             &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(data_span, spans.spans().end());
    EXPECT_EQ(data_span->outcome, "other")
        << "The SDK capture stores the metric-safe outcome bucket separately from the exact recode.result attribute.";
    EXPECT_TRUE(std::ranges::any_of(data_span->attributes, [](const telemetry::Field& field) {
        return field.key == "recode.result" && std::get_if<std::string>(&field.value) &&
               *std::get_if<std::string>(&field.value) == "complete_image_set_identity";
    }));
    EXPECT_TRUE(std::ranges::any_of(data_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.data_region_count" &&
               std::get_if<std::int64_t>(&field.value) && *std::get_if<std::int64_t>(&field.value) == 1;
    })) << "The stage span reports bounded counts without exposing raw bytes or digest labels.";
}

/// Verifies a whole image-set digest remains stable across rebasing for every known relocation equation.
/// Two complete modules include absolute cross-module pointers, place-relative values, and image-relative values;
/// the expected digest is available only when architecture and all relocation endpoints are known in RVA space.
TEST(ClassRecoveryIdentityTest, DerivesImageSetIdentityAcrossRelocationFormulaKinds) {
    telemetry::SpanCaptureScope spans;
    auto first_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto second_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t module_a_size = 64U;
    constexpr std::uint64_t module_b_size = 32U;
    constexpr std::uint64_t first_a_base = 0x120000U;
    constexpr std::uint64_t first_b_base = 0x230000U;
    constexpr std::uint64_t second_a_base = 0x560000U;
    constexpr std::uint64_t second_b_base = 0x890000U;

    // Writes the little-endian loader value into the placeholder slot so exact IDs visibly change after rebasing.
    const auto write_u64 = [](std::vector<std::uint8_t>& bytes, std::size_t offset, std::uint64_t value) {
        for (std::size_t byte_index = 0U; byte_index < 8U; ++byte_index)
            bytes[offset + byte_index] = static_cast<std::uint8_t>((value >> (byte_index * 8U)) & 0xffU);
    };
    // Builds the same two module layouts at arbitrary load bases with equivalent relocation equations.
    const auto make_machine_data = [&](std::uint64_t a_base, std::uint64_t b_base) {
        std::vector<std::uint8_t> a_bytes(module_a_size, 0x41U);
        std::vector<std::uint8_t> b_bytes(module_b_size, 0x52U);
        write_u64(a_bytes, 0U, b_base + 0x10U);
        a_bytes[8U] = 0x2bU; // A+0x30 - (A+0x08) + 3.
        a_bytes[12U] = 0x27U; // A+0x28 - image base A + (-1).
        write_u64(b_bytes, 0U, a_base + 0x20U);
        b_bytes[8U] = 0x12U; // B+0x1c - (B+0x08) - 2.

        std::vector<GlobalDfgMachineDataRegion> regions{
            GlobalDfgMachineDataRegion{
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, a_base},
                std::move(a_bytes), true, false, false},
            GlobalDfgMachineDataRegion{
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, b_base},
                std::move(b_bytes), true, false, false}};
        std::vector<GlobalDfgMachineDataRelocation> relocations{
            GlobalDfgMachineDataRelocation{
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, a_base}, 8U,
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, b_base + 0x10U}, 0,
                GlobalDfgRelocationKind::absolute},
            GlobalDfgMachineDataRelocation{
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, a_base + 8U}, 4U,
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, a_base + 0x30U}, 3,
                GlobalDfgRelocationKind::relative_to_place},
            GlobalDfgMachineDataRelocation{
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, a_base + 12U}, 4U,
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, a_base + 0x28U}, -1,
                GlobalDfgRelocationKind::image_relative},
            GlobalDfgMachineDataRelocation{
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, b_base}, 8U,
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, a_base + 0x20U}, 0,
                GlobalDfgRelocationKind::absolute},
            GlobalDfgMachineDataRelocation{
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, b_base + 8U}, 4U,
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, b_base + 0x1cU}, -2,
                GlobalDfgRelocationKind::relative_to_place}};
        return std::pair{std::move(regions), std::move(relocations)};
    };
    // Keeps provider module identities and declared sizes stable while varying only current load bases.
    const auto make_source_manifest = [](std::uint64_t a_base, std::uint64_t b_base) {
        SemanticProgramSourceManifest source;
        source.target_architecture_identity = "x86_64-windows-msvc-v1";
        source.image_set_content_id = "sha256:provider-image-set-v1";
        source.module_mapping_is_complete = true;
        source.modules = {
            SemanticModuleImageMapping{
                "image-a", "sha256:provider-module-a",
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, a_base}, module_a_size},
            SemanticModuleImageMapping{
                "image-b", "sha256:provider-module-b",
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, b_base}, module_b_size}};
        return source;
    };

    const auto first_input = arithmetic_fixture(first_a_base + 0x30U);
    const auto second_input = arithmetic_fixture(second_a_base + 0x30U);
    const auto first_graph = first_global_dfg->build_function(first_input);
    const auto second_graph = second_global_dfg->build_function(second_input);
    ASSERT_TRUE(first_graph) << first_graph.error().message;
    ASSERT_TRUE(second_graph) << second_graph.error().message;
    auto [first_regions, first_relocations] = make_machine_data(first_a_base, first_b_base);
    auto [second_regions, second_relocations] = make_machine_data(second_a_base, second_b_base);
    ASSERT_TRUE(first_global_dfg->replace_machine_data(std::move(first_regions), std::move(first_relocations)));
    ASSERT_TRUE(second_global_dfg->replace_machine_data(std::move(second_regions), std::move(second_relocations)));

    const auto first_model = service->build(*first_global_dfg, "relocation-stable-image-set-v1", {},
                                            make_source_manifest(first_a_base, first_b_base));
    const auto second_model = service->build(*second_global_dfg, "relocation-stable-image-set-v1", {},
                                             make_source_manifest(second_a_base, second_b_base));
    ASSERT_TRUE(first_model) << first_model.error().message;
    ASSERT_TRUE(second_model) << second_model.error().message;
    const auto& first_data = (*first_model)->data_manifest;
    const auto& second_data = (*second_model)->data_manifest;
    ASSERT_EQ(first_data.manifest_version, 3U);
    ASSERT_TRUE(first_data.derived_image_set_content_id);
    ASSERT_TRUE(second_data.derived_image_set_content_id);
    EXPECT_TRUE(first_data.derived_image_set_content_id->starts_with("psm-derived-image-set-sha256-v2-"));
    EXPECT_EQ(first_data.derived_image_set_content_id, second_data.derived_image_set_content_id)
        << "A stable image-set identity combines complete module digests by module-relative identity.";
    EXPECT_NE(first_data.content_id, second_data.content_id)
        << "Exact source-data identity retains rebased absolute pointer bytes.";
    EXPECT_EQ(first_data.relocation_normalized_content_id, second_data.relocation_normalized_content_id)
        << "Known absolute and relative formulas are normalized through their mapped module endpoints.";
    ASSERT_EQ(first_data.modules.size(), 2U);
    EXPECT_TRUE(std::ranges::all_of(first_data.modules, [](const auto& module) {
        return module.complete_image_coverage && module.identity_is_module_relative &&
               module.relocation_normalized_content_id.has_value();
    }));
    EXPECT_EQ(std::ranges::count(first_data.relocations, GlobalDfgRelocationKind::absolute,
                                 &SemanticMachineDataRelocationIdentity::kind), 2U);
    EXPECT_EQ(std::ranges::count(first_data.relocations, GlobalDfgRelocationKind::relative_to_place,
                                 &SemanticMachineDataRelocationIdentity::kind), 2U);
    EXPECT_EQ(std::ranges::count(first_data.relocations, GlobalDfgRelocationKind::image_relative,
                                 &SemanticMachineDataRelocationIdentity::kind), 1U);
    EXPECT_TRUE(std::ranges::all_of(first_data.relocations, [](const auto& relocation) {
        return relocation.place_module_relative && relocation.target_module_identity &&
               relocation.target_module_relative;
    })) << "Every relocation place and target is anchored to a stable module RVA.";

    // A legal image layout may reverse module address order after relocation; durable set identities stay semantic.
    constexpr std::uint64_t reordered_a_base = 0x810000U;
    constexpr std::uint64_t reordered_b_base = 0x720000U;
    auto reordered_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    const auto reordered_input = arithmetic_fixture(reordered_a_base + 0x30U);
    const auto reordered_graph = reordered_global_dfg->build_function(reordered_input);
    ASSERT_TRUE(reordered_graph) << reordered_graph.error().message;
    auto [reordered_regions, reordered_relocations] = make_machine_data(reordered_a_base, reordered_b_base);
    ASSERT_TRUE(reordered_global_dfg->replace_machine_data(std::move(reordered_regions),
                                                           std::move(reordered_relocations)));
    const auto reordered_model = service->build(*reordered_global_dfg, "relocation-stable-image-set-v1", {},
                                                make_source_manifest(reordered_a_base, reordered_b_base));
    ASSERT_TRUE(reordered_model) << reordered_model.error().message;
    EXPECT_EQ((*reordered_model)->data_manifest.derived_image_set_content_id,
              first_data.derived_image_set_content_id)
        << "Image-set hashing follows stable module identity, not current base-address order.";
    EXPECT_EQ((*reordered_model)->data_manifest.relocation_normalized_content_id,
              first_data.relocation_normalized_content_id)
        << "Normalized source-data identity remains stable when independent module mappings exchange order.";
    ASSERT_EQ((*reordered_model)->functions.size(), 1U);
    ASSERT_EQ((*first_model)->functions.size(), 1U);
    EXPECT_EQ((*reordered_model)->functions.front().function_anchor,
              (*first_model)->functions.front().function_anchor);

    // The digest must change when a normalized loader equation changes, even though the slot remains masked.
    auto changed_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    const auto changed_graph = changed_global_dfg->build_function(first_input);
    ASSERT_TRUE(changed_graph) << changed_graph.error().message;
    auto [changed_regions, changed_relocations] = make_machine_data(first_a_base, first_b_base);
    ++changed_regions.front().bytes[8U];
    ++changed_relocations[1U].addend;
    ASSERT_TRUE(changed_global_dfg->replace_machine_data(std::move(changed_regions),
                                                        std::move(changed_relocations)));
    const auto changed_model = service->build(*changed_global_dfg, "relocation-stable-image-set-v1", {},
                                              make_source_manifest(first_a_base, first_b_base));
    ASSERT_TRUE(changed_model) << changed_model.error().message;
    EXPECT_NE((*changed_model)->data_manifest.derived_image_set_content_id,
              first_data.derived_image_set_content_id)
        << "Relocation normalization removes load-base bytes but retains the loader formula and addend.";

    // Architecture qualifies the identity even when module contents and relocation equations are unchanged.
    auto other_architecture = make_source_manifest(first_a_base, first_b_base);
    other_architecture.target_architecture_identity = "x86_64-windows-msvc-alternate-v1";
    const auto other_architecture_model = service->build(*first_global_dfg, "relocation-stable-image-set-v1", {},
                                                        std::move(other_architecture));
    ASSERT_TRUE(other_architecture_model) << other_architecture_model.error().message;
    EXPECT_NE((*other_architecture_model)->data_manifest.derived_image_set_content_id,
              first_data.derived_image_set_content_id)
        << "An image digest is interpreted under a target architecture, so architecture is part of its identity.";
    auto unidentified_architecture = make_source_manifest(first_a_base, first_b_base);
    unidentified_architecture.target_architecture_identity.reset();
    const auto no_architecture_model = service->build(*first_global_dfg, "relocation-stable-image-set-v1", {},
                                                      std::move(unidentified_architecture));
    ASSERT_TRUE(no_architecture_model) << no_architecture_model.error().message;
    EXPECT_TRUE(std::ranges::all_of((*no_architecture_model)->data_manifest.modules, [](const auto& module) {
        return module.relocation_normalized_content_id.has_value();
    })) << "Module bytes can be stable without asserting how the target architecture interprets them.";
    EXPECT_FALSE((*no_architecture_model)->data_manifest.derived_image_set_content_id)
        << "A whole-program image-set identity requires a known target architecture.";

    const auto encoded = service->encode_snapshot(**first_model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":46"), std::string::npos);
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_EQ((*decoded)->data_manifest, first_data);
    auto incomplete_identity = **first_model;
    incomplete_identity.data_manifest.derived_image_set_content_id.reset();
    EXPECT_FALSE(recode::core::contracts::semantic_program_data_manifest_is_valid(
        incomplete_identity.data_manifest, incomplete_identity.source_manifest));
    EXPECT_FALSE(service->encode_snapshot(incomplete_identity))
        << "Snapshot validation rejects omission of a derivable complete image-set identity.";

    std::vector<SemanticReportFunction> report_functions{
        SemanticReportFunction{
            first_input, *first_graph, "void inspect_relocated_modules(void) { /* source image identity fixture */ }",
            make_machine_data(first_a_base, first_b_base).first,
            make_machine_data(first_a_base, first_b_base).second}};
    verify_semantic_reports(*first_global_dfg, "RelocationStableDerivedImageSetIdentity",
                            "Derive a load-base-independent identity for two complete modules using every known "
                            "loader relocation formula.", report_functions, **first_model,
                            {"Both module byte ranges fully cover their declared image sizes.",
                             "Absolute, place-relative, and image-relative relocations have mapped endpoints.",
                             "The derived whole-image-set identity remains equal after both modules move."},
                            {"Exact loaded-byte identity changes when absolute relocation slots rebase."},
                            {"Unresolved relocation equations do not contribute a derived image-set identity."});

    const auto data_span = std::ranges::find(spans.spans(), "class_recovery.build_machine_data_manifest",
                                             &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(data_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(data_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.data_fully_covered_module_count" &&
               std::get_if<std::int64_t>(&field.value) && *std::get_if<std::int64_t>(&field.value) == 2;
    })) << "The telemetry stage reports bounded complete-module coverage without enumerating every row.";
}

/// Verifies complete bytes alone cannot turn an un-attested module subset into a whole image-set identity.
/// Module-level digests remain valid because the one image is fully mapped, but the provider has not proved that
/// no additional modules belong to the program. Adding that explicit evidence enables the set identity.
TEST(ClassRecoveryIdentityTest, RequiresProviderAttestationForCompleteModuleInventory) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t base = 0xa10000U;
    constexpr std::uint64_t image_size = 64U;
    const auto input = arithmetic_fixture(base + 0x30U);
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;

    const GlobalDfgMachineDataRegion region{
        recode::core::Address{recode::core::AddressSpaceId{"ram"}, base},
        std::vector<std::uint8_t>(image_size, 0x6aU), true, false, false};
    ASSERT_TRUE(global_dfg->replace_machine_data({region}));

    SemanticProgramSourceManifest source;
    source.target_architecture_identity = "x86_64-windows-msvc-v1";
    source.modules.push_back(SemanticModuleImageMapping{
        "possibly-partial-module-set", "sha256:complete-single-module",
        recode::core::Address{recode::core::AddressSpaceId{"ram"}, base}, image_size});
    const auto unattested_model = service->build(*global_dfg, "module-completeness-attestation-v1", {}, source);
    ASSERT_TRUE(unattested_model) << unattested_model.error().message;
    ASSERT_EQ((*unattested_model)->data_manifest.modules.size(), 1U);
    EXPECT_TRUE((*unattested_model)->data_manifest.all_modules_fully_covered);
    EXPECT_TRUE((*unattested_model)->data_manifest.modules.front().complete_image_coverage);
    EXPECT_TRUE((*unattested_model)->data_manifest.modules.front().relocation_normalized_content_id);
    EXPECT_FALSE((*unattested_model)->data_manifest.derived_image_set_content_id)
        << "The complete module digest says nothing about whether the provider omitted another module.";

    std::vector<SemanticReportFunction> report_functions{
        SemanticReportFunction{input, *graph,
                               "void inspect_unattested_module_set(void) { /* one mapped module, set unknown */ }",
                               {region}, {}}};
    verify_semantic_reports(*global_dfg, "UnattestedModuleInventoryKeepsImageSetIdentityUnresolved",
                            "Withhold a whole-image-set identity until the provider attests that every module is "
                            "represented, while preserving the complete digest for the one mapped module.",
                            report_functions, **unattested_model,
                            {"The mapped module has exact complete byte coverage.",
                             "The provider has not attested that the module list covers the complete image set."},
                            {}, {"A module-level digest is not presented as a whole-program identity."});

    source.module_mapping_is_complete = true;
    const auto complete_model = service->build(*global_dfg, "module-completeness-attestation-v1", {}, source);
    ASSERT_TRUE(complete_model) << complete_model.error().message;
    ASSERT_TRUE((*complete_model)->data_manifest.derived_image_set_content_id);
    EXPECT_TRUE((*complete_model)->data_manifest.derived_image_set_content_id->starts_with(
        "psm-derived-image-set-sha256-v2-"));
    EXPECT_NE((*complete_model)->model_id, (*unattested_model)->model_id)
        << "Provider completeness is semantic identity input, not display-only metadata.";

    auto revoked_attestation = **complete_model;
    revoked_attestation.source_manifest.module_mapping_is_complete = false;
    EXPECT_FALSE(service->encode_snapshot(revoked_attestation))
        << "Snapshot validation must reject a whole-set ID whose required provider evidence was removed.";

    SemanticProgramSourceManifest impossible_empty_set;
    impossible_empty_set.module_mapping_is_complete = true;
    const auto empty_set_model = service->build(*global_dfg, "empty-complete-image-set-v1", {}, impossible_empty_set);
    EXPECT_FALSE(empty_set_model)
        << "A provider cannot attest an exhaustive module mapping while supplying no module mappings.";

    const auto data_span = std::ranges::find(spans.spans(), "class_recovery.build_machine_data_manifest",
                                             &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(data_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(data_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.derived_image_set_identity_available" &&
               std::get_if<bool>(&field.value) && !*std::get_if<bool>(&field.value);
    })) << "The span exposes that full per-module bytes alone did not justify a whole-set identity.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.build_machine_data_manifest" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "class_recovery.derived_image_set_identity_available" &&
                          std::get_if<bool>(&field.value) && *std::get_if<bool>(&field.value);
               });
    })) << "A provider-attested complete set publishes the corresponding bounded span outcome.";
}

/// Verifies an unknown relocation formula cannot be promoted to a stable derived image identity.
/// Complete bytes are insufficient when a masked loader slot has no stable target/formula to normalize.
TEST(ClassRecoveryIdentityTest, UnknownRelocationKeepsImageSetIdentityUnresolved) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t base = 0x9c000U;
    constexpr std::uint64_t image_size = 64U;
    const auto input = arithmetic_fixture(base + 0x30U);
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    std::vector<std::uint8_t> bytes(image_size, 0x6dU);
    for (std::size_t index = 0U; index < 8U; ++index)
        bytes[16U + index] = static_cast<std::uint8_t>(0x90U + index);
    const GlobalDfgMachineDataRegion region{
        recode::core::Address{recode::core::AddressSpaceId{"ram"}, base}, bytes, true, false, false};
    const GlobalDfgMachineDataRelocation relocation{
        recode::core::Address{recode::core::AddressSpaceId{"ram"}, base + 16U}, 8U, std::nullopt, 0,
        GlobalDfgRelocationKind::unknown};
    ASSERT_TRUE(global_dfg->replace_machine_data({region}, {relocation}));

    SemanticProgramSourceManifest source;
    source.target_architecture_identity = "x86_64-windows-msvc-v1";
    source.image_set_content_id = "sha256:unknown-relocation-fixture";
    source.module_mapping_is_complete = true;
    source.modules.push_back(SemanticModuleImageMapping{
        "unknown-relocation-image", "sha256:unknown-relocation-module",
        recode::core::Address{recode::core::AddressSpaceId{"ram"}, base}, image_size});
    const auto model = service->build(*global_dfg, "unknown-relocation-image-set-v1", {}, source);
    ASSERT_TRUE(model) << model.error().message;
    ASSERT_EQ((*model)->data_manifest.modules.size(), 1U);
    const auto& module = (*model)->data_manifest.modules.front();
    EXPECT_TRUE(module.complete_image_coverage)
        << "Coverage describes known bytes and remains true even when their relocation meaning is unresolved.";
    EXPECT_FALSE(module.identity_is_module_relative);
    EXPECT_FALSE(module.relocation_normalized_content_id)
        << "Unknown loader semantics prevent a module digest from claiming rebase stability.";
    EXPECT_TRUE((*model)->data_manifest.all_modules_fully_covered);
    EXPECT_FALSE((*model)->data_manifest.derived_image_set_content_id)
        << "A whole-image-set digest requires every module relocation to be stable.";

    const auto encoded = service->encode_snapshot(**model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_FALSE((*decoded)->data_manifest.derived_image_set_content_id);

    const std::vector<SemanticReportFunction> report_functions{
        SemanticReportFunction{input, *graph, "void inspect_unknown_relocation(void) { /* unresolved loader slot */ }",
                               {region}, {relocation}}};
    verify_semantic_reports(*global_dfg, "UnknownRelocationKeepsImageSetIdentityUnresolved",
                            "Retain a fully mapped image with an unresolved relocation while withholding a "
                            "rebase-stable image-set identity.", report_functions, **model,
                            {"The mapped module has complete byte coverage.",
                             "The loader formula and target remain explicitly unknown."}, {},
                            {"The masked unknown slot is not presented as a stable whole-image identity."});
}

/// Verifies a known relocation formula remains unresolved when its target has no stable module-relative address.
/// Complete source bytes keep the unmapped-target rule independent from ordinary coverage gaps.
TEST(ClassRecoveryIdentityTest, UnmappedRelocationTargetKeepsImageSetIdentityUnresolved) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t base = 0x9d000U;
    constexpr std::uint64_t image_size = 64U;
    const auto input = arithmetic_fixture(base + 0x30U);
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    const GlobalDfgMachineDataRegion region{
        recode::core::Address{recode::core::AddressSpaceId{"ram"}, base},
        std::vector<std::uint8_t>(image_size, 0x73U), true, false, false};
    const GlobalDfgMachineDataRelocation relocation{
        recode::core::Address{recode::core::AddressSpaceId{"ram"}, base + 16U}, 8U,
        recode::core::Address{recode::core::AddressSpaceId{"ram"}, base + 0x2000U}, 0,
        GlobalDfgRelocationKind::absolute};
    ASSERT_TRUE(global_dfg->replace_machine_data({region}, {relocation}));

    SemanticProgramSourceManifest source;
    source.target_architecture_identity = "x86_64-windows-msvc-v1";
    source.image_set_content_id = "sha256:unmapped-relocation-fixture";
    source.module_mapping_is_complete = true;
    source.modules.push_back(SemanticModuleImageMapping{
        "mapped-place-image", "sha256:mapped-place-module",
        recode::core::Address{recode::core::AddressSpaceId{"ram"}, base}, image_size});
    const auto model = service->build(*global_dfg, "unmapped-relocation-target-v1", {}, source);
    ASSERT_TRUE(model) << model.error().message;
    ASSERT_EQ((*model)->data_manifest.modules.size(), 1U);
    const auto& module = (*model)->data_manifest.modules.front();
    EXPECT_TRUE(module.complete_image_coverage)
        << "The relocation place and all image bytes are covered even when the target is not mapped.";
    EXPECT_FALSE(module.identity_is_module_relative);
    EXPECT_FALSE(module.relocation_normalized_content_id)
        << "An absolute target outside all declared modules cannot be compared across rebases safely.";
    EXPECT_FALSE((*model)->data_manifest.relocations.front().target_module_identity);
    EXPECT_FALSE((*model)->data_manifest.derived_image_set_content_id);

    const auto encoded = service->encode_snapshot(**model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_FALSE((*decoded)->data_manifest.derived_image_set_content_id);

    const std::vector<SemanticReportFunction> report_functions{
        SemanticReportFunction{input, *graph, "void inspect_unmapped_target(void) { /* absolute target fallback */ }",
                               {region}, {relocation}}};
    verify_semantic_reports(*global_dfg, "UnmappedRelocationTargetKeepsImageSetIdentityUnresolved",
                            "Keep a fully mapped module unresolved when a known absolute relocation points outside "
                            "the declared module set.", report_functions, **model,
                            {"The relocation place and complete byte range map to the declared module.",
                             "The absolute relocation target remains an explicit unmapped fallback."}, {},
                            {"The module and image set do not claim a rebase-stable content identity."});
}

/// Verifies malformed source maps fail before graph discovery instead of assigning ambiguous function ownership.
/// The overlap and overflowing half-open range cases protect the unique module-to-RVA anchor invariant.
TEST(ClassRecoveryIdentityTest, RejectsOverlappingAndOverflowingModuleImageMappings) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    SemanticProgramSourceManifest overlapping;
    overlapping.modules = {
        SemanticModuleImageMapping{"module-a", "sha256:a",
                                   recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0x1000U}, 0x100U},
        SemanticModuleImageMapping{"module-b", "sha256:b",
                                   recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0x1080U}, 0x100U}};
    const auto overlap_result = service->build(*global_dfg, "invalid-module-map-v1", {}, overlapping);
    ASSERT_FALSE(overlap_result);
    EXPECT_EQ(overlap_result.error().code, recode::core::DiagnosticCode::invalid_argument);

    SemanticProgramSourceManifest overflowing;
    overflowing.modules.push_back(SemanticModuleImageMapping{
        "overflow-module", "sha256:overflow",
        recode::core::Address{recode::core::AddressSpaceId{"ram"},
                              std::numeric_limits<std::uint64_t>::max() - 3U}, 8U});
    const auto overflow_result = service->build(*global_dfg, "invalid-module-map-v1", {}, overflowing);
    ASSERT_FALSE(overflow_result);
    EXPECT_EQ(overflow_result.error().code, recode::core::DiagnosticCode::invalid_argument);
}

/// Verifies only proven local branch targets become function-relative when no image map is available.
/// The owner anchors remain absolute, while the body fingerprint follows the equivalent local CFG across rebasing.
TEST(ClassRecoveryIdentityTest, FunctionContentNormalizesLocalBranchTargetsWithoutImageMappings) {
    auto first_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto second_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t relative_entry = 0x1000U;
    constexpr std::uint64_t first_base = 0x200000U;
    constexpr std::uint64_t second_base = 0x900000U;

    const auto first_graph = first_global_dfg->build_function(
        typed_guard_field_fixture("unmapped_local_branch", first_base + relative_entry));
    const auto second_graph = second_global_dfg->build_function(
        typed_guard_field_fixture("unmapped_local_branch", second_base + relative_entry));
    ASSERT_TRUE(first_graph) << first_graph.error().message;
    ASSERT_TRUE(second_graph) << second_graph.error().message;

    const auto first_model = service->build(*first_global_dfg, "unmapped-local-branch-identity-v1");
    const auto second_model = service->build(*second_global_dfg, "unmapped-local-branch-identity-v1");
    ASSERT_TRUE(first_model) << first_model.error().message;
    ASSERT_TRUE(second_model) << second_model.error().message;
    ASSERT_EQ((*first_model)->functions.size(), 1U);
    ASSERT_EQ((*second_model)->functions.size(), 1U);

    EXPECT_EQ((*first_model)->functions.front().function_content_id,
              (*second_model)->functions.front().function_content_id)
        << "The CBRANCH target resolves to an instruction in each local graph and has the same owner-relative offset.";
    EXPECT_NE((*first_model)->functions.front().function_anchor,
              (*second_model)->functions.front().function_anchor)
        << "A body digest without source mappings must not claim globally stable function ownership.";
}

/// Verifies a BRANCH outside the retained body is treated as an external transfer rather than a local edge.
/// This covers tail transfers, whose Low P-code opcode can be BRANCH even though the destination belongs elsewhere.
TEST(ClassRecoveryIdentityTest, KeepsUnmappedExternalBranchTargetsAbsolute) {
    auto first_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto second_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t first_base = 0x350000U;
    constexpr std::uint64_t second_base = 0x850000U;

    const auto first_graph = first_global_dfg->build_function(
        external_branch_identity_fixture(first_base + 0x1000U, first_base + 0x8000U));
    const auto second_graph = second_global_dfg->build_function(
        external_branch_identity_fixture(second_base + 0x1000U, second_base + 0x8000U));
    ASSERT_TRUE(first_graph) << first_graph.error().message;
    ASSERT_TRUE(second_graph) << second_graph.error().message;

    const auto first_model = service->build(*first_global_dfg, "unmapped-external-branch-identity-v1");
    const auto second_model = service->build(*second_global_dfg, "unmapped-external-branch-identity-v1");
    ASSERT_TRUE(first_model) << first_model.error().message;
    ASSERT_TRUE(second_model) << second_model.error().message;
    ASSERT_EQ((*first_model)->functions.size(), 1U);
    ASSERT_EQ((*second_model)->functions.size(), 1U);
    EXPECT_NE((*first_model)->functions.front().function_content_id,
              (*second_model)->functions.front().function_content_id)
        << "A transfer to an address absent from the local instruction set may be a tail call and remains exact.";
}

/// Verifies branch normalization does not turn unresolved calls or static memory addresses into relative guesses.
/// Direct call targets can leave the current function, and LOAD addresses denote data rather than local CFG nodes.
TEST(ClassRecoveryIdentityTest, KeepsUnmappedCallAndStaticDataTargetsAbsolute) {
    auto first_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto second_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t first_base = 0x300000U;
    constexpr std::uint64_t second_base = 0x800000U;

    const auto first_call_graph = first_global_dfg->build_function(
        direct_call_identity_fixture(first_base + 0x1000U, first_base + 0x8000U));
    const auto second_call_graph = second_global_dfg->build_function(
        direct_call_identity_fixture(second_base + 0x1000U, second_base + 0x8000U));
    ASSERT_TRUE(first_call_graph) << first_call_graph.error().message;
    ASSERT_TRUE(second_call_graph) << second_call_graph.error().message;
    const auto first_call_model = service->build(*first_global_dfg, "unmapped-call-target-identity-v1");
    const auto second_call_model = service->build(*second_global_dfg, "unmapped-call-target-identity-v1");
    ASSERT_TRUE(first_call_model) << first_call_model.error().message;
    ASSERT_TRUE(second_call_model) << second_call_model.error().message;
    ASSERT_EQ((*first_call_model)->functions.size(), 1U);
    ASSERT_EQ((*second_call_model)->functions.size(), 1U);
    EXPECT_NE((*first_call_model)->functions.front().function_content_id,
              (*second_call_model)->functions.front().function_content_id)
        << "A direct CALL destination may identify an independently relocated callee and stays exact without a map.";

    // Use fresh inventories so this half of the test observes only the static-data fixture, not the prior callers.
    auto first_data_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto second_data_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    const auto first_data_graph = first_data_global_dfg->build_function(mapped_static_access_fixture(first_base));
    const auto second_data_graph = second_data_global_dfg->build_function(mapped_static_access_fixture(second_base));
    ASSERT_TRUE(first_data_graph) << first_data_graph.error().message;
    ASSERT_TRUE(second_data_graph) << second_data_graph.error().message;
    const auto first_data_model = service->build(*first_data_global_dfg, "unmapped-static-data-identity-v1");
    const auto second_data_model = service->build(*second_data_global_dfg, "unmapped-static-data-identity-v1");
    ASSERT_TRUE(first_data_model) << first_data_model.error().message;
    ASSERT_TRUE(second_data_model) << second_data_model.error().message;
    ASSERT_EQ((*first_data_model)->functions.size(), 1U);
    ASSERT_EQ((*second_data_model)->functions.size(), 1U);
    EXPECT_NE((*first_data_model)->functions.front().function_content_id,
              (*second_data_model)->functions.front().function_content_id)
        << "Absolute LOAD and STORE operands must not be inferred to move with code absent module evidence.";
}

/// Verifies an unchanged function address cannot make a stable source reference survive changed Low P-code content.
/// The fixture changes only the arithmetic immediate, so the old stable reference must be rejected by its content
/// digest even though the function anchor and register-shaped node roles remain the same.
TEST(ClassRecoveryIdentityTest, BodyMutationChangesContentIdentityAndRejectsOldNodeReference) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t entry = 0x80fa00U;
    const auto original = arithmetic_fixture(entry, 1U);
    const auto original_graph = global_dfg->build_function(original);
    ASSERT_TRUE(original_graph) << original_graph.error().message;
    const auto original_model = service->build(*global_dfg, "body-mutation-identity-v1");
    ASSERT_TRUE(original_model) << original_model.error().message;
    ASSERT_FALSE((*original_model)->occurrences.empty());
    const auto old_reference = stable_node_reference(**original_model, 0U);
    ASSERT_TRUE(old_reference) << old_reference.error().message;

    const auto replacement = arithmetic_fixture(entry, 2U);
    const auto replacement_graph = global_dfg->build_function(replacement);
    ASSERT_TRUE(replacement_graph) << replacement_graph.error().message;
    const auto replacement_model = service->build(*global_dfg, "body-mutation-identity-v1");
    ASSERT_TRUE(replacement_model) << replacement_model.error().message;

    ASSERT_EQ((*original_model)->functions.size(), 1U);
    ASSERT_EQ((*replacement_model)->functions.size(), 1U);
    EXPECT_EQ((*original_model)->functions.front().function_anchor,
              (*replacement_model)->functions.front().function_anchor);
    EXPECT_NE((*original_model)->functions.front().function_content_id,
              (*replacement_model)->functions.front().function_content_id);
    EXPECT_NE((*original_model)->model_id, (*replacement_model)->model_id);
    const auto stale_views = service->find_node_views(**replacement_model, *old_reference);
    ASSERT_TRUE(stale_views);
    EXPECT_TRUE(stale_views->empty())
        << "Stable function identity alone is insufficient after the source graph contents change.";
}

/// Verifies equal local IDs in the operation and value namespaces resolve to independent durable model occurrences.
/// Global DFG allocates these two namespaces independently, so stable references must retain SemanticNodeKind in the
/// index key and query path rather than treating the numeric ID as a globally unique node handle.
TEST(ClassRecoveryIdentityTest, OverlappingOperationAndValueIdsRemainKindQualified) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto input = arithmetic_fixture(0x80fd00U);
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;

    const auto operation = std::ranges::find_if((*graph)->operations, [&](const GlobalDfgOperation& candidate) {
        return std::ranges::any_of((*graph)->values, [&](const GlobalDfgValue& value) {
            return value.id == candidate.id;
        });
    });
    ASSERT_NE(operation, (*graph)->operations.end())
        << "This fixture intentionally exercises the independently allocated ID namespaces' overlap.";
    const auto value = std::ranges::find((*graph)->values, operation->id, &GlobalDfgValue::id);
    ASSERT_NE(value, (*graph)->values.end());

    const auto model_result = service->build(*global_dfg, "node-kind-identity-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto operation_occurrence = find_model_occurrence(
        model, input.function.key, SemanticNodeKind::operation, operation->id);
    const auto value_occurrence = find_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, value->id);
    ASSERT_TRUE(operation_occurrence);
    ASSERT_TRUE(value_occurrence);
    ASSERT_NE(*operation_occurrence, *value_occurrence);
    EXPECT_EQ(*operation_occurrence,
              static_cast<std::uint32_t>(operation - (*graph)->operations.begin()))
        << "Operation IDs must map through their checked append-order occurrence range.";
    EXPECT_EQ(*value_occurrence,
              static_cast<std::uint32_t>((*graph)->operations.size() +
                                         static_cast<std::size_t>(value - (*graph)->values.begin())))
        << "Value IDs must map after the operation occurrence range without per-value index slots.";

    const auto operation_reference = stable_node_reference(model, *operation_occurrence);
    const auto value_reference = stable_node_reference(model, *value_occurrence);
    ASSERT_TRUE(operation_reference) << operation_reference.error().message;
    ASSERT_TRUE(value_reference) << value_reference.error().message;
    EXPECT_EQ(operation_reference->local_id, value_reference->local_id);
    EXPECT_EQ(operation_reference->kind, SemanticNodeKind::operation);
    EXPECT_EQ(value_reference->kind, SemanticNodeKind::value);

    const auto operation_views = service->find_node_views(model, *operation_reference);
    const auto value_views = service->find_node_views(model, *value_reference);
    ASSERT_TRUE(operation_views) << operation_views.error().message;
    ASSERT_TRUE(value_views) << value_views.error().message;
    ASSERT_EQ(operation_views->size(), 1U);
    ASSERT_EQ(value_views->size(), 1U);
    EXPECT_EQ(operation_views->front().node.kind, SemanticNodeKind::operation);
    EXPECT_EQ(value_views->front().node.kind, SemanticNodeKind::value);

    const auto captured_spans = spans.spans();
    const auto identity_span = std::ranges::find(captured_spans, "class_recovery.build_durable_identity_index",
                                                 &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(identity_span, captured_spans.end());
    const auto occurrence_index_bytes = std::ranges::find_if(identity_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.identity_occurrence_index_descriptor_bytes";
    });
    ASSERT_NE(occurrence_index_bytes, identity_span->attributes.end());
    const auto* measured_bytes = std::get_if<std::int64_t>(&occurrence_index_bytes->value);
    ASSERT_NE(measured_bytes, nullptr);
    EXPECT_EQ(*measured_bytes, static_cast<std::int64_t>(4U * sizeof(std::uint32_t)))
        << "One function retains exactly two fixed base/count descriptors, regardless of its local node count.";
}

/// Verifies build-only identity strings and the later-reusable stable anchor move into their durable function
/// manifest instead of remaining duplicated in FunctionWork. The output values and span/log counts prove identity
/// evidence survives the staged ownership transfer, and an unmapped fixture does not report a module string.
TEST(ClassRecoveryIdentityTest, MovesIdentityPayloadIntoFunctionManifestWithoutDuplicateStringStorage) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(arithmetic_fixture(0x80fd20U));
    ASSERT_TRUE(graph) << graph.error().message;
    const auto model = service->build(*global_dfg, "identity-string-transfer-v1");
    ASSERT_TRUE(model) << model.error().message;
    ASSERT_EQ((*model)->functions.size(), 1U);

    const auto& function = (*model)->functions.front();
    ASSERT_FALSE(function.function_anchor.empty());
    ASSERT_FALSE(function.function_anchor_material.empty());
    ASSERT_FALSE(function.function_content_id.empty());
    ASSERT_FALSE(function.module_identity)
        << "The fixture has no module manifest, so only the canonical anchor and content digest move.";
    const auto expected_string_count = 3U;
    const auto expected_payload_bytes = function.function_anchor.size() +
                                        function.function_anchor_material.size() +
                                        function.function_content_id.size();

    const auto captured_spans = spans.spans();
    const auto identity_span = std::ranges::find(
        captured_spans, "class_recovery.build_durable_identity_index", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(identity_span, captured_spans.end());
    const auto moved_string_count = std::ranges::find_if(identity_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.identity_manifest_string_count_moved";
    });
    ASSERT_NE(moved_string_count, identity_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&moved_string_count->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&moved_string_count->value),
              static_cast<std::int64_t>(expected_string_count));
    const auto moved_payload_bytes = std::ranges::find_if(
        identity_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.identity_manifest_string_payload_bytes_moved";
        });
    ASSERT_NE(moved_payload_bytes, identity_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&moved_payload_bytes->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&moved_payload_bytes->value),
              static_cast<std::int64_t>(expected_payload_bytes));
    const auto transfer_strategy = std::ranges::find_if(
        identity_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.identity_manifest_string_transfer_strategy";
        });
    ASSERT_NE(transfer_strategy, identity_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&transfer_strategy->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&transfer_strategy->value),
              "move_function_work_payload_into_manifest");

    const auto transfer_log = std::ranges::find_if(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Transferred identity strings into function manifests";
    });
    ASSERT_NE(transfer_log, logs.logs().end());
    const auto logged_payload_bytes = std::ranges::find(
        transfer_log->fields, "payload_bytes_moved", &telemetry::Field::key);
    ASSERT_NE(logged_payload_bytes, transfer_log->fields.end());
    ASSERT_NE(std::get_if<std::int64_t>(&logged_payload_bytes->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&logged_payload_bytes->value),
              static_cast<std::int64_t>(expected_payload_bytes));
    const auto logged_string_count = std::ranges::find(
        transfer_log->fields, "string_count_moved", &telemetry::Field::key);
    ASSERT_NE(logged_string_count, transfer_log->fields.end());
    ASSERT_NE(std::get_if<std::int64_t>(&logged_string_count->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&logged_string_count->value),
              static_cast<std::int64_t>(expected_string_count));

    // The model's outer-table estimate is intentionally a lower bound, but each dense directory buffer must be exact.
    const auto build_span = std::ranges::find(captured_spans, "class_recovery.build",
                                               &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, captured_spans.end());
    const auto read_integer = [](const std::vector<telemetry::Field>& fields,
                                 std::string_view key) -> std::optional<std::int64_t> {
        const auto field = std::ranges::find(fields, key, &telemetry::Field::key);
        if (field == fields.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&field->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    const auto occurrence_capacity = read_integer(
        build_span->attributes, "class_recovery.model_storage.occurrence_capacity_bytes");
    const auto node_index_capacity = read_integer(
        build_span->attributes, "class_recovery.model_storage.node_index_capacity_bytes");
    const auto table_capacity = read_integer(
        build_span->attributes, "class_recovery.model_storage.outer_vector_capacity_bytes");
    const auto query_index_capacity = read_integer(
        build_span->attributes, "class_recovery.model_storage.query_index_capacity_bytes");
    ASSERT_TRUE(occurrence_capacity);
    ASSERT_TRUE(node_index_capacity);
    ASSERT_TRUE(table_capacity);
    ASSERT_TRUE(query_index_capacity);
    EXPECT_EQ(*occurrence_capacity,
              static_cast<std::int64_t>((*model)->occurrences.capacity() * sizeof(SemanticOccurrence)));
    EXPECT_EQ(*node_index_capacity,
              static_cast<std::int64_t>((*model)->node_index.capacity() * sizeof(SemanticNodeIndexEntry)));
    EXPECT_GE(*table_capacity, *occurrence_capacity + *node_index_capacity);
    EXPECT_GE(*query_index_capacity,
              static_cast<std::int64_t>((*model)->query_index.stable_node_index_rows.capacity() *
                                        sizeof(std::uint32_t)));
    const auto estimate_scope = std::ranges::find(
        build_span->attributes, "class_recovery.model_storage.estimate_scope", &telemetry::Field::key);
    ASSERT_NE(estimate_scope, build_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&estimate_scope->value), nullptr);
    EXPECT_EQ(std::get<std::string>(estimate_scope->value),
              "top_level_vector_capacities_only_excludes_nested_payloads_and_allocator_metadata");

    const auto build_log = std::ranges::find_if(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" && log.message.starts_with("Program Semantic Model build");
    });
    ASSERT_NE(build_log, logs.logs().end());
    const auto logged_occurrence_capacity = read_integer(
        build_log->fields, "semantic_model_occurrence_capacity_bytes");
    ASSERT_TRUE(logged_occurrence_capacity);
    EXPECT_EQ(*logged_occurrence_capacity, *occurrence_capacity)
        << "The completion log must retain the same low-cost memory lower bound as its build span.";
}

/// Verifies fixed-layout query postings retain stable ordering and copy-on-write behavior after mapped spill.
/// The custom directory isolates the model-owned temporary file, while a cancellation case proves that failed staging
/// leaves every source vector untouched.
TEST(ClassRecoveryQueryIndexSpillTest, MovesSortedPostingsToTemporaryBackingAndPreservesReadSemantics) {
    telemetry::SpanCaptureScope spans;
    const auto temporary_directory = std::filesystem::temp_directory_path() /
        ("recode-class-recovery-query-index-spill-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    SemanticQueryIndexSpillOptions options;
    options.maximum_resident_bytes = 0U;
    options.maximum_spill_bytes = 4096U;
    options.temporary_directory = temporary_directory;

    {
        SemanticModelQueryIndex index;
        index.relations_by_occurrence.push_back(SemanticOccurrencePosting{3U, 9U});
        index.relations_by_occurrence.push_back(SemanticOccurrencePosting{5U, 11U});
        index.call_bindings_by_context.push_back(SemanticContextRelationPosting{7U, 13U});
        index.fields_by_owner_group.push_back(SemanticGroupPosting{17U, 19U});
        index.stable_node_index_rows.push_back(23U);
        const auto original_relation_count = index.relations_by_occurrence.size();

        const auto spilled = spill_semantic_query_index(index, options);
        ASSERT_TRUE(spilled);
        ASSERT_GT(*spilled, 0U);
        EXPECT_TRUE(index.relations_by_occurrence.is_backed());
        EXPECT_TRUE(index.call_bindings_by_context.is_backed());
        EXPECT_TRUE(index.fields_by_owner_group.is_backed());
        EXPECT_TRUE(index.stable_node_index_rows.is_backed());
        EXPECT_EQ(index.relations_by_occurrence.capacity(), 0U);
        EXPECT_EQ(index.relations_by_occurrence.backed_bytes(),
                  2U * sizeof(SemanticOccurrencePosting));
        ASSERT_EQ(index.relations_by_occurrence.size(), original_relation_count);
        EXPECT_EQ(index.relations_by_occurrence[0U].occurrence, 3U);
        EXPECT_EQ(index.relations_by_occurrence[0U].row_index, 9U);
        EXPECT_EQ(index.relations_by_occurrence[1U].occurrence, 5U);
        EXPECT_EQ(index.relations_by_occurrence[1U].row_index, 11U);
        EXPECT_EQ(index.call_bindings_by_context[0U].context_id, 7U);
        EXPECT_EQ(index.call_bindings_by_context[0U].relation_index, 13U);
        EXPECT_EQ(index.fields_by_owner_group[0U].group_id, 17U);
        EXPECT_EQ(index.fields_by_owner_group[0U].row_index, 19U);
        EXPECT_EQ(index.stable_node_index_rows[0U], 23U);

        auto copied_index = index;
        copied_index.relations_by_occurrence.push_back(SemanticOccurrencePosting{8U, 15U});
        EXPECT_FALSE(copied_index.relations_by_occurrence.is_backed())
            << "Mutating a copied posting table must materialize only the copy.";
        EXPECT_TRUE(index.relations_by_occurrence.is_backed());
        ASSERT_EQ(copied_index.relations_by_occurrence.size(), original_relation_count + 1U);
        EXPECT_EQ(copied_index.relations_by_occurrence[2U].occurrence, 8U);
        EXPECT_EQ(copied_index.relations_by_occurrence[2U].row_index, 15U);
        EXPECT_EQ(index.relations_by_occurrence.size(), original_relation_count);
    }

    const auto captured_spans = spans.spans();
    const auto spill_span = std::ranges::find(captured_spans, "class_recovery.query_index.spill",
                                               &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(spill_span, captured_spans.end());
    const auto spilled_attribute = std::ranges::find(
        spill_span->attributes, "class_recovery.query_index_spill.spilled", &telemetry::Field::key);
    ASSERT_NE(spilled_attribute, spill_span->attributes.end());
    ASSERT_NE(std::get_if<bool>(&spilled_attribute->value), nullptr);
    EXPECT_TRUE(std::get<bool>(spilled_attribute->value));
    const auto mapping_directory_empty = std::filesystem::directory_iterator{temporary_directory} ==
                                         std::filesystem::directory_iterator{};
    EXPECT_TRUE(mapping_directory_empty)
        << "The temporary mapping must be removed when the final table owner is destroyed.";
    std::error_code cleanup_error;
    std::filesystem::remove_all(temporary_directory, cleanup_error);
    EXPECT_FALSE(cleanup_error);
}

/// Verifies compact points-to support ranges remain ordered and amortize append capacity.
/// Bulk model construction and snapshot decoding append many rows, so exact-size reserves must not make them quadratic.
TEST(ProgramSemanticModelPointsToStorage, FlatSupportRangesRetainOrderWithGeometricGrowth) {
    ProgramSemanticModel model;
    constexpr std::uint32_t fact_count = 4097U;
    for (std::uint32_t index = 0U; index < fact_count; ++index) {
        SemanticPointsToFact fact;
        fact.pointer_occurrence = index;
        fact.region_id = index % 7U;
        fact.support_occurrences = {index, index + 1U};
        append_semantic_points_to_fact(model, std::move(fact));
    }

    ASSERT_EQ(model.points_to_facts.size(), fact_count);
    ASSERT_EQ(model.points_to_support_occurrences.size(), fact_count * 2U);
    EXPECT_LE(model.points_to_facts.capacity(), model.points_to_facts.size() * 2U);
    EXPECT_LE(model.points_to_support_occurrences.capacity(), model.points_to_support_occurrences.size() * 2U);
    const auto& final_row = model.points_to_facts.back();
    EXPECT_EQ(final_row.support_occurrence_offset, (fact_count - 1U) * 2U);
    EXPECT_TRUE(std::ranges::equal(semantic_points_to_supports(model, final_row),
                                   std::array<std::uint32_t, 2U>{fact_count - 1U, fact_count}));
    EXPECT_EQ(semantic_points_to_fact(model, final_row).support_occurrences,
              (std::vector<std::uint32_t>{fact_count - 1U, fact_count}));

    ProgramSemanticModel merged;
    append_semantic_points_to_facts(merged, model);
    ASSERT_EQ(merged.points_to_facts.size(), model.points_to_facts.size());
    ASSERT_EQ(merged.points_to_support_occurrences.size(), model.points_to_support_occurrences.size());
    const auto& merged_final_row = merged.points_to_facts.back();
    EXPECT_EQ(merged_final_row.support_occurrence_offset, final_row.support_occurrence_offset);
    EXPECT_TRUE(std::ranges::equal(semantic_points_to_supports(merged, merged_final_row),
                                   semantic_points_to_supports(model, final_row)));
}

/// Verifies exact-value groups use one compact member arena without changing their ordered value identity.
/// Snapshot batches may append thousands of groups, so both single and bulk append paths must rebase ranges safely.
TEST(ProgramSemanticModelExactValueGroupStorage, FlatMemberRangesRetainOrderWithGeometricGrowth) {
    ProgramSemanticModel model;
    constexpr std::uint32_t group_count = 4097U;
    for (std::uint32_t index = 0U; index < group_count; ++index)
        append_semantic_exact_value_group(
            model, SemanticExactValueGroup{index, {index, index + group_count}});

    ASSERT_EQ(model.exact_value_groups.size(), group_count);
    ASSERT_EQ(model.exact_value_group_members.size(), group_count * 2U);
    EXPECT_LE(model.exact_value_groups.capacity(), model.exact_value_groups.size() * 2U);
    EXPECT_LE(model.exact_value_group_members.capacity(), model.exact_value_group_members.size() * 2U);
    const auto& final_group = model.exact_value_groups.back();
    EXPECT_EQ(final_group.id, group_count - 1U);
    EXPECT_EQ(final_group.member_offset, (group_count - 1U) * 2U);
    EXPECT_TRUE(std::ranges::equal(
        semantic_exact_value_group_members(model, final_group),
        std::array<std::uint32_t, 2U>{group_count - 1U, (group_count - 1U) + group_count}));
    EXPECT_EQ(semantic_exact_value_group(model, final_group).members,
              (std::vector<std::uint32_t>{group_count - 1U, (group_count - 1U) + group_count}));

    ProgramSemanticModel merged;
    append_semantic_exact_value_groups(merged, model);
    ASSERT_EQ(merged.exact_value_groups.size(), model.exact_value_groups.size());
    ASSERT_EQ(merged.exact_value_group_members.size(), model.exact_value_group_members.size());
    const auto& merged_final_group = merged.exact_value_groups.back();
    EXPECT_EQ(merged_final_group.member_offset, final_group.member_offset);
    EXPECT_TRUE(std::ranges::equal(semantic_exact_value_group_members(merged, merged_final_group),
                                   semantic_exact_value_group_members(model, final_group)));

    ProgramSemanticModel destination_with_prefix;
    append_semantic_exact_value_group(destination_with_prefix, SemanticExactValueGroup{0U, {90U, 91U}});
    ProgramSemanticModel next_batch;
    append_semantic_exact_value_group(next_batch, SemanticExactValueGroup{1U, {7U, 8U}});
    append_semantic_exact_value_groups(destination_with_prefix, next_batch);
    ASSERT_EQ(destination_with_prefix.exact_value_groups.size(), 2U);
    EXPECT_EQ(destination_with_prefix.exact_value_groups[1U].id, 1U);
    EXPECT_EQ(destination_with_prefix.exact_value_groups[1U].member_offset, 2U);
    EXPECT_TRUE(std::ranges::equal(semantic_exact_value_group_members(
                                       destination_with_prefix,
                                       destination_with_prefix.exact_value_groups[1U]),
                                   std::array<std::uint32_t, 2U>{7U, 8U}));

    const auto rows_before_conflicting_batch = destination_with_prefix.exact_value_groups.size();
    EXPECT_THROW(append_semantic_exact_value_groups(destination_with_prefix, model), std::invalid_argument);
    EXPECT_EQ(destination_with_prefix.exact_value_groups.size(), rows_before_conflicting_batch)
        << "A batch with IDs from a different generation must be rejected before destination mutation.";
}

/// Verifies semantic quantity rows flatten both occurrence membership and bounded transfer-policy codes.
/// The owning SemanticDomain shape remains reconstructible for value-oriented clients and JSON serialization.
TEST(ProgramSemanticModelSemanticDomainStorage, FlatMemberAndRuleRangesRetainOrderWithGeometricGrowth) {
    ProgramSemanticModel model;
    constexpr std::uint32_t domain_count = 4097U;
    const std::vector<std::string> rule_names{
        "copy.same-width.bits.v1", "float.constant.quantity_update.v1",
        "integer.constant.quantity_update.v1"};
    for (std::uint32_t index = 0U; index < domain_count; ++index) {
        append_semantic_domain(model, SemanticDomain{
            index, {index, index + domain_count}, rule_names});
    }

    ASSERT_EQ(model.semantic_domains.size(), domain_count);
    ASSERT_EQ(model.semantic_domain_members.size(), domain_count * 2U);
    ASSERT_EQ(model.semantic_domain_rules.size(), domain_count * rule_names.size());
    EXPECT_LE(model.semantic_domains.capacity(), model.semantic_domains.size() * 2U);
    EXPECT_LE(model.semantic_domain_members.capacity(), model.semantic_domain_members.size() * 2U);
    EXPECT_LE(model.semantic_domain_rules.capacity(), model.semantic_domain_rules.size() * 2U);
    const auto& final_domain = model.semantic_domains.back();
    EXPECT_EQ(final_domain.id, domain_count - 1U);
    EXPECT_EQ(final_domain.member_offset, (domain_count - 1U) * 2U);
    EXPECT_EQ(final_domain.rule_offset, (domain_count - 1U) * rule_names.size());
    EXPECT_TRUE(std::ranges::equal(
        semantic_domain_members(model, final_domain),
        std::array<std::uint32_t, 2U>{domain_count - 1U, (domain_count - 1U) + domain_count}));
    EXPECT_TRUE(std::ranges::equal(
        semantic_domain_rule_kinds(model, final_domain),
        std::array<SemanticDomainRuleKind, 3U>{SemanticDomainRuleKind::copy_same_width_bits,
                                               SemanticDomainRuleKind::float_constant_quantity_update,
                                               SemanticDomainRuleKind::integer_constant_quantity_update}));
    const auto reconstructed_final_domain = semantic_domain(model, final_domain);
    EXPECT_EQ(reconstructed_final_domain.id, domain_count - 1U);
    EXPECT_EQ(reconstructed_final_domain.members,
              (std::vector<std::uint32_t>{domain_count - 1U, (domain_count - 1U) + domain_count}));
    EXPECT_EQ(reconstructed_final_domain.propagation_rules, rule_names);

    ProgramSemanticModel merged;
    append_semantic_domains(merged, model);
    ASSERT_EQ(merged.semantic_domains.size(), model.semantic_domains.size());
    ASSERT_EQ(merged.semantic_domain_members.size(), model.semantic_domain_members.size());
    ASSERT_EQ(merged.semantic_domain_rules.size(), model.semantic_domain_rules.size());
    const auto& merged_final_domain = merged.semantic_domains.back();
    EXPECT_EQ(merged_final_domain.member_offset, final_domain.member_offset);
    EXPECT_EQ(merged_final_domain.rule_offset, final_domain.rule_offset);
    EXPECT_TRUE(std::ranges::equal(semantic_domain_members(merged, merged_final_domain),
                                   semantic_domain_members(model, final_domain)));
    EXPECT_TRUE(std::ranges::equal(semantic_domain_rule_kinds(merged, merged_final_domain),
                                   semantic_domain_rule_kinds(model, final_domain)));

    ProgramSemanticModel destination_with_prefix;
    append_semantic_domain(destination_with_prefix,
                           SemanticDomain{0U, {90U, 91U}, {"copy.same-width.bits.v1"}});
    ProgramSemanticModel next_batch;
    append_semantic_domain(next_batch,
                           SemanticDomain{1U, {7U, 8U}, {"integer.constant.quantity_update.v1"}});
    append_semantic_domains(destination_with_prefix, next_batch);
    ASSERT_EQ(destination_with_prefix.semantic_domains.size(), 2U);
    EXPECT_EQ(destination_with_prefix.semantic_domains[1U].id, 1U);
    EXPECT_EQ(destination_with_prefix.semantic_domains[1U].member_offset, 2U);
    EXPECT_EQ(destination_with_prefix.semantic_domains[1U].rule_offset, 1U);
    EXPECT_TRUE(std::ranges::equal(semantic_domain_members(
                                       destination_with_prefix, destination_with_prefix.semantic_domains[1U]),
                                   std::array<std::uint32_t, 2U>{7U, 8U}));

    const auto rows_before_conflicting_batch = destination_with_prefix.semantic_domains.size();
    EXPECT_THROW(append_semantic_domains(destination_with_prefix, model), std::invalid_argument);
    EXPECT_EQ(destination_with_prefix.semantic_domains.size(), rows_before_conflicting_batch)
        << "A batch with IDs from a different generation must be rejected before destination mutation.";
}

/// Verifies spill budgets and cancellation fail before replacing resident query rows.
/// @return No value; each rejected spill must preserve readable and mutable resident postings.
TEST(ClassRecoveryQueryIndexSpillTest, BudgetAndCancellationLeaveResidentPostingsUnchanged) {
    SemanticModelQueryIndex index;
    index.relations_by_occurrence.push_back(SemanticOccurrencePosting{2U, 4U});
    index.relations_by_occurrence.push_back(SemanticOccurrencePosting{6U, 8U});
    const auto resident_capacity = index.relations_by_occurrence.capacity();

    SemanticQueryIndexSpillOptions constrained;
    constrained.maximum_resident_bytes = 0U;
    constrained.maximum_spill_bytes = 1U;
    const auto over_budget = spill_semantic_query_index(index, constrained);
    ASSERT_FALSE(over_budget);
    EXPECT_EQ(over_budget.error().code, recode::core::DiagnosticCode::resource_unavailable);
    EXPECT_FALSE(index.relations_by_occurrence.is_backed());
    EXPECT_EQ(index.relations_by_occurrence.capacity(), resident_capacity);
    ASSERT_EQ(index.relations_by_occurrence.size(), 2U);
    EXPECT_EQ(index.relations_by_occurrence[0U].occurrence, 2U);
    EXPECT_EQ(index.relations_by_occurrence[1U].occurrence, 6U);

    constrained.maximum_spill_bytes = 4096U;
    const auto cancelled = spill_semantic_query_index(index, constrained, [] { return true; });
    ASSERT_FALSE(cancelled);
    EXPECT_EQ(cancelled.error().code, recode::core::DiagnosticCode::cancelled);
    EXPECT_FALSE(index.relations_by_occurrence.is_backed());
    EXPECT_EQ(index.relations_by_occurrence.capacity(), resident_capacity);
    ASSERT_EQ(index.relations_by_occurrence.size(), 2U);
    EXPECT_EQ(index.relations_by_occurrence[0U].row_index, 4U);
    EXPECT_EQ(index.relations_by_occurrence[1U].row_index, 8U);
}

/// Verifies canonical type, operation-role, field, relation, memory-state, escape, and resume facts share bounded backing with query postings.
/// Failed staging must preserve all resident sources, and successful copy-on-write must detach only the mutated copy.
TEST(ClassRecoveryQueryIndexSpillTest, AuthoritativeFieldAndScalarFactsShareTheBoundedMapping) {
    telemetry::SpanCaptureScope spans;
    const auto temporary_directory = std::filesystem::temp_directory_path() /
        ("recode-class-recovery-type-fact-spill-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    SemanticQueryIndexSpillOptions options;
    options.maximum_resident_bytes = 0U;
    options.maximum_spill_bytes = 1U;
    options.temporary_directory = temporary_directory;

    {
        SemanticModelQueryIndex index;
        index.type_evidence_by_occurrence.push_back(SemanticOccurrencePosting{4U, 0U});
        SemanticRowTable<SemanticTypeEvidence> type_evidence;
        type_evidence.push_back(SemanticTypeEvidence{
            4U, SemanticTypeKind::integer, 32U, 9U, SemanticEvidenceStrength::must,
            std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});
        type_evidence.push_back(SemanticTypeEvidence{
            4U, SemanticTypeKind::integer, 32U, 12U, SemanticEvidenceStrength::must,
            std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::upper_requirement});
        SemanticRowTable<SemanticUseObservation> use_observations;
        auto operation_role = SemanticUseObservation{};
        operation_role.subject_occurrence = 4U;
        operation_role.provenance_occurrence = 9U;
        operation_role.role = SemanticUseRole::operation_operand;
        operation_role.operation_input_ordinal = 1U;
        operation_role.bit_width = 32U;
        operation_role.strength = SemanticEvidenceStrength::must;
        use_observations.push_back(operation_role);
        SemanticRowTable<SemanticExactValueGroupRow> exact_value_groups;
        exact_value_groups.push_back(SemanticExactValueGroupRow{1U, 0U, 2U});
        SemanticRowTable<std::uint32_t> exact_value_group_members;
        exact_value_group_members.push_back(4U);
        exact_value_group_members.push_back(9U);
        SemanticRowTable<SemanticDomainRow> semantic_domains;
        semantic_domains.push_back(SemanticDomainRow{0U, 0U, 2U, 0U, 2U});
        SemanticRowTable<std::uint32_t> semantic_domain_members;
        semantic_domain_members.push_back(4U);
        semantic_domain_members.push_back(9U);
        SemanticRowTable<SemanticDomainRuleKind> semantic_domain_rules;
        semantic_domain_rules.push_back(SemanticDomainRuleKind::copy_same_width_bits);
        semantic_domain_rules.push_back(SemanticDomainRuleKind::integer_constant_quantity_update);
        SemanticRowTable<SemanticPointsToFactRow> points_to_facts;
        const SemanticPointsToFactRow points_to_fact{
            4U, 2U, std::nullopt, std::numeric_limits<std::uint32_t>::max(), 0U, 2U,
            SemanticEvidenceStrength::may, true, 8};
        points_to_facts.push_back(points_to_fact);
        SemanticRowTable<std::uint32_t> points_to_support_occurrences;
        points_to_support_occurrences.push_back(4U);
        points_to_support_occurrences.push_back(9U);
        SemanticRowTable<SemanticEscapeFact> escape_facts;
        const SemanticEscapeFact escape_fact{
            2U, 4U, SemanticEscapeSink::global_storage, 12U,
            std::numeric_limits<std::uint32_t>::max(), SemanticEvidenceStrength::may, true, 8};
        escape_facts.push_back(escape_fact);
        SemanticRowTable<SemanticPendingDependency> pending_dependencies;
        auto pending_cursor = SemanticPendingDependency{};
        pending_cursor.source_pointer_occurrence = 4U;
        pending_cursor.source_region_id = 2U;
        pending_cursor.relation_index = 7U;
        pending_cursor.destination_occurrence = 8U;
        pending_cursor.bit_demand = SemanticBitRange{8U, 40U};
        pending_cursor.transfer_ordinal = 3U;
        pending_dependencies.push_back(pending_cursor);
        SemanticFieldObservationTable fields;
        SemanticFieldObservation packed_field;
        packed_field.owner_group = 3U;
        packed_field.byte_offset = -8;
        packed_field.access_width_bytes = 8U;
        packed_field.logical_bits = SemanticBitRange{3U, 10U};
        packed_field.bit_mappings.push_back(
            SemanticBitRangeMapping{SemanticBitRange{0U, 7U}, SemanticBitRange{3U, 10U}});
        packed_field.array_stride_bytes = 4;
        packed_field.address_terms.push_back(SemanticAddressIndexTerm{6U, 4});
        packed_field.operation_occurrence = 11U;
        packed_field.content_occurrence = 12U;
        packed_field.guard = "typed_guard";
        packed_field.strength = SemanticEvidenceStrength::may;
        packed_field.context_id = 5U;
        packed_field.is_write = true;
        packed_field.user_hypothesis_id = "reviewed-field";
        packed_field.projection_source_field = 2U;
        packed_field.projection_call_occurrence = 13U;
        packed_field.projection_actual_occurrence = 14U;
        packed_field.projection_byte_displacement = -4;
        fields.push_back(packed_field);
        SemanticRelationFactTable relations;
        SemanticRelationFact subobject_relation;
        subobject_relation.kind = SemanticRelationKind::subobject;
        subobject_relation.source_occurrence = 4U;
        subobject_relation.destination_occurrence = 8U;
        subobject_relation.source_bits = SemanticBitRange{0U, 64U};
        subobject_relation.destination_bits = SemanticBitRange{0U, 64U};
        subobject_relation.boundary_occurrence = 11U;
        subobject_relation.context_id = 5U;
        subobject_relation.support_occurrences = {4U, 9U, 12U};
        subobject_relation.support_bundles = {{{4U, 12U}}, {{9U, 12U}}};
        subobject_relation.strength = SemanticEvidenceStrength::hypothesis;
        subobject_relation.guard = "owner_type_is_known";
        subobject_relation.transformation = SemanticTransformationKind::address_calculation;
        subobject_relation.user_hypothesis_id = "reviewed-subobject";
        subobject_relation.byte_displacement = -8;
        relations.push_back(subobject_relation);
        SemanticRelationFact callback_relation;
        callback_relation.kind = SemanticRelationKind::external_callback_event;
        callback_relation.source_occurrence = 6U;
        callback_relation.destination_occurrence = 10U;
        callback_relation.source_bits = SemanticBitRange{8U, 24U};
        callback_relation.destination_bits = SemanticBitRange{0U, 16U};
        callback_relation.boundary_occurrence = 13U;
        callback_relation.context_id = 5U;
        callback_relation.support_occurrences = {6U, 13U};
        callback_relation.strength = SemanticEvidenceStrength::hypothesis;
        callback_relation.guard = "callback_registered";
        callback_relation.transformation = SemanticTransformationKind::exact_identity;
        callback_relation.environment_contract_id = "provider.callback.v2";
        relations.push_back(callback_relation);
        SemanticMemoryStateFactTable memory_state_facts;
        SemanticMemoryStateFact memory_state_fact;
        memory_state_fact.owner_group = 3U;
        memory_state_fact.byte_offset = -8;
        memory_state_fact.access_width_bytes = 8U;
        memory_state_fact.logical_bits = SemanticBitRange{3U, 10U};
        memory_state_fact.bit_mappings.push_back(
            SemanticBitRangeMapping{SemanticBitRange{0U, 7U}, SemanticBitRange{3U, 10U}});
        memory_state_fact.access_operation_occurrence = 11U;
        memory_state_fact.context_id = 5U;
        memory_state_fact.complete = true;
        memory_state_fact.strength = SemanticEvidenceStrength::must;
        SemanticMemoryStateAlternative memory_alternative;
        memory_alternative.constant_value = 0x2aU;
        memory_alternative.guard = "typed_guard";
        memory_alternative.strength = SemanticEvidenceStrength::must;
        SemanticMemoryStateSourceFragment memory_source;
        memory_source.source_operation_occurrence = 12U;
        memory_source.value_occurrence = 14U;
        memory_source.context_ids = {5U, 7U};
        memory_source.source_bit_mappings.push_back(
            SemanticMemoryValueBitMapping{SemanticBitRange{8U, 15U}, SemanticBitRange{3U, 10U}});
        memory_alternative.sources.push_back(memory_source);
        SemanticMemoryInvocationRoute memory_route;
        memory_route.call_occurrence = 13U;
        memory_route.guard = "caller_type == 1";
        memory_route.caller_context_id = 6U;
        memory_route.caller_memory_base = recode::core::StorageLocation{"register", 0x20U, 8U};
        memory_route.caller_memory_offset = -0x10;
        memory_route.callee_memory_base = recode::core::StorageLocation{"register", 0x30U, 8U};
        memory_route.callee_memory_offset = -0x8;
        memory_route.argument_relation_indexes = {17U, 19U};
        memory_route.caller_guard_field_bindings.push_back({0U, 1U, true, 21U, 22U, 23U});
        memory_route.binding_complete = true;
        memory_alternative.invocation_routes.push_back(memory_route);
        memory_alternative.invocation_routes_complete = true;
        memory_state_fact.alternatives.push_back(memory_alternative);
        memory_state_facts.push_back(memory_state_fact);
        SemanticContextFactTable contexts;
        SemanticContextFact context_fact;
        context_fact.id = 0U;
        context_fact.subject_occurrence = 4U;
        context_fact.predicate = "object_type == 1";
        context_fact.strength = SemanticEvidenceStrength::must;
        context_fact.alternative_contexts = {7U, 9U};
        context_fact.function_index = 2U;
        SemanticGuardPredicate context_atom;
        context_atom.left_occurrence = 4U;
        context_atom.right_occurrence = 5U;
        context_atom.branch_condition_occurrence = 6U;
        context_atom.alternative_group = 15U;
        context_atom.controlling_edge = 16U;
        context_atom.strength = SemanticEvidenceStrength::must;
        context_fact.typed_predicates.push_back(context_atom);
        context_fact.guard_alternatives.push_back(SemanticGuardAlternative{{context_atom}, true});
        contexts.push_back(context_fact);
        const auto posting_capacity = index.type_evidence_by_occurrence.capacity();
        const auto evidence_capacity = type_evidence.capacity();
        const auto use_observation_capacity = use_observations.capacity();
        const auto exact_group_capacity = exact_value_groups.capacity();
        const auto exact_group_member_capacity = exact_value_group_members.capacity();
        const auto semantic_domain_capacity = semantic_domains.capacity();
        const auto semantic_domain_member_capacity = semantic_domain_members.capacity();
        const auto semantic_domain_rule_capacity = semantic_domain_rules.capacity();
        const auto points_to_capacity = points_to_facts.capacity();
        const auto points_to_support_capacity = points_to_support_occurrences.capacity();
        const auto escape_fact_capacity = escape_facts.capacity();
        const auto pending_dependency_capacity = pending_dependencies.capacity();
        const auto field_fact_capacity_bytes = fields.resident_capacity_bytes();
        const auto relation_fact_capacity_bytes = relations.resident_capacity_bytes();
        const auto memory_state_fact_capacity_bytes = memory_state_facts.resident_capacity_bytes();
        const auto context_fact_capacity_bytes = contexts.resident_capacity_bytes();

        const auto over_budget = spill_semantic_model_tables(
            index, type_evidence, use_observations, exact_value_groups, exact_value_group_members,
            semantic_domains, semantic_domain_members, semantic_domain_rules,
            points_to_facts, points_to_support_occurrences,
            escape_facts, pending_dependencies, options, {}, &fields, &relations, &memory_state_facts, &contexts);
        ASSERT_FALSE(over_budget);
        EXPECT_EQ(over_budget.error().code, recode::core::DiagnosticCode::resource_unavailable);
        EXPECT_FALSE(index.type_evidence_by_occurrence.is_backed());
        EXPECT_FALSE(type_evidence.is_backed());
        EXPECT_FALSE(use_observations.is_backed());
        EXPECT_FALSE(exact_value_groups.is_backed());
        EXPECT_FALSE(exact_value_group_members.is_backed());
        EXPECT_FALSE(semantic_domains.is_backed());
        EXPECT_FALSE(semantic_domain_members.is_backed());
        EXPECT_FALSE(semantic_domain_rules.is_backed());
        EXPECT_FALSE(points_to_facts.is_backed());
        EXPECT_FALSE(points_to_support_occurrences.is_backed());
        EXPECT_FALSE(escape_facts.is_backed());
        EXPECT_FALSE(pending_dependencies.is_backed());
        EXPECT_FALSE(fields.is_backed());
        EXPECT_FALSE(relations.is_backed());
        EXPECT_FALSE(memory_state_facts.is_backed());
        EXPECT_FALSE(contexts.is_backed());
        ASSERT_EQ(relations.size(), 2U);
        EXPECT_EQ(relations.get(0U).guard, subobject_relation.guard);
        EXPECT_EQ(relations.get(1U).environment_contract_id, callback_relation.environment_contract_id);
        ASSERT_EQ(fields.size(), 1U);
        EXPECT_EQ(fields.get(0U).guard, packed_field.guard);
        EXPECT_EQ(fields.get(0U).bit_mappings, packed_field.bit_mappings);
        EXPECT_EQ(fields.get(0U).address_terms[0U].stride_bytes, 4);
        EXPECT_EQ(index.type_evidence_by_occurrence.capacity(), posting_capacity);
        EXPECT_EQ(type_evidence.capacity(), evidence_capacity);
        EXPECT_EQ(use_observations.capacity(), use_observation_capacity);
        EXPECT_EQ(exact_value_groups.capacity(), exact_group_capacity);
        EXPECT_EQ(exact_value_group_members.capacity(), exact_group_member_capacity);
        EXPECT_EQ(semantic_domains.capacity(), semantic_domain_capacity);
        EXPECT_EQ(semantic_domain_members.capacity(), semantic_domain_member_capacity);
        EXPECT_EQ(semantic_domain_rules.capacity(), semantic_domain_rule_capacity);
        EXPECT_EQ(points_to_facts.capacity(), points_to_capacity);
        EXPECT_EQ(points_to_support_occurrences.capacity(), points_to_support_capacity);
        EXPECT_EQ(escape_facts.capacity(), escape_fact_capacity);
        EXPECT_EQ(pending_dependencies.capacity(), pending_dependency_capacity);
        EXPECT_EQ(fields.resident_capacity_bytes(), field_fact_capacity_bytes);
        EXPECT_EQ(relations.resident_capacity_bytes(), relation_fact_capacity_bytes);
        EXPECT_EQ(memory_state_facts.resident_capacity_bytes(), memory_state_fact_capacity_bytes);
        EXPECT_EQ(memory_state_facts.get(0U), memory_state_fact);
        EXPECT_EQ(contexts.resident_capacity_bytes(), context_fact_capacity_bytes);
        EXPECT_EQ(contexts.get(0U).predicate, context_fact.predicate);
        ASSERT_EQ(type_evidence.size(), 2U);
        EXPECT_EQ(type_evidence[0U].kind, SemanticTypeKind::integer);
        EXPECT_EQ(type_evidence[1U].bound_kind, SemanticTypeBoundKind::upper_requirement);

        options.maximum_spill_bytes = 4096U;
        const auto cancelled = spill_semantic_model_tables(
            index, type_evidence, use_observations, exact_value_groups, exact_value_group_members,
            semantic_domains, semantic_domain_members, semantic_domain_rules,
            points_to_facts, points_to_support_occurrences,
            escape_facts, pending_dependencies, options,
            [] { return true; }, &fields, &relations, &memory_state_facts, &contexts);
        ASSERT_FALSE(cancelled);
        EXPECT_EQ(cancelled.error().code, recode::core::DiagnosticCode::cancelled);
        EXPECT_FALSE(index.type_evidence_by_occurrence.is_backed());
        EXPECT_FALSE(type_evidence.is_backed());
        EXPECT_FALSE(use_observations.is_backed());
        EXPECT_FALSE(exact_value_groups.is_backed());
        EXPECT_FALSE(exact_value_group_members.is_backed());
        EXPECT_FALSE(semantic_domains.is_backed());
        EXPECT_FALSE(semantic_domain_members.is_backed());
        EXPECT_FALSE(semantic_domain_rules.is_backed());
        EXPECT_FALSE(points_to_facts.is_backed());
        EXPECT_FALSE(points_to_support_occurrences.is_backed());
        EXPECT_FALSE(escape_facts.is_backed());
        EXPECT_FALSE(pending_dependencies.is_backed());
        EXPECT_FALSE(fields.is_backed());
        EXPECT_FALSE(relations.is_backed());
        EXPECT_FALSE(memory_state_facts.is_backed());
        EXPECT_FALSE(contexts.is_backed());
        EXPECT_EQ(fields.get(0U).user_hypothesis_id, packed_field.user_hypothesis_id);
        EXPECT_EQ(index.type_evidence_by_occurrence.capacity(), posting_capacity);
        EXPECT_EQ(type_evidence.capacity(), evidence_capacity);
        EXPECT_EQ(use_observations.capacity(), use_observation_capacity);
        EXPECT_EQ(exact_value_groups.capacity(), exact_group_capacity);
        EXPECT_EQ(exact_value_group_members.capacity(), exact_group_member_capacity);
        EXPECT_EQ(semantic_domains.capacity(), semantic_domain_capacity);
        EXPECT_EQ(semantic_domain_members.capacity(), semantic_domain_member_capacity);
        EXPECT_EQ(semantic_domain_rules.capacity(), semantic_domain_rule_capacity);
        EXPECT_EQ(points_to_facts.capacity(), points_to_capacity);
        EXPECT_EQ(points_to_support_occurrences.capacity(), points_to_support_capacity);
        EXPECT_EQ(escape_facts.capacity(), escape_fact_capacity);
        EXPECT_EQ(pending_dependencies.capacity(), pending_dependency_capacity);
        EXPECT_EQ(fields.resident_capacity_bytes(), field_fact_capacity_bytes);
        EXPECT_EQ(relations.resident_capacity_bytes(), relation_fact_capacity_bytes);
        EXPECT_EQ(memory_state_facts.resident_capacity_bytes(), memory_state_fact_capacity_bytes);
        EXPECT_EQ(memory_state_facts.get(0U), memory_state_fact);
        EXPECT_EQ(contexts.resident_capacity_bytes(), context_fact_capacity_bytes);
        EXPECT_EQ(contexts.get(0U).alternative_contexts, context_fact.alternative_contexts);

        const auto spilled = spill_semantic_model_tables(
            index, type_evidence, use_observations, exact_value_groups, exact_value_group_members,
            semantic_domains, semantic_domain_members, semantic_domain_rules,
            points_to_facts, points_to_support_occurrences,
            escape_facts, pending_dependencies, options, {}, &fields, &relations, &memory_state_facts, &contexts);
        ASSERT_TRUE(spilled);
        ASSERT_GT(*spilled, 0U);
        EXPECT_TRUE(index.type_evidence_by_occurrence.is_backed());
        EXPECT_TRUE(type_evidence.is_backed());
        EXPECT_TRUE(use_observations.is_backed());
        EXPECT_TRUE(exact_value_groups.is_backed());
        EXPECT_TRUE(exact_value_group_members.is_backed());
        EXPECT_TRUE(semantic_domains.is_backed());
        EXPECT_TRUE(semantic_domain_members.is_backed());
        EXPECT_TRUE(semantic_domain_rules.is_backed());
        EXPECT_TRUE(points_to_facts.is_backed());
        EXPECT_TRUE(points_to_support_occurrences.is_backed());
        EXPECT_TRUE(escape_facts.is_backed());
        EXPECT_TRUE(pending_dependencies.is_backed());
        EXPECT_TRUE(fields.is_backed());
        EXPECT_TRUE(fields.row_segment().is_backed());
        EXPECT_TRUE(fields.bit_mapping_segment().is_backed());
        EXPECT_TRUE(fields.address_term_segment().is_backed());
        EXPECT_TRUE(fields.text_segment().is_backed());
        EXPECT_TRUE(relations.is_backed());
        EXPECT_TRUE(relations.row_segment().is_backed());
        EXPECT_TRUE(relations.support_segment().is_backed());
        EXPECT_TRUE(relations.text_segment().is_backed());
        EXPECT_TRUE(memory_state_facts.is_backed());
        EXPECT_TRUE(memory_state_facts.row_segment().is_backed());
        EXPECT_TRUE(memory_state_facts.payload_segment().is_backed());
        EXPECT_TRUE(contexts.is_backed());
        EXPECT_TRUE(contexts.row_segment().is_backed());
        EXPECT_TRUE(contexts.predicate_text_segment().is_backed());
        EXPECT_TRUE(contexts.alternative_context_segment().is_backed());
        EXPECT_TRUE(contexts.typed_predicate_segment().is_backed());
        EXPECT_TRUE(contexts.guard_alternative_segment().is_backed());
        EXPECT_TRUE(contexts.guard_predicate_segment().is_backed());
        EXPECT_EQ(type_evidence.capacity(), 0U);
        EXPECT_EQ(use_observations.capacity(), 0U);
        EXPECT_EQ(exact_value_groups.capacity(), 0U);
        EXPECT_EQ(exact_value_group_members.capacity(), 0U);
        EXPECT_EQ(semantic_domains.capacity(), 0U);
        EXPECT_EQ(semantic_domain_members.capacity(), 0U);
        EXPECT_EQ(semantic_domain_rules.capacity(), 0U);
        EXPECT_EQ(points_to_facts.capacity(), 0U);
        EXPECT_EQ(points_to_support_occurrences.capacity(), 0U);
        EXPECT_EQ(escape_facts.capacity(), 0U);
        EXPECT_EQ(pending_dependencies.capacity(), 0U);
        EXPECT_EQ(fields.row_segment().capacity(), 0U);
        EXPECT_EQ(fields.bit_mapping_segment().capacity(), 0U);
        EXPECT_EQ(fields.address_term_segment().capacity(), 0U);
        EXPECT_EQ(fields.text_segment().capacity(), 0U);
        EXPECT_EQ(relations.row_segment().capacity(), 0U);
        EXPECT_EQ(relations.support_segment().capacity(), 0U);
        EXPECT_EQ(relations.support_bundle_segment().capacity(), 0U);
        EXPECT_EQ(relations.support_bundle_occurrence_segment().capacity(), 0U);
        EXPECT_EQ(relations.text_segment().capacity(), 0U);
        EXPECT_EQ(memory_state_facts.row_segment().capacity(), 0U);
        EXPECT_EQ(memory_state_facts.payload_segment().capacity(), 0U);
        EXPECT_EQ(contexts.row_segment().capacity(), 0U);
        EXPECT_EQ(contexts.predicate_text_segment().capacity(), 0U);
        EXPECT_EQ(contexts.alternative_context_segment().capacity(), 0U);
        EXPECT_EQ(contexts.typed_predicate_segment().capacity(), 0U);
        EXPECT_EQ(contexts.guard_alternative_segment().capacity(), 0U);
        EXPECT_EQ(contexts.guard_predicate_segment().capacity(), 0U);
        EXPECT_EQ(type_evidence.backed_bytes(), 2U * sizeof(SemanticTypeEvidence));
        EXPECT_EQ(use_observations.backed_bytes(), sizeof(SemanticUseObservation));
        EXPECT_EQ(exact_value_groups.backed_bytes(), sizeof(SemanticExactValueGroupRow));
        EXPECT_EQ(exact_value_group_members.backed_bytes(), 2U * sizeof(std::uint32_t));
        EXPECT_EQ(semantic_domains.backed_bytes(), sizeof(SemanticDomainRow));
        EXPECT_EQ(semantic_domain_members.backed_bytes(), 2U * sizeof(std::uint32_t));
        EXPECT_EQ(semantic_domain_rules.backed_bytes(), 2U * sizeof(SemanticDomainRuleKind));
        EXPECT_EQ(points_to_facts.backed_bytes(), sizeof(SemanticPointsToFactRow));
        EXPECT_EQ(points_to_support_occurrences.backed_bytes(), 2U * sizeof(std::uint32_t));
        EXPECT_EQ(escape_facts.backed_bytes(), sizeof(SemanticEscapeFact));
        EXPECT_EQ(pending_dependencies.backed_bytes(), sizeof(SemanticPendingDependency));
        EXPECT_EQ(fields.row_segment().backed_bytes(), sizeof(SemanticFieldObservationRow));
        EXPECT_EQ(relations.row_segment().backed_bytes(), 2U * sizeof(SemanticRelationFactRow));
        EXPECT_EQ(relations.support_segment().backed_bytes(), 5U * sizeof(std::uint32_t));
        EXPECT_EQ(relations.support_bundle_segment().backed_bytes(),
                  3U * sizeof(SemanticRelationSupportBundleRow));
        EXPECT_EQ(relations.support_bundle_occurrence_segment().backed_bytes(), 6U * sizeof(std::uint32_t));
        EXPECT_EQ(relations.backed_bytes(), relations.row_segment().backed_bytes() +
                                                relations.support_segment().backed_bytes() +
                                                relations.support_bundle_segment().backed_bytes() +
                                                relations.support_bundle_occurrence_segment().backed_bytes() +
                                                relations.text_segment().backed_bytes());
        EXPECT_EQ(fields.bit_mapping_segment().backed_bytes(), sizeof(SemanticBitRangeMapping));
        EXPECT_EQ(fields.address_term_segment().backed_bytes(), sizeof(SemanticAddressIndexTerm));
        EXPECT_EQ(fields.backed_bytes(), fields.row_segment().backed_bytes() +
                                            fields.bit_mapping_segment().backed_bytes() +
                                            fields.address_term_segment().backed_bytes() +
                                            fields.text_segment().backed_bytes());
        EXPECT_EQ(memory_state_facts.row_segment().backed_bytes(), sizeof(SemanticMemoryStateFactRow));
        EXPECT_EQ(memory_state_facts.payload_segment().backed_bytes(), memory_state_facts.payload_segment().size());
        EXPECT_EQ(memory_state_facts.backed_bytes(), memory_state_facts.row_segment().backed_bytes() +
                                                       memory_state_facts.payload_segment().backed_bytes());
        EXPECT_EQ(contexts.row_segment().backed_bytes(), sizeof(SemanticContextFactRow));
        EXPECT_EQ(contexts.predicate_text_segment().backed_bytes(), context_fact.predicate.size());
        EXPECT_EQ(contexts.alternative_context_segment().backed_bytes(),
                  context_fact.alternative_contexts.size() * sizeof(std::uint32_t));
        EXPECT_EQ(contexts.typed_predicate_segment().backed_bytes(), sizeof(SemanticGuardPredicate));
        EXPECT_EQ(contexts.guard_alternative_segment().backed_bytes(), sizeof(SemanticGuardAlternativeRow));
        EXPECT_EQ(contexts.guard_predicate_segment().backed_bytes(), sizeof(SemanticGuardPredicate));
        EXPECT_EQ(contexts.backed_bytes(), contexts.row_segment().backed_bytes() +
                                              contexts.predicate_text_segment().backed_bytes() +
                                              contexts.alternative_context_segment().backed_bytes() +
                                              contexts.typed_predicate_segment().backed_bytes() +
                                              contexts.guard_alternative_segment().backed_bytes() +
                                              contexts.guard_predicate_segment().backed_bytes());
        ASSERT_EQ(type_evidence.size(), 2U);
        ASSERT_EQ(use_observations.size(), 1U);
        ASSERT_EQ(exact_value_groups.size(), 1U);
        ASSERT_EQ(exact_value_group_members.size(), 2U);
        ASSERT_EQ(semantic_domains.size(), 1U);
        ASSERT_EQ(semantic_domain_members.size(), 2U);
        ASSERT_EQ(semantic_domain_rules.size(), 2U);
        ASSERT_EQ(points_to_facts.size(), 1U);
        ASSERT_EQ(points_to_support_occurrences.size(), 2U);
        ASSERT_EQ(escape_facts.size(), 1U);
        ASSERT_EQ(pending_dependencies.size(), 1U);
        EXPECT_EQ(type_evidence[0U].provenance_occurrence, 9U);
        EXPECT_EQ(type_evidence[0U].bound_kind, SemanticTypeBoundKind::lower_alternative);
        EXPECT_EQ(type_evidence[1U].provenance_occurrence, 12U);
        EXPECT_EQ(type_evidence[1U].bound_kind, SemanticTypeBoundKind::upper_requirement);
        EXPECT_EQ(use_observations[0U], operation_role);
        EXPECT_EQ(exact_value_groups[0U], (SemanticExactValueGroupRow{1U, 0U, 2U}));
        EXPECT_EQ(exact_value_group_members[0U], 4U);
        EXPECT_EQ(exact_value_group_members[1U], 9U);
        EXPECT_EQ(semantic_domains[0U], (SemanticDomainRow{0U, 0U, 2U, 0U, 2U}));
        EXPECT_EQ(semantic_domain_members[0U], 4U);
        EXPECT_EQ(semantic_domain_members[1U], 9U);
        EXPECT_EQ(semantic_domain_rules[0U], SemanticDomainRuleKind::copy_same_width_bits);
        EXPECT_EQ(semantic_domain_rules[1U], SemanticDomainRuleKind::integer_constant_quantity_update);
        EXPECT_EQ(points_to_facts[0U], points_to_fact);
        EXPECT_EQ(points_to_support_occurrences[0U], 4U);
        EXPECT_EQ(points_to_support_occurrences[1U], 9U);
        EXPECT_EQ(escape_facts[0U], escape_fact);
        EXPECT_EQ(pending_dependencies[0U], pending_cursor);
        const auto field_view = fields.view(0U);
        EXPECT_EQ(field_view.owner_group, packed_field.owner_group);
        EXPECT_EQ(field_view.byte_offset, packed_field.byte_offset);
        EXPECT_EQ(field_view.logical_bits, packed_field.logical_bits);
        ASSERT_EQ(field_view.bit_mappings.size(), 1U);
        EXPECT_EQ(field_view.bit_mappings.front(), packed_field.bit_mappings.front());
        EXPECT_EQ(field_view.guard, packed_field.guard);
        EXPECT_EQ(field_view.user_hypothesis_id, packed_field.user_hypothesis_id);
        EXPECT_EQ(field_view.projection_byte_displacement, packed_field.projection_byte_displacement);
        ASSERT_EQ(relations.size(), 2U);
        const auto subobject_view = relations.view(0U);
        EXPECT_EQ(subobject_view.kind, subobject_relation.kind);
        EXPECT_EQ(subobject_view.source_occurrence, subobject_relation.source_occurrence);
        EXPECT_EQ(subobject_view.destination_occurrence, subobject_relation.destination_occurrence);
        EXPECT_EQ(subobject_view.source_bits, subobject_relation.source_bits);
        EXPECT_EQ(subobject_view.destination_bits, subobject_relation.destination_bits);
        EXPECT_EQ(subobject_view.boundary_occurrence, subobject_relation.boundary_occurrence);
        EXPECT_EQ(subobject_view.context_id, subobject_relation.context_id);
        EXPECT_TRUE(std::ranges::equal(subobject_view.support_occurrences,
                                       subobject_relation.support_occurrences));
        ASSERT_EQ(subobject_view.support_bundle_rows.size(), 2U);
        EXPECT_TRUE(std::ranges::equal(subobject_view.support_bundle(0U),
                                       std::vector<std::uint32_t>{4U, 12U}));
        EXPECT_TRUE(std::ranges::equal(subobject_view.support_bundle(1U),
                                       std::vector<std::uint32_t>{9U, 12U}));
        EXPECT_EQ(subobject_view.guard, subobject_relation.guard);
        EXPECT_EQ(subobject_view.transformation, subobject_relation.transformation);
        EXPECT_EQ(subobject_view.user_hypothesis_id, subobject_relation.user_hypothesis_id);
        EXPECT_EQ(subobject_view.byte_displacement, subobject_relation.byte_displacement);
        const auto callback_view = relations.view(1U);
        EXPECT_EQ(callback_view.environment_contract_id, callback_relation.environment_contract_id);
        EXPECT_TRUE(std::ranges::equal(callback_view.support_occurrences,
                                       callback_relation.support_occurrences));
        ASSERT_EQ(callback_view.support_bundle_rows.size(), 1U);
        EXPECT_TRUE(std::ranges::equal(callback_view.support_bundle(0U),
                                       std::vector<std::uint32_t>{6U, 13U}));
        EXPECT_EQ(memory_state_facts.get(0U), memory_state_fact);
        const auto mapped_context = contexts.get(0U);
        EXPECT_EQ(mapped_context.predicate, context_fact.predicate);
        EXPECT_EQ(mapped_context.alternative_contexts, context_fact.alternative_contexts);
        ASSERT_EQ(mapped_context.typed_predicates.size(), 1U);
        EXPECT_EQ(mapped_context.typed_predicates.front().controlling_edge, context_atom.controlling_edge);
        ASSERT_EQ(mapped_context.guard_alternatives.size(), 1U);
        EXPECT_EQ(mapped_context.guard_alternatives.front().predicates.front().left_occurrence,
                  context_atom.left_occurrence);
        EXPECT_TRUE(mapped_context.guard_alternatives.front().complete);
        auto copied_contexts = contexts;
        copied_contexts.replace_predicate(0U, "object_type != 1");
        EXPECT_FALSE(copied_contexts.is_backed());
        EXPECT_TRUE(contexts.is_backed());
        EXPECT_EQ(copied_contexts.get(0U).predicate, "object_type != 1");
        EXPECT_EQ(contexts.get(0U).predicate, context_fact.predicate);
        auto copied_memory_state_facts = memory_state_facts;
        auto changed_memory_state_fact = memory_state_fact;
        changed_memory_state_fact.alternatives.front().invocation_routes.front().guard = "caller_type != 1";
        copied_memory_state_facts.replace(0U, changed_memory_state_fact);
        EXPECT_FALSE(copied_memory_state_facts.is_backed());
        EXPECT_TRUE(memory_state_facts.is_backed());
        EXPECT_EQ(copied_memory_state_facts.get(0U), changed_memory_state_fact);
        EXPECT_EQ(memory_state_facts.get(0U), memory_state_fact);

        auto copied_relations = relations;
        auto appended_relation = callback_relation;
        appended_relation.destination_occurrence = 14U;
        copied_relations.push_back(appended_relation);
        EXPECT_FALSE(copied_relations.is_backed());
        EXPECT_TRUE(relations.is_backed());
        ASSERT_EQ(copied_relations.size(), 3U);
        EXPECT_EQ(copied_relations.get(2U).destination_occurrence, 14U);
        ASSERT_EQ(copied_relations.view(2U).support_bundle_rows.size(), 1U);
        EXPECT_TRUE(std::ranges::equal(copied_relations.view(2U).support_bundle(0U),
                                       std::vector<std::uint32_t>{6U, 13U}));
        EXPECT_EQ(relations.get(1U).destination_occurrence, callback_relation.destination_occurrence);

        auto copied_fields = fields;
        copied_fields.push_back(SemanticFieldObservation{.owner_group = 4U, .guard = "copy"});
        EXPECT_FALSE(copied_fields.is_backed());
        EXPECT_TRUE(fields.is_backed());
        ASSERT_EQ(copied_fields.size(), 2U);
        EXPECT_EQ(copied_fields[1U].guard, "copy");
        EXPECT_EQ(fields.get(0U).guard, packed_field.guard);

        auto copied_evidence = type_evidence;
        copied_evidence.push_back(SemanticTypeEvidence{
            4U, SemanticTypeKind::floating_point, 32U, 14U, SemanticEvidenceStrength::may,
            std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});
        EXPECT_FALSE(copied_evidence.is_backed());
        EXPECT_TRUE(type_evidence.is_backed());
        ASSERT_EQ(copied_evidence.size(), 3U);
        EXPECT_EQ(copied_evidence.back().kind, SemanticTypeKind::floating_point);
        EXPECT_EQ(type_evidence.size(), 2U);

        auto copied_use_observations = use_observations;
        auto extra_role = operation_role;
        extra_role.role = SemanticUseRole::branch_condition;
        copied_use_observations.push_back(extra_role);
        EXPECT_FALSE(copied_use_observations.is_backed());
        EXPECT_TRUE(use_observations.is_backed());
        ASSERT_EQ(copied_use_observations.size(), 2U);
        EXPECT_EQ(copied_use_observations.back().role, SemanticUseRole::branch_condition);
        EXPECT_EQ(use_observations.size(), 1U);

        auto copied_exact_value_groups = exact_value_groups;
        copied_exact_value_groups.push_back(SemanticExactValueGroupRow{2U, 2U, 1U});
        EXPECT_FALSE(copied_exact_value_groups.is_backed());
        EXPECT_TRUE(exact_value_groups.is_backed());
        ASSERT_EQ(copied_exact_value_groups.size(), 2U);
        EXPECT_EQ(copied_exact_value_groups.back().id, 2U);
        EXPECT_EQ(exact_value_groups.size(), 1U);

        auto copied_exact_group_members = exact_value_group_members;
        copied_exact_group_members.push_back(12U);
        EXPECT_FALSE(copied_exact_group_members.is_backed());
        EXPECT_TRUE(exact_value_group_members.is_backed());
        ASSERT_EQ(copied_exact_group_members.size(), 3U);
        EXPECT_EQ(copied_exact_group_members.back(), 12U);
        EXPECT_EQ(exact_value_group_members.size(), 2U);

        auto copied_semantic_domains = semantic_domains;
        copied_semantic_domains.push_back(SemanticDomainRow{1U, 2U, 2U, 2U, 1U});
        EXPECT_FALSE(copied_semantic_domains.is_backed());
        EXPECT_TRUE(semantic_domains.is_backed());
        ASSERT_EQ(copied_semantic_domains.size(), 2U);
        EXPECT_EQ(copied_semantic_domains.back().id, 1U);
        EXPECT_EQ(semantic_domains.size(), 1U);

        auto copied_semantic_domain_members = semantic_domain_members;
        copied_semantic_domain_members.push_back(12U);
        EXPECT_FALSE(copied_semantic_domain_members.is_backed());
        EXPECT_TRUE(semantic_domain_members.is_backed());
        ASSERT_EQ(copied_semantic_domain_members.size(), 3U);
        EXPECT_EQ(copied_semantic_domain_members.back(), 12U);
        EXPECT_EQ(semantic_domain_members.size(), 2U);

        auto copied_semantic_domain_rules = semantic_domain_rules;
        copied_semantic_domain_rules.push_back(SemanticDomainRuleKind::float_constant_quantity_update);
        EXPECT_FALSE(copied_semantic_domain_rules.is_backed());
        EXPECT_TRUE(semantic_domain_rules.is_backed());
        ASSERT_EQ(copied_semantic_domain_rules.size(), 3U);
        EXPECT_EQ(copied_semantic_domain_rules.back(), SemanticDomainRuleKind::float_constant_quantity_update);
        EXPECT_EQ(semantic_domain_rules.size(), 2U);

        auto copied_escape_facts = escape_facts;
        auto additional_escape = escape_fact;
        additional_escape.sink = SemanticEscapeSink::function_return;
        copied_escape_facts.push_back(additional_escape);
        EXPECT_FALSE(copied_escape_facts.is_backed());
        EXPECT_TRUE(escape_facts.is_backed());
        ASSERT_EQ(copied_escape_facts.size(), 2U);
        EXPECT_EQ(copied_escape_facts.back().sink, SemanticEscapeSink::function_return);
        EXPECT_EQ(escape_facts.size(), 1U);

        auto copied_points_to_facts = points_to_facts;
        auto additional_points_to_fact = points_to_fact;
        additional_points_to_fact.region_id = 3U;
        copied_points_to_facts.push_back(additional_points_to_fact);
        EXPECT_FALSE(copied_points_to_facts.is_backed());
        EXPECT_TRUE(points_to_facts.is_backed());
        ASSERT_EQ(copied_points_to_facts.size(), 2U);
        EXPECT_EQ(copied_points_to_facts.back().region_id, 3U);
        EXPECT_EQ(points_to_facts.size(), 1U);

        auto copied_pending_dependencies = pending_dependencies;
        auto next_cursor = pending_cursor;
        next_cursor.transfer_ordinal = 4U;
        copied_pending_dependencies.push_back(next_cursor);
        EXPECT_FALSE(copied_pending_dependencies.is_backed());
        EXPECT_TRUE(pending_dependencies.is_backed());
        ASSERT_EQ(copied_pending_dependencies.size(), 2U);
        EXPECT_EQ(copied_pending_dependencies.back().transfer_ordinal, 4U);
        EXPECT_EQ(pending_dependencies.size(), 1U);
    }

    EXPECT_EQ(std::filesystem::directory_iterator{temporary_directory}, std::filesystem::directory_iterator{});
    std::error_code cleanup_error;
    std::filesystem::remove_all(temporary_directory, cleanup_error);
    EXPECT_FALSE(cleanup_error);

    const auto captured_spans = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_index.spill" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& field) {
                return field.key == "class_recovery.query_index_spill.authoritative_type_evidence_row_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == 2;
            });
    })) << "The spill span exposes a bounded aggregate count for canonical type-use rows.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_index.spill" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& field) {
                return field.key == "class_recovery.query_index_spill.authoritative_use_observation_row_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == 1;
            });
    })) << "The spill span exposes a bounded aggregate count for canonical operation-role rows.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_index.spill" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& field) {
                return field.key == "class_recovery.query_index_spill.authoritative_exact_value_group_row_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == 1;
            });
    })) << "The spill span exposes canonical exact-value group rows.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_index.spill" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& field) {
                return field.key ==
                           "class_recovery.query_index_spill.authoritative_exact_value_group_member_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == 2;
            });
    })) << "The spill span exposes exact-group member handles in the flat arena.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_index.spill" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& field) {
                return field.key == "class_recovery.query_index_spill.authoritative_pending_dependency_row_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == 1;
            });
    })) << "The spill span exposes a bounded aggregate count for canonical dependency-cursor rows.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_index.spill" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& field) {
                return field.key == "class_recovery.query_index_spill.authoritative_escape_fact_row_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == 1;
            });
    })) << "The spill span exposes a bounded aggregate count for canonical escape-route rows.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_index.spill" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& field) {
                return field.key == "class_recovery.query_index_spill.authoritative_points_to_fact_row_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == 1;
            });
    })) << "The spill span reports canonical points-to fact rows.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_index.spill" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& field) {
                return field.key ==
                           "class_recovery.query_index_spill.authoritative_points_to_support_occurrence_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == 2;
            });
    })) << "The spill span reports the compact support-provenance payload rows.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_index.spill" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& field) {
                return field.key == "class_recovery.query_index_spill.authoritative_memory_state_fact_row_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == 1;
            });
    })) << "The spill span reports compact current-memory observation rows.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_index.spill" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& field) {
                return field.key == "class_recovery.query_index_spill.authoritative_memory_state_payload_bytes" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) > 0;
            });
    })) << "The spill span reports the bounded nested memory-state payload size.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_index.spill" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& field) {
                return field.key == "class_recovery.query_index_spill.authoritative_context_fact_row_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == 1;
            });
    })) << "The spill span reports canonical context rows.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_index.spill" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& field) {
                return field.key == "class_recovery.query_index_spill.authoritative_context_route_predicate_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == 1;
            });
    })) << "The spill span reports route-scoped guard atoms separately from caller alternatives.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_index.spill" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& field) {
                return field.key == "class_recovery.query_index_spill.authoritative_relation_support_bundle_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == 3;
            });
    })) << "The spill span reports compact relation producer groups.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.query_index.spill" && std::ranges::any_of(
            span.attributes, [](const telemetry::Field& field) {
                return field.key ==
                           "class_recovery.query_index_spill.authoritative_relation_support_bundle_occurrence_count" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == 6;
            });
    })) << "Bundle occurrence storage remains visible as a bounded aggregate metric.";
}

/// Verifies public model queries and snapshot round trips are identical with resident and file-backed postings.
/// The same graph generation feeds both analyzers, while the mapped analyzer is forced to spill every nonempty table.
TEST(ClassRecoveryQueryIndexSpillTest, PublicQueriesAndSnapshotReloadRemainStorageIndependent) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto resident_service = recode::services::class_recovery::make_class_recovery_service();
    SemanticQueryIndexSpillOptions options;
    options.maximum_resident_bytes = 0U;
    options.maximum_spill_bytes = 4096U;
    auto mapped_service = recode::services::class_recovery::make_class_recovery_service(options);

    const auto input = arithmetic_fixture(0x80fbf0U);
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    const auto resident_model = resident_service->build(*global_dfg, "query-index-storage-equivalence-v1");
    ASSERT_TRUE(resident_model) << resident_model.error().message;
    const auto mapped_model = mapped_service->build(*global_dfg, "query-index-storage-equivalence-v1");
    ASSERT_TRUE(mapped_model) << mapped_model.error().message;
    ASSERT_EQ((*resident_model)->model_id, (*mapped_model)->model_id)
        << "Storage policy must not change semantic identity.";
    ASSERT_FALSE((*resident_model)->occurrences.empty());
    ASSERT_FALSE((*resident_model)->use_observations.empty());
    ASSERT_TRUE((*mapped_model)->query_index.relations_by_occurrence.is_backed());
    ASSERT_TRUE((*mapped_model)->query_index.stable_node_index_rows.is_backed());
    ASSERT_FALSE((*mapped_model)->type_evidence.empty());
    ASSERT_TRUE((*mapped_model)->type_evidence.is_backed());
    ASSERT_TRUE((*mapped_model)->use_observations.is_backed());

    const auto occurrence = static_cast<std::uint32_t>((*resident_model)->occurrences.size() - 1U);
    const auto resident_reference = stable_node_reference(**resident_model, occurrence);
    const auto mapped_reference = stable_node_reference(**mapped_model, occurrence);
    ASSERT_TRUE(resident_reference) << resident_reference.error().message;
    ASSERT_TRUE(mapped_reference) << mapped_reference.error().message;
    EXPECT_EQ(resident_reference->node_anchor, mapped_reference->node_anchor);
    const auto resident_views = resident_service->find_node_views(**resident_model, *resident_reference);
    const auto mapped_views = mapped_service->find_node_views(**mapped_model, *mapped_reference);
    ASSERT_TRUE(resident_views) << resident_views.error().message;
    ASSERT_TRUE(mapped_views) << mapped_views.error().message;
    ASSERT_EQ(resident_views->size(), mapped_views->size());
    ASSERT_FALSE(resident_views->empty());
    EXPECT_EQ(resident_views->front().relation_indexes, mapped_views->front().relation_indexes);
    EXPECT_EQ(resident_views->front().field_indexes, mapped_views->front().field_indexes);
    EXPECT_EQ(resident_views->front().memory_state_fact_indexes,
              mapped_views->front().memory_state_fact_indexes);
    EXPECT_EQ(resident_views->front().points_to_fact_indexes, mapped_views->front().points_to_fact_indexes);
    EXPECT_EQ(resident_views->front().type_evidence_indexes, mapped_views->front().type_evidence_indexes);
    EXPECT_EQ(resident_views->front().frontier_indexes, mapped_views->front().frontier_indexes);

    const auto resident_snapshot = resident_service->encode_snapshot(**resident_model);
    const auto mapped_snapshot = mapped_service->encode_snapshot(**mapped_model);
    ASSERT_TRUE(resident_snapshot) << resident_snapshot.error().message;
    ASSERT_TRUE(mapped_snapshot) << mapped_snapshot.error().message;
    EXPECT_EQ(*resident_snapshot, *mapped_snapshot)
        << "Derived posting storage is excluded from the canonical durable snapshot.";
    const auto decoded = mapped_service->decode_snapshot(*mapped_snapshot);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_TRUE((*decoded)->query_index.relations_by_occurrence.is_backed());
    EXPECT_TRUE((*decoded)->type_evidence.is_backed());
    EXPECT_TRUE((*decoded)->use_observations.is_backed());
    ASSERT_EQ((*decoded)->type_evidence.size(), (*resident_model)->type_evidence.size());
    EXPECT_EQ((*decoded)->type_evidence[0U].kind, (*resident_model)->type_evidence[0U].kind);
    EXPECT_EQ((*decoded)->type_evidence[0U].bit_width, (*resident_model)->type_evidence[0U].bit_width);
    EXPECT_EQ((*decoded)->type_evidence[0U].bound_kind, (*resident_model)->type_evidence[0U].bound_kind);
    ASSERT_EQ((*decoded)->use_observations.size(), (*resident_model)->use_observations.size());
    EXPECT_EQ((*decoded)->use_observations[0U], (*resident_model)->use_observations[0U]);
    const auto decoded_views = mapped_service->find_node_views(**decoded, *mapped_reference);
    ASSERT_TRUE(decoded_views) << decoded_views.error().message;
    ASSERT_EQ(decoded_views->size(), resident_views->size());
    EXPECT_EQ(decoded_views->front().relation_indexes, resident_views->front().relation_indexes);
    EXPECT_EQ(decoded_views->front().field_indexes, resident_views->front().field_indexes);
    EXPECT_EQ(decoded_views->front().type_evidence_indexes, resident_views->front().type_evidence_indexes);
}

/// Verifies Class Recovery compacts detached CFG adjacency, instruction coordinates, and operation membership before
/// reclaiming the remaining block projection after lifetime analysis. A guarded branch exercises both directions of
/// canonical cfg_edges, while an opaque call separates two reads of the same aliased receiver into distinct lifetime
/// epochs. The regression proves that the final operation remains available for frontier explanation and canonical
/// operation order preserves both pre-call and post-call field observations.
TEST(ClassRecoveryResidencyTest, ConsumedCfgBlocksAreReleasedBeforeMemoryProjection) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto input = cfg_projection_lifetime_fixture(0x80fc80U);
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    ASSERT_FALSE((*graph)->blocks.empty()) << "The regression requires owned CFG block storage to reclaim.";
    const auto expected_block_count = (*graph)->blocks.size();
    const auto expected_cfg_edge_count = (*graph)->cfg_edges.size();
    std::uint64_t expected_predecessor_links{};
    std::uint64_t expected_successor_links{};
    std::uint64_t expected_adjacency_capacity_bytes{};
    std::uint64_t expected_instruction_rows{};
    std::uint64_t expected_retained_instruction_rows{};
    std::uint64_t expected_operation_membership_rows{};
    std::uint64_t expected_retained_operation_membership_rows{};
    for (const auto& block : (*graph)->blocks) {
        expected_predecessor_links += block.predecessors.size();
        expected_successor_links += block.successors.size();
        expected_adjacency_capacity_bytes +=
            (block.predecessors.capacity() + block.successors.capacity()) * sizeof(GlobalDfgId);
        expected_instruction_rows += block.instructions.size();
        if (!block.instructions.empty()) {
            const auto entry_instruction = std::ranges::find(block.instructions, (*graph)->function.entry);
            expected_retained_instruction_rows +=
                entry_instruction != block.instructions.end() && *entry_instruction != block.instructions.front()
                    ? 2U
                    : 1U;
        }
        expected_operation_membership_rows += block.operations.size();
        expected_retained_operation_membership_rows += static_cast<std::uint64_t>(!block.operations.empty());
    }
    ASSERT_GT(expected_predecessor_links + expected_successor_links, 0U)
        << "The branch fixture must carry adjacency rows that can be omitted from the detached projection.";
    ASSERT_GT(expected_instruction_rows, expected_retained_instruction_rows)
        << "The fixture must contain non-head instruction addresses that are unnecessary for Class Recovery.";
    ASSERT_EQ((*graph)->call_boundaries.size(), 1U)
        << "An unresolved direct call must create a lifetime boundary inside the multi-operation payload block.";
    ASSERT_GT(expected_operation_membership_rows, expected_retained_operation_membership_rows)
        << "The fixture must contain ordered block operation rows that can be replaced by canonical operation order.";

    const auto model = service->build(*global_dfg, "cfg-projection-release-v1");
    ASSERT_TRUE(model) << model.error().message;
    EXPECT_EQ((*model)->cfg_edge_identities.size(), expected_cfg_edge_count)
        << "Canonical CFG edges retain all semantic identities when block-local adjacency copies are omitted.";
    EXPECT_TRUE(std::ranges::any_of((*model)->fields, [](const SemanticFieldObservation& field) {
        return field.byte_offset == 0x10 && field.guard != "true";
    })) << "The branch-controlled payload observation must retain its nontrivial field guard.";
    std::set<std::uint32_t> payload_lifetime_epochs;
    std::size_t payload_read_count{};
    for (const auto& field : (*model)->fields) {
        if (field.byte_offset != 0x10 || field.is_write || field.owner_group >= (*model)->object_groups.size())
            continue;
        ++payload_read_count;
        payload_lifetime_epochs.insert((*model)->object_groups[field.owner_group].lifetime_epoch);
    }
    EXPECT_GE(payload_read_count, 2U)
        << "The fixture reads the same receiver-relative payload both before and after the opaque call.";
    EXPECT_TRUE(payload_lifetime_epochs.contains(0U))
        << "The first field read must retain the empty pre-call lifetime set.";
    EXPECT_GE(payload_lifetime_epochs.size(), 2U)
        << "The post-call field read must retain the call-delimited lifetime set.";

    const auto captured_spans = spans.spans();
    const auto handoff_span = std::ranges::find(
        captured_spans, "class_recovery.compact_graph_handoff", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(handoff_span, captured_spans.end());
    const auto handoff_metric = [&](std::string_view key) {
        return std::ranges::find_if(handoff_span->attributes, [&](const telemetry::Field& field) {
            return field.key == key;
        });
    };
    const auto omitted_predecessors = handoff_metric("class_recovery.graph_handoff.block_predecessor_links_omitted");
    ASSERT_NE(omitted_predecessors, handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&omitted_predecessors->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&omitted_predecessors->value),
              static_cast<std::int64_t>(expected_predecessor_links));
    const auto omitted_successors = handoff_metric("class_recovery.graph_handoff.block_successor_links_omitted");
    ASSERT_NE(omitted_successors, handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&omitted_successors->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&omitted_successors->value),
              static_cast<std::int64_t>(expected_successor_links));
    const auto avoided_bytes = handoff_metric("class_recovery.graph_handoff.block_adjacency_capacity_bytes_avoided");
    ASSERT_NE(avoided_bytes, handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&avoided_bytes->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&avoided_bytes->value),
              static_cast<std::int64_t>(expected_adjacency_capacity_bytes));
    const auto adjacency_strategy = handoff_metric("class_recovery.graph_handoff.cfg_adjacency_strategy");
    ASSERT_NE(adjacency_strategy, handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&adjacency_strategy->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&adjacency_strategy->value), "canonical_cfg_edges_only");
    const auto instruction_source_rows = handoff_metric("class_recovery.graph_handoff.block_instruction_rows_source");
    ASSERT_NE(instruction_source_rows, handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&instruction_source_rows->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&instruction_source_rows->value),
              static_cast<std::int64_t>(expected_instruction_rows));
    const auto instruction_retained_rows =
        handoff_metric("class_recovery.graph_handoff.block_instruction_rows_retained");
    ASSERT_NE(instruction_retained_rows, handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&instruction_retained_rows->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&instruction_retained_rows->value),
              static_cast<std::int64_t>(expected_retained_instruction_rows));
    const auto instruction_omitted_rows =
        handoff_metric("class_recovery.graph_handoff.block_instruction_rows_omitted");
    ASSERT_NE(instruction_omitted_rows, handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&instruction_omitted_rows->value), nullptr);
    const auto expected_instruction_rows_omitted = expected_instruction_rows - expected_retained_instruction_rows;
    EXPECT_EQ(*std::get_if<std::int64_t>(&instruction_omitted_rows->value),
              static_cast<std::int64_t>(expected_instruction_rows_omitted));
    const auto instruction_bytes_avoided =
        handoff_metric("class_recovery.graph_handoff.block_instruction_payload_bytes_avoided");
    ASSERT_NE(instruction_bytes_avoided, handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&instruction_bytes_avoided->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&instruction_bytes_avoided->value),
              static_cast<std::int64_t>(expected_instruction_rows_omitted * sizeof(Address)));
    const auto instruction_strategy = handoff_metric("class_recovery.graph_handoff.block_instruction_strategy");
    ASSERT_NE(instruction_strategy, handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&instruction_strategy->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&instruction_strategy->value),
              "block_head_plus_function_entry_membership");
    const auto operation_rows_source =
        handoff_metric("class_recovery.graph_handoff.block_operation_membership_rows_source");
    ASSERT_NE(operation_rows_source, handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&operation_rows_source->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&operation_rows_source->value),
              static_cast<std::int64_t>(expected_operation_membership_rows));
    const auto operation_rows_retained =
        handoff_metric("class_recovery.graph_handoff.block_operation_membership_rows_retained");
    ASSERT_NE(operation_rows_retained, handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&operation_rows_retained->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&operation_rows_retained->value),
              static_cast<std::int64_t>(expected_retained_operation_membership_rows));
    const auto operation_rows_omitted =
        handoff_metric("class_recovery.graph_handoff.block_operation_membership_rows_omitted");
    ASSERT_NE(operation_rows_omitted, handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&operation_rows_omitted->value), nullptr);
    const auto expected_operation_membership_rows_omitted =
        expected_operation_membership_rows - expected_retained_operation_membership_rows;
    EXPECT_EQ(*std::get_if<std::int64_t>(&operation_rows_omitted->value),
              static_cast<std::int64_t>(expected_operation_membership_rows_omitted));
    const auto operation_bytes_avoided =
        handoff_metric("class_recovery.graph_handoff.block_operation_membership_payload_bytes_avoided");
    ASSERT_NE(operation_bytes_avoided, handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&operation_bytes_avoided->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&operation_bytes_avoided->value),
              static_cast<std::int64_t>(expected_operation_membership_rows_omitted * sizeof(GlobalDfgId)));
    const auto compacted_functions =
        handoff_metric("class_recovery.graph_handoff.compacted_operation_membership_function_count");
    ASSERT_NE(compacted_functions, handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&compacted_functions->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&compacted_functions->value), 1);
    const auto fallback_functions =
        handoff_metric("class_recovery.graph_handoff.fallback_operation_membership_function_count");
    ASSERT_NE(fallback_functions, handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&fallback_functions->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&fallback_functions->value), 0);
    const auto operation_membership_strategy =
        handoff_metric("class_recovery.graph_handoff.block_operation_membership_strategy");
    ASSERT_NE(operation_membership_strategy, handoff_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&operation_membership_strategy->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&operation_membership_strategy->value),
              "canonical_operation_scan_with_last_operation_for_frontiers");

    const auto handoff_log = std::ranges::find_if(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Detached compact graph facts for semantic staging";
    });
    ASSERT_NE(handoff_log, logs.logs().end());
    const auto logged_instruction_rows = std::ranges::find(
        handoff_log->fields, "block_instruction_rows_omitted", &telemetry::Field::key);
    ASSERT_NE(logged_instruction_rows, handoff_log->fields.end());
    ASSERT_NE(std::get_if<std::int64_t>(&logged_instruction_rows->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&logged_instruction_rows->value),
              static_cast<std::int64_t>(expected_instruction_rows_omitted));
    const auto logged_operation_rows = std::ranges::find(
        handoff_log->fields, "block_operation_membership_rows_omitted", &telemetry::Field::key);
    ASSERT_NE(logged_operation_rows, handoff_log->fields.end());
    ASSERT_NE(std::get_if<std::int64_t>(&logged_operation_rows->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&logged_operation_rows->value),
              static_cast<std::int64_t>(expected_operation_membership_rows_omitted));

    const auto release_span = std::ranges::find(
        captured_spans, "class_recovery.release_consumed_cfg_blocks", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(release_span, captured_spans.end());
    const auto memory_span = std::ranges::find(
        captured_spans, "class_recovery.memory_state_projection", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(memory_span, captured_spans.end());
    const auto released_blocks = std::ranges::find_if(release_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.cfg_block_release.block_count";
    });
    ASSERT_NE(released_blocks, release_span->attributes.end());
    const auto* block_count = std::get_if<std::int64_t>(&released_blocks->value);
    ASSERT_NE(block_count, nullptr);
    EXPECT_EQ(*block_count, static_cast<std::int64_t>(expected_block_count));

    const auto released_bytes = std::ranges::find_if(release_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.cfg_block_release.estimated_bytes";
    });
    ASSERT_NE(released_bytes, release_span->attributes.end());
    const auto* byte_count = std::get_if<std::int64_t>(&released_bytes->value);
    ASSERT_NE(byte_count, nullptr);
    EXPECT_GT(*byte_count, 0)
        << "The release metric accounts for retained block slots and their instruction/operation memberships.";
    const auto released_edge_memberships = std::ranges::find_if(
        release_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.cfg_block_release.edge_membership_count";
        });
    ASSERT_NE(released_edge_memberships, release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&released_edge_memberships->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&released_edge_memberships->value), 0)
        << "Block predecessor/successor links were not copied, while canonical cfg_edges remain represented.";
    const auto released_operation_memberships = std::ranges::find_if(
        release_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.cfg_block_release.operation_membership_count";
        });
    ASSERT_NE(released_operation_memberships, release_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&released_operation_memberships->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&released_operation_memberships->value),
              static_cast<std::int64_t>(expected_retained_operation_membership_rows))
        << "Only each nonempty block's final frontier operation is retained after verified canonical compaction.";

    const auto remaining_blocks = std::ranges::find_if(memory_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.memory_state_projection.remaining_cfg_block_count";
    });
    ASSERT_NE(remaining_blocks, memory_span->attributes.end());
    const auto* remaining_block_count = std::get_if<std::int64_t>(&remaining_blocks->value);
    ASSERT_NE(remaining_block_count, nullptr);
    EXPECT_EQ(*remaining_block_count, 0)
        << "The downstream memory phase must begin after the copied CFG block vectors were reclaimed.";
}

/// Verifies detached memory-access rows are reclaimed only after every raw-access consumer has completed.
/// Three explicit Low P-code LOADs keep the projection nonempty, and the release span reports its exact input count,
/// predecessor count, and empty post-release state independently of span-record collection order.
TEST(ClassRecoveryResidencyTest, ConsumedMemoryAccessesAreReleasedBeforeFieldProjection) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto input = absolute_memory_alias_fixture(0x80fc90U);
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    ASSERT_EQ((*graph)->memory_accesses.size(), 3U)
        << "The fixture's three static LOADs must exercise nonempty detached memory-access storage.";
    const auto expected_access_count = (*graph)->memory_accesses.size();
    std::uint64_t expected_predecessor_count{};
    for (const auto& access : (*graph)->memory_accesses)
        expected_predecessor_count += access.may_reach_accesses.size();

    const auto model = service->build(*global_dfg, "memory-access-release-v1");
    ASSERT_TRUE(model) << model.error().message;

    const auto captured_spans = spans.spans();
    const auto release_span = std::ranges::find(
        captured_spans, "class_recovery.release_consumed_memory_accesses", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(release_span, captured_spans.end());

    // Keep metric lookup local to the release span so the test does not assume captured-span ordering.
    const auto read_count = [&](std::string_view key) {
        return std::ranges::find_if(release_span->attributes, [&](const telemetry::Field& field) {
            return field.key == key;
        });
    };
    const auto released_accesses = read_count("class_recovery.memory_access_release.access_count");
    ASSERT_NE(released_accesses, release_span->attributes.end());
    const auto* access_count = std::get_if<std::int64_t>(&released_accesses->value);
    ASSERT_NE(access_count, nullptr);
    EXPECT_EQ(*access_count, static_cast<std::int64_t>(expected_access_count));

    const auto released_predecessors = read_count("class_recovery.memory_access_release.predecessor_count");
    ASSERT_NE(released_predecessors, release_span->attributes.end());
    const auto* predecessor_count = std::get_if<std::int64_t>(&released_predecessors->value);
    ASSERT_NE(predecessor_count, nullptr);
    EXPECT_EQ(*predecessor_count, static_cast<std::int64_t>(expected_predecessor_count));

    const auto released_bytes = read_count("class_recovery.memory_access_release.estimated_bytes");
    ASSERT_NE(released_bytes, release_span->attributes.end());
    const auto* byte_count = std::get_if<std::int64_t>(&released_bytes->value);
    ASSERT_NE(byte_count, nullptr);
    EXPECT_GT(*byte_count, 0)
        << "The capacity estimate must include the nonempty memory-access row allocation.";

    const auto remaining_accesses = read_count("class_recovery.memory_access_release.remaining_access_count");
    ASSERT_NE(remaining_accesses, release_span->attributes.end());
    const auto* remaining_count = std::get_if<std::int64_t>(&remaining_accesses->value);
    ASSERT_NE(remaining_count, nullptr);
    EXPECT_EQ(*remaining_count, 0)
        << "All raw access rows must be gone after memory-state, use-role, and points-to consumers finish.";
}

/// Verifies graph bodies and bulky FunctionWork rows are released before guard normalization while compact alpha maps
/// survive in a narrow directory through their last use. The model must preserve its scanned rows and field facts.
TEST(ClassRecoveryResidencyTest, GraphProjectionsAreReleasedBeforeGuardNormalization) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto input = absolute_memory_alias_fixture(0x80fca0U);
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    const auto expected_operations = (*graph)->operations.size();
    const auto expected_values = (*graph)->values.size();
    ASSERT_GT(expected_operations, 0U);
    ASSERT_GT(expected_values, 0U);

    const auto model = service->build(*global_dfg, "detached-projection-release-v1");
    ASSERT_TRUE(model) << model.error().message;
    EXPECT_EQ((*model)->statistics.operations_scanned, expected_operations);
    EXPECT_EQ((*model)->statistics.values_scanned, expected_values);

    EXPECT_FALSE((*model)->fields.empty())
        << "Graph-body reclamation must preserve the memory-backed field evidence already transferred to the model.";

    const auto captured_spans = spans.spans();
    const auto graph_release_span = std::ranges::find(
        captured_spans, "class_recovery.release_consumed_graph_projections",
        &telemetry::CapturedSpanRecord::name);
    const auto guard_normalization_span = std::ranges::find(
        captured_spans, "class_recovery.normalize_guard_text", &telemetry::CapturedSpanRecord::name);
    const auto guard_alpha_compaction_span = std::ranges::find(
        captured_spans, "class_recovery.compact_function_work_for_guard_normalization",
        &telemetry::CapturedSpanRecord::name);
    const auto guard_alpha_release_span = std::ranges::find(
        captured_spans, "class_recovery.release_consumed_guard_alpha_slot_directory",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(graph_release_span, captured_spans.end());
    ASSERT_NE(guard_normalization_span, captured_spans.end());
    ASSERT_NE(guard_alpha_compaction_span, captured_spans.end());
    ASSERT_NE(guard_alpha_release_span, captured_spans.end());
    EXPECT_LT(std::ranges::distance(captured_spans.begin(), graph_release_span),
              std::ranges::distance(captured_spans.begin(), guard_alpha_compaction_span))
        << "Graph projections must be released before their remaining alpha maps are moved out of FunctionWork.";
    EXPECT_LT(std::ranges::distance(captured_spans.begin(), guard_alpha_compaction_span),
              std::ranges::distance(captured_spans.begin(), guard_normalization_span))
        << "Bulky FunctionWork rows must be reclaimed before guard normalization starts.";
    EXPECT_LT(std::ranges::distance(captured_spans.begin(), guard_normalization_span),
              std::ranges::distance(captured_spans.begin(), guard_alpha_release_span))
        << "The compact unique-space alpha directory must remain alive through guard normalization and release after.";
    // Keyed lookup avoids coupling the lifecycle regression to attribute registration order.
    const auto metric = [&](std::string_view key) {
        return std::ranges::find_if(graph_release_span->attributes, [&](const telemetry::Field& field) {
            return field.key == key;
        });
    };
    const auto operation_count_field = metric("class_recovery.graph_projection_release.operation_count");
    ASSERT_NE(operation_count_field, graph_release_span->attributes.end());
    const auto* operation_count = std::get_if<std::int64_t>(&operation_count_field->value);
    ASSERT_NE(operation_count, nullptr);
    EXPECT_EQ(*operation_count, static_cast<std::int64_t>(expected_operations));

    const auto value_count_field = metric("class_recovery.graph_projection_release.value_count");
    ASSERT_NE(value_count_field, graph_release_span->attributes.end());
    const auto* value_count = std::get_if<std::int64_t>(&value_count_field->value);
    ASSERT_NE(value_count, nullptr);
    EXPECT_EQ(*value_count, static_cast<std::int64_t>(expected_values));

    const auto estimated_bytes_field = metric("class_recovery.graph_projection_release.estimated_vector_bytes");
    ASSERT_NE(estimated_bytes_field, graph_release_span->attributes.end());
    const auto* estimated_bytes = std::get_if<std::int64_t>(&estimated_bytes_field->value);
    ASSERT_NE(estimated_bytes, nullptr);
    EXPECT_GT(*estimated_bytes, 0)
        << "Graph projection release must account for the nonempty operation/value vector buffers.";

    const auto remaining_count_field = metric("class_recovery.graph_projection_release.remaining_projection_count");
    ASSERT_NE(remaining_count_field, graph_release_span->attributes.end());
    const auto* remaining_count = std::get_if<std::int64_t>(&remaining_count_field->value);
    ASSERT_NE(remaining_count, nullptr);
    EXPECT_EQ(*remaining_count, 0)
        << "Every detached graph projection must be gone before guard normalization begins.";

    const auto retained_work_field = metric("class_recovery.graph_projection_release.retained_function_work_count");
    ASSERT_NE(retained_work_field, graph_release_span->attributes.end());
    const auto* retained_work_count = std::get_if<std::int64_t>(&retained_work_field->value);
    ASSERT_NE(retained_work_count, nullptr);
    EXPECT_GT(*retained_work_count, 0)
        << "The source work records remain populated until their alpha maps are transferred to the compact directory.";

    const auto compacted_function_count = std::ranges::find_if(
        guard_alpha_compaction_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.guard_alpha_compaction.function_count";
        });
    ASSERT_NE(compacted_function_count, guard_alpha_compaction_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&compacted_function_count->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&compacted_function_count->value),
              static_cast<std::int64_t>((*model)->functions.size()));
    const auto compacted_directory_count = std::ranges::find_if(
        guard_alpha_compaction_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.guard_alpha_compaction.retained_directory_entry_count";
        });
    ASSERT_NE(compacted_directory_count, guard_alpha_compaction_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&compacted_directory_count->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&compacted_directory_count->value),
              static_cast<std::int64_t>((*model)->functions.size()));
    const auto compacted_work_remainder = std::ranges::find_if(
        guard_alpha_compaction_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.guard_alpha_compaction.remaining_function_work_count";
        });
    ASSERT_NE(compacted_work_remainder, guard_alpha_compaction_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&compacted_work_remainder->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&compacted_work_remainder->value), 0)
        << "No heavy per-function work row should survive into guard normalization.";
    const auto estimated_reclaimed_bytes = std::ranges::find_if(
        guard_alpha_compaction_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.guard_alpha_compaction.estimated_reclaimed_container_bytes";
        });
    ASSERT_NE(estimated_reclaimed_bytes, guard_alpha_compaction_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&estimated_reclaimed_bytes->value), nullptr);
    EXPECT_GT(*std::get_if<std::int64_t>(&estimated_reclaimed_bytes->value), 0)
        << "The compact alpha directory must replace a measurably larger outer FunctionWork allocation.";
    const auto compacted_index_parity = std::ranges::find_if(
        guard_alpha_compaction_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.guard_alpha_compaction.function_order_matches_manifest";
        });
    ASSERT_NE(compacted_index_parity, guard_alpha_compaction_span->attributes.end());
    ASSERT_NE(std::get_if<bool>(&compacted_index_parity->value), nullptr);
    EXPECT_TRUE(*std::get_if<bool>(&compacted_index_parity->value));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [&](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            log.message != "Compacted function work to guard alpha-slot directory")
            return false;
        const auto bytes = std::ranges::find(log.fields, "estimated_reclaimed_container_bytes", &telemetry::Field::key);
        const auto remaining = std::ranges::find(log.fields, "remaining_function_work_count", &telemetry::Field::key);
        return bytes != log.fields.end() && std::get_if<std::int64_t>(&bytes->value) != nullptr &&
               *std::get_if<std::int64_t>(&bytes->value) > 0 && remaining != log.fields.end() &&
               std::get_if<std::int64_t>(&remaining->value) != nullptr &&
               *std::get_if<std::int64_t>(&remaining->value) == 0;
    })) << "The lifecycle log must record positive row-container reclamation and an empty FunctionWork vector.";

    const auto normalized_projection_count = std::ranges::find_if(
        guard_normalization_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.guard_normalization.remaining_graph_projection_count";
        });
    ASSERT_NE(normalized_projection_count, guard_normalization_span->attributes.end());
    const auto* projections_during_normalization = std::get_if<std::int64_t>(&normalized_projection_count->value);
    ASSERT_NE(projections_during_normalization, nullptr);
    EXPECT_EQ(*projections_during_normalization, 0);

    const auto avoided_pointer_rows = std::ranges::find_if(
        guard_normalization_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.guard_normalization.pointer_directory_entries_avoided";
        });
    ASSERT_NE(avoided_pointer_rows, guard_normalization_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&avoided_pointer_rows->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&avoided_pointer_rows->value),
              static_cast<std::int64_t>((*model)->functions.size()))
        << "The removed pointer directory would have one row for each published function.";
    const auto lookup_strategy = std::ranges::find_if(
        guard_normalization_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.guard_normalization.lookup_strategy";
        });
    ASSERT_NE(lookup_strategy, guard_normalization_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&lookup_strategy->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&lookup_strategy->value),
              "checked_sorted_guard_alpha_slot_directory_position");

    const auto build_span = std::ranges::find(captured_spans, "class_recovery.build",
                                              &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, captured_spans.end());
    const auto build_avoided_rows = std::ranges::find_if(
        build_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.function_work_lookup.pointer_directory_entries_avoided";
        });
    ASSERT_NE(build_avoided_rows, build_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&build_avoided_rows->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&build_avoided_rows->value),
              static_cast<std::int64_t>((*model)->functions.size()));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [&](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            !log.message.starts_with("Program Semantic Model build"))
            return false;
        const auto field = std::ranges::find(
            log.fields, "function_work_lookup_pointer_directory_entries_avoided", &telemetry::Field::key);
        return field != log.fields.end() && std::get_if<std::int64_t>(&field->value) != nullptr &&
               *std::get_if<std::int64_t>(&field->value) ==
                   static_cast<std::int64_t>((*model)->functions.size());
    })) << "The completion log must report the same exact avoided work-pointer rows.";

    const auto remaining_alpha_directory_field = std::ranges::find_if(
        guard_alpha_release_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.guard_alpha_slot_directory_release.remaining_function_count";
        });
    ASSERT_NE(remaining_alpha_directory_field, guard_alpha_release_span->attributes.end());
    const auto* remaining_alpha_directory_count =
        std::get_if<std::int64_t>(&remaining_alpha_directory_field->value);
    ASSERT_NE(remaining_alpha_directory_count, nullptr);
    EXPECT_EQ(*remaining_alpha_directory_count, 0)
        << "Function-local normalization maps are reclaimed after their last guard-text consumer.";
    const auto remaining_alpha_slot_field = std::ranges::find_if(
        guard_alpha_release_span->attributes, [](const telemetry::Field& field) {
            return field.key == "class_recovery.guard_alpha_slot_directory_release.remaining_unique_slot_count";
        });
    ASSERT_NE(remaining_alpha_slot_field, guard_alpha_release_span->attributes.end());
    const auto* remaining_alpha_slot_count = std::get_if<std::int64_t>(&remaining_alpha_slot_field->value);
    ASSERT_NE(remaining_alpha_slot_count, nullptr);
    EXPECT_EQ(*remaining_alpha_slot_count, 0)
        << "No nested unique-space range rows should remain after the alpha directory is swapped out.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [&](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            log.message != "Released consumed guard alpha-slot directory")
            return false;
        const auto remaining_functions =
            std::ranges::find(log.fields, "remaining_function_count", &telemetry::Field::key);
        const auto remaining_slots =
            std::ranges::find(log.fields, "remaining_unique_slot_count", &telemetry::Field::key);
        return remaining_functions != log.fields.end() &&
               std::get_if<std::int64_t>(&remaining_functions->value) != nullptr &&
               *std::get_if<std::int64_t>(&remaining_functions->value) == 0 &&
               remaining_slots != log.fields.end() && std::get_if<std::int64_t>(&remaining_slots->value) != nullptr &&
               *std::get_if<std::int64_t>(&remaining_slots->value) == 0;
    })) << "The lifecycle log must confirm that both the directory and all nested slot rows are gone.";
}

/// Verifies the temporary access-to-field join uses a compact sorted array, is released after its final discriminator
/// consumer, and does not lose memory-field evidence. Three statically addressed LOADs exercise packed-flow,
/// contextual, and discriminator lookup paths; lifecycle assertions ensure the release precedes memory-state work.
TEST(ClassRecoveryResidencyTest, FieldAccessIndexUsesCompactRowsAndPreservesObservations) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(absolute_memory_alias_fixture(0x80fcb0U));
    ASSERT_TRUE(graph) << graph.error().message;
    ASSERT_EQ((*graph)->memory_accesses.size(), 3U)
        << "The fixture must create three raw memory accesses that should map to field observations.";

    const auto model = service->build(*global_dfg, "compact-field-access-index-v1");
    ASSERT_TRUE(model) << model.error().message;

    // The source fixture has three independent exact-address reads; each must survive under its physical RAM root.
    std::size_t fixture_field_count{};
    for (const auto& field : (*model)->fields) {
        if (field.owner_group >= (*model)->object_groups.size())
            continue;
        const auto& group = (*model)->object_groups[field.owner_group];
        if (group.origin && group.origin->address && group.origin->address->space == AddressSpaceId{"ram"} &&
            (group.origin->address->offset == 0xa100U || group.origin->address->offset == 0xa102U ||
             group.origin->address->offset == 0xa108U))
            ++fixture_field_count;
    }
    EXPECT_EQ(fixture_field_count, 3U)
        << "Compact lookup must preserve the three machine-backed memory observations at their original offsets.";

    const auto captured_spans = spans.spans();
    const auto compact_span = std::ranges::find(
        captured_spans, "class_recovery.compact_field_index", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(compact_span, captured_spans.end());
    const auto metric = [&](std::string_view key) {
        return std::ranges::find_if(compact_span->attributes, [&](const telemetry::Field& field) {
            return field.key == key;
        });
    };
    const auto row_count_field = metric("class_recovery.field_index.row_count");
    ASSERT_NE(row_count_field, compact_span->attributes.end());
    const auto* row_count = std::get_if<std::int64_t>(&row_count_field->value);
    ASSERT_NE(row_count, nullptr);
    EXPECT_EQ(*row_count, 3)
        << "Only the three fixture accesses should need local access-to-field join rows.";

    const auto capacity_field = metric("class_recovery.field_index.estimated_capacity_bytes");
    ASSERT_NE(capacity_field, compact_span->attributes.end());
    const auto* capacity_bytes = std::get_if<std::int64_t>(&capacity_field->value);
    ASSERT_NE(capacity_bytes, nullptr);
    EXPECT_GE(*capacity_bytes, *row_count * static_cast<std::int64_t>(sizeof(std::pair<GlobalDfgId, std::uint32_t>)))
        << "The vector-capacity estimate must at least cover every compact pair stored in the index.";

    const auto duplicate_count_field = metric("class_recovery.field_index.duplicate_access_id_count");
    ASSERT_NE(duplicate_count_field, compact_span->attributes.end());
    const auto* duplicate_count = std::get_if<std::int64_t>(&duplicate_count_field->value);
    ASSERT_NE(duplicate_count, nullptr);
    EXPECT_EQ(*duplicate_count, 0)
        << "One canonical Global DFG access must not map to multiple initial field rows.";

    const auto field_index_release_span = std::ranges::find(
        captured_spans, "class_recovery.release_consumed_field_indexes", &telemetry::CapturedSpanRecord::name);
    const auto memory_state_span = std::ranges::find(
        captured_spans, "class_recovery.memory_state_projection", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(field_index_release_span, captured_spans.end());
    ASSERT_NE(memory_state_span, captured_spans.end());
    EXPECT_LT(std::ranges::distance(captured_spans.begin(), field_index_release_span),
              std::ranges::distance(captured_spans.begin(), memory_state_span))
        << "The access-to-field directory must be reclaimed before memory-state projection starts.";
    const auto release_metric = [&](std::string_view key) {
        return std::ranges::find_if(field_index_release_span->attributes, [&](const telemetry::Field& field) {
            return field.key == key;
        });
    };
    const auto released_rows_field = release_metric("class_recovery.field_index_release.row_count");
    ASSERT_NE(released_rows_field, field_index_release_span->attributes.end());
    const auto* released_rows = std::get_if<std::int64_t>(&released_rows_field->value);
    ASSERT_NE(released_rows, nullptr);
    EXPECT_EQ(*released_rows, *row_count)
        << "Every compact access-to-field association must be counted exactly once at release.";

    const auto release_capacity_field = release_metric(
        "class_recovery.field_index_release.estimated_capacity_bytes");
    ASSERT_NE(release_capacity_field, field_index_release_span->attributes.end());
    const auto* release_capacity_bytes = std::get_if<std::int64_t>(&release_capacity_field->value);
    ASSERT_NE(release_capacity_bytes, nullptr);
    EXPECT_GE(*release_capacity_bytes,
              *released_rows * static_cast<std::int64_t>(sizeof(std::pair<GlobalDfgId, std::uint32_t>)));

    const auto remaining_rows_field = release_metric("class_recovery.field_index_release.remaining_row_count");
    ASSERT_NE(remaining_rows_field, field_index_release_span->attributes.end());
    const auto* remaining_rows = std::get_if<std::int64_t>(&remaining_rows_field->value);
    ASSERT_NE(remaining_rows, nullptr);
    EXPECT_EQ(*remaining_rows, 0);
    const auto release_strategy_field = release_metric("class_recovery.field_index_release.strategy");
    ASSERT_NE(release_strategy_field, field_index_release_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&release_strategy_field->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&release_strategy_field->value),
              "swap_after_discriminator_projection");

    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [&](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" || log.message != "Released consumed access-to-field indexes")
            return false;
        const auto rows = std::ranges::find(log.fields, "row_count", &telemetry::Field::key);
        const auto remaining = std::ranges::find(log.fields, "remaining_row_count", &telemetry::Field::key);
        return rows != log.fields.end() && remaining != log.fields.end() &&
               std::get_if<std::int64_t>(&rows->value) != nullptr &&
               *std::get_if<std::int64_t>(&rows->value) == *released_rows &&
               std::get_if<std::int64_t>(&remaining->value) != nullptr &&
               *std::get_if<std::int64_t>(&remaining->value) == 0;
    })) << "The lifecycle log must agree with the exact released and remaining row counts.";
}

/// Verifies ABI metadata participates in durable function provenance even when the Low P-code bytes stay identical.
/// A convention profile can change argument, return, stack, or preserved-register interpretation, so source-node
/// references from the previous profile must not silently resolve into the replacement semantic model.
TEST(ClassRecoveryIdentityTest, CallingConventionChangeInvalidatesFunctionContentIdentity) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());

    auto original = arithmetic_fixture(0x80fb00U);
    original.calling_convention_profile = **profile_result;
    const auto original_graph = global_dfg->build_function(original);
    ASSERT_TRUE(original_graph) << original_graph.error().message;
    const auto original_model = service->build(*global_dfg, "abi-profile-identity-v1");
    ASSERT_TRUE(original_model) << original_model.error().message;

    auto changed_profile = **profile_result;
    ASSERT_FALSE(changed_profile.argument_register_slots.empty());
    const auto unchanged_profile_id = changed_profile.id;
    // Preserve the profile label so this test proves the field values, rather than just the caller-chosen ID, bind identity.
    changed_profile.argument_register_slots.front().storage.offset += 0x1000U;
    auto replacement = arithmetic_fixture(0x80fb00U);
    replacement.calling_convention_profile = std::move(changed_profile);
    const auto replacement_graph = global_dfg->build_function(replacement);
    ASSERT_TRUE(replacement_graph) << replacement_graph.error().message;
    const auto replacement_model = service->build(*global_dfg, "abi-profile-identity-v1");
    ASSERT_TRUE(replacement_model) << replacement_model.error().message;

    ASSERT_TRUE((*original_model)->functions.front().calling_convention_profile);
    ASSERT_TRUE((*replacement_model)->functions.front().calling_convention_profile);
    EXPECT_EQ((*original_model)->functions.front().calling_convention_profile->id, unchanged_profile_id);
    EXPECT_EQ((*replacement_model)->functions.front().calling_convention_profile->id, unchanged_profile_id);
    EXPECT_NE((*original_model)->functions.front().function_content_id,
              (*replacement_model)->functions.front().function_content_id);
    EXPECT_NE((*original_model)->model_id, (*replacement_model)->model_id);
}

/// Verifies machine-effect facts participate in content-qualified node provenance even with identical Low P-code.
/// Stack-pointer and preserved-register rules change how call and memory effects are interpreted, so old node handles
/// cannot be reused after an effect profile is attached or replaced.
TEST(ClassRecoveryIdentityTest, MachineEffectProfileChangeInvalidatesFunctionContentIdentity) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t entry = 0x80fc00U;

    auto original = arithmetic_fixture(entry);
    GlobalDfgMachineEffectProfile effect_profile;
    effect_profile.id = "fixture-stack-effect-v1";
    effect_profile.return_address_size = 8U;
    effect_profile.stack_pointer = StorageLocation{"register", 0x20U, 8U};
    effect_profile.convention_is_established = true;
    original.effect_profile = effect_profile;
    const auto original_graph = global_dfg->build_function(original);
    ASSERT_TRUE(original_graph) << original_graph.error().message;
    const auto original_model = service->build(*global_dfg, "effect-profile-identity-v1");
    ASSERT_TRUE(original_model) << original_model.error().message;

    auto replacement = arithmetic_fixture(entry);
    auto changed_effect_profile = effect_profile;
    changed_effect_profile.stack_pointer->offset += 8U;
    replacement.effect_profile = std::move(changed_effect_profile);
    const auto replacement_graph = global_dfg->build_function(replacement);
    ASSERT_TRUE(replacement_graph) << replacement_graph.error().message;
    const auto replacement_model = service->build(*global_dfg, "effect-profile-identity-v1");
    ASSERT_TRUE(replacement_model) << replacement_model.error().message;

    ASSERT_TRUE((*original_model)->functions.front().machine_effect_profile);
    ASSERT_TRUE((*replacement_model)->functions.front().machine_effect_profile);
    EXPECT_EQ((*original_model)->functions.front().machine_effect_profile->id,
              (*replacement_model)->functions.front().machine_effect_profile->id);
    EXPECT_NE((*original_model)->functions.front().function_content_id,
              (*replacement_model)->functions.front().function_content_id);
    EXPECT_NE((*original_model)->model_id, (*replacement_model)->model_id);
}

/// Verifies ABI, machine-effect, and byte-order assumptions remain directly queryable after graph eviction.
/// The graph's content digest alone is not an inspectable substitute for the concrete rules clients need to review.
TEST(ClassRecoverySnapshotTest, PersistsInspectableFunctionMachineProfiles) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto abi_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(abi_result) << abi_result.error().message;
    ASSERT_TRUE(abi_result->has_value());

    constexpr std::uint64_t entry = 0x80faf0U;
    auto input = arithmetic_fixture(entry);
    input.calling_convention_profile = **abi_result;
    input.memory_big_endian = false;
    GlobalDfgMachineEffectProfile effect_profile;
    effect_profile.id = "fixture-machine-effect-v1";
    effect_profile.return_address_size = 8U;
    effect_profile.stack_pointer = StorageLocation{"register", 0x20U, 8U};
    effect_profile.preserved_storage.push_back(StorageLocation{"register", 0x30U, 8U});
    effect_profile.volatile_storage.push_back(StorageLocation{"register", 0x08U, 8U});
    effect_profile.register_write_rules.push_back(GlobalDfgRegisterWriteRule{
        StorageLocation{"register", 0x08U, 4U}, StorageLocation{"register", 0x08U, 8U},
        GlobalDfgRegisterWriteMode::zero_extend_high_bits});
    effect_profile.convention_is_established = true;
    input.effect_profile = effect_profile;
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;

    const auto model = service->build(*global_dfg, "inspectable-machine-profile-v1");
    ASSERT_TRUE(model) << model.error().message;
    ASSERT_EQ((*model)->functions.size(), 1U);
    const auto& manifest = (*model)->functions.front();
    ASSERT_TRUE(manifest.calling_convention_profile);
    ASSERT_TRUE(manifest.machine_effect_profile);
    ASSERT_TRUE(manifest.memory_big_endian.has_value());
    EXPECT_EQ(*manifest.calling_convention_profile, **abi_result);
    EXPECT_EQ(*manifest.memory_big_endian, false);
    EXPECT_EQ(manifest.machine_effect_profile->id, effect_profile.id);
    EXPECT_EQ(manifest.machine_effect_profile->return_address_size, effect_profile.return_address_size);
    EXPECT_EQ(manifest.machine_effect_profile->stack_pointer, effect_profile.stack_pointer);
    EXPECT_EQ(manifest.machine_effect_profile->preserved_storage, effect_profile.preserved_storage);
    EXPECT_EQ(manifest.machine_effect_profile->volatile_storage, effect_profile.volatile_storage);
    ASSERT_EQ(manifest.machine_effect_profile->register_write_rules.size(), 1U);
    EXPECT_EQ(manifest.machine_effect_profile->register_write_rules.front().written_storage,
              effect_profile.register_write_rules.front().written_storage);
    EXPECT_EQ(manifest.machine_effect_profile->register_write_rules.front().full_storage,
              effect_profile.register_write_rules.front().full_storage);
    EXPECT_EQ(manifest.machine_effect_profile->register_write_rules.front().mode,
              effect_profile.register_write_rules.front().mode);
    EXPECT_TRUE(manifest.machine_effect_profile->convention_is_established);

    const auto encoded = service->encode_snapshot(**model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":46"), std::string::npos);
    EXPECT_NE(encoded->find("\"calling_convention_profile\""), std::string::npos);
    EXPECT_NE(encoded->find("\"machine_effect_profile\""), std::string::npos);
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_EQ((*decoded)->functions.size(), 1U);
    const auto& restored = (*decoded)->functions.front();
    EXPECT_EQ(restored.calling_convention_profile, manifest.calling_convention_profile);
    EXPECT_EQ(restored.memory_big_endian, manifest.memory_big_endian);
    ASSERT_TRUE(restored.machine_effect_profile);
    EXPECT_EQ(restored.machine_effect_profile->id, manifest.machine_effect_profile->id);
    EXPECT_EQ(restored.machine_effect_profile->return_address_size,
              manifest.machine_effect_profile->return_address_size);
    EXPECT_EQ(restored.machine_effect_profile->stack_pointer, manifest.machine_effect_profile->stack_pointer);
    EXPECT_EQ(restored.machine_effect_profile->preserved_storage,
              manifest.machine_effect_profile->preserved_storage);
    EXPECT_EQ(restored.machine_effect_profile->volatile_storage,
              manifest.machine_effect_profile->volatile_storage);
    ASSERT_EQ(restored.machine_effect_profile->register_write_rules.size(),
              manifest.machine_effect_profile->register_write_rules.size());
    for (std::size_t index = 0U; index < restored.machine_effect_profile->register_write_rules.size(); ++index) {
        const auto& actual = restored.machine_effect_profile->register_write_rules[index];
        const auto& expected = manifest.machine_effect_profile->register_write_rules[index];
        EXPECT_EQ(actual.written_storage, expected.written_storage);
        EXPECT_EQ(actual.full_storage, expected.full_storage);
        EXPECT_EQ(actual.mode, expected.mode);
    }
    EXPECT_EQ(restored.machine_effect_profile->convention_is_established,
              manifest.machine_effect_profile->convention_is_established);

    const auto schema_v18 = schema_v18_snapshot_from_v19(*encoded);
    ASSERT_TRUE(schema_v18);
    const auto migrated_v18 = service->decode_snapshot(*schema_v18);
    ASSERT_TRUE(migrated_v18) << migrated_v18.error().message;
    ASSERT_EQ((*migrated_v18)->functions.size(), 1U);
    EXPECT_TRUE((*migrated_v18)->functions.front().calling_convention_profile)
        << "Schema v18 already persisted typed ABI facts and must preserve them during the v19 mapping migration.";
    EXPECT_TRUE((*migrated_v18)->source_manifest.modules.empty())
        << "Schema v18 did not retain module mappings, so migration must leave them unknown.";

    auto prior_schema = schema_v17_snapshot_from_v18(*encoded);
    ASSERT_TRUE(prior_schema);
    const auto migrated = service->decode_snapshot(*prior_schema);
    ASSERT_TRUE(migrated) << migrated.error().message;
    ASSERT_EQ((*migrated)->functions.size(), 1U);
    EXPECT_FALSE((*migrated)->functions.front().calling_convention_profile);
    EXPECT_FALSE((*migrated)->functions.front().machine_effect_profile);
    EXPECT_FALSE((*migrated)->functions.front().memory_big_endian.has_value())
        << "Schema v17 had no typed machine-profile manifest, so migration must preserve that absence as unknown.";

    auto malformed = *encoded;
    const auto invalid_id = malformed.find("fixture-machine-effect-v1");
    ASSERT_NE(invalid_id, std::string::npos);
    malformed.replace(invalid_id, std::string_view{"fixture-machine-effect-v1"}.size(), "");
    EXPECT_FALSE(service->decode_snapshot(malformed))
        << "A snapshot cannot retain a present machine-effect profile with no stable profile identity.";
    const auto build_span = std::ranges::find(spans.spans(), "class_recovery.build",
                                              &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end());
    const auto profile_count = std::ranges::find(build_span->attributes,
                                                 "class_recovery.machine_profile_function_count",
                                                 &telemetry::Field::key);
    ASSERT_NE(profile_count, build_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&profile_count->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&profile_count->value), 1);
}

/// Verifies deterministic build controls survive snapshots without being confused with semantic-result identity.
/// The same small graph is analyzed under two nonbinding work budgets, so its facts stay identical while the
/// persisted policy fingerprint changes; schema-v15 migration intentionally reports the formerly absent policy as
/// unknown instead of inventing default settings.
TEST(ClassRecoverySnapshotTest, PersistsAndValidatesBuildPolicyManifest) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t entry = 0x80fe00U;
    const auto graph = global_dfg->build_function(arithmetic_fixture(entry));
    ASSERT_TRUE(graph) << graph.error().message;

    ClassRecoveryBuildPolicy first_policy;
    first_policy.maximum_work_items = 10000000U;
    first_policy.query.maximum_visited_states = 2048U;
    first_policy.query.maximum_call_depth = 5U;
    const auto first_model = service->build(*global_dfg, "policy-manifest-v1", first_policy);
    ASSERT_TRUE(first_model) << first_model.error().message;
    ASSERT_TRUE((*first_model)->build_policy_manifest);
    const auto& captured = *(*first_model)->build_policy_manifest;
    EXPECT_EQ(captured.maximum_work_items, first_policy.maximum_work_items);
    EXPECT_EQ(captured.query_maximum_visited_states, first_policy.query.maximum_visited_states);
    EXPECT_EQ(captured.query_maximum_call_depth, first_policy.query.maximum_call_depth);
    EXPECT_EQ(captured.query_return_resolution_mode, first_policy.query.return_resolution_mode);
    EXPECT_TRUE(captured.allow_partial_results);
    EXPECT_TRUE(captured.policy_id.starts_with("psm-build-policy-sha256-v1-"));

    const auto encoded = service->encode_snapshot(**first_model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":46"), std::string::npos);
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_TRUE((*decoded)->build_policy_manifest);
    EXPECT_EQ(*(*decoded)->build_policy_manifest, captured)
        << "Snapshot reload must preserve the exact deterministic analysis controls and their fingerprint.";

    auto equivalent_policy = first_policy;
    ++equivalent_policy.maximum_work_items;
    const auto equivalent_model = service->build(*global_dfg, "policy-manifest-v1", equivalent_policy);
    ASSERT_TRUE(equivalent_model) << equivalent_model.error().message;
    ASSERT_TRUE((*equivalent_model)->build_policy_manifest);
    EXPECT_EQ((*equivalent_model)->model_id, (*first_model)->model_id)
        << "Equivalent published facts keep one semantic model identity even if a nonbinding budget differs.";
    EXPECT_NE((*equivalent_model)->build_policy_manifest->policy_id, captured.policy_id)
        << "The separate build-policy identity records how those equal facts were obtained.";

    auto tampered_policy = *encoded;
    const auto work_limit_marker = tampered_policy.find("\"maximum_work_items\":");
    ASSERT_NE(work_limit_marker, std::string::npos);
    const auto work_limit_start = work_limit_marker + std::string_view{"\"maximum_work_items\":"}.size();
    const auto work_limit_end = tampered_policy.find_first_not_of("0123456789", work_limit_start);
    ASSERT_NE(work_limit_end, std::string::npos);
    tampered_policy.replace(work_limit_start, work_limit_end - work_limit_start, "10000001");
    const auto rejected_tampering = service->decode_snapshot(tampered_policy);
    ASSERT_FALSE(rejected_tampering);
    EXPECT_EQ(rejected_tampering.error().code, recode::core::DiagnosticCode::invalid_argument)
        << "A persisted policy row cannot be edited without also invalidating its manifest digest.";

    auto inconsistent_model = **first_model;
    ++inconsistent_model.build_policy_manifest->maximum_occurrences;
    const auto rejected_encoding = service->encode_snapshot(inconsistent_model);
    ASSERT_FALSE(rejected_encoding);
    EXPECT_EQ(rejected_encoding.error().code, recode::core::DiagnosticCode::invalid_argument)
        << "In-memory policy edits must be caught before publishing a snapshot.";

    const auto prior_schema = schema_v15_snapshot_from_v17(*encoded);
    ASSERT_TRUE(prior_schema);
    const auto migrated = service->decode_snapshot(*prior_schema);
    ASSERT_TRUE(migrated) << migrated.error().message;
    EXPECT_FALSE((*migrated)->build_policy_manifest)
        << "Schema v15 did not record these controls, so migration must preserve their unknown status.";
    EXPECT_TRUE((*migrated)->model_id.starts_with("psm-model-sha256-v12-"))
        << "The migrated snapshot must retain its historical content-ID algorithm because it has no body manifest.";
    EXPECT_NE((*migrated)->model_id, (*first_model)->model_id)
        << "A legacy snapshot without source-body facts cannot claim the current provenance-qualified identity.";
    ASSERT_EQ((*migrated)->functions.size(), (*first_model)->functions.size());
    EXPECT_EQ((*migrated)->functions.front().operation_count, (*first_model)->functions.front().operation_count);
    EXPECT_EQ((*migrated)->functions.front().value_count, (*first_model)->functions.front().value_count);
    EXPECT_EQ((*migrated)->occurrences.size(), (*first_model)->occurrences.size());
    EXPECT_EQ((*migrated)->exact_value_groups.size(), (*first_model)->exact_value_groups.size());
    EXPECT_EQ((*migrated)->semantic_domains.size(), (*first_model)->semantic_domains.size());
    EXPECT_EQ((*migrated)->object_groups.size(), (*first_model)->object_groups.size());
    EXPECT_EQ((*migrated)->fields.size(), (*first_model)->fields.size());
    EXPECT_EQ((*migrated)->memory_state_facts.size(), (*first_model)->memory_state_facts.size());
    EXPECT_EQ((*migrated)->relations.size(), (*first_model)->relations.size());
    EXPECT_EQ((*migrated)->type_evidence.size(), (*first_model)->type_evidence.size())
        << "Dropping provenance-only schema additions must leave every semantic row inventory unchanged.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "class_recovery.decode_snapshot" || span.outcome != "error")
            return false;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
            return attribute.key == "recode.error.stage" &&
                   std::get_if<std::string>(&attribute.value) &&
                   *std::get_if<std::string>(&attribute.value) == "validate_build_policy_manifest";
        });
    })) << "Tampered manifest metadata must leave a typed diagnostic on the snapshot boundary span.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "class_recovery.decode_snapshot" || span.outcome != "ok")
            return false;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
            return attribute.key == "class_recovery.build_policy_manifest_present" &&
                   std::get_if<bool>(&attribute.value) && *std::get_if<bool>(&attribute.value);
        });
    })) << "Current snapshot reloads report that deterministic build-policy provenance is available.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "class_recovery.encode_snapshot" || span.outcome != "error")
            return false;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
            return attribute.key == "recode.error.stage" &&
                   std::get_if<std::string>(&attribute.value) &&
                   *std::get_if<std::string>(&attribute.value) == "validate_build_policy_manifest";
        });
    })) << "The encode span identifies policy-manifest validation failures at the snapshot boundary.";
}

/// Persists grouped relation provenance in schema v46 and refuses to invent old groupings during migration.
TEST(ClassRecoverySnapshotTest, RoundTripsRelationSupportBundlesAndMarksLegacyGroupingUnknown) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph = global_dfg->build_function(arithmetic_fixture(0x8d0000U));
    ASSERT_TRUE(graph) << graph.error().message;
    const auto built = service->build(*global_dfg, "relation-support-bundles-snapshot-v1");
    ASSERT_TRUE(built) << built.error().message;
    ASSERT_NE(*built, nullptr);
    const auto& model = **built;
    std::optional<SemanticRelationFact> source_relation;
    for (auto relation : model.relations) {
        if (!relation.support_occurrences.empty() && !relation.support_bundles.empty()) {
            source_relation = std::move(relation);
            break;
        }
    }
    ASSERT_TRUE(source_relation)
        << "The Low P-code fixture must produce provenance-bearing relation rows.";

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":46"), std::string::npos);
    EXPECT_NE(encoded->find("\"support_bundles\":"), std::string::npos);
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_EQ((*decoded)->model_id, model.model_id);
    ASSERT_EQ((*decoded)->relations.size(), model.relations.size());
    for (std::size_t index = 0U; index < model.relations.size(); ++index) {
        const auto expected = model.relations.view(index);
        const auto actual = (*decoded)->relations.view(index);
        EXPECT_EQ(actual.support_bundles_complete, expected.support_bundles_complete);
        EXPECT_TRUE(std::ranges::equal(actual.support_occurrences, expected.support_occurrences));
        ASSERT_EQ(actual.support_bundle_rows.size(), expected.support_bundle_rows.size());
        for (std::size_t bundle_index = 0U; bundle_index < expected.support_bundle_rows.size(); ++bundle_index)
            EXPECT_TRUE(std::ranges::equal(actual.support_bundle(bundle_index), expected.support_bundle(bundle_index)));
    }
    const auto canonical_round_trip = service->encode_snapshot(**decoded);
    ASSERT_TRUE(canonical_round_trip) << canonical_round_trip.error().message;
    EXPECT_EQ(*canonical_round_trip, *encoded);

    auto malformed_v46 = *encoded;
    ASSERT_TRUE(erase_json_property(malformed_v46, "support_bundles"));
    EXPECT_FALSE(service->decode_snapshot(malformed_v46))
        << "Schema v46 cannot silently accept relation rows with absent provenance-group arrays.";

    auto legacy_v45 = *encoded;
    const auto schema_marker = legacy_v45.find("\"schema\":46");
    ASSERT_NE(schema_marker, std::string::npos);
    legacy_v45.replace(schema_marker, std::string_view{"\"schema\":46"}.size(), "\"schema\":45");
    ASSERT_TRUE(erase_json_property(legacy_v45, "support_bundles"));
    ASSERT_TRUE(erase_json_property(legacy_v45, "support_bundles_complete"));
    const auto legacy_decoded = service->decode_snapshot(legacy_v45);
    ASSERT_TRUE(legacy_decoded) << legacy_decoded.error().message;
    std::optional<SemanticRelationFact> matching_legacy_relation;
    for (auto relation : (*legacy_decoded)->relations) {
        if (relation.kind == source_relation->kind &&
            relation.source_occurrence == source_relation->source_occurrence &&
            relation.destination_occurrence == source_relation->destination_occurrence) {
            matching_legacy_relation = std::move(relation);
            break;
        }
    }
    ASSERT_TRUE(matching_legacy_relation);
    EXPECT_FALSE(matching_legacy_relation->support_bundles_complete);
    EXPECT_TRUE(std::ranges::equal(matching_legacy_relation->support_occurrences,
                                   source_relation->support_occurrences));
    EXPECT_TRUE(matching_legacy_relation->support_bundles.empty());
    const auto migrated_round_trip = service->encode_snapshot(**legacy_decoded);
    ASSERT_TRUE(migrated_round_trip) << migrated_round_trip.error().message;
    const auto reloaded_legacy = service->decode_snapshot(*migrated_round_trip);
    ASSERT_TRUE(reloaded_legacy) << reloaded_legacy.error().message;
    std::optional<SemanticRelationFact> retained_legacy_relation;
    for (auto relation : (*reloaded_legacy)->relations) {
        if (relation.kind == source_relation->kind &&
            relation.source_occurrence == source_relation->source_occurrence &&
            relation.destination_occurrence == source_relation->destination_occurrence) {
            retained_legacy_relation = std::move(relation);
            break;
        }
    }
    ASSERT_TRUE(retained_legacy_relation);
    EXPECT_FALSE(retained_legacy_relation->support_bundles_complete)
        << "Re-encoding a legacy row must keep its uncertainty instead of fabricating one bundle from the union.";
    EXPECT_TRUE(retained_legacy_relation->support_bundles.empty());
}

/// Confirms that snapshot decoding rejects malformed external bytes before any model tables are exposed.
/// Durable caches can be read after process restarts, so parsing must not trust stored cross-table handles.
TEST(ClassRecoverySnapshotTest, RejectsMalformedJson) {
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto decoded = service->decode_snapshot("{broken-json");
    ASSERT_FALSE(decoded);
    EXPECT_EQ(decoded.error().code, recode::core::DiagnosticCode::invalid_argument);
}

/// Verifies automatic whole-corpus indexing keeps arithmetic influence separate from exact machine-bit identity.
/// A tag may intentionally follow the semantic quantity domain, but default exact propagation must stop at the
/// arithmetic operation so computed values are never described as copies.
TEST(ClassRecoveryValueIntegration, DiscoversExactAndComputedRelationsWithoutASelectedRoot) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    auto input = arithmetic_fixture(0x810000U);
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    const auto add = find_graph_operation(*graph, recode::core::PcodeOpcode::int_add);
    ASSERT_NE(add, nullptr);
    const auto add_output = find_operation_output(*graph, add->id);
    ASSERT_TRUE(add_output);
    const auto entry = find_graph_value(*graph, GlobalDfgValueKind::local_entry,
                                        StorageLocation{"register", 0x10U, 4U});
    ASSERT_NE(entry, nullptr);

    const auto model_result = service->build(*global_dfg, "automatic-value-fixture-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_TRUE(model.complete) << "The local arithmetic fixture has no unresolved calls or CFG routes.";
    ASSERT_EQ(model.statistics.functions_scanned, 1U);
    ASSERT_GT(model.statistics.operations_scanned, 0U);

    const auto entry_occurrence = find_model_occurrence(model, input.function.key, SemanticNodeKind::value,
                                                         entry->id);
    const auto output_occurrence = find_model_occurrence(model, input.function.key, SemanticNodeKind::value,
                                                          *add_output);
    ASSERT_TRUE(entry_occurrence);
    ASSERT_TRUE(output_occurrence);

    // The first COPY must remain an exact group while its increment stays a separate bit identity in the quantity domain.
    const auto copy = find_graph_operation(
        *graph, recode::core::PcodeOpcode::copy,
        StorageLocation{"unique", input.function.key.entry.offset + 0x100U, 4U});
    ASSERT_NE(copy, nullptr);
    ASSERT_TRUE(copy->output);
    const auto copy_occurrence = find_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, *copy->output);
    ASSERT_TRUE(copy_occurrence);
    const auto exact_group_id = model.occurrences[*entry_occurrence].exact_value_group;
    ASSERT_NE(exact_group_id, std::numeric_limits<std::uint32_t>::max());
    EXPECT_EQ(exact_group_id, model.occurrences[*copy_occurrence].exact_value_group);
    const auto exact_group = std::ranges::find(model.exact_value_groups, exact_group_id,
                                               &SemanticExactValueGroupRow::id);
    ASSERT_NE(exact_group, model.exact_value_groups.end());
    const auto exact_members = semantic_exact_value_group_members(model, *exact_group);
    EXPECT_TRUE(std::ranges::find(exact_members, *entry_occurrence) != exact_members.end());
    EXPECT_TRUE(std::ranges::find(exact_members, *copy_occurrence) != exact_members.end());
    const auto domain_id = model.occurrences[*entry_occurrence].semantic_domain;
    ASSERT_NE(domain_id, std::numeric_limits<std::uint32_t>::max());
    const auto domain = std::ranges::find(model.semantic_domains, domain_id, &SemanticDomainRow::id);
    ASSERT_NE(domain, model.semantic_domains.end());
    const auto domain_members = semantic_domain_members(model, *domain);
    EXPECT_TRUE(std::ranges::find(domain_members, *entry_occurrence) != domain_members.end());
    EXPECT_TRUE(std::ranges::find(domain_members, *output_occurrence) != domain_members.end());
    const auto domain_rules = semantic_domain_rule_kinds(model, *domain);
    EXPECT_TRUE(std::ranges::find(domain_rules, SemanticDomainRuleKind::copy_same_width_bits) != domain_rules.end());
    EXPECT_TRUE(std::ranges::find(domain_rules,
                                  SemanticDomainRuleKind::integer_constant_quantity_update) != domain_rules.end());
    EXPECT_NE(model.occurrences[*entry_occurrence].exact_value_group,
              model.occurrences[*output_occurrence].exact_value_group)
        << "An incremented value must not share a bit-identity component with its unmodified input.";
    EXPECT_EQ(model.occurrences[*entry_occurrence].semantic_domain,
              model.occurrences[*output_occurrence].semantic_domain)
        << "The approved integer quantity rule should connect the counter and its increment.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.destination_occurrence == *output_occurrence &&
               relation.kind == SemanticRelationKind::computed_dependency;
    }));

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("copy.same-width.bits.v1"), std::string::npos);
    EXPECT_NE(encoded->find("integer.constant.quantity_update.v1"), std::string::npos);
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_EQ((*decoded)->semantic_domains.size(), model.semantic_domains.size());
    ASSERT_EQ((*decoded)->semantic_domain_members.size(), model.semantic_domain_members.size());
    ASSERT_EQ((*decoded)->semantic_domain_rules.size(), model.semantic_domain_rules.size());
    const auto& decoded_domain = (*decoded)->semantic_domains[domain_id];
    EXPECT_EQ(semantic_domain(**decoded, decoded_domain).id, semantic_domain(model, *domain).id);
    EXPECT_EQ(semantic_domain(**decoded, decoded_domain).members, semantic_domain(model, *domain).members);
    EXPECT_EQ(semantic_domain(**decoded, decoded_domain).propagation_rules,
              semantic_domain(model, *domain).propagation_rules);

    // Verify that the temporary union-find and ordered partitions are gone while the same member rows live in the model.
    const auto captured_grouping_spans = spans.spans();
    const auto parent_release = std::ranges::find(
        captured_grouping_spans, "class_recovery.release_consumed_value_group_parents",
        &telemetry::CapturedSpanRecord::name);
    const auto partition_release = std::ranges::find(
        captured_grouping_spans, "class_recovery.release_consumed_value_group_partitions",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(parent_release, captured_grouping_spans.end());
    ASSERT_NE(partition_release, captured_grouping_spans.end());
    EXPECT_LT(std::ranges::distance(captured_grouping_spans.begin(), parent_release),
              std::ranges::distance(captured_grouping_spans.begin(), partition_release));
    // Read one integer attribute from the captured span record; `record` owns the span snapshot and `key` is the exact
    // fully qualified attribute name. Missing or non-integer attributes return no value so the assertion names them.
    const auto integer_span_metric = [](const telemetry::CapturedSpanRecord& record,
                                        std::string_view key) -> std::optional<std::int64_t> {
        const auto field = std::ranges::find(record.attributes, key, &telemetry::Field::key);
        if (field == record.attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&field->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    ASSERT_TRUE(integer_span_metric(*parent_release,
                                    "class_recovery.value_group_parent_release.element_count"));
    EXPECT_EQ(*integer_span_metric(*parent_release,
                                   "class_recovery.value_group_parent_release.element_count"),
              static_cast<std::int64_t>(model.occurrences.size() * 2U));
    ASSERT_TRUE(integer_span_metric(*parent_release,
                                    "class_recovery.value_group_parent_release.estimated_capacity_bytes"));
    EXPECT_GT(*integer_span_metric(*parent_release,
                                   "class_recovery.value_group_parent_release.estimated_capacity_bytes"), 0);
    ASSERT_TRUE(integer_span_metric(*parent_release,
                                    "class_recovery.value_group_parent_release.remaining_element_count"));
    EXPECT_EQ(*integer_span_metric(*parent_release,
                                   "class_recovery.value_group_parent_release.remaining_element_count"), 0);
    std::uint64_t exact_member_rows{};
    for (const auto& group : model.exact_value_groups)
        exact_member_rows += group.member_count;
    std::uint64_t domain_member_rows{};
    std::uint64_t domain_rule_rows{};
    for (const auto& group : model.semantic_domains) {
        domain_member_rows += group.member_count;
        domain_rule_rows += group.rule_count;
    }
    ASSERT_EQ(domain_member_rows, model.semantic_domain_members.size());
    ASSERT_EQ(domain_rule_rows, model.semantic_domain_rules.size());
    ASSERT_TRUE(integer_span_metric(*partition_release,
                                    "class_recovery.value_group_partition_release.exact_member_row_count_transferred"));
    EXPECT_EQ(*integer_span_metric(
                  *partition_release,
                  "class_recovery.value_group_partition_release.exact_member_row_count_transferred"),
              static_cast<std::int64_t>(exact_member_rows));
    ASSERT_TRUE(integer_span_metric(*partition_release,
                                    "class_recovery.value_group_partition_release.domain_member_row_count_transferred"));
    EXPECT_EQ(*integer_span_metric(
                  *partition_release,
                  "class_recovery.value_group_partition_release.domain_member_row_count_transferred"),
              static_cast<std::int64_t>(domain_member_rows));
    ASSERT_TRUE(integer_span_metric(*partition_release,
                                    "class_recovery.value_group_partition_release.domain_rule_row_count_transferred"));
    EXPECT_EQ(*integer_span_metric(
                  *partition_release,
                  "class_recovery.value_group_partition_release.domain_rule_row_count_transferred"),
              static_cast<std::int64_t>(domain_rule_rows));
    ASSERT_TRUE(integer_span_metric(*partition_release,
                                    "class_recovery.value_group_partition_release.semantic_domain_count_reserved"));
    EXPECT_EQ(*integer_span_metric(
                  *partition_release,
                  "class_recovery.value_group_partition_release.semantic_domain_count_reserved"),
              static_cast<std::int64_t>(model.semantic_domains.size()));
    ASSERT_TRUE(integer_span_metric(
        *partition_release,
        "class_recovery.value_group_partition_release.semantic_domain_member_count_reserved"));
    EXPECT_EQ(*integer_span_metric(
                  *partition_release,
                  "class_recovery.value_group_partition_release.semantic_domain_member_count_reserved"),
              static_cast<std::int64_t>(domain_member_rows));
    ASSERT_TRUE(integer_span_metric(
        *partition_release,
        "class_recovery.value_group_partition_release.semantic_domain_rule_count_reserved"));
    EXPECT_EQ(*integer_span_metric(
                  *partition_release,
                  "class_recovery.value_group_partition_release.semantic_domain_rule_count_reserved"),
              static_cast<std::int64_t>(domain_rule_rows));
    ASSERT_TRUE(integer_span_metric(
        *partition_release,
        "class_recovery.value_group_partition_release.semantic_domain_row_table_capacity_bytes"));
    EXPECT_GE(*integer_span_metric(
                  *partition_release,
                  "class_recovery.value_group_partition_release.semantic_domain_row_table_capacity_bytes"),
              static_cast<std::int64_t>(model.semantic_domains.size() * sizeof(SemanticDomainRow)));
    ASSERT_TRUE(integer_span_metric(
        *partition_release,
        "class_recovery.value_group_partition_release.semantic_domain_member_arena_capacity_bytes"));
    EXPECT_GE(*integer_span_metric(
                  *partition_release,
                  "class_recovery.value_group_partition_release.semantic_domain_member_arena_capacity_bytes"),
              static_cast<std::int64_t>(domain_member_rows * sizeof(std::uint32_t)));
    ASSERT_TRUE(integer_span_metric(
        *partition_release,
        "class_recovery.value_group_partition_release.semantic_domain_rule_arena_capacity_bytes"));
    EXPECT_GE(*integer_span_metric(
                  *partition_release,
                  "class_recovery.value_group_partition_release.semantic_domain_rule_arena_capacity_bytes"),
              static_cast<std::int64_t>(domain_rule_rows * sizeof(SemanticDomainRuleKind)));
    ASSERT_TRUE(integer_span_metric(*partition_release,
                                    "class_recovery.value_group_partition_release.exact_member_staging_capacity_bytes_consumed"));
    EXPECT_GT(*integer_span_metric(
                  *partition_release,
                  "class_recovery.value_group_partition_release.exact_member_staging_capacity_bytes_consumed"), 0);
    ASSERT_TRUE(integer_span_metric(*partition_release,
                                    "class_recovery.value_group_partition_release.exact_member_table_capacity_bytes"));
    EXPECT_GT(*integer_span_metric(
                  *partition_release,
                  "class_recovery.value_group_partition_release.exact_member_table_capacity_bytes"), 0);
    ASSERT_TRUE(integer_span_metric(*partition_release,
                                    "class_recovery.value_group_partition_release.exact_group_table_capacity_bytes"));
    EXPECT_GE(*integer_span_metric(
                  *partition_release,
                  "class_recovery.value_group_partition_release.exact_group_table_capacity_bytes"),
              static_cast<std::int64_t>(model.exact_value_groups.size() * sizeof(SemanticExactValueGroupRow)));
    ASSERT_TRUE(integer_span_metric(*partition_release,
                                    "class_recovery.value_group_partition_release.exact_group_count_reserved"));
    EXPECT_EQ(*integer_span_metric(
                  *partition_release,
                  "class_recovery.value_group_partition_release.exact_group_count_reserved"),
              static_cast<std::int64_t>(model.exact_value_groups.size()));
    ASSERT_TRUE(integer_span_metric(*partition_release,
                                    "class_recovery.value_group_partition_release.exact_member_count_reserved"));
    EXPECT_EQ(*integer_span_metric(
                  *partition_release,
                  "class_recovery.value_group_partition_release.exact_member_count_reserved"),
              static_cast<std::int64_t>(exact_member_rows));
    ASSERT_TRUE(integer_span_metric(*partition_release,
                                    "class_recovery.value_group_partition_release.estimated_temporary_bytes_released"));
    EXPECT_GT(*integer_span_metric(
                  *partition_release,
                  "class_recovery.value_group_partition_release.estimated_temporary_bytes_released"), 0);
    ASSERT_TRUE(integer_span_metric(*partition_release,
                                    "class_recovery.value_group_partition_release.remaining_entry_count"));
    EXPECT_EQ(*integer_span_metric(*partition_release,
                                   "class_recovery.value_group_partition_release.remaining_entry_count"), 0);
    // Structured lifecycle records expose the same zero-residual guarantees outside the tracing backend.
    const auto captured_grouping_logs = logs.logs();
    const auto parent_release_log = std::ranges::find_if(
        captured_grouping_logs, [](const telemetry::CapturedDiagnosticLog& log) {
            return log.component == "class_recovery" &&
                   log.message == "Released consumed value-group union-find parents";
        });
    ASSERT_NE(parent_release_log, captured_grouping_logs.end());
    const auto parent_log_remaining = std::ranges::find(
        parent_release_log->fields, "remaining_element_count", &telemetry::Field::key);
    ASSERT_NE(parent_log_remaining, parent_release_log->fields.end());
    ASSERT_NE(std::get_if<std::int64_t>(&parent_log_remaining->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&parent_log_remaining->value), 0);
    const auto partition_release_log = std::ranges::find_if(
        captured_grouping_logs, [](const telemetry::CapturedDiagnosticLog& log) {
            return log.component == "class_recovery" && log.message == "Transferred and released value-group partitions";
        });
    ASSERT_NE(partition_release_log, captured_grouping_logs.end());
    const auto partition_log_remaining = std::ranges::find(
        partition_release_log->fields, "remaining_entry_count", &telemetry::Field::key);
    ASSERT_NE(partition_log_remaining, partition_release_log->fields.end());
    ASSERT_NE(std::get_if<std::int64_t>(&partition_log_remaining->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&partition_log_remaining->value), 0);

    const std::array seed{SemanticTagSeed{"Counter", *entry_occurrence,
                                          std::numeric_limits<std::uint32_t>::max()}};
    const auto exact_overlay = service->build_tag_overlay(model, seed);
    ASSERT_TRUE(exact_overlay);
    EXPECT_FALSE(std::ranges::any_of(exact_overlay->bindings, [&](const SemanticTagBinding& binding) {
        return binding.occurrence == *output_occurrence;
    })) << "Default tag propagation must not cross a computed arithmetic dependency.";
    auto quantity_policy = SemanticTagPropagationPolicy{};
    quantity_policy.through_semantic_domains = true;
    quantity_policy.require_must = false;
    const auto quantity_overlay = service->build_tag_overlay(model, seed, quantity_policy);
    ASSERT_TRUE(quantity_overlay);
    EXPECT_TRUE(std::ranges::any_of(quantity_overlay->bindings, [&](const SemanticTagBinding& binding) {
        return binding.occurrence == *output_occurrence &&
               binding.propagation_relation == SemanticRelationKind::semantic_quantity;
    }));
    const std::array ammo_seed{SemanticTagSeed{"Ammo", *entry_occurrence,
                                               std::numeric_limits<std::uint32_t>::max()}};
    const auto ammo_overlay = service->build_tag_overlay(model, ammo_seed, quantity_policy);
    ASSERT_TRUE(ammo_overlay);
    EXPECT_TRUE(std::ranges::any_of(ammo_overlay->bindings, [&](const SemanticTagBinding& binding) {
        return binding.tag == "Ammo" && binding.occurrence == *output_occurrence &&
               binding.propagation_relation == SemanticRelationKind::semantic_quantity &&
               binding.strength == SemanticEvidenceStrength::hypothesis;
    })) << "A domain tag such as Ammo can cross an increment only under its explicit quantity policy.";

    const auto stable = stable_node_reference(model, *output_occurrence);
    ASSERT_TRUE(stable);
    const auto node_views = service->find_node_views(model, *stable);
    ASSERT_TRUE(node_views);
    ASSERT_FALSE(node_views->empty());
    EXPECT_TRUE(std::ranges::any_of(node_views->front().relation_indexes, [&](std::uint32_t index) {
        return index < model.relations.size() &&
               model.relations[index].kind == SemanticRelationKind::computed_dependency;
    }));

    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "struct Counter { unsigned int value; };\n"
        "unsigned int update(Counter *p) { return p->value + 1; }"}};
    verify_semantic_reports(*global_dfg, "SemanticValueRelationsClassRecovery",
                            "Automatic discovery indexes an exact copied input and its computed increment as related "
                            "quantity evidence while keeping their bit identities distinct.",
                            report_functions, model,
                            {"The read register bits reach the first COPY with exact identity.",
                             "The increment result has a computed-dependency relation and a policy-qualified "
                             "quantity-domain relation."},
                            {"A client may propagate a Counter tag through the quantity domain after explicitly "
                             "enabling non-MUST quantity propagation."},
                            {"The arithmetic result is not an exact bit copy of the original input.",
                             "The analyzer receives no source declaration or nominated root."});

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build";
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build_tag_overlay" && span.outcome == "ok";
    }));
}

/// Verifies clients can distinguish pointer addressing, loaded contents, and a branch-condition use without decoding
/// the originating P-code themselves, and that the compact role facts survive semantic snapshot round trips.
TEST(ClassRecoveryUseObservationIntegration, IndexesMemoryAndControlRolesWithProvenance) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto input = typed_guard_field_fixture("use_role_fixture", 0x811000U);
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    const auto load = find_graph_operation(
        *graph, recode::core::PcodeOpcode::load,
        StorageLocation{"unique", input.function.key.entry.offset + 0x108U, 4U});
    ASSERT_NE(load, nullptr);
    ASSERT_TRUE(load->output);
    ASSERT_EQ(load->inputs.size(), 2U);
    const auto branch = find_graph_operation(*graph, recode::core::PcodeOpcode::cbranch);
    ASSERT_NE(branch, nullptr);
    ASSERT_EQ(branch->inputs.size(), 2U);

    const auto model_result = service->build(*global_dfg, "machine-use-role-fixture-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto load_occurrence = find_model_occurrence(
        model, input.function.key, SemanticNodeKind::operation, load->id);
    const auto address_occurrence = find_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, load->inputs[1]);
    const auto contents_occurrence = find_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, *load->output);
    const auto branch_occurrence = find_model_occurrence(
        model, input.function.key, SemanticNodeKind::operation, branch->id);
    const auto condition_occurrence = find_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, branch->inputs[1]);
    ASSERT_TRUE(load_occurrence);
    ASSERT_TRUE(address_occurrence);
    ASSERT_TRUE(contents_occurrence);
    ASSERT_TRUE(branch_occurrence);
    ASSERT_TRUE(condition_occurrence);

    const auto address_uses = service->query_use_observations(model, *address_occurrence);
    ASSERT_TRUE(address_uses) << address_uses.error().message;
    EXPECT_TRUE(std::ranges::any_of(address_uses->rows, [&](const SemanticUseObservation& use) {
        return use.role == SemanticUseRole::memory_address &&
               use.provenance_occurrence == *load_occurrence && use.operation_input_ordinal == 1U &&
               use.bit_width == 64U && use.strength == SemanticEvidenceStrength::must;
    })) << "The address operand must remain distinct from bytes loaded at that address.";

    const auto content_uses = service->query_use_observations(model, *contents_occurrence);
    ASSERT_TRUE(content_uses) << content_uses.error().message;
    EXPECT_TRUE(std::ranges::any_of(content_uses->rows, [&](const SemanticUseObservation& use) {
        return use.role == SemanticUseRole::memory_read_value &&
               use.provenance_occurrence == *load_occurrence && use.bit_width == 32U;
    })) << "A LOAD result is a memory-content role even though P-code represents it as an output.";

    const auto condition_uses = service->query_use_observations(model, *condition_occurrence);
    ASSERT_TRUE(condition_uses) << condition_uses.error().message;
    EXPECT_TRUE(std::ranges::any_of(condition_uses->rows, [&](const SemanticUseObservation& use) {
        return use.role == SemanticUseRole::branch_condition &&
               use.provenance_occurrence == *branch_occurrence && use.operation_input_ordinal == 1U;
    })) << "The branch predicate must not be confused with CBRANCH's destination operand.";

    const auto stable_address = stable_node_reference(model, *address_occurrence);
    ASSERT_TRUE(stable_address);
    const auto explanation = service->explain(model, *stable_address);
    ASSERT_TRUE(explanation) << explanation.error().message;
    EXPECT_TRUE(std::ranges::any_of(explanation->use_observations.rows,
                                    [&](const SemanticUseObservation& use) {
        return use.role == SemanticUseRole::memory_address && use.provenance_occurrence == *load_occurrence;
    }));
    EXPECT_FALSE(model.use_observations.empty());
    EXPECT_TRUE(std::ranges::is_sorted(model.use_observations, [](const auto& left, const auto& right) {
        const auto key = [](const auto& row) {
            return std::tuple{row.subject_occurrence, row.provenance_occurrence, row.role,
                              row.operation_input_ordinal, row.abi_argument_ordinal, row.related_occurrence,
                              row.relation_index, row.subject_bits.has_value(),
                              row.subject_bits ? row.subject_bits->begin_bit : 0U,
                              row.subject_bits ? row.subject_bits->end_bit : 0U,
                              row.bit_width, row.context_id, row.strength};
        };
        return key(left) < key(right);
    }));

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_TRUE(std::ranges::equal((*decoded)->use_observations, model.use_observations));
    EXPECT_FALSE((*decoded)->query_index.use_observations_by_occurrence.empty());
    const auto schema_v26 = schema_v26_snapshot_from_v27(*encoded);
    ASSERT_TRUE(schema_v26);
    const auto decoded_v26 = service->decode_snapshot(*schema_v26);
    ASSERT_TRUE(decoded_v26) << decoded_v26.error().message;
    EXPECT_TRUE((*decoded_v26)->use_observations.empty())
        << "Legacy snapshots must not synthesize use-role facts that were absent from their schema.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.query_use_observations" && span.outcome == "ok";
    }));
    const auto build_span = std::ranges::find(spans.spans(), "class_recovery.build",
                                              &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end());
    const auto use_count = std::ranges::find(build_span->attributes,
                                             "class_recovery.use_observation_count",
                                             &telemetry::Field::key);
    ASSERT_NE(use_count, build_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&use_count->value), nullptr);
    EXPECT_GT(*std::get_if<std::int64_t>(&use_count->value), 0);
}

/// Verifies sparse tail-call boundaries join ordered operation rows without losing either call or branch semantics.
/// Two external transfers sit behind a conditional split so the scan must advance across ordinary operations and
/// then match both boundary rows at their exact operation IDs.
TEST(ClassRecoveryUseObservationIntegration, StreamsMultipleOrderedTailCallBoundaries) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    using recode::services::global_dfg::tests::branch_flow;
    using recode::services::global_dfg::tests::conditional_flow;
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::one_operation_instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::storage;

    constexpr std::uint64_t entry = 0x811100U;
    const std::string name{"ordered_tail_role_join"};
    const auto first_target = entry + 0x1000U;
    const auto second_target = entry + 0x2000U;
    const auto input = function_input(name, "ram", entry, {
        instruction(name, recode::core::Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 2U, 8U), storage("const", 1U, 1U)}),
        }, conditional_flow("ram", entry + 2U)),
        one_operation_instruction(name, "ram", entry + 1U,
                                  operation(PcodeOpcode::branch, std::nullopt,
                                            {storage("const", first_target, 8U)}),
                                  branch_flow("ram", first_target)),
        one_operation_instruction(name, "ram", entry + 2U,
                                  operation(PcodeOpcode::branch, std::nullopt,
                                            {storage("const", second_target, 8U)}),
                                  branch_flow("ram", second_target)),
    });
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    ASSERT_EQ(graph->call_boundaries.size(), 2U);
    ASSERT_TRUE(std::ranges::all_of(graph->call_boundaries, [](const GlobalDfgCallBoundary& boundary) {
        return boundary.kind == GlobalDfgCallKind::tail && boundary.target_value.has_value();
    }));
    ASSERT_TRUE(std::ranges::is_sorted(graph->call_boundaries, {}, &GlobalDfgCallBoundary::operation));

    const auto model_result = service->build(*global_dfg, "ordered-tail-role-join-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    for (const auto& boundary : graph->call_boundaries) {
        const auto operation_occurrence = find_model_occurrence(
            model, input.function.key, SemanticNodeKind::operation, boundary.operation);
        const auto target_occurrence = find_model_occurrence(
            model, input.function.key, SemanticNodeKind::value, *boundary.target_value);
        ASSERT_TRUE(operation_occurrence);
        ASSERT_TRUE(target_occurrence);
        const auto uses = service->query_use_observations(model, *target_occurrence);
        ASSERT_TRUE(uses) << uses.error().message;
        EXPECT_TRUE(std::ranges::any_of(uses->rows, [&](const SemanticUseObservation& use) {
            return use.role == SemanticUseRole::call_target &&
                   use.provenance_occurrence == *operation_occurrence && use.operation_input_ordinal == 0U;
        })) << "A boundary-matched external tail target must remain visible as a call target.";
        EXPECT_TRUE(std::ranges::any_of(uses->rows, [&](const SemanticUseObservation& use) {
            return use.role == SemanticUseRole::branch_target &&
                   use.provenance_occurrence == *operation_occurrence && use.operation_input_ordinal == 0U;
        })) << "The same Low P-code operand must retain its independent control-flow role.";
    }

    const auto captured = spans.spans();
    const auto use_span = std::ranges::find(captured, "class_recovery.derive_use_observations",
                                            &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(use_span, captured.end());
    const auto joined_rows = std::ranges::find(
        use_span->attributes, "class_recovery.use_observation.call_boundary_pointer_rows_avoided",
        &telemetry::Field::key);
    ASSERT_NE(joined_rows, use_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&joined_rows->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&joined_rows->value), 2);
    const auto build_span = std::ranges::find(captured, "class_recovery.build",
                                              &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, captured.end());
    const auto build_joined_rows = std::ranges::find(
        build_span->attributes, "class_recovery.graph_lookup.call_boundary_pointer_rows_avoided",
        &telemetry::Field::key);
    ASSERT_NE(build_joined_rows, build_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&build_joined_rows->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&build_joined_rows->value), 2);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            !log.message.starts_with("Program Semantic Model build"))
            return false;
        const auto field = std::ranges::find(
            log.fields, "graph_lookup_call_boundary_pointer_rows_avoided", &telemetry::Field::key);
        return field != log.fields.end() && std::get_if<std::int64_t>(&field->value) != nullptr &&
               *std::get_if<std::int64_t>(&field->value) == 2;
    })) << "The build completion record must report the same exact number of joined boundary rows.";
}

/// Verifies a width-preserving CAST remains an exact bit relation after COPY, while arithmetic remains computed.
/// The fixture deliberately gives the analysis no source types or nominated root; its only exactness proof is the
/// Low P-code transfer semantics, which is the P3 boundary between a value copy and computed influence.
TEST(ClassRecoveryValueIntegration, PreservesExactCopyCastChainAndSeparatesComputedResult) {
    using recode::core::Address;
    using recode::core::AddressSpaceId;
    using recode::core::PcodeOpcode;
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t entry = 0x811200U;
    const auto copied = storage("unique", entry + 0x100U, 8U);
    const auto casted = storage("unique", entry + 0x108U, 8U);
    const auto computed = storage("unique", entry + 0x110U, 8U);
    const auto fixture = function_input("copy_cast_exactness", "ram", entry, {
        instruction("copy_cast_exactness", Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::copy, copied, {storage("register", 0x10U, 8U)}),
            operation(PcodeOpcode::cast, casted, {copied}),
            operation(PcodeOpcode::int_add, computed, {casted, storage("const", 1U, 8U)}),
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {computed}),
        }, return_flow()),
    });
    const auto graph_result = global_dfg->build_function(fixture);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto& graph = **graph_result;
    const auto input_value = find_graph_value(graph, GlobalDfgValueKind::local_entry,
                                               StorageLocation{"register", 0x10U, 8U});
    ASSERT_NE(input_value, nullptr);
    const auto copy_operation = find_graph_operation(graph, PcodeOpcode::copy, copied);
    const auto cast_operation = find_graph_operation(graph, PcodeOpcode::cast, casted);
    const auto add_operation = find_graph_operation(graph, PcodeOpcode::int_add, computed);
    ASSERT_NE(copy_operation, nullptr);
    ASSERT_NE(cast_operation, nullptr);
    ASSERT_NE(add_operation, nullptr);
    ASSERT_TRUE(copy_operation->output);
    ASSERT_TRUE(cast_operation->output);
    ASSERT_TRUE(add_operation->output);

    const auto model_result = service->build(*global_dfg, "copy-cast-exactness-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto input_occurrence = find_model_occurrence(
        model, fixture.function.key, SemanticNodeKind::value, input_value->id);
    const auto copy_occurrence = find_model_occurrence(
        model, fixture.function.key, SemanticNodeKind::value, *copy_operation->output);
    const auto cast_occurrence = find_model_occurrence(
        model, fixture.function.key, SemanticNodeKind::value, *cast_operation->output);
    const auto add_occurrence = find_model_occurrence(
        model, fixture.function.key, SemanticNodeKind::value, *add_operation->output);
    ASSERT_TRUE(input_occurrence);
    ASSERT_TRUE(copy_occurrence);
    ASSERT_TRUE(cast_occurrence);
    ASSERT_TRUE(add_occurrence);

    EXPECT_EQ(model.occurrences[*input_occurrence].exact_value_group,
              model.occurrences[*copy_occurrence].exact_value_group);
    EXPECT_EQ(model.occurrences[*copy_occurrence].exact_value_group,
              model.occurrences[*cast_occurrence].exact_value_group)
        << "A same-width CAST preserves the represented machine bits across this exact transfer.";
    EXPECT_NE(model.occurrences[*cast_occurrence].exact_value_group,
              model.occurrences[*add_occurrence].exact_value_group)
        << "The incremented result is computed and must not join the exact identity component.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *copy_occurrence &&
               relation.destination_occurrence == *cast_occurrence;
    }));
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::computed_dependency &&
               relation.destination_occurrence == *add_occurrence;
    }));
}

/// Verifies tag propagation revisits a scoped node when a later route improves its evidence strength.
/// The synthetic relation rows place a MAY edge before a MUST edge to the same intermediate occurrence; the
/// downstream tag must inherit the stronger proof after the worklist reaches its fixed point.
TEST(ClassRecoveryTagIntegration, StrongerAlternativeProofReachesDownstreamBindings) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto input = arithmetic_fixture(0x81b000U);
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    const auto built = service->build(*global_dfg, "tag-strength-fixed-point-v1");
    ASSERT_TRUE(built) << built.error().message;
    ASSERT_GE((*built)->occurrences.size(), 3U);

    auto model = **built;
    const auto make_relation = [](std::uint32_t source, std::uint32_t destination,
                                  SemanticEvidenceStrength strength) {
        SemanticRelationFact relation;
        relation.kind = SemanticRelationKind::same_object;
        relation.source_occurrence = source;
        relation.destination_occurrence = destination;
        relation.context_id = std::numeric_limits<std::uint32_t>::max();
        relation.strength = strength;
        return relation;
    };
    model.relations.push_back(make_relation(0U, 1U, SemanticEvidenceStrength::may));
    model.relations.push_back(make_relation(0U, 1U, SemanticEvidenceStrength::must));
    model.relations.push_back(make_relation(1U, 2U, SemanticEvidenceStrength::must));
    rebuild_semantic_query_index(model);

    const std::array seeds{SemanticTagSeed{"RecoveredValue", 0U}};
    SemanticTagPropagationPolicy policy;
    policy.through_exact_bits = false;
    policy.through_same_object = true;
    policy.require_must = false;
    const auto overlay = service->build_tag_overlay(model, seeds, policy);
    ASSERT_TRUE(overlay);
    const auto downstream = std::ranges::find_if(overlay->bindings, [](const SemanticTagBinding& binding) {
        return binding.tag == "RecoveredValue" && binding.occurrence == 2U &&
               binding.propagation_relation == SemanticRelationKind::same_object;
    });
    ASSERT_NE(downstream, overlay->bindings.end());
    EXPECT_EQ(downstream->strength, SemanticEvidenceStrength::must)
        << "A shorter MAY route must not suppress a later MUST proof for the same scoped binding.";
}

/// Verifies client tags follow only the selected discriminator alternative through nested same-object call views.
/// The shared callee value has Vehicle and Ped caller routes, so propagation must preserve each route context and
/// must not merge their tags merely because they meet at one static occurrence.
TEST(ClassRecoveryTagIntegration, KeepsNestedVariantTagsInsideTheirCallerContexts) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto input = arithmetic_fixture(0x81b100U);
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    const auto built = service->build(*global_dfg, "scoped-variant-tag-overlay-v1");
    ASSERT_TRUE(built) << built.error().message;
    auto model = **built;
    ASSERT_GE(model.occurrences.size(), 4U)
        << "The fixture must provide four durable semantic occurrences for a two-route relay chain.";

    const auto add_context = [&](std::string predicate, std::uint32_t subject) {
        SemanticContextFact context;
        context.id = static_cast<std::uint32_t>(model.contexts.size());
        context.subject_occurrence = subject;
        context.predicate = std::move(predicate);
        context.strength = SemanticEvidenceStrength::must;
        model.contexts.push_back(std::move(context));
        return static_cast<std::uint32_t>(model.contexts.size() - 1U);
    };
    const auto vehicle_context = add_context("object.type == 1", 0U);
    const auto ped_context = add_context("object.type == 2", 0U);
    const auto add_same_object = [&](std::uint32_t left, std::uint32_t right, std::uint32_t context) {
        SemanticRelationFact relation;
        relation.kind = SemanticRelationKind::same_object;
        relation.source_occurrence = left;
        relation.destination_occurrence = right;
        relation.context_id = context;
        relation.strength = SemanticEvidenceStrength::must;
        relation.guard = model.contexts[context].predicate;
        model.relations.push_back(std::move(relation));
    };

    // Occurrence 0 is the shared callee value. Vehicle and Ped callers bind it under separate contexts;
    // occurrence 3 is a nested helper reached only from the Vehicle route.
    add_same_object(0U, 1U, vehicle_context);
    add_same_object(0U, 2U, ped_context);
    add_same_object(1U, 3U, vehicle_context);
    rebuild_semantic_query_index(model);

    const std::array seeds{
        SemanticTagSeed{"Vehicle", 1U, vehicle_context},
        SemanticTagSeed{"Ped", 2U, ped_context},
    };
    SemanticTagPropagationPolicy policy;
    policy.through_exact_bits = false;
    policy.through_same_object = true;
    const auto overlay = service->build_tag_overlay(model, seeds, policy);
    ASSERT_TRUE(overlay);

    const auto has_binding = [&](std::string_view tag, std::uint32_t occurrence, std::uint32_t context) {
        return std::ranges::any_of(overlay->bindings, [&](const SemanticTagBinding& binding) {
            return binding.tag == tag && binding.occurrence == occurrence && binding.context_id == context &&
                   binding.strength == SemanticEvidenceStrength::must;
        });
    };
    EXPECT_TRUE(has_binding("Vehicle", 0U, vehicle_context));
    EXPECT_TRUE(has_binding("Vehicle", 3U, vehicle_context))
        << "The nested helper inherits the tag only through the Vehicle-qualified same-object route.";
    EXPECT_TRUE(has_binding("Ped", 0U, ped_context));
    EXPECT_FALSE(has_binding("Vehicle", 2U, ped_context));
    EXPECT_FALSE(has_binding("Ped", 1U, vehicle_context));
    EXPECT_FALSE(has_binding("Ped", 3U, vehicle_context));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build_tag_overlay" && span.outcome == "ok";
    })) << "The scoped client projection remains observable at its service boundary.";
}

/// Verifies explain returns an explicit empty result for a syntactically valid but stale stable-node reference.
/// Clients need to distinguish absent provenance from malformed queries without receiving fabricated evidence.
TEST(ClassRecoveryExplainIntegration, ReportsStaleStableNodeAsMissingWithoutEvidence) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto input = arithmetic_fixture(0x81b200U);
    const auto graph = global_dfg->build_function(input);
    ASSERT_TRUE(graph) << graph.error().message;
    const auto built = service->build(*global_dfg, "stale-node-explanation-v1");
    ASSERT_TRUE(built) << built.error().message;
    ASSERT_FALSE((*built)->occurrences.empty());

    const auto stable = stable_node_reference(**built, 0U);
    ASSERT_TRUE(stable);
    auto stale = *stable;
    stale.function_content_id += "-stale";
    const auto explanation = service->explain(**built, stale);
    ASSERT_TRUE(explanation) << explanation.error().message;
    EXPECT_FALSE(explanation->source_present);
    EXPECT_TRUE(explanation->views.empty());
    EXPECT_EQ(explanation->relations.total_count, 0U);
    EXPECT_EQ(explanation->fields.total_count, 0U);
    EXPECT_EQ(explanation->type_evidence.total_count, 0U);
    EXPECT_EQ(explanation->frontiers.total_count, 0U)
        << "A stale anchor is a supported absence result, not a reason to attach unrelated model rows.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        if (span.name != "class_recovery.explain")
            return false;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
            return attribute.key == "recode.result" && std::get_if<std::string>(&attribute.value) &&
                   *std::get_if<std::string>(&attribute.value) == "source_missing";
        });
    })) << "Telemetry distinguishes a missing stable node from malformed query input.";
}

/// Verifies typed discriminator guards retain SSA operands and edge polarity without merging equal text across functions.
/// Two independent bodies intentionally use the same tag offset, constant, register spelling, and guard expression.
TEST(ClassRecoveryGuardContextIntegration, KeepsTypedDiscriminatorAtomsFunctionScopedAndDurable) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto first_input = typed_guard_field_fixture("typed_guard_first", 0x818000U);
    const auto second_input = typed_guard_field_fixture("typed_guard_second", 0x819000U);
    const auto first_graph = global_dfg->build_function(first_input);
    const auto second_graph = global_dfg->build_function(second_input);
    ASSERT_TRUE(first_graph) << first_graph.error().message;
    ASSERT_TRUE(second_graph) << second_graph.error().message;
    const auto image_revision = global_dfg->replace_machine_data(
        {GlobalDfgMachineDataRegion{recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0x81a000U},
                                    {0x01U, 0x00U, 0x00U, 0x00U}, true, false, false}});
    ASSERT_TRUE(image_revision);

    const auto model_result = service->build(*global_dfg, "typed-guard-context-fixture-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision)
        << "The model must identify the exact image view pinned with its graph inventory.";
    std::deque<SemanticFieldObservation> retained_guarded_field_rows;
    const auto find_guarded_field = [&](const GlobalDfgFunctionInput& input,
                                        const GlobalDfgLocalGraph& graph) -> const SemanticFieldObservation* {
        const auto access = std::ranges::find_if(graph.memory_accesses, [](const GlobalDfgMemoryAccess& row) {
            return !row.is_write && row.normalized_offset == 0x10;
        });
        if (access == graph.memory_accesses.end())
            return nullptr;
        const auto operation = find_model_occurrence(model, input.function.key, SemanticNodeKind::operation,
                                                     access->operation);
        if (!operation)
            return nullptr;
        const auto field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& row) {
            return row.operation_occurrence == *operation;
        });
        if (field == model.fields.end())
            return nullptr;
        retained_guarded_field_rows.push_back(*field);
        return &retained_guarded_field_rows.back();
    };

    const auto* first_field = find_guarded_field(first_input, **first_graph);
    const auto* second_field = find_guarded_field(second_input, **second_graph);
    ASSERT_NE(first_field, nullptr);
    ASSERT_NE(second_field, nullptr);
    ASSERT_NE(first_field->context_id, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(second_field->context_id, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(first_field->context_id, second_field->context_id)
        << "Identical rendered guard strings must not merge local SSA values from different functions.";

    const auto validate_context = [&](const GlobalDfgFunctionInput& input,
                                      const GlobalDfgLocalGraph& graph,
                                      const SemanticFieldObservation& field) {
        ASSERT_LT(field.context_id, model.contexts.size());
        const auto& context = model.contexts[field.context_id];
        ASSERT_FALSE(context.typed_predicates.empty());
        ASSERT_EQ(context.guard_alternatives.size(), 1U);
        ASSERT_EQ(context.guard_alternatives.front().predicates.size(), 1U);
        const auto& predicate = context.typed_predicates.front();
        ASSERT_LT(predicate.left_occurrence, model.occurrences.size());
        ASSERT_EQ(context.function_index, model.occurrences[predicate.left_occurrence].function_index);
        EXPECT_EQ(predicate.predicate, GlobalDfgPredicateOperator::equal);
        EXPECT_NE(predicate.right_occurrence, std::nullopt);
        EXPECT_NE(predicate.comparison_operation_occurrence, std::nullopt);

        const auto tag_access = std::ranges::find_if(graph.memory_accesses, [](const GlobalDfgMemoryAccess& row) {
            return !row.is_write && row.normalized_offset == 0x08;
        });
        ASSERT_NE(tag_access, graph.memory_accesses.end());
        ASSERT_TRUE(tag_access->content_value);
        const auto tag_occurrence = find_model_occurrence(model, input.function.key, SemanticNodeKind::value,
                                                          *tag_access->content_value);
        ASSERT_TRUE(tag_occurrence);
        EXPECT_EQ(predicate.left_occurrence, *tag_occurrence)
            << "The guard left operand must refer to the discriminator LOAD result, not just its register label.";
        EXPECT_EQ(predicate.left_width_bits, 32U);
        EXPECT_EQ(predicate.right_width_bits, 32U)
            << "The constant comparison is retained as a 32-bit Low P-code bit-vector operation.";
        EXPECT_EQ(predicate.strength, SemanticEvidenceStrength::may)
            << "The edge-qualified fact is a feasible alternative and cannot be promoted to a global MUST fact.";
        EXPECT_EQ(context.typed_predicates.size(), 1U);

        const auto branch = std::ranges::find_if(graph.operations, [](const GlobalDfgOperation& row) {
            return row.low_pcode.opcode == recode::core::PcodeOpcode::cbranch;
        });
        ASSERT_NE(branch, graph.operations.end());
        const auto edge = std::ranges::find(graph.cfg_edges, predicate.controlling_edge,
                                            &GlobalDfgCfgEdge::id);
        ASSERT_NE(edge, graph.cfg_edges.end());
        EXPECT_EQ(edge->source, predicate.alternative_group);
        EXPECT_EQ(edge->predicate, GlobalDfgEdgePredicate::branch_taken);
        EXPECT_NE(edge->typed_predicate, std::nullopt);
    };
    validate_context(first_input, **first_graph, *first_field);
    validate_context(second_input, **second_graph, *second_field);

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded);
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_EQ((*decoded)->machine_data_snapshot_version, model.machine_data_snapshot_version);
    ASSERT_EQ((*decoded)->contexts.size(), model.contexts.size());
    const auto& reloaded = (*decoded)->contexts[first_field->context_id];
    ASSERT_EQ(reloaded.typed_predicates.size(), 1U);
    ASSERT_EQ(reloaded.guard_alternatives.size(), 1U);
    ASSERT_EQ(reloaded.guard_alternatives.front().predicates.size(), 1U);
    EXPECT_EQ(reloaded.typed_predicates.front().predicate, GlobalDfgPredicateOperator::equal);
    EXPECT_EQ(reloaded.typed_predicates.front().controlling_edge,
              model.contexts[first_field->context_id].typed_predicates.front().controlling_edge);
    EXPECT_EQ(reloaded.guard_alternatives.front().predicates.front().controlling_edge,
              reloaded.typed_predicates.front().controlling_edge);

    EXPECT_NE(encoded->find("\"schema\":46"), std::string::npos);
    const auto schema_v12 = schema_v12_snapshot_from_v17(*encoded);
    ASSERT_TRUE(schema_v12);
    const auto decoded_v12 = service->decode_snapshot(*schema_v12);
    ASSERT_TRUE(decoded_v12) << decoded_v12.error().message;
    EXPECT_TRUE(std::ranges::all_of((*decoded_v12)->object_groups, [](const SemanticObjectGroup& group) {
        return !group.origin;
    })) << "Schema 12 predates durable storage-origin facts, so decoding cannot fabricate them.";
    const auto schema_v11 = schema_v11_snapshot_from_v17(*encoded);
    ASSERT_TRUE(schema_v11);
    const auto decoded_v11 = service->decode_snapshot(*schema_v11);
    ASSERT_TRUE(decoded_v11) << decoded_v11.error().message;
    EXPECT_TRUE((*decoded_v11)->observed_layout_shapes.empty());
    EXPECT_TRUE(std::ranges::all_of((*decoded_v11)->object_groups, [](const SemanticObjectGroup& group) {
        return !group.observed_layout_shape;
    })) << "Schema 11 reload keeps field evidence but does not fabricate shape candidates.";
    const auto legacy_snapshot = schema_v7_snapshot_from_v17(*encoded);
    ASSERT_TRUE(legacy_snapshot)
        << "The fixture must remove schema-v8 routes, schema-v9/v10 scalar facts, schema-v11 projections, and schema-v12 layout shapes before it is labelled schema 7.";
    EXPECT_EQ(legacy_snapshot->find("\"guard_alternatives\":"), std::string::npos);
    EXPECT_EQ(legacy_snapshot->find("_operand_mask"), std::string::npos);
    const auto legacy_decoded = service->decode_snapshot(*legacy_snapshot);
    ASSERT_TRUE(legacy_decoded) << legacy_decoded.error().message;
    const auto& legacy_context = (*legacy_decoded)->contexts[first_field->context_id];
    ASSERT_EQ(legacy_context.typed_predicates.size(), 1U)
        << "Schema 7 snapshots retain their flattened typed guard atoms.";
    EXPECT_TRUE(legacy_context.guard_alternatives.empty())
        << "Route formulas and operand masks were introduced after schema 7 and must not be fabricated on migration.";

    auto invalid_route_model = model;
    auto invalid_context = invalid_route_model.contexts.get(first_field->context_id);
    auto& invalid_route = invalid_context.guard_alternatives.front();
    invalid_route.predicates.front().left_occurrence =
        static_cast<std::uint32_t>(invalid_route_model.occurrences.size());
    invalid_route_model.contexts.replace(first_field->context_id, invalid_context);
    const auto invalid_route_snapshot = service->encode_snapshot(invalid_route_model);
    EXPECT_FALSE(invalid_route_snapshot)
        << "Nested route predicates use the same checked occurrence handles as the compatibility index.";

    const std::vector<SemanticReportFunction> report_functions{
        {first_input, *first_graph,
         "struct Guarded { unsigned int type; unsigned int payload; };\n"
         "unsigned int read_first(Guarded *object) {\n"
         "    if (object->type == 1) return object->payload;\n"
         "    return 0;\n"
         "}"},
        {second_input, *second_graph,
         "struct Guarded { unsigned int type; unsigned int payload; };\n"
         "unsigned int read_second(Guarded *object) {\n"
         "    if (object->type == 1) return object->payload;\n"
         "    return 0;\n"
         "}"}};
    verify_semantic_reports(*global_dfg, "TypedGuardContextClassRecovery",
                            "Two functions use the same tag comparison text. The model must retain the actual SSA "
                            "LOAD operand and exact CFG edge in function-scoped typed contexts.",
                            report_functions, model,
                            {"Each guarded +0x10 read carries a typed equality atom whose left occurrence is the "
                             "same function's +0x08 LOAD result.",
                             "The typed predicate and its edge identity survive value-only snapshot reload."},
                            {"The predicate is an edge-qualified may alternative, not a globally exhaustive type "
                             "classification."},
                            {"Equal display strings from different function-local SSA graphs do not share a context "
                             "or merge their operand identities."});
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build" && span.outcome == "ok";
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [&](const auto& span) {
        return span.name == "class_recovery.build" && std::ranges::any_of(
            span.attributes, [&](const telemetry::Field& field) {
                return field.key == "class_recovery.machine_data_snapshot_version" &&
                       std::holds_alternative<std::int64_t>(field.value) &&
                       std::get<std::int64_t>(field.value) == static_cast<std::int64_t>(*image_revision);
            });
    }));
}

/// Verifies a guarded callee STORE keeps its exact invocation guard and argument substitution in the semantic model.
/// The caller reads a tag, invokes a writer only on the matching branch, and then reads another field; the current
/// tag value comes from the callee's STORE while the historical branch guard remains attached to the call hop.
TEST(ClassRecoveryMemoryStateIntegration, RetainsGuardedCalleeStoreInvocationRoute) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    constexpr std::uint64_t caller_entry = 0x81c800U;
    constexpr std::uint64_t relay_entry = 0x81d000U;
    constexpr std::uint64_t callee_entry = 0x81d800U;
    auto [caller, relay, callee] = guarded_callee_memory_state_fixture(
        caller_entry, relay_entry, callee_entry, **profile_result);
    const auto callee_graph_result = global_dfg->build_function(callee);
    ASSERT_TRUE(callee_graph_result) << callee_graph_result.error().message;
    const auto relay_graph_result = global_dfg->build_function(relay);
    ASSERT_TRUE(relay_graph_result) << relay_graph_result.error().message;
    const auto caller_graph_result = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph_result) << caller_graph_result.error().message;
    const auto caller_graph = *caller_graph_result;
    ASSERT_EQ(caller_graph->call_boundaries.size(), 1U);
    const auto call_boundary = caller_graph->call_boundaries.front();
    ASSERT_TRUE(global_dfg->update_call_targets(call_boundary.id, {relay.function.key}, false));
    ASSERT_EQ((*relay_graph_result)->call_boundaries.size(), 1U);
    const auto relay_call_boundary = (*relay_graph_result)->call_boundaries.front();
    ASSERT_TRUE(global_dfg->update_call_targets(relay_call_boundary.id, {callee.function.key}, false));

    const auto payload_access = std::ranges::find_if(caller_graph->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == 0x10;
        });
    ASSERT_NE(payload_access, caller_graph->memory_accesses.end());
    // Query the discriminator bytes at the same program point first so a failed family proof can distinguish a
    // resolver frontier from a later evidence-validation rejection.
    GlobalDfgLocation discriminator_state_location{
        recode::services::global_dfg::tests::storage("unique", 0U, 4U), true,
        payload_access->memory_space};
    discriminator_state_location.memory_base = payload_access->normalized_base;
    discriminator_state_location.memory_offset = 4;
    const auto discriminator_state = global_dfg->resolve_value_at(
        caller.function.key,
        GlobalDfgProgramPoint{payload_access->operation, GlobalDfgPointPosition::before,
                              caller_graph->graph_version},
        discriminator_state_location);
    ASSERT_TRUE(discriminator_state);
    EXPECT_FALSE(discriminator_state->has_unresolved_remainder) << discriminator_state->incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(discriminator_state->alternatives,
        [](const GlobalDfgResolutionAlternative& alternative) {
            return alternative.value.constant_value == 2U && alternative.call_context_guards.size() == 2U;
        })) << "The raw memory resolver should retain the writer's value and both invocation contexts.";
    const auto discriminator_result = global_dfg->analyze_discriminator(GlobalDfgObjectFamilyCandidate{
        caller.function.key, recode::services::global_dfg::tests::storage("register", 0x38U, 8U),
        0x10, 0x14, caller_graph->graph_version});
    ASSERT_FALSE(discriminator_result.incomplete) << discriminator_result.incomplete_reason;
    const auto current_state = std::ranges::find_if(discriminator_result.evidence,
        [](const GlobalDfgDiscriminatorEvidence& evidence) {
            return evidence.kind == GlobalDfgDiscriminatorEvidenceKind::exact_reaching_store;
        });
    ASSERT_NE(current_state, discriminator_result.evidence.end());
    ASSERT_EQ(current_state->state_call_context_guards.size(), 2U);
    EXPECT_EQ(current_state->state_call_context_guards[0].call_site, relay_call_boundary.id)
        << "Global DFG records nested invocation guards as calls unwind from the STORE toward the root caller.";
    EXPECT_EQ(current_state->state_call_context_guards[1].call_site, call_boundary.id);
    EXPECT_NE(current_state->state_call_context_guards[0].expression, "unknown");
    EXPECT_NE(current_state->state_call_context_guards.back().expression, "unknown")
        << "The invocation guard must survive independently from the callee STORE's local guard.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.analyze_discriminator" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key ==
                              "recode.global_dfg.discriminator_state_invocation_guard_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) >= 1;
               });
    })) << "Global DFG must expose aggregate retained invocation-guard counts.";

    const auto model_result = service->build(*global_dfg, "guarded-callee-current-memory-state-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto payload_operation = find_model_occurrence(
        model, caller.function.key, SemanticNodeKind::operation, payload_access->operation);
    ASSERT_TRUE(payload_operation);
    const auto state_fact = std::ranges::find_if(model.memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *payload_operation;
        });
    ASSERT_NE(state_fact, model.memory_state_facts.end());
    ASSERT_FALSE(state_fact->alternatives.empty());
    const auto callee_store = find_graph_operation(
        **callee_graph_result, recode::core::PcodeOpcode::store);
    ASSERT_NE(callee_store, nullptr);
    const auto callee_store_occurrence = find_model_occurrence(
        model, callee.function.key, SemanticNodeKind::operation, callee_store->id);
    ASSERT_TRUE(callee_store_occurrence);
    const auto routed_alternative = std::ranges::find_if(state_fact->alternatives,
        [&](const SemanticMemoryStateAlternative& alternative) {
            return alternative.sources.front().source_operation_occurrence == *callee_store_occurrence;
        });
    ASSERT_NE(routed_alternative, state_fact->alternatives.end());
    ASSERT_TRUE(routed_alternative->invocation_routes_complete);
    ASSERT_EQ(routed_alternative->invocation_routes.size(), 2U);
    const auto call_occurrence = find_model_occurrence(
        model, caller.function.key, SemanticNodeKind::operation, call_boundary.operation);
    ASSERT_TRUE(call_occurrence);
    const auto relay_call_occurrence = find_model_occurrence(
        model, relay.function.key, SemanticNodeKind::operation, relay_call_boundary.operation);
    ASSERT_TRUE(relay_call_occurrence);
    const auto& outer_route = routed_alternative->invocation_routes[0];
    const auto& inner_route = routed_alternative->invocation_routes[1];
    EXPECT_EQ(outer_route.call_occurrence, call_occurrence);
    EXPECT_EQ(inner_route.call_occurrence, relay_call_occurrence);
    EXPECT_NE(inner_route.guard, "unknown")
        << "The inner relay call keeps its own invocation guard even when that guard is unconditional.";
    EXPECT_NE(outer_route.guard.find("const:1:4"), std::string::npos)
        << "The route must retain the caller's typed branch predicate after unique-space normalization.";
    EXPECT_EQ(outer_route.guard.find(std::to_string(caller_entry + 0x108U)), std::string::npos)
        << "The durable route guard must normalize process-specific unique-space addresses.";
    for (std::size_t route_index = 0U;
         route_index < routed_alternative->invocation_routes.size(); ++route_index) {
        const auto& route = routed_alternative->invocation_routes[route_index];
        ASSERT_TRUE(route.call_occurrence);
        ASSERT_TRUE(route.binding_complete);
        auto expected_callee_function = model.occurrences[*callee_store_occurrence].function_index;
        if (route_index + 1U < routed_alternative->invocation_routes.size()) {
            const auto& next_route = routed_alternative->invocation_routes[route_index + 1U];
            ASSERT_TRUE(next_route.call_occurrence);
            expected_callee_function = model.occurrences[*next_route.call_occurrence].function_index;
        }
        ASSERT_TRUE(route.caller_memory_base);
        ASSERT_TRUE(route.callee_memory_base);
        EXPECT_EQ(*route.caller_memory_base, route_index == 0U
            ? recode::services::global_dfg::tests::storage("register", 0x38U, 8U)
            : recode::services::global_dfg::tests::storage("register", 0x08U, 8U));
        EXPECT_EQ(*route.callee_memory_base,
                  recode::services::global_dfg::tests::storage("register", 0x08U, 8U))
            << "The exact base substitution must survive even if a transit-only formal has no local SSA value.";
        EXPECT_EQ(route.caller_memory_offset, std::optional<std::int64_t>{4});
        EXPECT_EQ(route.callee_memory_offset, std::optional<std::int64_t>{4})
            << "The durable hop must identify the same byte address at caller offset +4 and callee offset +4.";
        EXPECT_TRUE(std::ranges::all_of(route.argument_relation_indexes, [&](std::uint32_t relation_index) {
            if (relation_index >= model.relations.size())
                return false;
            const auto& relation = model.relations[relation_index];
            return relation.kind == SemanticRelationKind::call_argument &&
                   relation.boundary_occurrence == route.call_occurrence &&
                   model.occurrences[relation.source_occurrence].function_index ==
                       model.occurrences[*route.call_occurrence].function_index &&
                   model.occurrences[relation.destination_occurrence].function_index == expected_callee_function;
        })) << "Any materialized call_argument rows must follow this exact hop to the next function.";
    }

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":46"), std::string::npos);
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    const auto decoded_fact = std::ranges::find_if((*decoded)->memory_state_facts,
        [&](const SemanticMemoryStateFact& fact) {
            return fact.access_operation_occurrence == *payload_operation;
        });
    ASSERT_NE(decoded_fact, (*decoded)->memory_state_facts.end());
    const auto decoded_alternative = std::ranges::find_if(decoded_fact->alternatives,
        [&](const SemanticMemoryStateAlternative& alternative) {
            return alternative.sources.front().source_operation_occurrence == *callee_store_occurrence;
        });
    ASSERT_NE(decoded_alternative, decoded_fact->alternatives.end());
    EXPECT_EQ(*decoded_alternative, *routed_alternative)
        << "The serialized model must preserve each call hop and its canonical argument relation indexes.";

    const auto build_span = std::ranges::find(spans.spans(), "class_recovery.build",
                                              &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(build_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.memory_state_invocation_route_count" &&
               std::holds_alternative<std::int64_t>(field.value) && std::get<std::int64_t>(field.value) >= 1;
    }));
    EXPECT_TRUE(std::ranges::any_of(build_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.memory_state_invocation_exact_address_route_count" &&
               std::holds_alternative<std::int64_t>(field.value) && std::get<std::int64_t>(field.value) >= 1;
    }));
    EXPECT_TRUE(std::ranges::any_of(build_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.incomplete_memory_state_invocation_route_count" &&
               std::holds_alternative<std::int64_t>(field.value) && std::get<std::int64_t>(field.value) == 0;
    }));

    const auto memory_state_span = std::ranges::find(
        spans.spans(), "class_recovery.memory_state_projection", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(memory_state_span, spans.spans().end());
    // Read the bounded graph-construction counters by name so this assertion is stable under attribute ordering.
    const auto read_memory_state_count = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto field = std::ranges::find_if(memory_state_span->attributes,
            [&](const telemetry::Field& attribute) { return attribute.key == key; });
        if (field == memory_state_span->attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&field->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    const auto candidate_rows = read_memory_state_count(
        "class_recovery.memory_state.callee_candidate_row_count");
    const auto unique_edges = read_memory_state_count("class_recovery.memory_state.callee_edge_count");
    const auto duplicate_candidate_rows = read_memory_state_count(
        "class_recovery.memory_state.callee_candidate_duplicate_row_count");
    const auto avoided_membership_rows = read_memory_state_count(
        "class_recovery.memory_state.callee_membership_rows_avoided");
    const auto marker_capacity_bytes = read_memory_state_count(
        "class_recovery.memory_state.callee_membership_marker_capacity_bytes");
    ASSERT_TRUE(candidate_rows);
    ASSERT_TRUE(unique_edges);
    ASSERT_TRUE(duplicate_candidate_rows);
    ASSERT_TRUE(avoided_membership_rows);
    ASSERT_TRUE(marker_capacity_bytes);
    EXPECT_GE(*candidate_rows, 2);
    EXPECT_EQ(*unique_edges, 2)
        << "The staged caller, relay, and leaf form two unique function-level call edges.";
    EXPECT_EQ(*duplicate_candidate_rows, *candidate_rows - *unique_edges)
        << "Target facts from multiple call-boundary sources must deduplicate before reverse adjacency is stored.";
    EXPECT_EQ(*avoided_membership_rows, *unique_edges)
        << "One per-function forward set row is avoided for every unique edge represented by reverse adjacency.";
    EXPECT_GE(*marker_capacity_bytes,
              static_cast<std::int64_t>(model.functions.size() * sizeof(std::size_t)))
        << "Duplicate suppression uses one dense caller stamp per staged callee.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [&](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            log.message != "Projected local and interprocedural field memory sources")
            return false;
        const auto field = std::ranges::find(
            log.fields, "callee_membership_rows_avoided", &telemetry::Field::key);
        return field != log.fields.end() && std::get_if<std::int64_t>(&field->value) != nullptr &&
               *std::get_if<std::int64_t>(&field->value) == *unique_edges;
    })) << "The stage log must report the same number of redundant forward membership rows removed.";

    verify_semantic_reports(
        *global_dfg, "GuardedCalleeStoreCurrentMemoryRoute",
        "A caller reads its discriminator, invokes a writer on the matching CFG branch, and then reads a payload. "
        "The current discriminator comes from the callee STORE; the earlier predicate remains attached to the exact "
        "call hop and argument substitution.",
        {{caller, caller_graph,
          "struct GuardedRecord { unsigned int type; unsigned int payload; };\n"
          "void relay_update_type(GuardedRecord *object);\n"
          "unsigned int read_payload(GuardedRecord *object) {\n"
          "    if (object->type == 1) { relay_update_type(object); return object->payload; }\n"
          "    return 0;\n"
          "}"},
         {relay, *relay_graph_result,
          "void relay_update_type(GuardedRecord *object) { update_type(object); }"},
         {callee, *callee_graph_result,
          "void update_type(GuardedRecord *object) { object->type = 2; }"}},
        model,
        {"The callee STORE is retained as the current discriminator source at the caller payload access.",
         "Both call hops are ordered from the guarded caller toward the STORE-owning function.",
         "Each hop names an exact full-width caller-to-callee storage substitution for the object base."},
        {"The invocation guard is path history; it does not imply that the callee still sees the old tag value."},
        {"A caller guard is copied onto sibling callsites or another indirect target.",
         "A cross-function STORE is treated as an unconditional memory fact when its argument substitution is absent."});
}

/// Verifies OR-separated guard routes preserve conjunctions within each branch and survive durable snapshots.
/// One accepted route tests the first discriminator directly; the second route must include its failed test and
/// the succeeding second discriminator, preventing flattening from implying that either atom holds everywhere.
TEST(ClassRecoveryGuardContextIntegration, PreservesDisjunctiveGuardRoutesAndTheirConjunctiveAtoms) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto input = typed_guard_disjunction_fixture(0x81c000U);
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    const auto model_result = service->build(*global_dfg, "guard-route-disjunction-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_EQ(duplicate_relation_identity_count(model.relations), 0U)
        << "Staged pointer and guard passes must publish one row per exact relation identity.";
    EXPECT_EQ(duplicate_guard_structure_count(model.contexts), 0U)
        << "Repeated propagation must not duplicate an identical edge atom or complete route.";

    const auto access = std::ranges::find_if(graph->memory_accesses, [](const GlobalDfgMemoryAccess& row) {
        return !row.is_write && row.normalized_offset == 0x10;
    });
    ASSERT_NE(access, graph->memory_accesses.end());
    const auto operation_occurrence = find_model_occurrence(
        model, input.function.key, SemanticNodeKind::operation, access->operation);
    ASSERT_TRUE(operation_occurrence);
    const auto field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& row) {
        return row.operation_occurrence == *operation_occurrence;
    });
    ASSERT_NE(field, model.fields.end());
    ASSERT_LT(field->context_id, model.contexts.size());
    const auto& context = model.contexts[field->context_id];
    ASSERT_EQ(context.guard_alternatives.size(), 2U)
        << "The payload is reached directly and through the fallthrough block, so its guard is a disjunction.";
    EXPECT_TRUE(std::ranges::all_of(context.guard_alternatives, [](const SemanticGuardAlternative& route) {
        return route.complete;
    }));
    const auto direct_route = std::ranges::find_if(context.guard_alternatives, [](const auto& route) {
        return route.predicates.size() == 1U;
    });
    ASSERT_NE(direct_route, context.guard_alternatives.end());
    EXPECT_EQ(direct_route->predicates.front().predicate, GlobalDfgPredicateOperator::equal);
    const auto nested_route = std::ranges::find_if(context.guard_alternatives, [](const auto& route) {
        return route.predicates.size() == 2U;
    });
    ASSERT_NE(nested_route, context.guard_alternatives.end());
    EXPECT_EQ(nested_route->predicates[0].predicate, GlobalDfgPredicateOperator::not_equal)
        << "The nested route must retain why execution fell through the first branch.";
    EXPECT_EQ(nested_route->predicates[1].predicate, GlobalDfgPredicateOperator::equal)
        << "The nested route additionally requires the second discriminator to match.";
    EXPECT_EQ(context.typed_predicates.size(), 3U)
        << "The compatibility index is the union of route atoms; the nested formula remains authoritative.";

    const auto build_span = std::ranges::find(spans.spans(), "class_recovery.build",
                                              &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end());
    const auto route_count = std::ranges::find(build_span->attributes,
                                               "class_recovery.typed_guard_route_mapping_count",
                                               &telemetry::Field::key);
    ASSERT_NE(route_count, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(route_count->value));
    EXPECT_GE(std::get<std::int64_t>(route_count->value), 2)
        << "The build span must account for each machine guard route that entered the semantic projection.";
    const auto atom_count = std::ranges::find(build_span->attributes,
                                              "class_recovery.typed_guard_atom_mapping_count",
                                              &telemetry::Field::key);
    ASSERT_NE(atom_count, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(atom_count->value));
    EXPECT_GE(std::get<std::int64_t>(atom_count->value), 3)
        << "Aggregate guard instrumentation records the mapped path atoms without per-node events.";
    const auto incomplete_route_count = std::ranges::find(
        build_span->attributes, "class_recovery.incomplete_guard_route_mapping_count", &telemetry::Field::key);
    ASSERT_NE(incomplete_route_count, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(incomplete_route_count->value));
    EXPECT_EQ(std::get<std::int64_t>(incomplete_route_count->value), 0)
        << "Both routes are complete in this closed fixture, so telemetry must agree with the model.";

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    const auto& restored = (*decoded)->contexts[field->context_id];
    ASSERT_EQ(restored.guard_alternatives.size(), 2U);
    for (std::size_t route_index = 0U; route_index < context.guard_alternatives.size(); ++route_index) {
        const auto& expected_route = context.guard_alternatives[route_index];
        const auto& restored_route = restored.guard_alternatives[route_index];
        EXPECT_EQ(restored_route.complete, expected_route.complete);
        ASSERT_EQ(restored_route.predicates.size(), expected_route.predicates.size());
        for (std::size_t predicate_index = 0U; predicate_index < expected_route.predicates.size(); ++predicate_index) {
            EXPECT_EQ(restored_route.predicates[predicate_index].predicate,
                      expected_route.predicates[predicate_index].predicate);
            EXPECT_EQ(restored_route.predicates[predicate_index].controlling_edge,
                      expected_route.predicates[predicate_index].controlling_edge);
        }
    }

    const auto graph_view = global_dfg->get_local_graph(input.function.key);
    ASSERT_TRUE(graph_view) << graph_view.error().message;
    verify_semantic_reports(
        *global_dfg, "DisjunctiveTypedGuardRoutes",
        "The same payload load is reachable through a direct first-tag match or a second-tag match after the first "
        "comparison fails. The semantic context must preserve OR between routes and AND within the second route.",
        {{input, *graph_view,
          "struct GuardedAlternatives { unsigned int first; unsigned int second; unsigned int payload; };\n"
          "unsigned int read_payload(GuardedAlternatives *object) {\n"
          "    if (object->first == 1) return object->payload;\n"
          "    if (object->second == 2) return object->payload;\n"
          "    return 0;\n"
          "}"}},
        model,
        {"The direct route retains first == 1.",
         "The nested route retains first != 1 AND second == 2.",
         "Both route groupings survive a value-only snapshot round trip."},
        {"Both alternatives are edge-qualified feasible paths, not a global MUST classification."},
        {"Flattening the three guard atoms into one conjunction.",
         "Dropping the first-branch fallthrough predicate from the second route."});
}

/// Verifies a constant bit mask in a typed guard remains attached to the original packed field value.
/// The comparison's temporary INT_AND output is retained as provenance while its input occurrence and mask are
/// made directly queryable and durable for discriminator and packed-layout clients.
TEST(ClassRecoveryGuardContextIntegration, RetainsMaskedGuardOperandAndConstantMask) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto input = typed_mask_guard_fixture(0x81d000U);
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    const auto model_result = service->build(*global_dfg, "masked-guard-operand-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto payload_access = std::ranges::find_if(graph->memory_accesses, [](const GlobalDfgMemoryAccess& access) {
        return !access.is_write && access.normalized_offset == 0x10U;
    });
    ASSERT_NE(payload_access, graph->memory_accesses.end());
    const auto payload_operation = find_model_occurrence(
        model, input.function.key, SemanticNodeKind::operation, payload_access->operation);
    ASSERT_TRUE(payload_operation);
    const auto field = std::ranges::find(model.fields, *payload_operation, &SemanticFieldObservation::operation_occurrence);
    ASSERT_NE(field, model.fields.end());
    ASSERT_LT(field->context_id, model.contexts.size());
    const auto& context = model.contexts[field->context_id];
    ASSERT_EQ(context.typed_predicates.size(), 1U);
    ASSERT_EQ(context.guard_alternatives.size(), 1U);
    ASSERT_EQ(context.guard_alternatives.front().predicates.size(), 1U);
    const auto& predicate = context.typed_predicates.front();
    EXPECT_EQ(predicate.predicate, GlobalDfgPredicateOperator::equal);
    EXPECT_EQ(predicate.left_operand_mask, std::optional<std::uint64_t>{0x0cU});
    EXPECT_EQ(predicate.right_operand_mask, std::nullopt);
    ASSERT_TRUE(predicate.right_occurrence);
    ASSERT_TRUE(predicate.comparison_operation_occurrence);

    const auto flags_access = std::ranges::find_if(graph->memory_accesses, [](const GlobalDfgMemoryAccess& access) {
        return !access.is_write && access.normalized_offset == 0x08U;
    });
    ASSERT_NE(flags_access, graph->memory_accesses.end());
    ASSERT_TRUE(flags_access->content_value);
    const auto flags_occurrence = find_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, *flags_access->content_value);
    ASSERT_TRUE(flags_occurrence);
    EXPECT_EQ(predicate.left_occurrence, *flags_occurrence)
        << "The guard must name the packed flags LOAD, not the temporary result of INT_AND.";
    const auto masked_operation = std::ranges::find_if(graph->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == recode::core::PcodeOpcode::int_and && operation.output.has_value();
    });
    ASSERT_NE(masked_operation, graph->operations.end());
    const auto masked_occurrence = find_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, *masked_operation->output);
    ASSERT_TRUE(masked_occurrence);
    EXPECT_NE(predicate.left_occurrence, *masked_occurrence)
        << "The structured guard keeps the transform's source and mask instead of disguising the temporary as a field.";

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":46"), std::string::npos);
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    const auto& restored = (*decoded)->contexts[field->context_id];
    ASSERT_EQ(restored.typed_predicates.size(), 1U);
    EXPECT_EQ(restored.typed_predicates.front().left_operand_mask, predicate.left_operand_mask);
    ASSERT_EQ(restored.guard_alternatives.size(), 1U);
    ASSERT_EQ(restored.guard_alternatives.front().predicates.size(), 1U);
    EXPECT_EQ(restored.guard_alternatives.front().predicates.front().left_operand_mask,
              predicate.left_operand_mask);

    const auto build_span = std::ranges::find(spans.spans(), "class_recovery.build",
                                              &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end());
    const auto mask_count = std::ranges::find(build_span->attributes,
                                              "class_recovery.masked_guard_operand_mapping_count",
                                              &telemetry::Field::key);
    ASSERT_NE(mask_count, build_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(mask_count->value));
    EXPECT_GE(std::get<std::int64_t>(mask_count->value), 1)
        << "The aggregate build span must report constant-masked operands projected into semantic guards.";

    const auto graph_view = global_dfg->get_local_graph(input.function.key);
    ASSERT_TRUE(graph_view) << graph_view.error().message;
    verify_semantic_reports(
        *global_dfg, "MaskedTypedGuardRetainsPackedSource",
        "The payload read is guarded by a mask comparison over the packed flags field. The semantic predicate keeps "
        "the original LOAD occurrence, the constant mask, and the comparison constant as separate evidence.",
        {{input, *graph_view,
          "struct PackedFlags { unsigned int flags; unsigned int payload; };\n"
          "unsigned int read_payload(PackedFlags *packet) {\n"
        "    if (((packet->flags & 0x0f) & 0x0c) == 0x08) return packet->payload;\n"
          "    return 0;\n"
          "}"}},
        model,
        {"The guard's source occurrence is the +0x08 flags LOAD.",
         "The left operand mask is 0x0c and the right comparison value remains an independent constant occurrence.",
         "Schema-v11 snapshot reload preserves the mask in both the compatibility atom list and route formula."},
        {"The +0x10 payload read remains conditional on the exact edge carrying the masked equality."},
        {"The INT_AND result is reported as if it were the original field value.",
         "The mask is dropped from the durable typed predicate."});
}

/// Verifies exact receiver deltas remain queryable and stale thunk facts disappear after replacing the body.
/// The same memory access moves from +0x10 to +0x08 when the adjustment changes from -0x10 to -0x18.
TEST(ClassRecoveryAddressExpressionIntegration, ReplacingThunkDeltaRebasesFieldsAndRetractsOldAddressFacts) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t entry = 0x81e000U;
    const auto receiver_storage = recode::services::global_dfg::tests::storage("register", 0x08U, 8U);
    const auto adjusted_storage = recode::services::global_dfg::tests::storage("unique", entry + 0x100U, 8U);
    const auto field_address_storage = recode::services::global_dfg::tests::storage("unique", entry + 0x108U, 8U);
    const auto make_model = [&](std::int64_t delta, std::shared_ptr<const GlobalDfgLocalGraph>& graph) {
        const auto input = adjusted_subobject_fixture(entry, delta);
        const auto graph_result = global_dfg->build_function(input);
        EXPECT_TRUE(graph_result) << (graph_result ? "" : graph_result.error().message);
        if (!graph_result)
            return std::pair{input, std::shared_ptr<const ProgramSemanticModel>{}};
        graph = *graph_result;
        const auto model_result = service->build(*global_dfg, "m14-thunk-delta-mutation-v1");
        EXPECT_TRUE(model_result) << (model_result ? "" : model_result.error().message);
        return std::pair{input, model_result ? *model_result : std::shared_ptr<const ProgramSemanticModel>{}};
    };

    std::shared_ptr<const GlobalDfgLocalGraph> before_graph;
    auto [before_input, before_model] = make_model(-0x10, before_graph);
    ASSERT_NE(before_model, nullptr);
    ASSERT_NE(before_graph, nullptr);
    EXPECT_EQ(duplicate_relation_identity_count(before_model->relations), 0U)
        << "Each signed arithmetic step and its normalized subobject view should have one durable fact row.";
    const auto* before_adjustment = find_graph_operation(
        *before_graph, recode::core::PcodeOpcode::int_add, adjusted_storage);
    ASSERT_NE(before_adjustment, nullptr);
    const auto* before_adjusted_value = find_graph_value(
        *before_graph, GlobalDfgValueKind::operation_output, adjusted_storage);
    ASSERT_NE(before_adjusted_value, nullptr);
    const auto before_source = find_model_occurrence(
        *before_model, before_input.function.key, SemanticNodeKind::value, before_adjustment->inputs.front());
    const auto before_destination = find_model_occurrence(
        *before_model, before_input.function.key, SemanticNodeKind::value, before_adjusted_value->id);
    const auto before_adjustment_occurrence = find_model_occurrence(
        *before_model, before_input.function.key, SemanticNodeKind::operation, before_adjustment->id);
    ASSERT_TRUE(before_source);
    ASSERT_TRUE(before_destination);
    ASSERT_TRUE(before_adjustment_occurrence);
    const auto before_delta = std::ranges::find_if(before_model->relations, [&](const SemanticRelationFact& row) {
        return row.kind == SemanticRelationKind::address_expression &&
               row.source_occurrence == *before_source && row.destination_occurrence == *before_destination &&
               row.byte_displacement == -0x10;
    });
    ASSERT_NE(before_delta, before_model->relations.end())
        << "The first address edge must expose the thunk's signed -0x10 adjustment.";
    EXPECT_EQ(before_delta->transformation, SemanticTransformationKind::address_calculation);
    EXPECT_NE(before_delta->boundary_occurrence, std::nullopt);
    EXPECT_TRUE(std::ranges::any_of(before_delta->support_occurrences, [&](std::uint32_t occurrence) {
        return occurrence == *before_adjustment_occurrence;
    }));
    const auto* before_field_address = find_graph_value(
        *before_graph, GlobalDfgValueKind::operation_output, field_address_storage);
    ASSERT_NE(before_field_address, nullptr);
    const auto before_field_address_occurrence = find_model_occurrence(
        *before_model, before_input.function.key, SemanticNodeKind::value, before_field_address->id);
    ASSERT_TRUE(before_field_address_occurrence);
    EXPECT_TRUE(std::ranges::any_of(before_model->relations, [&](const SemanticRelationFact& row) {
        return row.kind == SemanticRelationKind::address_expression &&
               row.source_occurrence == *before_destination &&
               row.destination_occurrence == *before_field_address_occurrence &&
               row.byte_displacement == 0x20;
    })) << "The second address calculation must remain a separate +0x20 edge.";
    EXPECT_FALSE(std::ranges::any_of(before_model->relations, [&](const SemanticRelationFact& row) {
        return row.source_occurrence == *before_source && row.destination_occurrence == *before_destination &&
               (row.kind == SemanticRelationKind::exact_bits || row.kind == SemanticRelationKind::same_object);
    })) << "An address delta is arithmetic provenance; it must not become pointer-bit identity or object equality.";
    EXPECT_TRUE(std::ranges::any_of(before_model->relations, [&](const SemanticRelationFact& row) {
        return row.kind == SemanticRelationKind::subobject && row.source_occurrence == *before_destination &&
               row.destination_occurrence == *before_source && row.byte_displacement == 0x10 &&
               row.transformation == SemanticTransformationKind::address_calculation;
    })) << "A known negative pointer adjustment is also queryable as a positive byte-relative view from its result.";

    const auto before_load = std::ranges::find_if(before_graph->memory_accesses, [](const auto& access) {
        return !access.is_write;
    });
    ASSERT_NE(before_load, before_graph->memory_accesses.end());
    const auto before_load_operation = find_model_occurrence(
        *before_model, before_input.function.key, SemanticNodeKind::operation, before_load->operation);
    ASSERT_TRUE(before_load_operation);
    const auto before_field = std::ranges::find_if(before_model->fields, [&](const auto& field) {
        return field.operation_occurrence == *before_load_operation;
    });
    ASSERT_NE(before_field, before_model->fields.end());
    EXPECT_EQ(before_field->byte_offset, 0x10);

    const auto before_snapshot = service->encode_snapshot(*before_model);
    ASSERT_TRUE(before_snapshot) << before_snapshot.error().message;
    EXPECT_NE(before_snapshot->find("\"schema\":46"), std::string::npos);
    const auto before_decoded = service->decode_snapshot(*before_snapshot);
    ASSERT_TRUE(before_decoded) << before_decoded.error().message;
    EXPECT_EQ((*before_decoded)->model_id, before_model->model_id)
        << "A current-schema snapshot keeps its canonical identity after reload.";
    EXPECT_TRUE(std::ranges::any_of((*before_decoded)->relations, [](const SemanticRelationFact& row) {
        return row.kind == SemanticRelationKind::address_expression && row.byte_displacement == -0x10;
    })) << "The durable model must preserve signed address arithmetic after source graph release.";
    EXPECT_TRUE(std::ranges::any_of((*before_decoded)->relations, [](const SemanticRelationFact& row) {
        return row.kind == SemanticRelationKind::subobject && row.byte_displacement == 0x10;
    })) << "The durable snapshot also retains its normalized positive adjusted-view relation.";
    const auto legacy_snapshot = schema_v7_snapshot_from_v17(*before_snapshot);
    ASSERT_TRUE(legacy_snapshot);
    EXPECT_EQ(legacy_snapshot->find("byte_displacement"), std::string::npos);
    const auto legacy_model = service->decode_snapshot(*legacy_snapshot);
    ASSERT_TRUE(legacy_model) << legacy_model.error().message;
    EXPECT_FALSE(std::ranges::any_of((*legacy_model)->relations, [](const SemanticRelationFact& row) {
        return row.byte_displacement.has_value();
    })) << "Older schemas preserve the generic address relation but do not fabricate its later exact delta.";
    auto malformed_relation_model = *before_model;
    SemanticRelationFactTable malformed_relations;
    bool malformed_relation_added{};
    for (std::size_t relation_index = 0U; relation_index < malformed_relation_model.relations.size();
         ++relation_index) {
        auto relation = malformed_relation_model.relations.get(relation_index);
        if (!malformed_relation_added && relation.kind == SemanticRelationKind::exact_bits) {
            relation.byte_displacement = 4;
            malformed_relation_added = true;
        }
        malformed_relations.push_back(std::move(relation));
    }
    ASSERT_TRUE(malformed_relation_added);
    malformed_relation_model.relations = std::move(malformed_relations);
    EXPECT_FALSE(service->encode_snapshot(malformed_relation_model))
        << "Exact byte displacements are limited to address calculations and their derived byte-view relations.";

    const auto before_span = std::ranges::find(spans.spans(), "class_recovery.build",
                                               &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(before_span, spans.spans().end());
    const auto before_adjustment_count = std::ranges::find(
        before_span->attributes, "class_recovery.address_adjustment_relation_count", &telemetry::Field::key);
    ASSERT_NE(before_adjustment_count, before_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(before_adjustment_count->value));
    EXPECT_GE(std::get<std::int64_t>(before_adjustment_count->value), 2)
        << "The model span counts the two exact address steps used to reach the field.";

    const auto before_graph_view = global_dfg->get_local_graph(before_input.function.key);
    ASSERT_TRUE(before_graph_view) << before_graph_view.error().message;
    verify_semantic_reports(
        *global_dfg, "M14ThunkDeltaMinus0x10",
        "A receiver is adjusted by -0x10 and then advanced by +0x20 before a field read. The semantic graph must "
        "retain each address step as a signed relation while reporting the net field offset.",
        {{before_input, *before_graph_view,
          "unsigned int read_adjusted(unsigned char *complete) {\n"
          "    unsigned char *view = complete - 0x10;\n"
          "    return *(unsigned int *)(view + 0x20);\n"
          "}"}},
        *before_model,
        {"The receiver-to-view edge records delta -16 bytes.",
         "The final memory observation is at +0x10 relative to the incoming receiver."},
        {"The +0x20 operation remains a distinct address step from the thunk adjustment."},
        {"The adjusted pointer is not reported as an exact-bit copy of the original receiver.",
         "Address arithmetic alone does not assert a source-language base class or pointee type."});

    std::shared_ptr<const GlobalDfgLocalGraph> after_graph;
    auto [after_input, after_model] = make_model(-0x18, after_graph);
    ASSERT_NE(after_model, nullptr);
    ASSERT_NE(after_graph, nullptr);
    EXPECT_NE(after_model->model_id, before_model->model_id)
        << "Replacing the thunk body must publish a content-distinct immutable model generation.";
    EXPECT_TRUE(std::ranges::any_of(before_model->relations, [](const SemanticRelationFact& row) {
        return row.kind == SemanticRelationKind::address_expression && row.byte_displacement == -0x10;
    })) << "A previously returned immutable model remains valid after graph replacement.";
    EXPECT_FALSE(std::ranges::any_of(after_model->relations, [](const SemanticRelationFact& row) {
        return row.kind == SemanticRelationKind::address_expression && row.byte_displacement == -0x10;
    })) << "The new generation must not retain the removed thunk displacement.";
    EXPECT_TRUE(std::ranges::any_of(after_model->relations, [](const SemanticRelationFact& row) {
        return row.kind == SemanticRelationKind::address_expression && row.byte_displacement == -0x18;
    }));

    const auto after_load = std::ranges::find_if(after_graph->memory_accesses, [](const auto& access) {
        return !access.is_write;
    });
    ASSERT_NE(after_load, after_graph->memory_accesses.end());
    const auto after_load_operation = find_model_occurrence(
        *after_model, after_input.function.key, SemanticNodeKind::operation, after_load->operation);
    ASSERT_TRUE(after_load_operation);
    const auto after_field = std::ranges::find_if(after_model->fields, [&](const auto& field) {
        return field.operation_occurrence == *after_load_operation;
    });
    ASSERT_NE(after_field, after_model->fields.end());
    EXPECT_EQ(after_field->byte_offset, 0x08);
    const auto* after_adjusted_value = find_graph_value(
        *after_graph, GlobalDfgValueKind::operation_output, adjusted_storage);
    const auto* after_field_address = find_graph_value(
        *after_graph, GlobalDfgValueKind::operation_output, field_address_storage);
    ASSERT_NE(after_adjusted_value, nullptr);
    ASSERT_NE(after_field_address, nullptr);
    const auto after_adjusted_occurrence = find_model_occurrence(
        *after_model, after_input.function.key, SemanticNodeKind::value, after_adjusted_value->id);
    const auto after_field_address_occurrence = find_model_occurrence(
        *after_model, after_input.function.key, SemanticNodeKind::value, after_field_address->id);
    ASSERT_TRUE(after_adjusted_occurrence);
    ASSERT_TRUE(after_field_address_occurrence);
    EXPECT_TRUE(std::ranges::any_of(after_model->relations, [&](const SemanticRelationFact& row) {
        return row.kind == SemanticRelationKind::address_expression &&
               row.source_occurrence == *after_adjusted_occurrence &&
               row.destination_occurrence == *after_field_address_occurrence &&
               row.byte_displacement == 0x20;
    })) << "The fixed +0x20 follow-up adjustment survives the thunk delta mutation.";

    const auto after_graph_view = global_dfg->get_local_graph(after_input.function.key);
    ASSERT_TRUE(after_graph_view) << after_graph_view.error().message;
    verify_semantic_reports(
        *global_dfg, "M14ThunkDeltaMinus0x18",
        "Replacing the receiver adjustment with -0x18 changes the net field offset to +0x08. Old address facts "
        "must disappear from the rebuilt model while the old model generation stays immutable.",
        {{after_input, *after_graph_view,
          "unsigned int read_adjusted(unsigned char *complete) {\n"
          "    unsigned char *view = complete - 0x18;\n"
          "    return *(unsigned int *)(view + 0x20);\n"
          "}"}},
        *after_model,
        {"The receiver-to-view edge records delta -24 bytes.",
         "The final memory observation moves to +0x08 relative to the incoming receiver."},
        {"The +0x20 operation remains separately visible in relation provenance."},
        {"The new model contains no relation carrying the replaced -0x10 thunk delta.",
         "Address arithmetic does not merge the view pointer into an exact-bit or same-object group."});
}

/// Verifies signed address adjustment provenance crosses a real ABI call boundary and rebases a callee field.
/// The caller passes `complete - delta` in RCX; the callee reads `receiver + 0x20`, so the caller-relative view is
/// +0x10 for delta -0x10 and +0x08 after changing the thunk to -0x18.
TEST(ClassRecoveryAddressExpressionIntegration, ComposesAdjustorDeltaAcrossCallAndRebuildsFieldRoute) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;
    constexpr std::uint64_t thunk_entry = 0x81f000U;
    constexpr std::uint64_t callee_entry = 0x81f100U;
    const auto callee = adjusted_base_method_fixture(callee_entry, profile);
    const auto callee_graph_result = global_dfg->build_function(callee);
    ASSERT_TRUE(callee_graph_result) << callee_graph_result.error().message;
    const auto* callee_formal_value = find_graph_value(
        **callee_graph_result, GlobalDfgValueKind::local_entry,
        recode::services::global_dfg::tests::storage("register", 0x08U, 8U));
    ASSERT_NE(callee_formal_value, nullptr);
    const auto* callee_adjustment = find_graph_operation(
        **callee_graph_result, recode::core::PcodeOpcode::int_add,
        recode::services::global_dfg::tests::storage("unique", callee_entry + 0x100U, 8U));
    ASSERT_NE(callee_adjustment, nullptr);
    const auto callee_address_value = find_operation_output(**callee_graph_result, callee_adjustment->id);
    ASSERT_TRUE(callee_address_value);
    const auto* callee_load = find_graph_operation(**callee_graph_result, recode::core::PcodeOpcode::load);
    ASSERT_NE(callee_load, nullptr);

    const auto rebuild = [&](std::int64_t delta,
                             std::shared_ptr<const GlobalDfgLocalGraph>& thunk_graph,
                             std::shared_ptr<const ProgramSemanticModel>& model) {
        auto thunk = interprocedural_adjustor_thunk_fixture(thunk_entry, callee_entry, delta, profile);
        const auto graph = global_dfg->build_function(thunk);
        EXPECT_TRUE(graph) << (graph ? "" : graph.error().message);
        if (!graph)
            return thunk;
        thunk_graph = *graph;
        const auto built = service->build(*global_dfg, "m14-interprocedural-adjustor-v1");
        EXPECT_TRUE(built) << (built ? "" : built.error().message);
        if (built)
            model = *built;
        return thunk;
    };

    std::shared_ptr<const GlobalDfgLocalGraph> before_thunk_graph;
    std::shared_ptr<const ProgramSemanticModel> before_model;
    const auto before_thunk = rebuild(-0x10, before_thunk_graph, before_model);
    ASSERT_NE(before_thunk_graph, nullptr);
    ASSERT_NE(before_model, nullptr);
    const auto* thunk_formal_value = find_graph_value(
        *before_thunk_graph, GlobalDfgValueKind::local_entry,
        recode::services::global_dfg::tests::storage("register", 0x08U, 8U));
    ASSERT_NE(thunk_formal_value, nullptr);
    const auto* thunk_adjustment = find_graph_operation(
        *before_thunk_graph, recode::core::PcodeOpcode::int_add,
        recode::services::global_dfg::tests::storage("unique", thunk_entry + 0x100U, 8U));
    ASSERT_NE(thunk_adjustment, nullptr);
    const auto thunk_adjusted_value = find_operation_output(*before_thunk_graph, thunk_adjustment->id);
    ASSERT_TRUE(thunk_adjusted_value);
    const auto* thunk_call = find_graph_operation(*before_thunk_graph, recode::core::PcodeOpcode::call);
    ASSERT_NE(thunk_call, nullptr);
    const auto thunk_formal_occurrence = find_model_occurrence(
        *before_model, before_thunk.function.key, SemanticNodeKind::value, thunk_formal_value->id);
    const auto thunk_adjusted_occurrence = find_model_occurrence(
        *before_model, before_thunk.function.key, SemanticNodeKind::value, *thunk_adjusted_value);
    const auto thunk_call_occurrence = find_model_occurrence(
        *before_model, before_thunk.function.key, SemanticNodeKind::operation, thunk_call->id);
    const auto base_formal_occurrence = find_model_occurrence(
        *before_model, callee.function.key, SemanticNodeKind::value, callee_formal_value->id);
    const auto base_address_occurrence = find_model_occurrence(
        *before_model, callee.function.key, SemanticNodeKind::value, *callee_address_value);
    const auto base_load_occurrence = find_model_occurrence(
        *before_model, callee.function.key, SemanticNodeKind::operation, callee_load->id);
    ASSERT_TRUE(thunk_formal_occurrence);
    ASSERT_TRUE(thunk_adjusted_occurrence);
    ASSERT_TRUE(thunk_call_occurrence);
    ASSERT_TRUE(base_formal_occurrence);
    ASSERT_TRUE(base_address_occurrence);
    ASSERT_TRUE(base_load_occurrence);

    const auto before_delta = std::ranges::find_if(before_model->relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::address_expression &&
               relation.source_occurrence == *thunk_formal_occurrence &&
               relation.destination_occurrence == *thunk_adjusted_occurrence &&
               relation.boundary_occurrence == *thunk_call_occurrence &&
               relation.byte_displacement == -0x10;
    });
    ASSERT_NE(before_delta, before_model->relations.end())
        << "The caller-side -0x10 delta must be retained under the exact callsite context.";
    const auto before_argument = std::ranges::find_if(before_model->relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.destination_occurrence == *base_formal_occurrence &&
               relation.boundary_occurrence == *thunk_call_occurrence;
    });
    ASSERT_NE(before_argument, before_model->relations.end());
    EXPECT_EQ(before_delta->context_id, before_argument->context_id)
        << "The adjustment and ABI binding must describe the same invocation alternative.";
    EXPECT_TRUE(std::ranges::any_of(before_model->relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *thunk_adjusted_occurrence &&
               relation.destination_occurrence == before_argument->source_occurrence;
    })) << "The local COPY into RCX must connect the adjusted pointer to the call's actual input.";
    EXPECT_TRUE(std::ranges::any_of(before_model->type_evidence, [&](const auto& evidence) {
        return evidence.kind == SemanticTypeKind::data_pointer &&
               evidence.subject_occurrence == *thunk_formal_occurrence;
    })) << "Pointer use in the callee must flow backward through the address transform to the complete receiver.";
    EXPECT_FALSE(std::ranges::any_of(before_model->relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::semantic_quantity &&
               (relation.source_occurrence == *thunk_formal_occurrence ||
                relation.destination_occurrence == *thunk_adjusted_occurrence);
    })) << "A receiver adjustment used as a call argument is address flow, not an integer quantity update.";
    EXPECT_FALSE(std::ranges::any_of(before_model->relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               relation.source_occurrence == *thunk_formal_occurrence &&
               relation.destination_occurrence == *thunk_adjusted_occurrence;
    })) << "Pointer interpretation can flow across adjustment without claiming equal runtime addresses.";
    const auto input_view = std::ranges::find_if(before_model->object_groups, [&](const auto& group) {
        return std::ranges::find(group.root_occurrences, *thunk_formal_occurrence) != group.root_occurrences.end();
    });
    const auto adjusted_view = std::ranges::find_if(before_model->object_groups, [&](const auto& group) {
        return std::ranges::find(group.root_occurrences, *thunk_adjusted_occurrence) != group.root_occurrences.end();
    });
    ASSERT_NE(input_view, before_model->object_groups.end());
    ASSERT_NE(adjusted_view, before_model->object_groups.end());
    EXPECT_NE(input_view->id, adjusted_view->id)
        << "An address adjustment creates distinct pointer views instead of one unqualified object group.";
    EXPECT_TRUE(std::ranges::find(input_view->related_object_groups, adjusted_view->id) !=
                input_view->related_object_groups.end());
    EXPECT_TRUE(std::ranges::find(adjusted_view->related_object_groups, input_view->id) !=
                adjusted_view->related_object_groups.end());
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        if (span.name != "class_recovery.build")
            return false;
        // These bounded aggregate counters prove the pointer prepass and relation emitter are observable.
        const auto has_positive_counter = [&](std::string_view key) {
            const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
            return attribute != span.attributes.end() &&
                   std::holds_alternative<std::int64_t>(attribute->value) &&
                   std::get<std::int64_t>(attribute->value) > 0;
        };
        return has_positive_counter("class_recovery.pointer_call_input_query_count") &&
               has_positive_counter("class_recovery.pointer_call_address_root_count") &&
               has_positive_counter("class_recovery.address_adjustment_relation_count") &&
               has_positive_counter("class_recovery.interprocedural_field_projection_count");
    })) << "The model build span reports bounded pointer-call classification and address adjustment work.";
    EXPECT_TRUE(std::ranges::any_of(before_model->relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::address_expression &&
               relation.source_occurrence == *base_formal_occurrence &&
               relation.destination_occurrence == *base_address_occurrence &&
               relation.boundary_occurrence == *base_load_occurrence &&
               relation.byte_displacement == 0x20;
    })) << "The callee field's +0x20 offset remains a separate address step.";
    EXPECT_EQ(before_delta->byte_displacement.value() + 0x20, 0x10)
        << "The complete-object-relative field route is (-0x10) + 0x20 = +0x10.";
    const auto before_field = std::ranges::find_if(before_model->fields, [&](const auto& field) {
        return field.operation_occurrence == *base_load_occurrence;
    });
    ASSERT_NE(before_field, before_model->fields.end());
    EXPECT_EQ(before_field->byte_offset, 0x20)
        << "The original callee observation remains relative to its receiver formal.";
    const auto before_field_index = static_cast<std::uint32_t>(before_field - before_model->fields.begin());
    const auto before_projection = std::ranges::find_if(before_model->fields, [&](const auto& field) {
        return field.projection_source_field == before_field_index &&
               field.projection_call_occurrence == *thunk_call_occurrence;
    });
    ASSERT_NE(before_projection, before_model->fields.end())
        << "The index must materialize a caller-owned field view for the adjusted receiver.";
    EXPECT_EQ(before_projection->owner_group, input_view->id);
    EXPECT_EQ(before_projection->byte_offset, 0x10);
    EXPECT_EQ(before_projection->projection_byte_displacement, -0x10);
    EXPECT_EQ(before_projection->projection_actual_occurrence, before_argument->source_occurrence);
    EXPECT_EQ(before_projection->context_id, before_argument->context_id);
    EXPECT_EQ(before_projection->strength, before_argument->strength)
        << "The projected field retains the call binding's may-level confidence.";
    const auto caller_group_view = service->get_group(*before_model, input_view->id, SemanticQueryPage{0U, 32U});
    ASSERT_TRUE(caller_group_view);
    EXPECT_TRUE(std::ranges::any_of(caller_group_view->fields.rows, [&](const auto& field) {
        return field.projection_source_field == before_field_index && field.byte_offset == 0x10;
    })) << "The public group index exposes the rebased field with its callsite provenance.";

    // This fixture has a real pointer-formal prepass hit; verify its cached result is borrowed during binding and
    // destroyed before the later whole-program memory state is expanded.
    const auto captured_before_spans = spans.spans();
    const auto call_input_cache_release = std::ranges::find(
        captured_before_spans, "class_recovery.release_consumed_pointer_call_input_cache",
        &telemetry::CapturedSpanRecord::name);
    const auto adjustment_candidate_release = std::ranges::find(
        captured_before_spans, "class_recovery.release_consumed_pointer_adjustment_candidate_keys",
        &telemetry::CapturedSpanRecord::name);
    const auto adjustment_fixpoint_release = std::ranges::find(
        captured_before_spans, "class_recovery.release_consumed_pointer_adjustment_fixpoint_staging",
        &telemetry::CapturedSpanRecord::name);
    const auto memory_state_projection = std::ranges::find(
        captured_before_spans, "class_recovery.memory_state_projection", &telemetry::CapturedSpanRecord::name);
    const auto preserved_call_effect_release = std::ranges::find(
        captured_before_spans, "class_recovery.release_consumed_preserved_call_effect_inputs",
        &telemetry::CapturedSpanRecord::name);
    const auto pointer_formal_release = std::ranges::find(
        captured_before_spans, "class_recovery.release_consumed_pointer_register_formals",
        &telemetry::CapturedSpanRecord::name);
    const auto address_root_release = std::ranges::find(
        captured_before_spans, "class_recovery.release_consumed_interprocedural_address_roots",
        &telemetry::CapturedSpanRecord::name);
    const auto address_value_directory_release = std::ranges::find(
        captured_before_spans, "class_recovery.release_consumed_address_value_directory",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(call_input_cache_release, captured_before_spans.end());
    ASSERT_NE(adjustment_candidate_release, captured_before_spans.end());
    ASSERT_NE(adjustment_fixpoint_release, captured_before_spans.end());
    ASSERT_NE(preserved_call_effect_release, captured_before_spans.end());
    ASSERT_NE(memory_state_projection, captured_before_spans.end());
    ASSERT_NE(pointer_formal_release, captured_before_spans.end());
    ASSERT_NE(address_root_release, captured_before_spans.end());
    ASSERT_NE(address_value_directory_release, captured_before_spans.end());
    EXPECT_LT(std::ranges::distance(captured_before_spans.begin(), pointer_formal_release),
              std::ranges::distance(captured_before_spans.begin(), address_root_release))
        << "The ABI formal directory ends after prepass cache construction and before root seed expansion.";
    EXPECT_LT(std::ranges::distance(captured_before_spans.begin(), address_root_release),
              std::ranges::distance(captured_before_spans.begin(), address_value_directory_release))
        << "Interprocedural roots transfer into per-function worklists before the address-value directory is consumed.";
    EXPECT_LT(std::ranges::distance(captured_before_spans.begin(), call_input_cache_release),
              std::ranges::distance(captured_before_spans.begin(), memory_state_projection))
        << "Call-input alternatives must be reclaimed after ABI binding and before memory-state projection.";
    EXPECT_LT(std::ranges::distance(captured_before_spans.begin(), adjustment_candidate_release),
              std::ranges::distance(captured_before_spans.begin(), preserved_call_effect_release))
        << "Duplicate candidate keys end at the scan boundary, while the copied adjustment rows remain for the fixpoint.";
    EXPECT_LT(std::ranges::distance(captured_before_spans.begin(), preserved_call_effect_release),
              std::ranges::distance(captured_before_spans.begin(), adjustment_fixpoint_release))
        << "The fixpoint still consumes preserved-call inputs during candidate discovery before releasing its own state.";
    EXPECT_LT(std::ranges::distance(captured_before_spans.begin(), adjustment_fixpoint_release),
              std::ranges::distance(captured_before_spans.begin(), memory_state_projection))
        << "Durable pointer relations and types must be materialized before the larger memory-state stage begins.";
    // Resolve integer attributes against any captured stage so the lifecycle checks are not tied to field order.
    const auto span_metric = [](const telemetry::CapturedSpanRecord& record,
                                std::string_view key) -> std::optional<std::int64_t> {
        const auto field = std::ranges::find(record.attributes, key, &telemetry::Field::key);
        if (field == record.attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&field->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    // The fixture's interprocedural adjustor arithmetic populates both the deduplication key set and fixpoint caches.
    ASSERT_TRUE(span_metric(*adjustment_candidate_release,
                            "class_recovery.pointer_adjustment_candidate_key_release.row_count"));
    EXPECT_GT(*span_metric(*adjustment_candidate_release,
                           "class_recovery.pointer_adjustment_candidate_key_release.row_count"), 0);
    ASSERT_TRUE(span_metric(*adjustment_candidate_release,
                            "class_recovery.pointer_adjustment_candidate_key_release.estimated_capacity_bytes"));
    EXPECT_GT(*span_metric(*adjustment_candidate_release,
                           "class_recovery.pointer_adjustment_candidate_key_release.estimated_capacity_bytes"), 0);
    ASSERT_TRUE(span_metric(*adjustment_candidate_release,
                            "class_recovery.pointer_adjustment_candidate_key_release.remaining_row_count"));
    EXPECT_EQ(*span_metric(*adjustment_candidate_release,
                           "class_recovery.pointer_adjustment_candidate_key_release.remaining_row_count"), 0);
    ASSERT_TRUE(span_metric(*adjustment_fixpoint_release,
                            "class_recovery.pointer_adjustment_fixpoint_release.state_count"));
    EXPECT_GT(*span_metric(*adjustment_fixpoint_release,
                           "class_recovery.pointer_adjustment_fixpoint_release.state_count"), 0);
    ASSERT_TRUE(span_metric(*adjustment_fixpoint_release,
                            "class_recovery.pointer_adjustment_fixpoint_release.adjustment_row_count"));
    EXPECT_GT(*span_metric(*adjustment_fixpoint_release,
                           "class_recovery.pointer_adjustment_fixpoint_release.adjustment_row_count"), 0);
    ASSERT_TRUE(span_metric(*adjustment_fixpoint_release,
                            "class_recovery.pointer_adjustment_fixpoint_release.emitted_relation_key_count"));
    EXPECT_GT(*span_metric(*adjustment_fixpoint_release,
                           "class_recovery.pointer_adjustment_fixpoint_release.emitted_relation_key_count"), 0);
    ASSERT_TRUE(span_metric(*adjustment_fixpoint_release,
                            "class_recovery.pointer_adjustment_fixpoint_release.estimated_capacity_bytes"));
    EXPECT_GT(*span_metric(*adjustment_fixpoint_release,
                           "class_recovery.pointer_adjustment_fixpoint_release.estimated_capacity_bytes"), 0);
    for (const auto key : {
             "class_recovery.pointer_adjustment_fixpoint_release.remaining_state_count",
             "class_recovery.pointer_adjustment_fixpoint_release.remaining_state_occurrence_count",
             "class_recovery.pointer_adjustment_fixpoint_release.remaining_adjustment_row_count",
             "class_recovery.pointer_adjustment_fixpoint_release.remaining_emitted_relation_key_count",
             "class_recovery.pointer_adjustment_fixpoint_release.remaining_local_context_cache_count",
             "class_recovery.pointer_adjustment_fixpoint_release.remaining_combined_context_cache_count",
             "class_recovery.pointer_adjustment_fixpoint_release.remaining_reverse_seed_count"}) {
        ASSERT_TRUE(span_metric(*adjustment_fixpoint_release, key)) << key;
        EXPECT_EQ(*span_metric(*adjustment_fixpoint_release, key), 0) << key;
    }
    const auto adjustment_candidate_release_log = std::ranges::find_if(
        logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
            return log.component == "class_recovery" &&
                   log.message == "Released consumed pointer-adjustment candidate keys";
        });
    ASSERT_NE(adjustment_candidate_release_log, logs.logs().end());
    const auto candidate_log_remaining = std::ranges::find(
        adjustment_candidate_release_log->fields, "remaining_row_count", &telemetry::Field::key);
    ASSERT_NE(candidate_log_remaining, adjustment_candidate_release_log->fields.end());
    ASSERT_NE(std::get_if<std::int64_t>(&candidate_log_remaining->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&candidate_log_remaining->value), 0);
    const auto candidate_log_rows = std::ranges::find(
        adjustment_candidate_release_log->fields, "row_count", &telemetry::Field::key);
    ASSERT_NE(candidate_log_rows, adjustment_candidate_release_log->fields.end());
    ASSERT_NE(std::get_if<std::int64_t>(&candidate_log_rows->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&candidate_log_rows->value),
              *span_metric(*adjustment_candidate_release,
                           "class_recovery.pointer_adjustment_candidate_key_release.row_count"));
    const auto adjustment_fixpoint_release_log = std::ranges::find_if(
        logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
            return log.component == "class_recovery" &&
                   log.message == "Released consumed pointer-adjustment fixpoint staging";
        });
    ASSERT_NE(adjustment_fixpoint_release_log, logs.logs().end());
    const auto fixpoint_log_remaining = std::ranges::find(
        adjustment_fixpoint_release_log->fields, "remaining_state_count", &telemetry::Field::key);
    ASSERT_NE(fixpoint_log_remaining, adjustment_fixpoint_release_log->fields.end());
    ASSERT_NE(std::get_if<std::int64_t>(&fixpoint_log_remaining->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&fixpoint_log_remaining->value), 0);
    const auto fixpoint_log_states = std::ranges::find(
        adjustment_fixpoint_release_log->fields, "state_count", &telemetry::Field::key);
    ASSERT_NE(fixpoint_log_states, adjustment_fixpoint_release_log->fields.end());
    ASSERT_NE(std::get_if<std::int64_t>(&fixpoint_log_states->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&fixpoint_log_states->value),
              *span_metric(*adjustment_fixpoint_release,
                           "class_recovery.pointer_adjustment_fixpoint_release.state_count"));
    const auto fixpoint_log_adjustments = std::ranges::find(
        adjustment_fixpoint_release_log->fields, "adjustment_row_count", &telemetry::Field::key);
    ASSERT_NE(fixpoint_log_adjustments, adjustment_fixpoint_release_log->fields.end());
    ASSERT_NE(std::get_if<std::int64_t>(&fixpoint_log_adjustments->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&fixpoint_log_adjustments->value),
              *span_metric(*adjustment_fixpoint_release,
                           "class_recovery.pointer_adjustment_fixpoint_release.adjustment_row_count"));
    ASSERT_TRUE(span_metric(*pointer_formal_release,
                            "class_recovery.pointer_register_formal_release.storage_row_count"));
    EXPECT_GT(*span_metric(*pointer_formal_release,
                           "class_recovery.pointer_register_formal_release.storage_row_count"), 0);
    ASSERT_TRUE(span_metric(*pointer_formal_release,
                            "class_recovery.pointer_register_formal_release.estimated_capacity_bytes"));
    EXPECT_GT(*span_metric(*pointer_formal_release,
                           "class_recovery.pointer_register_formal_release.estimated_capacity_bytes"), 0);
    ASSERT_TRUE(span_metric(*pointer_formal_release,
                            "class_recovery.pointer_register_formal_release.remaining_map_entry_count"));
    EXPECT_EQ(*span_metric(*pointer_formal_release,
                           "class_recovery.pointer_register_formal_release.remaining_map_entry_count"), 0);
    ASSERT_TRUE(span_metric(*address_root_release,
                            "class_recovery.interprocedural_address_root_release.root_value_count"));
    ASSERT_TRUE(span_metric(*address_root_release,
                            "class_recovery.interprocedural_address_root_release.transferred_root_value_count"));
    ASSERT_TRUE(span_metric(*address_root_release,
                            "class_recovery.interprocedural_address_root_release.estimated_capacity_bytes"));
    EXPECT_GT(*span_metric(*address_root_release,
                           "class_recovery.interprocedural_address_root_release.root_value_count"), 0);
    EXPECT_GT(*span_metric(*address_root_release,
                           "class_recovery.interprocedural_address_root_release.estimated_capacity_bytes"), 0);
    EXPECT_EQ(*span_metric(*address_root_release,
                           "class_recovery.interprocedural_address_root_release.transferred_root_value_count"),
              *span_metric(*address_root_release,
                           "class_recovery.interprocedural_address_root_release.root_value_count"));
    ASSERT_TRUE(span_metric(*address_root_release,
                            "class_recovery.interprocedural_address_root_release.function_count"));
    ASSERT_TRUE(span_metric(*address_root_release,
                            "class_recovery.interprocedural_address_root_release.transferred_function_count"));
    EXPECT_EQ(*span_metric(*address_root_release,
                           "class_recovery.interprocedural_address_root_release.transferred_function_count"),
              *span_metric(*address_root_release,
                           "class_recovery.interprocedural_address_root_release.function_count"));
    ASSERT_TRUE(span_metric(*address_root_release,
                            "class_recovery.interprocedural_address_root_release.unclaimed_root_value_count"));
    EXPECT_EQ(*span_metric(*address_root_release,
                           "class_recovery.interprocedural_address_root_release.unclaimed_root_value_count"), 0);
    ASSERT_TRUE(span_metric(*address_root_release,
                            "class_recovery.interprocedural_address_root_release.remaining_function_count"));
    EXPECT_EQ(*span_metric(*address_root_release,
                           "class_recovery.interprocedural_address_root_release.remaining_function_count"), 0);
    // Structured logs mirror the span's zero-residual state so operational consumers can verify reclamation too.
    const auto formal_release_log = std::ranges::find_if(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Released consumed pointer-register formal directory";
    });
    ASSERT_NE(formal_release_log, logs.logs().end());
    const auto formal_log_remaining = std::ranges::find(
        formal_release_log->fields, "remaining_map_entry_count", &telemetry::Field::key);
    ASSERT_NE(formal_log_remaining, formal_release_log->fields.end());
    ASSERT_NE(std::get_if<std::int64_t>(&formal_log_remaining->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&formal_log_remaining->value), 0);
    const auto root_release_log = std::ranges::find_if(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Released consumed interprocedural address roots";
    });
    ASSERT_NE(root_release_log, logs.logs().end());
    const auto root_log_unclaimed = std::ranges::find(
        root_release_log->fields, "unclaimed_root_value_count", &telemetry::Field::key);
    ASSERT_NE(root_log_unclaimed, root_release_log->fields.end());
    ASSERT_NE(std::get_if<std::int64_t>(&root_log_unclaimed->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&root_log_unclaimed->value), 0);
    // Keyed metric lookup keeps the assertions stable if the cache-release span gains additional attributes.
    const auto release_metric = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto field = std::ranges::find(call_input_cache_release->attributes, key, &telemetry::Field::key);
        if (field == call_input_cache_release->attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&field->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    ASSERT_TRUE(release_metric("class_recovery.pointer_call_input_cache_release.entry_count"));
    EXPECT_GT(*release_metric("class_recovery.pointer_call_input_cache_release.entry_count"), 0);
    ASSERT_TRUE(release_metric("class_recovery.pointer_call_input_cache_release.alternative_count"));
    EXPECT_GT(*release_metric("class_recovery.pointer_call_input_cache_release.alternative_count"), 0);
    ASSERT_TRUE(release_metric("class_recovery.pointer_call_input_cache_release.cache_hit_count"));
    EXPECT_GT(*release_metric("class_recovery.pointer_call_input_cache_release.cache_hit_count"), 0);
    ASSERT_TRUE(release_metric("class_recovery.pointer_call_input_cache_release.estimated_capacity_bytes"));
    EXPECT_GT(*release_metric("class_recovery.pointer_call_input_cache_release.estimated_capacity_bytes"), 0);
    ASSERT_TRUE(release_metric("class_recovery.pointer_call_input_cache_release.remaining_entry_count"));
    EXPECT_EQ(*release_metric("class_recovery.pointer_call_input_cache_release.remaining_entry_count"), 0);
    const auto last_consumer = std::ranges::find(
        call_input_cache_release->attributes, "class_recovery.pointer_call_input_cache_release.last_consumer",
        &telemetry::Field::key);
    ASSERT_NE(last_consumer, call_input_cache_release->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&last_consumer->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&last_consumer->value), "call_argument_binding_scan");
    const auto cache_release_log = std::ranges::find_if(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Released consumed pointer call-input cache";
    });
    ASSERT_NE(cache_release_log, logs.logs().end());
    const auto logged_remaining_entries = std::ranges::find(
        cache_release_log->fields, "remaining_entry_count", &telemetry::Field::key);
    ASSERT_NE(logged_remaining_entries, cache_release_log->fields.end());
    ASSERT_NE(std::get_if<std::int64_t>(&logged_remaining_entries->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&logged_remaining_entries->value), 0);

    const auto before_snapshot = service->encode_snapshot(*before_model);
    ASSERT_TRUE(before_snapshot) << before_snapshot.error().message;
    EXPECT_NE(before_snapshot->find("\"schema\":46"), std::string::npos);
    const auto before_decoded = service->decode_snapshot(*before_snapshot);
    ASSERT_TRUE(before_decoded) << before_decoded.error().message;
    EXPECT_TRUE(std::ranges::any_of((*before_decoded)->fields, [&](const auto& field) {
        return field.projection_source_field == before_field_index &&
               field.projection_call_occurrence == *thunk_call_occurrence && field.byte_offset == 0x10 &&
               field.projection_actual_occurrence == before_argument->source_occurrence &&
               field.projection_byte_displacement == -0x10;
    })) << "Schema 11 persists the source row, callsite, and exact rebasing delta.";
    const auto schema_v10 = schema_v10_snapshot_from_v17(*before_snapshot);
    ASSERT_TRUE(schema_v10);
    const auto decoded_v10 = service->decode_snapshot(*schema_v10);
    ASSERT_TRUE(decoded_v10) << decoded_v10.error().message;
    EXPECT_NE((*decoded_v10)->model_id.find("psm-model-sha256-v12-"), std::string::npos)
        << "Schema v10 has no source-body provenance fields, so decoding must use the legacy model identity domain.";
    EXPECT_FALSE(std::ranges::any_of((*decoded_v10)->fields, [](const auto& field) {
        return field.projection_source_field || field.projection_call_occurrence ||
               field.projection_actual_occurrence ||
               field.projection_byte_displacement;
    })) << "Schema 10 reload does not fabricate projected-field provenance.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        if (span.name != "class_recovery.decode_snapshot")
            return false;
        const auto attribute = std::ranges::find(
            span.attributes, "class_recovery.identity_recomputed", &telemetry::Field::key);
        return attribute != span.attributes.end() && std::holds_alternative<bool>(attribute->value) &&
               std::get<bool>(attribute->value);
    })) << "Snapshot migration emits a bounded identity-recompute attribute.";
    auto malformed_projection = *before_model;
    auto malformed_projected_field = std::ranges::find_if(malformed_projection.fields, [](const auto& field) {
        return field.projection_source_field.has_value();
    });
    ASSERT_NE(malformed_projected_field, malformed_projection.fields.end());
    malformed_projection.fields.replace_projection_call_occurrence(
        static_cast<std::size_t>(malformed_projected_field - malformed_projection.fields.begin()), std::nullopt);
    EXPECT_FALSE(service->encode_snapshot(malformed_projection))
        << "A projected field cannot be serialized without its callsite provenance.";

    const auto before_thunk_graph_view = global_dfg->get_local_graph(before_thunk.function.key);
    ASSERT_TRUE(before_thunk_graph_view) << before_thunk_graph_view.error().message;
    verify_semantic_reports(
        *global_dfg, "M14InterproceduralAdjustorDeltaMinus0x10",
        "An adjustor thunk subtracts 0x10 from its RCX receiver, passes the adjusted pointer to a separate base "
        "method, and the callee reads +0x20. The report must expose the contextual route whose net caller-relative "
        "field address is +0x10.",
        {{before_thunk, *before_thunk_graph_view,
          "void adjustor(unsigned char *complete) {\n"
          "    unsigned char *secondary = complete - 0x10;\n"
          "    base_method(secondary);\n"
          "}\n"},
         {callee, *callee_graph_result,
          "unsigned int base_method(unsigned char *secondary) {\n"
          "    return *(unsigned int *)(secondary + 0x20);\n"
          "}"}},
        *before_model,
        {"The thunk's -16 byte calculation and its RCX call binding share one callsite context.",
         "The callee independently records a +32 byte load address, so the route totals +16 bytes from the incoming "
         "complete-object pointer."},
        {"The callee row stays at +0x20; a provenance-linked caller view is materialized at +0x10."},
        {"Address arithmetic is not an exact copy and does not prove source-language inheritance or type equality."});

    std::shared_ptr<const GlobalDfgLocalGraph> after_thunk_graph;
    std::shared_ptr<const ProgramSemanticModel> after_model;
    const auto after_thunk = rebuild(-0x18, after_thunk_graph, after_model);
    ASSERT_NE(after_thunk_graph, nullptr);
    ASSERT_NE(after_model, nullptr);
    EXPECT_NE(after_model->model_id, before_model->model_id);
    EXPECT_TRUE(std::ranges::any_of(before_model->relations, [](const auto& relation) {
        return relation.kind == SemanticRelationKind::address_expression && relation.byte_displacement == -0x10;
    })) << "Previously returned model generations remain immutable after replacing the thunk body.";
    EXPECT_FALSE(std::ranges::any_of(after_model->relations, [](const auto& relation) {
        return relation.kind == SemanticRelationKind::address_expression && relation.byte_displacement == -0x10;
    })) << "The rebuilt generation cannot retain the replaced caller adjustment.";
    EXPECT_TRUE(std::ranges::any_of(after_model->relations, [](const auto& relation) {
        return relation.kind == SemanticRelationKind::address_expression && relation.byte_displacement == -0x18;
    }));
    const auto after_net_displacement = std::ranges::find_if(after_model->relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::address_expression &&
               relation.boundary_occurrence && relation.byte_displacement == -0x18;
    });
    ASSERT_NE(after_net_displacement, after_model->relations.end());
    EXPECT_EQ(after_net_displacement->byte_displacement.value() + 0x20, 0x08)
        << "Replacing the adjustor delta changes the caller-relative route to +0x08.";
    const auto after_load_occurrence = find_model_occurrence(
        *after_model, callee.function.key, SemanticNodeKind::operation, callee_load->id);
    ASSERT_TRUE(after_load_occurrence);
    const auto after_projection = std::ranges::find_if(after_model->fields, [&](const auto& field) {
        return field.projection_byte_displacement == -0x18 &&
               field.operation_occurrence == *after_load_occurrence;
    });
    ASSERT_NE(after_projection, after_model->fields.end());
    EXPECT_EQ(after_projection->byte_offset, 0x08);
    EXPECT_FALSE(std::ranges::any_of(after_model->fields, [](const auto& field) {
        return field.projection_byte_displacement == -0x10;
    })) << "The rebuilt index retracts the prior projected offset with the replaced thunk body.";

    const auto after_thunk_graph_view = global_dfg->get_local_graph(after_thunk.function.key);
    ASSERT_TRUE(after_thunk_graph_view) << after_thunk_graph_view.error().message;
    verify_semantic_reports(
        *global_dfg, "M14InterproceduralAdjustorDeltaMinus0x18",
        "Replacing the thunk adjustment with -0x18 changes the same callee field route to +0x08. The prior model "
        "must remain immutable and the new report must not retain the old delta.",
        {{after_thunk, *after_thunk_graph_view,
          "void adjustor(unsigned char *complete) {\n"
          "    unsigned char *secondary = complete - 0x18;\n"
          "    base_method(secondary);\n"
          "}\n"},
         {callee, *callee_graph_result,
          "unsigned int base_method(unsigned char *secondary) {\n"
          "    return *(unsigned int *)(secondary + 0x20);\n"
          "}"}},
        *after_model,
        {"The new caller-side relation and projected field record -24 bytes at the call boundary.",
         "The callee still reads +32 bytes, giving a complete-object-relative route of +8 bytes."},
        {"Only the thunk body changes; the callee content and its local field offset remain stable."},
        {"The previous -16 relation is absent from the new model generation."});
}

/// Verifies signedness and branch-edge inversion remain explicit in scalar field guards.
/// One read is controlled by a taken signed-less edge; the other is reached on the fallthrough of an unsigned-less
/// test, so it must retain the inverted unsigned-greater-or-equal fact rather than the branch's source expression.
TEST(ClassRecoveryGuardContextIntegration, PreservesSignedUnsignedOrderingAndFallthroughPolarity) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto signed_input = typed_ordering_guard_fixture(
        "signed_ordering_guard", 0x821000U, recode::core::PcodeOpcode::int_sless, 0U, true);
    const auto unsigned_input = typed_ordering_guard_fixture(
        "unsigned_fallthrough_guard", 0x822000U, recode::core::PcodeOpcode::int_less, 5U, false);
    const auto signed_graph_result = global_dfg->build_function(signed_input);
    const auto unsigned_graph_result = global_dfg->build_function(unsigned_input);
    ASSERT_TRUE(signed_graph_result) << signed_graph_result.error().message;
    ASSERT_TRUE(unsigned_graph_result) << unsigned_graph_result.error().message;
    const auto model_result = service->build(*global_dfg, "signed-unsigned-ordering-guards-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    // A single validator checks that each expected operator remains tied to its own discriminator LOAD.
    const auto validate_guard = [&](const GlobalDfgFunctionInput& input, const GlobalDfgLocalGraph& graph,
                                    GlobalDfgPredicateOperator expected) {
        const auto payload = std::ranges::find_if(graph.memory_accesses, [](const auto& access) {
            return !access.is_write && access.normalized_offset == 0x10;
        });
        ASSERT_NE(payload, graph.memory_accesses.end());
        const auto payload_operation = find_model_occurrence(
            model, input.function.key, SemanticNodeKind::operation, payload->operation);
        ASSERT_TRUE(payload_operation);
        const auto field = std::ranges::find_if(model.fields, [&](const auto& observation) {
            return observation.operation_occurrence == *payload_operation;
        });
        ASSERT_NE(field, model.fields.end());
        ASSERT_LT(field->context_id, model.contexts.size());
        const auto& context = model.contexts[field->context_id];
        ASSERT_EQ(context.guard_alternatives.size(), 1U);
        ASSERT_EQ(context.guard_alternatives.front().predicates.size(), 1U);
        const auto& predicate = context.guard_alternatives.front().predicates.front();
        EXPECT_EQ(predicate.predicate, expected);
        EXPECT_EQ(predicate.left_width_bits, 32U);
        EXPECT_EQ(predicate.right_width_bits, 32U);
        ASSERT_TRUE(predicate.right_occurrence);
        ASSERT_TRUE(predicate.comparison_operation_occurrence);
        const auto discriminator = std::ranges::find_if(graph.memory_accesses, [](const auto& access) {
            return !access.is_write && access.normalized_offset == 0x08;
        });
        ASSERT_NE(discriminator, graph.memory_accesses.end());
        ASSERT_TRUE(discriminator->content_value);
        const auto discriminator_occurrence = find_model_occurrence(
            model, input.function.key, SemanticNodeKind::value, *discriminator->content_value);
        ASSERT_TRUE(discriminator_occurrence);
        EXPECT_EQ(predicate.left_occurrence, *discriminator_occurrence)
            << "Ordering guards must stay attached to the exact field LOAD, including its signedness and edge.";
    };
    validate_guard(signed_input, **signed_graph_result, GlobalDfgPredicateOperator::signed_less);
    validate_guard(unsigned_input, **unsigned_graph_result, GlobalDfgPredicateOperator::unsigned_greater_equal);

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_TRUE(std::ranges::any_of((*decoded)->contexts, [](const SemanticContextFact& context) {
        return std::ranges::any_of(context.guard_alternatives, [](const SemanticGuardAlternative& route) {
            return std::ranges::any_of(route.predicates, [](const SemanticGuardPredicate& predicate) {
                return predicate.predicate == GlobalDfgPredicateOperator::signed_less;
            });
        });
    }));
    EXPECT_TRUE(std::ranges::any_of((*decoded)->contexts, [](const SemanticContextFact& context) {
        return std::ranges::any_of(context.guard_alternatives, [](const SemanticGuardAlternative& route) {
            return std::ranges::any_of(route.predicates, [](const SemanticGuardPredicate& predicate) {
                return predicate.predicate == GlobalDfgPredicateOperator::unsigned_greater_equal;
            });
        });
    })) << "Snapshot reload keeps the effective fallthrough comparison, not merely the CBRANCH condition.";

    verify_semantic_reports(
        *global_dfg, "S1_7SignedUnsignedOrderingGuards",
        "The guards compare object fields with signed and unsigned ordering. One payload executes on the taken edge; "
        "the other executes after the unsigned comparison fails.",
        {{signed_input, *signed_graph_result,
          "struct SignedRecord { int discriminator; unsigned int payload; };\n"
          "unsigned int read_if_negative(SignedRecord *object) {\n"
          "    if (object->discriminator < 0) return object->payload;\n"
          "    return 0;\n"
          "}"},
         {unsigned_input, *unsigned_graph_result,
          "struct UnsignedRecord { unsigned int discriminator; unsigned int payload; };\n"
          "unsigned int read_if_at_least_five(UnsignedRecord *object) {\n"
          "    if (object->discriminator < 5) return 0;\n"
          "    return object->payload;\n"
          "}"}},
        model,
        {"The signed field comparison remains signed-less with a 32-bit operand width.",
         "The unsigned payload's fallthrough route is unsigned-greater-or-equal to 5.",
         "Each guard's left occurrence is the discriminator LOAD from the same function."},
        {"The predicates are edge-qualified scalar constraints, not global class discriminators."},
        {"Signed comparison is not rewritten as unsigned ordering.",
         "Fallthrough is not mislabeled with the unsigned-less source predicate.",
         "Ordering guards do not fabricate equality or SameType relations."});
    const auto build_span = std::ranges::find(spans.spans(), "class_recovery.build",
                                              &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(build_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(build_span->attributes, [](const telemetry::Field& attribute) {
        return attribute.key == "class_recovery.typed_guard_atom_mapping_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) >= 2;
    }));
}

/// Verifies inequality and guard-subject identity remain visible without naming a class discriminator.
/// A not-equal test excludes one value but leaves the variant open, while q.kind guarding p.payload must keep q's
/// LOAD as the predicate subject and must not refine the candidate object p.
TEST(ClassRecoveryGuardContextIntegration, KeepsInequalityAndUnrelatedObjectSubjectsConservative) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    using recode::services::global_dfg::tests::storage;
    const auto inequality_input = typed_ordering_guard_fixture(
        "s1_7_not_equal_guard", 0x823000U, PcodeOpcode::int_not_equal, 1U, true);
    const auto inequality_graph = global_dfg->build_function(inequality_input);
    ASSERT_TRUE(inequality_graph) << inequality_graph.error().message;

    /// Builds a p-field reader whose sole branch predicate loads the same displacement from q instead.
    /// @param entry Stable function entry used by all local instruction and temporary identities.
    /// @return Low P-code graph where q.kind == 1 controls a read from p+0x30.
    /// @pre The Microsoft x64 first and second integer argument locations are modeled as independent entry values.
    /// @post No source-level receiver or type declaration is stored in the function input.
    const auto make_unrelated_subject_fixture = [](std::uint64_t entry) {
        using recode::services::global_dfg::tests::conditional_flow;
        using recode::services::global_dfg::tests::function_input;
        using recode::services::global_dfg::tests::instruction;
        using recode::services::global_dfg::tests::memory_space;
        using recode::services::global_dfg::tests::one_operation_instruction;
        using recode::services::global_dfg::tests::operation;
        using recode::services::global_dfg::tests::return_flow;
        using recode::services::global_dfg::tests::storage;
        const std::string name{"s1_7_unrelated_guard_subject"};
        const auto p = storage("register", 0x08U, 8U);
        const auto q = storage("register", 0x10U, 8U);
        const auto q_tag_address = storage("unique", entry + 0x100U, 8U);
        const auto q_tag = storage("unique", entry + 0x108U, 4U);
        const auto condition = storage("unique", entry + 0x10cU, 1U);
        const auto p_payload_address = storage("unique", entry + 0x110U, 8U);
        const auto p_payload = storage("unique", entry + 0x118U, 4U);
        return function_input(name, "ram", entry, {
            instruction(name, recode::core::Address{AddressSpaceId{"ram"}, entry}, {
                operation(PcodeOpcode::int_add, q_tag_address, {q, storage("const", 4U, 8U)}),
                operation(PcodeOpcode::load, q_tag,
                          {storage("const", 1U, 8U), q_tag_address}, memory_space("ram")),
                operation(PcodeOpcode::int_equal, condition, {q_tag, storage("const", 1U, 4U)}),
                operation(PcodeOpcode::cbranch, std::nullopt,
                          {storage("const", entry + 3U, 8U), condition}),
            }, conditional_flow("ram", entry + 3U)),
            one_operation_instruction(name, "ram", entry + 1U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
            instruction(name, recode::core::Address{AddressSpaceId{"ram"}, entry + 3U}, {
                operation(PcodeOpcode::int_add, p_payload_address,
                          {p, storage("const", 0x30U, 8U)}),
                operation(PcodeOpcode::load, p_payload,
                          {storage("const", 1U, 8U), p_payload_address}, memory_space("ram")),
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
            }, return_flow()),
        });
    };
    const auto unrelated_input = make_unrelated_subject_fixture(0x824000U);
    const auto unrelated_graph = global_dfg->build_function(unrelated_input);
    ASSERT_TRUE(unrelated_graph) << unrelated_graph.error().message;
    const auto model_result = service->build(*global_dfg, "s1-7-guard-subjects-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    /// Finds the semantic context attached to one exact raw field access and its corresponding field observation.
    /// @param input Function input whose stable key scopes the requested operation identity.
    /// @param graph Raw graph whose normalized field displacement selects the access.
    /// @param offset Object-relative byte offset of the payload access.
    /// @return Pair of field fact and its durable context, or no pair when either side was not indexed.
    /// @pre The function was included in the model build and contains one read at offset.
    /// @post The returned references remain valid for the immutable model lifetime.
    const auto field_and_context = [&](const GlobalDfgFunctionInput& input,
                                       const std::shared_ptr<const GlobalDfgLocalGraph>& graph,
                                       std::int64_t offset)
        -> std::optional<std::pair<const SemanticFieldObservation*, SemanticContextFactView>> {
        const auto access = std::ranges::find_if(graph->memory_accesses, [&](const auto& row) {
            return !row.is_write && row.normalized_offset == offset;
        });
        if (access == graph->memory_accesses.end())
            return std::nullopt;
        const auto operation_occurrence = find_model_occurrence(
            model, input.function.key, SemanticNodeKind::operation, access->operation);
        if (!operation_occurrence)
            return std::nullopt;
        const auto field = std::ranges::find(model.fields, *operation_occurrence,
                                             &SemanticFieldObservation::operation_occurrence);
        if (field == model.fields.end() || field->context_id >= model.contexts.size())
            return std::nullopt;
        return std::pair{&*field, model.contexts.view(field->context_id)};
    };
    const auto inequality_field = field_and_context(inequality_input, *inequality_graph, 0x10);
    const auto unrelated_field = field_and_context(unrelated_input, *unrelated_graph, 0x30);
    ASSERT_TRUE(inequality_field);
    ASSERT_TRUE(unrelated_field);
    ASSERT_EQ(inequality_field->second.guard_routes.size(), 1U);
    const auto inequality_route = inequality_field->second.guard_alternative(0U);
    ASSERT_EQ(inequality_route.predicates.size(), 1U);
    EXPECT_EQ(inequality_route.predicates.front().predicate,
              GlobalDfgPredicateOperator::not_equal);

    const auto q_tag_access = std::ranges::find_if((*unrelated_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 4 && access.content_value.has_value();
    });
    ASSERT_NE(q_tag_access, (*unrelated_graph)->memory_accesses.end());
    ASSERT_TRUE(q_tag_access->content_value);
    const auto q_tag_occurrence = find_model_occurrence(
        model, unrelated_input.function.key, SemanticNodeKind::value, *q_tag_access->content_value);
    ASSERT_TRUE(q_tag_occurrence);
    ASSERT_EQ(unrelated_field->second.guard_routes.size(), 1U);
    const auto unrelated_route = unrelated_field->second.guard_alternative(0U);
    ASSERT_EQ(unrelated_route.predicates.size(), 1U);
    EXPECT_EQ(unrelated_route.predicates.front().left_occurrence,
              *q_tag_occurrence)
        << "The path formula must identify q.kind as its subject even though the guarded LOAD belongs to p.";

    const auto unrelated_discriminator = global_dfg->analyze_discriminator(GlobalDfgObjectFamilyCandidate{
        unrelated_input.function.key, storage("register", 0x08U, 8U), 0x30, 0x34,
        (*unrelated_graph)->graph_version});
    EXPECT_TRUE(unrelated_discriminator.evidence.empty());
    EXPECT_FALSE(unrelated_discriminator.incomplete)
        << "A complete q guard cannot establish a discriminator or variant for p.";

    verify_semantic_reports(
        *global_dfg, "S1_7InequalityAndGuardSubjectIdentity",
        "The report contrasts a same-object `kind != 1` payload guard with a payload read on p that is guarded by "
        "q.kind == 1. Typed predicate rows preserve the exact LOAD subject so consumers cannot turn exclusion of "
        "one tag into a concrete variant or transfer q's condition onto p.",
        {{inequality_input, *inequality_graph,
          "struct TaggedRecord { unsigned int kind; unsigned int payload; };\n"
          "unsigned int read_when_not_one(TaggedRecord *p) {\n"
          "    if (p->kind != 1) return p->payload;\n"
          "    return 0;\n"
          "}"},
         {unrelated_input, *unrelated_graph,
          "struct P { unsigned int payload_at_0x30; };\n"
          "struct Q { unsigned int kind; };\n"
          "unsigned int guarded_by_other_object(P *p, Q *q) {\n"
          "    if (q->kind == 1) return p->payload_at_0x30;\n"
          "    return 0;\n"
          "}"}},
        model,
        {"The `not_equal` atom is retained with its exact discriminator LOAD and does not create a concrete tag value.",
         "The second payload field is guarded by the value occurrence loaded from q+4, while its owner remains p.",
         "Global DFG discriminator analysis returns no p variant evidence for the q.kind guard."},
        {"The `kind != 1` path remains useful history but leaves the set of possible discriminator values open."},
        {"`kind != 1` is reported as `kind == 1` or as any single alternative class.",
         "q.kind == 1 is used to refine p's field group without a same-object proof."});
}

/// Verifies overlapping packet payload accesses remain separate context-qualified layout interpretations.
/// The same bytes are read as four bytes for opcode 5 and eight bytes for opcode 6; machine evidence must preserve
/// both guarded views while leaving packet, tagged-union, and network-buffer source interpretations unresolved.
TEST(ClassRecoveryGuardContextIntegration, KeepsPacketOverlayLayoutsConditionalAndNonHierarchical) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t entry = 0x825000U;
    const auto input = packet_overlay_fixture(entry);
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto& graph = **graph_result;
    EXPECT_FALSE(graph.cfg_incomplete);
    EXPECT_FALSE(graph.has_unmodeled_control_flow);

    const auto opcode_access = std::ranges::find_if(graph.memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 2 && access.size_bytes == 2U;
    });
    const auto payload32_access = std::ranges::find_if(graph.memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 4 && access.size_bytes == 4U;
    });
    const auto payload64_access = std::ranges::find_if(graph.memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 4 && access.size_bytes == 8U;
    });
    ASSERT_NE(opcode_access, graph.memory_accesses.end());
    ASSERT_NE(payload32_access, graph.memory_accesses.end());
    ASSERT_NE(payload64_access, graph.memory_accesses.end());
    ASSERT_TRUE(opcode_access->content_value);
    ASSERT_TRUE(payload32_access->content_value);
    ASSERT_TRUE(payload64_access->content_value);

    const auto model_result = service->build(*global_dfg, "s1-8-packet-overlay-layouts-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    /// Resolves an exact raw memory operation to the field row that retains its access context.
    /// @param access Global DFG access record selected by normalized byte offset and physical width.
    /// @return Semantic field observation indexed from that access, or null when provenance was lost.
    /// @pre The access belongs to the function graph included in this model build.
    /// @post The returned pointer remains valid while the immutable model is alive.
    std::deque<SemanticFieldObservation> retained_opcode_field_rows;
    const auto field_for_access = [&](const auto& access) -> const SemanticFieldObservation* {
        const auto operation_occurrence = find_model_occurrence(
            model, input.function.key, SemanticNodeKind::operation, access.operation);
        if (!operation_occurrence)
            return nullptr;
        const auto field = std::ranges::find(model.fields, *operation_occurrence,
                                             &SemanticFieldObservation::operation_occurrence);
        if (field == model.fields.end())
            return nullptr;
        retained_opcode_field_rows.push_back(*field);
        return &retained_opcode_field_rows.back();
    };
    const auto* opcode_field = field_for_access(*opcode_access);
    const auto* payload32_field = field_for_access(*payload32_access);
    const auto* payload64_field = field_for_access(*payload64_access);
    ASSERT_NE(opcode_field, nullptr);
    ASSERT_NE(payload32_field, nullptr);
    ASSERT_NE(payload64_field, nullptr);
    EXPECT_EQ(opcode_field->byte_offset, 2);
    EXPECT_EQ(payload32_field->byte_offset, 4);
    EXPECT_EQ(payload64_field->byte_offset, 4);
    EXPECT_EQ(payload32_field->access_width_bytes, 4U);
    EXPECT_EQ(payload64_field->access_width_bytes, 8U);
    EXPECT_EQ(opcode_field->owner_group, payload32_field->owner_group);
    EXPECT_EQ(payload32_field->owner_group, payload64_field->owner_group)
        << "Overlapping observations share a candidate packet view but remain separate field facts.";
    ASSERT_LT(payload32_field->owner_group, model.object_groups.size());

    const auto opcode_occurrence = find_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, *opcode_access->content_value);
    const auto payload32_occurrence = find_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, *payload32_access->content_value);
    const auto payload64_occurrence = find_model_occurrence(
        model, input.function.key, SemanticNodeKind::value, *payload64_access->content_value);
    ASSERT_TRUE(opcode_occurrence);
    ASSERT_TRUE(payload32_occurrence);
    ASSERT_TRUE(payload64_occurrence);

    /// Resolves a typed guard atom's constant from the exact function-local SSA value it names.
    /// @param predicate Guard atom whose right-hand occurrence is expected to be a constant.
    /// @return Constant bit pattern when the model occurrence maps to a constant graph value.
    /// @pre The predicate is owned by a field context in this fixture's immutable model.
    const auto predicate_constant = [&](const SemanticGuardPredicate& predicate)
        -> std::optional<std::uint64_t> {
        if (!predicate.right_occurrence || *predicate.right_occurrence >= model.occurrences.size())
            return std::nullopt;
        const auto& occurrence = model.occurrences[*predicate.right_occurrence];
        if (occurrence.function_index >= model.functions.size() ||
            model.functions[occurrence.function_index].function != input.function.key)
            return std::nullopt;
        const auto value = std::ranges::find(graph.values, occurrence.local_id, &GlobalDfgValue::id);
        return value == graph.values.end() ? std::nullopt : value->constant_value;
    };

    /// Checks that one field context contains an exact comparison over the shared opcode LOAD.
    /// @param field Context-qualified access whose route is under review.
    /// @param predicate_kind Expected effective edge operator after branch polarity is applied.
    /// @param constant Exact discriminator bit pattern named by the predicate.
    /// @return True when at least one route retains the complete subject/operator/constant triple.
    /// @pre field->context_id is a valid model context and opcode_occurrence names the raw +0x02 LOAD result.
    const auto has_opcode_guard = [&](const SemanticFieldObservation* field,
                                      GlobalDfgPredicateOperator predicate_kind,
                                      std::uint64_t constant) {
        if (field == nullptr || field->context_id >= model.contexts.size())
            return false;
        const auto& context = model.contexts[field->context_id];
        return std::ranges::any_of(context.guard_alternatives, [&](const SemanticGuardAlternative& route) {
            return route.complete && std::ranges::any_of(route.predicates, [&](const auto& predicate) {
                return predicate.left_occurrence == *opcode_occurrence &&
                       predicate.predicate == predicate_kind && predicate_constant(predicate) == constant;
            });
        });
    };
    EXPECT_TRUE(has_opcode_guard(payload32_field, GlobalDfgPredicateOperator::equal, 5U))
        << "The four-byte candidate belongs to the opcode == 5 path.";
    EXPECT_TRUE(has_opcode_guard(payload64_field, GlobalDfgPredicateOperator::equal, 6U))
        << "The eight-byte candidate belongs to the opcode == 6 path.";
    EXPECT_TRUE(has_opcode_guard(payload64_field, GlobalDfgPredicateOperator::not_equal, 5U))
        << "The second candidate also retains the first branch's fallthrough exclusion.";
    EXPECT_NE(payload32_field->context_id, payload64_field->context_id)
        << "Mutually exclusive payload widths cannot be flattened into one unconditional field declaration.";

    const auto& owner = model.object_groups[payload32_field->owner_group];
    ASSERT_TRUE(owner.observed_layout_shape);
    ASSERT_LT(*owner.observed_layout_shape, model.observed_layout_shapes.size());
    const auto& observed_shape = model.observed_layout_shapes[*owner.observed_layout_shape];
    EXPECT_TRUE(std::ranges::any_of(observed_shape.fields, [](const SemanticObservedLayoutField& slot) {
        return slot.byte_offset == 2 && slot.access_width_bytes == 2U && slot.read_observed;
    }));
    EXPECT_TRUE(std::ranges::any_of(observed_shape.fields, [](const SemanticObservedLayoutField& slot) {
        return slot.byte_offset == 4 && slot.access_width_bytes == 4U && slot.read_observed;
    }));
    EXPECT_TRUE(std::ranges::any_of(observed_shape.fields, [](const SemanticObservedLayoutField& slot) {
        return slot.byte_offset == 4 && slot.access_width_bytes == 8U && slot.read_observed;
    })) << "The compact shape lists both physical spans; exact branch contexts remain on the source rows.";

    /// Queries the public owner view so a client can construct alternatives from contextual source rows.
    /// @param group_id Candidate object view whose packet observations are being projected.
    /// @return A bounded copy of the object's source fields and their contexts.
    /// @pre The selected owner belongs to this immutable model generation.
    const auto owner_view_result = service->get_group(model, owner.id, SemanticQueryPage{0U, 16U});
    ASSERT_TRUE(owner_view_result);
    const auto& owner_fields = owner_view_result->fields.rows;
    const auto queried_opcode = std::ranges::find(owner_fields, opcode_field->operation_occurrence,
                                                   &SemanticFieldObservation::operation_occurrence);
    const auto queried_payload32 = std::ranges::find(owner_fields, payload32_field->operation_occurrence,
                                                      &SemanticFieldObservation::operation_occurrence);
    const auto queried_payload64 = std::ranges::find(owner_fields, payload64_field->operation_occurrence,
                                                      &SemanticFieldObservation::operation_occurrence);
    ASSERT_NE(queried_opcode, owner_fields.end());
    ASSERT_NE(queried_payload32, owner_fields.end());
    ASSERT_NE(queried_payload64, owner_fields.end());
    EXPECT_EQ(queried_opcode->context_id, opcode_field->context_id);
    EXPECT_EQ(queried_payload32->context_id, payload32_field->context_id);
    EXPECT_EQ(queried_payload64->context_id, payload64_field->context_id);
    EXPECT_NE(queried_payload32->context_id, queried_payload64->context_id)
        << "The public query keeps both overlapping candidates individually conditional.";

    GlobalDfgObjectFamilyCandidate packet_family{
        input.function.key, recode::services::global_dfg::tests::storage("register", 0x08U, 8U),
        4, 12, graph.graph_version};
    const auto discriminator = global_dfg->analyze_discriminator(packet_family);
    EXPECT_FALSE(discriminator.incomplete) << discriminator.incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(discriminator.evidence, [&](const auto& evidence) {
        return evidence.field_access == payload32_access->id && evidence.discriminator_offset == 2 &&
               evidence.discriminator_value == 5U && !evidence.contextual;
    })) << "Raw discriminator evidence links opcode 5 to the exact four-byte payload access.";
    EXPECT_TRUE(std::ranges::any_of(discriminator.evidence, [&](const auto& evidence) {
        return evidence.field_access == payload64_access->id && evidence.discriminator_offset == 2 &&
               evidence.discriminator_value == 6U && !evidence.contextual;
    })) << "Raw discriminator evidence links opcode 6 to the exact eight-byte payload access.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_type &&
               ((relation.source_occurrence == *payload32_occurrence &&
                 relation.destination_occurrence == *payload64_occurrence) ||
                (relation.source_occurrence == *payload64_occurrence &&
                 relation.destination_occurrence == *payload32_occurrence));
    })) << "Different overlapping read widths are not proof that the contents share a source type.";
    EXPECT_TRUE(model.indirect_call_targets.empty());
    EXPECT_TRUE(graph.call_boundaries.empty())
        << "The packet discriminator is not a vptr or evidence of virtual dispatch.";

    verify_semantic_reports(
        *global_dfg, "S1_8PacketOverlayLayouts",
        "This parser reads a 16-bit opcode at +0x02, then reads the same payload start at +0x04 as four bytes "
        "under opcode 5 or eight bytes under opcode 6. The aggregate observed shape is only an evidence envelope "
        "over those branch-qualified views; it does not say both payload widths coexist in one runtime layout. The "
        "observations can describe packet variants, a tagged union, or a network-buffer parser equally well; machine "
        "evidence alone does not select a C++ class hierarchy or prove that the bytes were allocated as an object.",
        {{input, *graph_result,
          "uint64_t parse_packet(const unsigned char *bytes) {\n"
          "    uint16_t opcode = read_u16(bytes + 0x02);\n"
          "    if (opcode == 5) return read_u32(bytes + 0x04);\n"
          "    if (opcode == 6) return read_u64(bytes + 0x04);\n"
          "    return 0;\n"
          "}"}},
        model,
        {"The +0x02/2-byte opcode LOAD is the exact predicate subject for both guarded payload paths.",
         "The opcode 5 route reads +0x04/4 bytes; the opcode 6 route reads +0x04/8 bytes, and the latter also "
         "retains the preceding not-equal fallthrough predicate.",
         "The compact observed shape preserves both overlapping physical spans while source field rows keep "
         "their separate contexts."},
        {"A tagged union, discriminated packet family, or network byte-buffer parser remains a viable explanation."},
        {"Do not infer C++ inheritance, polymorphism, a vptr, a source allocation boundary, or SameType between "
         "the four-byte and eight-byte contents."});
}

/// Verifies embedded storage arithmetic, pointer dereferencing, and callsite-adjusted receiver views stay distinct.
/// The inline path resolves to owner+0x1c, the loaded child uses child+0x14, and passing owner+0x08 to a callee that
/// reads +0x10 projects a separate caller observation at owner+0x18.
TEST(ClassRecoveryPointerViewIntegration, SeparatesEmbeddedSubobjectFromPointerDereferenceAndCallAdjustment) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    using recode::services::global_dfg::tests::microsoft_x64_test_profile;
    using recode::services::global_dfg::tests::storage;
    constexpr std::uint64_t owner_entry = 0x826000U;
    constexpr std::uint64_t wrapper_entry = 0x826100U;
    constexpr std::uint64_t callee_entry = 0x826200U;

    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    auto owner_input = embedded_pointer_reader_fixture(owner_entry);
    auto wrapper_input = embedded_call_wrapper_fixture(wrapper_entry, callee_entry);
    auto callee_input = transform_reader_fixture(callee_entry);
    owner_input.calling_convention_profile = profile;
    wrapper_input.calling_convention_profile = profile;
    callee_input.calling_convention_profile = profile;

    const auto owner_graph_result = global_dfg->build_function(owner_input);
    const auto wrapper_graph_result = global_dfg->build_function(wrapper_input);
    const auto callee_graph_result = global_dfg->build_function(callee_input);
    ASSERT_TRUE(owner_graph_result) << owner_graph_result.error().message;
    ASSERT_TRUE(wrapper_graph_result) << wrapper_graph_result.error().message;
    ASSERT_TRUE(callee_graph_result) << callee_graph_result.error().message;
    const auto& owner_graph = **owner_graph_result;
    const auto& wrapper_graph = **wrapper_graph_result;
    const auto& callee_graph = **callee_graph_result;
    EXPECT_FALSE(owner_graph.cfg_incomplete);
    EXPECT_FALSE(wrapper_graph.cfg_incomplete);
    EXPECT_FALSE(callee_graph.cfg_incomplete);

    /// Selects one exact raw memory access from a function graph by its normalized owner-relative range.
    /// @param graph Immutable graph whose Low P-code anchors are under review.
    /// @param offset Normalized byte displacement from the address expression's base.
    /// @param width Physical access size in bytes.
    /// @return Matching read access, or graph.memory_accesses.end() when the machine prerequisite is missing.
    /// @pre The fixture emits no duplicate reads at the selected offset and width within one function.
    const auto find_read = [](const GlobalDfgLocalGraph& graph, std::int64_t offset, std::uint32_t width) {
        return std::ranges::find_if(graph.memory_accesses, [&](const auto& access) {
            return !access.is_write && access.normalized_offset == offset && access.size_bytes == width;
        });
    };
    const auto inline_access = find_read(owner_graph, 0x1c, 4U);
    const auto pointer_slot_access = find_read(owner_graph, 0x28, 8U);
    const auto pointee_access = find_read(owner_graph, 0x14, 4U);
    const auto callee_access = find_read(callee_graph, 0x10, 4U);
    ASSERT_NE(inline_access, owner_graph.memory_accesses.end())
        << "The raw address chain (owner+8)+0x10+4 must normalize to owner+0x1c.";
    ASSERT_NE(pointer_slot_access, owner_graph.memory_accesses.end());
    ASSERT_NE(pointee_access, owner_graph.memory_accesses.end())
        << "The second +0x14 access is relative to the loaded child pointer, not owner+0x28.";
    ASSERT_NE(callee_access, callee_graph.memory_accesses.end());
    ASSERT_TRUE(inline_access->content_value);
    ASSERT_TRUE(pointer_slot_access->content_value);
    ASSERT_TRUE(pointee_access->content_value);

    const auto wrapper_call = std::ranges::find_if(wrapper_graph.call_boundaries, [&](const auto& call) {
        return call.kind == GlobalDfgCallKind::direct && call.direct_target == callee_entry;
    });
    ASSERT_NE(wrapper_call, wrapper_graph.call_boundaries.end())
        << "The wrapper must transfer its adjusted receiver across an exact direct-call boundary.";
    const auto* wrapper_adjustment = find_graph_operation(
        wrapper_graph, PcodeOpcode::int_add, storage("unique", wrapper_entry + 0x100U, 8U));
    ASSERT_NE(wrapper_adjustment, nullptr);
    const auto wrapper_adjusted_value = find_operation_output(wrapper_graph, wrapper_adjustment->id);
    ASSERT_TRUE(wrapper_adjusted_value);
    const auto* child_pointer_load = find_graph_operation(
        owner_graph, PcodeOpcode::load, storage("unique", owner_entry + 0x128U, 8U));
    ASSERT_NE(child_pointer_load, nullptr);
    const auto child_pointer_value = find_operation_output(owner_graph, child_pointer_load->id);
    ASSERT_TRUE(child_pointer_value);
    ASSERT_TRUE(pointee_access->normalized_base)
        << "The pointee dereference must retain a symbolic loaded-pointer base.";

    const auto model_result = service->build(*global_dfg, "s1-9-embedded-versus-pointer-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    /// Maps one raw memory access to its field row without assuming equal operation and value ID namespaces.
    /// @param function Function key that scopes the access's local operation identity.
    /// @param access Raw Global DFG memory-access occurrence selected by exact offset and width.
    /// @return The field observation that retains the access operation, or null when indexing omitted its provenance.
    /// @pre The function graph was installed before this model generation was built.
    std::deque<SemanticFieldObservation> retained_access_field_rows;
    const auto field_for_access = [&](const FunctionKey& function, const auto& access)
        -> const SemanticFieldObservation* {
        const auto operation_occurrence = find_model_occurrence(
            model, function, SemanticNodeKind::operation, access.operation);
        if (!operation_occurrence)
            return nullptr;
        const auto field = std::ranges::find(model.fields, *operation_occurrence,
                                             &SemanticFieldObservation::operation_occurrence);
        if (field == model.fields.end())
            return nullptr;
        retained_access_field_rows.push_back(*field);
        return &retained_access_field_rows.back();
    };
    const auto* inline_field = field_for_access(owner_input.function.key, *inline_access);
    const auto* pointer_slot_field = field_for_access(owner_input.function.key, *pointer_slot_access);
    const auto* pointee_field = field_for_access(owner_input.function.key, *pointee_access);
    const auto* callee_field = field_for_access(callee_input.function.key, *callee_access);
    ASSERT_NE(inline_field, nullptr);
    ASSERT_NE(pointer_slot_field, nullptr);
    ASSERT_NE(pointee_field, nullptr);
    ASSERT_NE(callee_field, nullptr);
    EXPECT_EQ(inline_field->byte_offset, 0x1c);
    EXPECT_EQ(pointer_slot_field->byte_offset, 0x28);
    EXPECT_EQ(pointee_field->byte_offset, 0x14);
    EXPECT_EQ(callee_field->byte_offset, 0x10);
    EXPECT_EQ(inline_field->owner_group, pointer_slot_field->owner_group);
    EXPECT_NE(inline_field->owner_group, pointee_field->owner_group)
        << "An embedded field stays in the owner view; dereferencing the pointer slot starts another view.";
    ASSERT_LT(inline_field->owner_group, model.object_groups.size());
    ASSERT_LT(pointee_field->owner_group, model.object_groups.size());
    EXPECT_FALSE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.owner_group == inline_field->owner_group && field.byte_offset == 0x3c;
    })) << "The pointer child field +0x14 must not be flattened to owner+0x28+0x14.";
    EXPECT_TRUE(std::ranges::find(model.object_groups[inline_field->owner_group].related_object_groups,
                                  pointee_field->owner_group) !=
                model.object_groups[inline_field->owner_group].related_object_groups.end())
        << "The owner and pointee remain navigably related without sharing one object identity.";

    const auto owner_formal = find_graph_value(
        owner_graph, GlobalDfgValueKind::local_entry, storage("register", 0x08U, 8U));
    const auto wrapper_formal = find_graph_value(
        wrapper_graph, GlobalDfgValueKind::local_entry, storage("register", 0x08U, 8U));
    const auto callee_formal = find_graph_value(
        callee_graph, GlobalDfgValueKind::local_entry, storage("register", 0x08U, 8U));
    ASSERT_NE(owner_formal, nullptr);
    ASSERT_NE(wrapper_formal, nullptr);
    ASSERT_NE(callee_formal, nullptr);
    const auto owner_formal_occurrence = find_model_occurrence(
        model, owner_input.function.key, SemanticNodeKind::value, owner_formal->id);
    const auto wrapper_formal_occurrence = find_model_occurrence(
        model, wrapper_input.function.key, SemanticNodeKind::value, wrapper_formal->id);
    const auto adjusted_occurrence = find_model_occurrence(
        model, wrapper_input.function.key, SemanticNodeKind::value, *wrapper_adjusted_value);
    const auto callee_formal_occurrence = find_model_occurrence(
        model, callee_input.function.key, SemanticNodeKind::value, callee_formal->id);
    const auto call_occurrence = find_model_occurrence(
        model, wrapper_input.function.key, SemanticNodeKind::operation, wrapper_call->operation);
    ASSERT_TRUE(owner_formal_occurrence);
    ASSERT_TRUE(wrapper_formal_occurrence);
    ASSERT_TRUE(adjusted_occurrence);
    ASSERT_TRUE(callee_formal_occurrence);
    ASSERT_TRUE(call_occurrence);

    const auto adjustment_relation = std::ranges::find_if(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::address_expression &&
               relation.source_occurrence == *wrapper_formal_occurrence &&
               relation.destination_occurrence == *adjusted_occurrence &&
               relation.boundary_occurrence == *call_occurrence && relation.byte_displacement == 0x08;
    });
    ASSERT_NE(adjustment_relation, model.relations.end())
        << "The receiver delta is retained at the same exact call boundary that uses it.";
    const auto call_argument = std::ranges::find_if(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.destination_occurrence == *callee_formal_occurrence &&
               relation.boundary_occurrence == *call_occurrence;
    });
    ASSERT_NE(call_argument, model.relations.end());
    EXPECT_EQ(adjustment_relation->context_id, call_argument->context_id);
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *adjusted_occurrence &&
               relation.destination_occurrence == call_argument->source_occurrence;
    })) << "The exact COPY into RCX connects the adjusted pointer to the call's resolved actual.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *wrapper_formal_occurrence &&
               relation.destination_occurrence == *callee_formal_occurrence;
    })) << "The owner base is not bit-identical to the callee's adjusted Transform pointer.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               relation.source_occurrence == *wrapper_formal_occurrence &&
               relation.destination_occurrence == *callee_formal_occurrence;
    })) << "The +0x08 transform must not become an unconditional same-address claim.";

    /// Resolves RCX at the call to confirm the Global DFG boundary sees the computed embedded-view actual.
    /// @param boundary Exact direct call-site record owned by the wrapper graph.
    /// @return Resolved caller-side RCX value whose identity can be compared to the adjustment output.
    /// @pre The wrapper and callee ABI profiles use the same established Microsoft x64 argument mapping.
    const auto resolved_rcx = global_dfg->resolve_call_input(
        wrapper_call->id, GlobalDfgLocation{storage("register", 0x08U, 8U), false, {}});
    ASSERT_TRUE(resolved_rcx);
    EXPECT_FALSE(resolved_rcx->has_unresolved_remainder) << resolved_rcx->incomplete_reason;
    ASSERT_EQ(resolved_rcx->alternatives.size(), 1U);
    ASSERT_EQ(resolved_rcx->alternatives.front().value.function,
              std::optional<FunctionKey>{wrapper_input.function.key});
    ASSERT_EQ(resolved_rcx->alternatives.front().value.graph_version, wrapper_graph.graph_version);
    ASSERT_TRUE(resolved_rcx->alternatives.front().value.value_id);
    const auto resolved_rcx_occurrence = find_model_occurrence(
        model, wrapper_input.function.key, SemanticNodeKind::value,
        *resolved_rcx->alternatives.front().value.value_id);
    ASSERT_TRUE(resolved_rcx_occurrence);
    EXPECT_EQ(*resolved_rcx_occurrence, call_argument->source_occurrence)
        << "The resolver returns the exact post-COPY RCX value recorded as the call's actual endpoint.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *adjusted_occurrence &&
               relation.destination_occurrence == *resolved_rcx_occurrence;
    })) << "The call's RCX SSA value is a bit-exact copy of the owner+0x08 adjusted pointer.";

    const auto callee_field_index = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.operation_occurrence == callee_field->operation_occurrence;
    });
    ASSERT_NE(callee_field_index, model.fields.end());
    const auto callee_field_row_index = static_cast<std::uint32_t>(callee_field_index - model.fields.begin());
    const auto projected_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.projection_source_field ==
                   std::optional<std::uint32_t>{callee_field_row_index} &&
               field.projection_call_occurrence == *call_occurrence;
    });
    ASSERT_NE(projected_field, model.fields.end())
        << "The callee's +0x10 observation should be projected through owner+0x08 for this invocation.";
    const auto wrapper_owner_group = std::ranges::find_if(model.object_groups, [&](const auto& group) {
        return std::ranges::find(group.root_occurrences, *wrapper_formal_occurrence) !=
               group.root_occurrences.end();
    });
    ASSERT_NE(wrapper_owner_group, model.object_groups.end());
    EXPECT_EQ(projected_field->owner_group, wrapper_owner_group->id)
        << "The rebased field belongs to the wrapper's original owner view.";
    EXPECT_EQ(projected_field->byte_offset, 0x18);
    EXPECT_EQ(projected_field->projection_byte_displacement, 0x08);
    EXPECT_NE(projected_field->owner_group, pointee_field->owner_group);

    // Candidate views must expose complete support counts even when a client requests only the first field row.
    // The envelope summarizes all represented static access coordinates, while unknown allocation size stays explicit.
    const auto paged_owner_view = service->get_group(
        model, wrapper_owner_group->id, SemanticQueryPage{0U, 1U});
    ASSERT_TRUE(paged_owner_view) << paged_owner_view.error().message;
    const auto& owner_envelope = paged_owner_view->observed_access_envelope;
    ASSERT_TRUE(owner_envelope.summary_complete)
        << "All owned physical access ranges in this fixture are bounded and representable.";
    EXPECT_EQ(paged_owner_view->fields.total_count,
              model.object_groups[wrapper_owner_group->id].field_indexes.size());
    EXPECT_EQ(paged_owner_view->fields.rows.size(), 1U)
        << "The test deliberately pages the field rows to ensure the envelope does not inherit page truncation.";
    EXPECT_FALSE(owner_envelope.exact_object_extent_bytes)
        << "Observed field accesses do not establish the complete source object or allocation extent.";
    bool expected_dynamic_index_terms{};
    std::optional<std::int64_t> expected_lowest_offset;
    std::optional<std::int64_t> expected_highest_end;
    for (const auto field_index : model.object_groups[wrapper_owner_group->id].field_indexes) {
        ASSERT_LT(field_index, model.fields.size());
        const auto& field = model.fields[field_index];
        expected_dynamic_index_terms = expected_dynamic_index_terms || !field.address_terms.empty();
        ASSERT_NE(field.access_width_bytes, 0U);
        const auto width = static_cast<std::int64_t>(field.access_width_bytes);
        ASSERT_LE(field.byte_offset, std::numeric_limits<std::int64_t>::max() - width);
        const auto access_end = field.byte_offset + width;
        expected_lowest_offset = expected_lowest_offset
            ? std::min(*expected_lowest_offset, field.byte_offset)
            : std::optional<std::int64_t>{field.byte_offset};
        expected_highest_end = expected_highest_end
            ? std::max(*expected_highest_end, access_end)
            : std::optional<std::int64_t>{access_end};
    }
    EXPECT_EQ(owner_envelope.lowest_observed_offset, expected_lowest_offset);
    EXPECT_EQ(owner_envelope.highest_observed_access_end_exclusive, expected_highest_end);
    EXPECT_EQ(owner_envelope.has_dynamic_index_terms, expected_dynamic_index_terms);

    // The public object-view projection carries evidence-tiered adjusted-view relations without claiming inheritance.
    const auto complete_owner_view = service->get_group(
        model, wrapper_owner_group->id, SemanticQueryPage{0U, 256U});
    ASSERT_TRUE(complete_owner_view) << complete_owner_view.error().message;
    const auto public_subobject = std::ranges::find_if(
        complete_owner_view->relations.rows, [&](const SemanticRelationFact& relation) {
            return relation.kind == SemanticRelationKind::subobject &&
                   relation.source_occurrence == *wrapper_formal_occurrence &&
                   relation.destination_occurrence == *adjusted_occurrence &&
                   relation.byte_displacement == 0x08;
        });
    ASSERT_NE(public_subobject, complete_owner_view->relations.rows.end())
        << "A client-facing candidate view must expose the adjusted pointer evidence and its support tier.";
    EXPECT_NE(public_subobject->strength, SemanticEvidenceStrength::unknown);
    EXPECT_EQ(public_subobject->strength, adjustment_relation->strength);
    EXPECT_EQ(public_subobject->transformation, SemanticTransformationKind::address_calculation);
    EXPECT_FALSE(public_subobject->support_occurrences.empty())
        << "The adjusted-view interpretation must retain operation-level evidence provenance.";

    ASSERT_TRUE(wrapper_owner_group->observed_layout_shape)
        << "The projected physical access should participate in an observed layout candidate.";
    ASSERT_LT(*wrapper_owner_group->observed_layout_shape, model.observed_layout_shapes.size());
    const auto& owner_shape = model.observed_layout_shapes[*wrapper_owner_group->observed_layout_shape];
    const auto shape_view = service->get_observed_layout_shape(
        model, owner_shape.id, SemanticQueryPage{0U, 1U});
    ASSERT_TRUE(shape_view) << shape_view.error().message;
    EXPECT_EQ(shape_view->fields.total_count, owner_shape.fields.size());
    EXPECT_EQ(shape_view->support_field_indexes.total_count, owner_shape.support_field_indexes.size());
    EXPECT_EQ(shape_view->object_groups.total_count, owner_shape.object_groups.size());
    EXPECT_TRUE(shape_view->observed_access_envelope.summary_complete);
    EXPECT_FALSE(shape_view->observed_access_envelope.exact_object_extent_bytes)
        << "A layout signature is still only an observed candidate; its maximum access is not a sizeof proof.";
    EXPECT_FALSE(shape_view->observed_access_envelope.has_dynamic_index_terms);
    const auto complete_shape_view = service->get_observed_layout_shape(
        model, owner_shape.id, SemanticQueryPage{0U, 256U});
    ASSERT_TRUE(complete_shape_view) << complete_shape_view.error().message;
    EXPECT_EQ(complete_shape_view->support_field_indexes.rows, owner_shape.support_field_indexes)
        << "The canonical candidate exposes every field row that supports its layout signature.";

    const auto owner_group = inline_field->owner_group;
    EXPECT_LT(owner_group, model.object_groups.size());
    const auto child_pointer_value_occurrence = find_model_occurrence(
        model, owner_input.function.key, SemanticNodeKind::value, *child_pointer_value);
    ASSERT_TRUE(child_pointer_value_occurrence);
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        {owner_input.function.key, *child_pointer_value, false, owner_graph.graph_version},
        {wrapper_input.function.key, *wrapper_adjusted_value, false, wrapper_graph.graph_version}};
    verify_semantic_reports(
        *global_dfg, "S1_9EmbeddedSubobjectVersusPointerDereference",
        "The fixture reads an inline Transform field through (owner+0x08)+0x10+0x04, reads a pointer slot at "
        "owner+0x28 and then dereferences child+0x14, and passes owner+0x08 to a separate callee that reads "
        "+0x10. The report must preserve reversible address steps, separate owner/pointee views, and the exact "
        "callsite adjustment rather than treating every offset as one flat object layout.",
        {{owner_input, *owner_graph_result,
          "struct fx_Vec3 { float x, y, z, pad; };\n"
          "struct fx_Transform { fx_Vec3 position, rotation; };\n"
          "struct fx_TransformOwner { unsigned long long id; fx_Transform inline_tx; "
          "fx_Transform *heap_tx; };\n"
          "void read_both(fx_TransformOwner *owner) {\n"
          "    float inline_value = *(float *)((unsigned char *)owner + 0x1c);\n"
          "    float pointer_value = *(float *)((unsigned char *)*(void **)((unsigned char *)owner + 0x28) + 0x14);\n"
          "    (void)(inline_value + pointer_value);\n"
          "}"},
         {wrapper_input, *wrapper_graph_result,
          "void call_on_embedded(fx_TransformOwner *owner) {\n"
          "    fx_use_transform((fx_Transform *)((unsigned char *)owner + 0x08));\n"
          "}"},
         {callee_input, *callee_graph_result,
          "void fx_use_transform(fx_Transform *transform) {\n"
          "    float field_value = *(float *)((unsigned char *)transform + 0x10);\n"
          "    (void)(field_value + field_value);\n"
          "}"}},
        model,
        {"The embedded access is +0x1c on the owner view and the pointer field is +0x28/8; its child access is "
         "+0x14 relative to the value loaded from that slot.",
         "The exact call resolver binds RCX to owner+0x08; the callee retains +0x10 locally and a contextual "
         "caller projection is +0x18.",
         "Address-expression, call-argument, and field projection rows share the invocation context while the "
         "pointer child remains a separate owner group."},
        {"The embedded call's adjusted receiver is a useful subobject-view hypothesis with exact displacement and "
         "provenance; the source nesting itself is not proven by pointer addition alone."},
        {"Do not equate the original owner pointer with owner+0x08 or the callee formal.",
         "Do not flatten child+0x14 into owner+0x3c or merge the inline Transform and pointer-referenced Transform "
         "as one runtime object."},
        {}, traversal_origins,
        {"The owner reader's +0x28 pointer-slot LOAD feeds a distinct child+0x14 address calculation and LOAD.",
         "The wrapper's owner+0x08 adjustment feeds RCX at the direct call; the callee's +0x10 field projects to "
         "owner+0x18 only in that call context."});
}

/// Verifies absolute and place-relative CALLIND targets are discovered from vptr/table relocations, that read-content
/// provenance is revision-independent but changes with backing bytes, and that writable tables remain unresolved.
TEST(ClassRecoveryStaticDispatchIntegration, DiscoversAndRetractsRelocationBackedVirtualTargets) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;
    constexpr std::uint64_t image_object = 0xa00000U;
    constexpr std::uint64_t image_vtable = 0xa00100U;
    constexpr std::uint64_t image_method_slot = image_vtable + 8U;
    constexpr std::uint64_t relative_image_object = 0xa00200U;
    constexpr std::uint64_t relative_image_vtable = 0xa00300U;
    constexpr std::uint64_t relative_image_method_slot = relative_image_vtable + 8U;
    constexpr std::uint64_t caller_entry = 0xa10000U;
    constexpr std::uint64_t relative_caller_entry = 0xa11000U;
    constexpr std::uint64_t first_method_entry = 0xa20000U;
    constexpr std::uint64_t second_method_entry = 0xa30000U;

    /// Creates a hand-authored CALLIND body whose target is loaded through a receiver vptr and one vtable slot.
    /// @return Low-P-code input with exact image-load operations and a CALLIND target value.
    const auto make_caller = [&]() {
        using recode::services::global_dfg::tests::function_input;
        using recode::services::global_dfg::tests::instruction;
        using recode::services::global_dfg::tests::memory_space;
        using recode::services::global_dfg::tests::operation;
        using recode::services::global_dfg::tests::return_flow;
        using recode::services::global_dfg::tests::storage;
        const std::string name{"relocation_virtual_dispatch_caller"};
        const auto vptr_value = storage("unique", caller_entry + 0x100U, 8U);
        const auto slot_address = storage("unique", caller_entry + 0x108U, 8U);
        const auto method_value = storage("unique", caller_entry + 0x110U, 8U);
        auto input = function_input(name, "ram", caller_entry, {
            instruction(name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, caller_entry}, {
                operation(recode::core::PcodeOpcode::load, vptr_value,
                          {storage("const", 1U, 8U), storage("const", image_object, 8U)},
                          memory_space("ram")),
            }),
            instruction(name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, caller_entry + 1U}, {
                operation(recode::core::PcodeOpcode::int_add, slot_address,
                          {vptr_value, storage("const", 8U, 8U)}),
            }),
            instruction(name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, caller_entry + 2U}, {
                operation(recode::core::PcodeOpcode::load, method_value,
                          {storage("const", 1U, 8U), slot_address}, memory_space("ram")),
            }),
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", caller_entry + 3U,
                operation(recode::core::PcodeOpcode::call_ind, std::nullopt, {method_value}),
                recode::core::FlowInfo{recode::core::FlowKind::indirect_call, std::nullopt,
                                       method_value, true, false}),
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", caller_entry + 4U,
                operation(recode::core::PcodeOpcode::return_op, std::nullopt,
                          {storage("const", 0U, 8U)}), return_flow()),
        });
        input.calling_convention_profile = profile;
        return input;
    };

    /// Creates a second CALLIND whose vtable slot stores a signed place-relative method displacement.
    /// @return Low-P-code input that sign-extends the 32-bit slot and adds it to the slot address before CALLIND.
    const auto make_relative_caller = [&]() {
        using recode::services::global_dfg::tests::function_input;
        using recode::services::global_dfg::tests::instruction;
        using recode::services::global_dfg::tests::memory_space;
        using recode::services::global_dfg::tests::operation;
        using recode::services::global_dfg::tests::return_flow;
        using recode::services::global_dfg::tests::storage;
        const std::string name{"relative_relocation_virtual_dispatch_caller"};
        const auto vptr_value = storage("unique", relative_caller_entry + 0x100U, 8U);
        const auto slot_address = storage("unique", relative_caller_entry + 0x108U, 8U);
        const auto relative_delta = storage("unique", relative_caller_entry + 0x110U, 4U);
        const auto extended_delta = storage("unique", relative_caller_entry + 0x118U, 8U);
        const auto method_value = storage("unique", relative_caller_entry + 0x120U, 8U);
        auto input = function_input(name, "ram", relative_caller_entry, {
            instruction(name, recode::core::Address{recode::core::AddressSpaceId{"ram"},
                                                     relative_caller_entry}, {
                operation(recode::core::PcodeOpcode::load, vptr_value,
                          {storage("const", 1U, 8U), storage("const", relative_image_object, 8U)},
                          memory_space("ram")),
            }),
            instruction(name, recode::core::Address{recode::core::AddressSpaceId{"ram"},
                                                     relative_caller_entry + 1U}, {
                operation(recode::core::PcodeOpcode::int_add, slot_address,
                          {vptr_value, storage("const", 8U, 8U)}),
            }),
            instruction(name, recode::core::Address{recode::core::AddressSpaceId{"ram"},
                                                     relative_caller_entry + 2U}, {
                operation(recode::core::PcodeOpcode::load, relative_delta,
                          {storage("const", 1U, 8U), slot_address}, memory_space("ram")),
            }),
            instruction(name, recode::core::Address{recode::core::AddressSpaceId{"ram"},
                                                     relative_caller_entry + 3U}, {
                operation(recode::core::PcodeOpcode::int_sext, extended_delta, {relative_delta}),
            }),
            instruction(name, recode::core::Address{recode::core::AddressSpaceId{"ram"},
                                                     relative_caller_entry + 4U}, {
                operation(recode::core::PcodeOpcode::int_add, method_value,
                          {slot_address, extended_delta}),
            }),
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", relative_caller_entry + 5U,
                operation(recode::core::PcodeOpcode::call_ind, std::nullopt, {method_value}),
                recode::core::FlowInfo{recode::core::FlowKind::indirect_call, std::nullopt,
                                       method_value, true, false}),
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", relative_caller_entry + 6U,
                operation(recode::core::PcodeOpcode::return_op, std::nullopt,
                          {storage("const", 0U, 8U)}), return_flow()),
        });
        input.calling_convention_profile = profile;
        return input;
    };

    /// Creates two independently installed candidate method bodies with the same field observation shape.
    /// @param name Distinct function name retained in stable manifests and report output.
    /// @param entry Exact code entry address that the image relocation may select.
    /// @return Method body which reads the receiver's +0x20 payload through RCX.
    const auto make_method = [&](std::string name, std::uint64_t entry) {
        using recode::services::global_dfg::tests::function_input;
        using recode::services::global_dfg::tests::memory_space;
        using recode::services::global_dfg::tests::operation;
        using recode::services::global_dfg::tests::return_flow;
        using recode::services::global_dfg::tests::storage;
        const auto receiver = storage("register", 0x08U, 8U);
        const auto field_address = storage("unique", entry + 0x100U, 8U);
        const auto field_value = storage("unique", entry + 0x108U, 4U);
        auto input = function_input(name, "ram", entry, {
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", entry,
                operation(recode::core::PcodeOpcode::int_add, field_address,
                          {receiver, storage("const", 0x20U, 8U)})),
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", entry + 1U,
                operation(recode::core::PcodeOpcode::load, field_value,
                          {storage("const", 1U, 8U), field_address}, memory_space("ram"))),
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", entry + 2U,
                operation(recode::core::PcodeOpcode::return_op, std::nullopt,
                          {storage("const", 0U, 8U)}), return_flow()),
        });
        input.calling_convention_profile = profile;
        return input;
    };

    /// Replaces one complete non-executable image view while changing targets and table write permission.
    /// @param target Entry address written by the absolute vtable-slot relocation.
    /// @param relative_target Entry address encoded by the place-relative vtable-slot relocation.
    /// @param read_only Whether the fixture image marks the entire region non-writable.
    /// @param relocation_placeholder_byte Byte retained underneath the relocation but ignored for target evaluation.
    /// @return New image epoch, or a fixture setup error reported by Global DFG.
    const auto publish_image = [&](const auto& target_dfg, std::uint64_t target,
                                   std::uint64_t relative_target, bool read_only,
                                   std::uint8_t relocation_placeholder_byte) {
        std::vector<std::uint8_t> bytes(0x310U, 0U);
        // The loader's relocation expression, not its placeholder bytes, determines these pointer values.
        bytes.front() = relocation_placeholder_byte;
        GlobalDfgMachineDataRegion region{
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, image_object},
            std::move(bytes), read_only, false, false};
        std::vector<GlobalDfgMachineDataRelocation> relocations{
            {recode::core::Address{recode::core::AddressSpaceId{"ram"}, image_object}, 8U,
             recode::core::Address{recode::core::AddressSpaceId{"ram"}, image_vtable}, 0,
             GlobalDfgRelocationKind::absolute},
            {recode::core::Address{recode::core::AddressSpaceId{"ram"}, image_method_slot}, 8U,
             recode::core::Address{recode::core::AddressSpaceId{"ram"}, target}, 0,
             GlobalDfgRelocationKind::absolute},
            {recode::core::Address{recode::core::AddressSpaceId{"ram"}, relative_image_object}, 8U,
             recode::core::Address{recode::core::AddressSpaceId{"ram"}, relative_image_vtable}, 0,
             GlobalDfgRelocationKind::absolute},
            {recode::core::Address{recode::core::AddressSpaceId{"ram"}, relative_image_method_slot}, 4U,
             recode::core::Address{recode::core::AddressSpaceId{"ram"}, relative_target}, 0,
             GlobalDfgRelocationKind::relative_to_place},
        };
        return target_dfg->replace_machine_data({std::move(region)}, std::move(relocations));
    };

    const auto caller = make_caller();
    const auto relative_caller = make_relative_caller();
    const auto first_method = make_method("relocation_virtual_method_A", first_method_entry);
    const auto second_method = make_method("relocation_virtual_method_B", second_method_entry);
    const auto caller_graph = global_dfg->build_function(caller);
    const auto relative_caller_graph = global_dfg->build_function(relative_caller);
    const auto first_method_graph = global_dfg->build_function(first_method);
    const auto second_method_graph = global_dfg->build_function(second_method);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;
    ASSERT_TRUE(relative_caller_graph) << relative_caller_graph.error().message;
    ASSERT_TRUE(first_method_graph) << first_method_graph.error().message;
    ASSERT_TRUE(second_method_graph) << second_method_graph.error().message;
    const auto call_operation = find_graph_operation(**caller_graph, recode::core::PcodeOpcode::call_ind);
    ASSERT_NE(call_operation, nullptr);
    ASSERT_EQ((*caller_graph)->call_boundaries.size(), 1U);
    ASSERT_EQ((*relative_caller_graph)->call_boundaries.size(), 1U);
    const auto call_site_id = (*caller_graph)->call_boundaries.front().id;
    const auto original_caller_graph = *caller_graph;

    const auto first_image_revision = publish_image(global_dfg, first_method_entry, second_method_entry, true, 0U);
    ASSERT_TRUE(first_image_revision) << first_image_revision.error().message;
    const auto first_model_result = service->build(*global_dfg, "relocation-virtual-dispatch-fixture-v1");
    ASSERT_TRUE(first_model_result) << first_model_result.error().message;
    const auto& first_model = **first_model_result;
    EXPECT_EQ(first_model.machine_data_snapshot_version, *first_image_revision);
    ASSERT_EQ(first_model.indirect_call_targets.size(), 2U);
    /// Finds the target-fact row owned by one caller without assuming model function ordering.
    /// @param model Immutable semantic generation whose CALLIND facts are searched.
    /// @param function Stable function identity owning the callsite.
    /// @return Matching target fact, or null when the caller has no indexed indirect call.
    const auto find_target_for = [&](const ProgramSemanticModel& model,
                                     const recode::core::FunctionKey& function) -> const SemanticIndirectCallTargetFact* {
        const auto found = std::ranges::find_if(model.indirect_call_targets, [&](const auto& fact) {
            return fact.call_occurrence < model.occurrences.size() &&
                   model.occurrences[fact.call_occurrence].function_index < model.functions.size() &&
                   model.functions[model.occurrences[fact.call_occurrence].function_index].function == function;
        });
        return found == model.indirect_call_targets.end() ? nullptr : &*found;
    };
    const auto* first_target_fact_ptr = find_target_for(first_model, caller.function.key);
    const auto* relative_target_fact_ptr = find_target_for(first_model, relative_caller.function.key);
    ASSERT_NE(first_target_fact_ptr, nullptr);
    ASSERT_NE(relative_target_fact_ptr, nullptr);
    const auto& first_target_fact = *first_target_fact_ptr;
    ASSERT_EQ(first_target_fact.candidate_entries.size(), 1U);
    EXPECT_EQ(first_target_fact.candidate_entries.front().offset, first_method_entry);
    EXPECT_TRUE(first_target_fact.residual_unknown)
        << "Read-only image relocations identify a candidate but do not establish runtime immutability.";
    std::ostringstream dispatch_frontiers;
    for (const auto& frontier : first_model.frontiers)
        dispatch_frontiers << frontier.reason << ": " << frontier.explanation << '\n';
    EXPECT_TRUE(first_target_fact.expression_resolution_complete) << dispatch_frontiers.str();
    ASSERT_EQ(first_target_fact.candidate_function_indexes.size(), 1U);
    EXPECT_EQ(first_model.functions[first_target_fact.candidate_function_indexes.front()].function,
              first_method.function.key);
    ASSERT_EQ(first_model.machine_data_reads.size(), 4U);
    for (const auto& image_read : first_model.machine_data_reads) {
        EXPECT_TRUE(image_read.width_bytes == 8U || image_read.width_bytes == 4U);
        EXPECT_EQ(image_read.mapped_byte_count, image_read.width_bytes);
        ASSERT_TRUE(image_read.image_content_id);
        EXPECT_TRUE(image_read.image_content_id->starts_with("psm-image-read-sha256-v1-"));
        EXPECT_TRUE(image_read.read_only);
        EXPECT_FALSE(image_read.executable);
        if (image_read.address.offset == relative_image_method_slot) {
            EXPECT_EQ(image_read.relocation_kind, GlobalDfgRelocationKind::relative_to_place);
            EXPECT_EQ(image_read.resolution,
                      SemanticMachineDataReadResolution::relative_to_place_relocation);
        } else {
            EXPECT_EQ(image_read.relocation_kind, GlobalDfgRelocationKind::absolute);
            EXPECT_EQ(image_read.resolution, SemanticMachineDataReadResolution::absolute_relocation);
        }
    }
    EXPECT_TRUE(std::ranges::any_of(first_model.machine_data_reads, [](const auto& image_read) {
        return image_read.address.offset == image_object;
    }));
    EXPECT_TRUE(std::ranges::any_of(first_model.machine_data_reads, [](const auto& image_read) {
        return image_read.address.offset == image_method_slot;
    }));
    EXPECT_TRUE(std::ranges::any_of(first_model.machine_data_reads, [](const auto& image_read) {
        return image_read.address.offset == relative_image_method_slot && image_read.width_bytes == 4U &&
               image_read.relocation_kind == GlobalDfgRelocationKind::relative_to_place &&
               image_read.resolution == SemanticMachineDataReadResolution::relative_to_place_relocation;
    }));
    ASSERT_EQ(relative_target_fact_ptr->candidate_entries.size(), 1U);
    EXPECT_EQ(relative_target_fact_ptr->candidate_entries.front().offset, second_method_entry)
        << "The relative table displacement must be sign-extended and added to its slot address.";

    const auto target_snapshot = global_dfg->get_call_site_snapshot(call_site_id);
    ASSERT_TRUE(target_snapshot) << target_snapshot.error().message;
    EXPECT_TRUE(target_snapshot->targets.functions.empty())
        << "Static candidates belong to this PSM generation's immutable query view, not the shared registry.";
    EXPECT_TRUE(target_snapshot->targets.residual_unknown);
    const auto relative_call_site_id = (*relative_caller_graph)->call_boundaries.front().id;
    const auto relative_target_snapshot = global_dfg->get_call_site_snapshot(relative_call_site_id);
    ASSERT_TRUE(relative_target_snapshot) << relative_target_snapshot.error().message;
    EXPECT_TRUE(relative_target_snapshot->targets.functions.empty())
        << "The independently discovered relative target must not leak into default Global DFG queries.";
    EXPECT_TRUE(relative_target_snapshot->targets.residual_unknown);
    const auto call_occurrence = find_model_occurrence(first_model, caller.function.key,
                                                       SemanticNodeKind::operation, call_operation->id);
    ASSERT_TRUE(call_occurrence);
    const auto stable_call = recode::core::contracts::stable_node_reference(first_model, *call_occurrence);
    ASSERT_TRUE(stable_call) << stable_call.error().message;
    const auto explanation = service->explain(first_model, *stable_call, SemanticQueryPage{0U, 16U});
    ASSERT_TRUE(explanation) << explanation.error().message;
    EXPECT_EQ(explanation->indirect_call_targets.total_count, 1U);
    EXPECT_EQ(explanation->machine_data_reads.total_count, 2U)
        << "The CALLIND explanation must expose its object-vptr and vtable-slot image reads.";

    const auto encoded = service->encode_snapshot(first_model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_EQ((*decoded)->indirect_call_targets.size(), 2U);
    ASSERT_EQ((*decoded)->machine_data_reads.size(), 4U);
    for (std::size_t read_index = 0; read_index < first_model.machine_data_reads.size(); ++read_index)
        EXPECT_EQ((*decoded)->machine_data_reads[read_index].image_content_id,
                  first_model.machine_data_reads[read_index].image_content_id);
    EXPECT_EQ((*decoded)->indirect_call_targets.front().candidate_entries.front().offset,
              first_method_entry);

    const auto schema_v16_snapshot = schema_v16_snapshot_from_v17(*encoded);
    ASSERT_TRUE(schema_v16_snapshot);
    const auto schema_v16_model = service->decode_snapshot(*schema_v16_snapshot);
    ASSERT_TRUE(schema_v16_model) << schema_v16_model.error().message;
    ASSERT_EQ((*schema_v16_model)->machine_data_reads.size(), first_model.machine_data_reads.size());
    EXPECT_TRUE(std::ranges::all_of((*schema_v16_model)->machine_data_reads, [](const auto& read) {
        return !read.image_content_id;
    })) << "Schema v16 predates image-byte identities, so migration must not fabricate them.";

    auto malformed_image_identity = *encoded;
    const auto image_identity_marker = malformed_image_identity.find(
        "\"image_content_id\":\"psm-image-read-sha256-v1-");
    ASSERT_NE(image_identity_marker, std::string::npos);
    const auto image_identity_start = image_identity_marker +
        std::string_view{"\"image_content_id\":\"psm-image-read-sha256-v1-"}.size();
    malformed_image_identity.replace(image_identity_start, 64U, "not-a-sha256-digest");
    const auto rejected_image_identity = service->decode_snapshot(malformed_image_identity);
    ASSERT_FALSE(rejected_image_identity);
    EXPECT_EQ(rejected_image_identity.error().code, recode::core::DiagnosticCode::invalid_argument)
        << "Malformed image provenance must be rejected before a model can expose the read fact.";

    const std::vector<SemanticReportFunction> report_functions{
        {caller, *caller_graph,
         "struct VirtualOwner { unsigned long long (*vptr)[2]; unsigned long long payload; };\n"
         "unsigned long long invoke(VirtualOwner *object) {\n"
         "    return ((unsigned long long (*)(VirtualOwner *))object->vptr[1])(object);\n"
         "}"},
        {relative_caller, *relative_caller_graph,
         "unsigned long long invoke_relative(VirtualOwner *object) {\n"
         "    auto displacement = *(int *)(object->vptr + 1);\n"
         "    auto method = (void *)((char *)(object->vptr + 1) + displacement);\n"
         "    return ((unsigned long long (*)(VirtualOwner *))method)(object);\n"
         "}"},
        {first_method, *first_method_graph,
         "unsigned long long virtual_method_A(VirtualOwner *object) { return object->payload; }"},
        {second_method, *second_method_graph,
         "unsigned long long virtual_method_B(VirtualOwner *object) { return object->payload; }"}};
    verify_semantic_reports(*global_dfg, "RelocationBackedVirtualDispatchClassRecovery",
                            "A receiver vptr and a vtable slot are loaded from a read-only image region. Exact "
                            "relocations identify one installed candidate in the PSM query view while preserving "
                            "residual uncertainty. Repointing the slot changes the next model without mutating "
                            "the caller's canonical graph or the shared Global DFG target registry.",
                            report_functions, first_model,
                            {"Both exact image loads retain width, mapped coverage, permissions, relocation kind, "
                             "and the selected target in the semantic snapshot.",
                             "The PSM target fact identifies method A while default Global DFG queries remain isolated."},
                            {"The candidate remains open because an image permission bit does not prove runtime "
                             "immutability."},
                            {"The vtable slot is not reported as a field of the receiver object.",
                             "An unselected installed method B is not included in the call-site target candidates."});

    // Use an independent Global DFG instance so these provenance-only image revisions cannot change report epochs
    // for the original fixture. Installing identical inputs twice proves revision numbers are not hashed.
    auto provenance_dfg = recode::services::global_dfg::make_global_dfg_service();
    for (const auto* input : {&caller, &relative_caller, &first_method, &second_method}) {
        const auto graph = provenance_dfg->build_function(*input);
        ASSERT_TRUE(graph) << graph.error().message;
    }
    const auto first_provenance_revision = publish_image(
        provenance_dfg, first_method_entry, second_method_entry, true, 0U);
    ASSERT_TRUE(first_provenance_revision) << first_provenance_revision.error().message;
    const auto same_image_revision = publish_image(
        provenance_dfg, first_method_entry, second_method_entry, true, 0U);
    ASSERT_TRUE(same_image_revision) << same_image_revision.error().message;
    EXPECT_NE(*same_image_revision, *first_provenance_revision);
    const auto same_image_result = service->build(*provenance_dfg, "relocation-virtual-dispatch-fixture-v1");
    ASSERT_TRUE(same_image_result) << same_image_result.error().message;
    const auto& same_image_model = **same_image_result;
    EXPECT_EQ(same_image_model.model_id, first_model.model_id)
        << "Machine-data revisions are ephemeral; identical bytes, permissions, and relocations share provenance.";
    ASSERT_EQ(same_image_model.machine_data_reads.size(), first_model.machine_data_reads.size());
    for (std::size_t read_index = 0; read_index < first_model.machine_data_reads.size(); ++read_index)
        EXPECT_EQ(same_image_model.machine_data_reads[read_index].image_content_id,
                  first_model.machine_data_reads[read_index].image_content_id);

    // Mutating only relocation placeholder bytes must change content provenance while the target remains exact.
    const auto changed_placeholder_revision = publish_image(
        provenance_dfg, first_method_entry, second_method_entry, true, 0x5aU);
    ASSERT_TRUE(changed_placeholder_revision) << changed_placeholder_revision.error().message;
    const auto changed_placeholder_result = service->build(
        *provenance_dfg, "relocation-virtual-dispatch-fixture-v1");
    ASSERT_TRUE(changed_placeholder_result) << changed_placeholder_result.error().message;
    const auto& changed_placeholder = **changed_placeholder_result;
    EXPECT_NE(changed_placeholder.model_id, first_model.model_id);
    const auto original_object_read = std::ranges::find_if(first_model.machine_data_reads, [&](const auto& read) {
        return read.address.offset == image_object;
    });
    const auto changed_object_read = std::ranges::find_if(changed_placeholder.machine_data_reads, [&](const auto& read) {
        return read.address.offset == image_object;
    });
    ASSERT_NE(original_object_read, first_model.machine_data_reads.end());
    ASSERT_NE(changed_object_read, changed_placeholder.machine_data_reads.end());
    EXPECT_NE(original_object_read->image_content_id, changed_object_read->image_content_id);
    const auto* unchanged_target = find_target_for(changed_placeholder, caller.function.key);
    ASSERT_NE(unchanged_target, nullptr);
    ASSERT_EQ(unchanged_target->candidate_entries.size(), 1U);
    EXPECT_EQ(unchanged_target->candidate_entries.front().offset, first_method_entry);

    const auto second_image_revision = publish_image(global_dfg, second_method_entry, second_method_entry, true, 0U);
    ASSERT_TRUE(second_image_revision) << second_image_revision.error().message;
    const auto second_model_result = service->build(*global_dfg, "relocation-virtual-dispatch-fixture-v1");
    ASSERT_TRUE(second_model_result) << second_model_result.error().message;
    const auto& second_model = **second_model_result;
    EXPECT_EQ(second_model.machine_data_snapshot_version, *second_image_revision);
    ASSERT_EQ(second_model.indirect_call_targets.size(), 2U);
    const auto* second_absolute_target = find_target_for(second_model, caller.function.key);
    const auto* second_relative_target = find_target_for(second_model, relative_caller.function.key);
    ASSERT_NE(second_absolute_target, nullptr);
    ASSERT_NE(second_relative_target, nullptr);
    ASSERT_EQ(second_absolute_target->candidate_entries.size(), 1U);
    EXPECT_EQ(second_absolute_target->candidate_entries.front().offset, second_method_entry);
    ASSERT_EQ(second_relative_target->candidate_entries.size(), 1U);
    EXPECT_EQ(second_relative_target->candidate_entries.front().offset, second_method_entry);
    verify_semantic_reports(*global_dfg, "RelocationBackedVirtualDispatchAfterImageMutation",
                            "The exact vtable-slot relocation now names method B. Rebuilding the semantic model "
                            "must replace method A with method B in the new model's isolated target view while "
                            "retaining the same local CALLIND graph and unknown remainder.",
                            report_functions, second_model,
                            {"The new pinned image epoch records method B as the sole discovered installed body.",
                             "The default Global DFG call-site snapshot remains empty and unresolved."},
                            {"Method B remains a candidate with residual uncertainty because runtime writes to the "
                             "table are outside this static-image fixture."},
                            {"The old method A candidate is not retained in the new PSM target view.",
                             "Image mutation does not rebuild the caller's canonical Low-P-code graph."});
    const auto retracted_snapshot = global_dfg->get_call_site_snapshot(call_site_id);
    ASSERT_TRUE(retracted_snapshot) << retracted_snapshot.error().message;
    EXPECT_TRUE(retracted_snapshot->targets.functions.empty());
    EXPECT_TRUE(retracted_snapshot->targets.residual_unknown)
        << "The shared default view stays unknown across independent PSM builds.";

    const auto writable_image_revision = publish_image(global_dfg, second_method_entry, second_method_entry, false, 0U);
    ASSERT_TRUE(writable_image_revision) << writable_image_revision.error().message;
    const auto writable_model_result = service->build(
        *global_dfg, "relocation-virtual-dispatch-fixture-v1");
    ASSERT_TRUE(writable_model_result) << writable_model_result.error().message;
    const auto& writable_model = **writable_model_result;
    EXPECT_EQ(writable_model.machine_data_snapshot_version, *writable_image_revision);
    ASSERT_EQ(writable_model.indirect_call_targets.size(), 2U);
    for (const auto& target_fact : writable_model.indirect_call_targets) {
        EXPECT_TRUE(target_fact.candidate_entries.empty())
            << "Writable image tables cannot be treated as immutable target sources.";
        EXPECT_TRUE(target_fact.residual_unknown);
        EXPECT_FALSE(target_fact.expression_resolution_complete);
    }
    EXPECT_TRUE(std::ranges::all_of(writable_model.machine_data_reads, [](const auto& image_read) {
        return !image_read.read_only && image_read.resolution == SemanticMachineDataReadResolution::unresolved;
    }));
    verify_semantic_reports(*global_dfg, "WritableVirtualDispatchTableRemainsUnknown",
                            "The same relocation formulas are present in a writable image region. The analyzer "
                            "must preserve the LOAD provenance but decline to treat initial table contents as "
                            "current CALLIND targets.",
                            report_functions, writable_model,
                            {"The two calls retain their exact image-read ranges and unresolved permission facts."},
                            {"The model remains partial because writable image state may change at runtime."},
                            {"Neither static candidate is included in the writable-table model query view.",
                             "Default Global DFG target state remains untouched by all three model generations."});
    const auto writable_call_snapshot = global_dfg->get_call_site_snapshot(call_site_id);
    ASSERT_TRUE(writable_call_snapshot) << writable_call_snapshot.error().message;
    EXPECT_TRUE(writable_call_snapshot->targets.functions.empty())
        << "Writable-image analysis must not publish a replacement into the shared target registry.";
    EXPECT_TRUE(writable_call_snapshot->targets.residual_unknown);
    const auto caller_after_image_update = global_dfg->get_local_graph(caller.function.key);
    ASSERT_TRUE(caller_after_image_update) << caller_after_image_update.error().message;
    EXPECT_EQ(caller_after_image_update->get(), original_caller_graph.get())
        << "Changing image evidence updates only the derived target overlay, not canonical Low-P-code graph identity.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.static_dispatch_candidate_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) >= 1;
               });
    }));
    /// Finds one build span that both discovered a static target and reports the dense lookup rows it avoided.
    /// @param span Completed span retained by the test capture.
    /// @return True when this span summarizes at least one candidate target.
    /// @pre The fixture has produced one or more image-backed CALLIND target candidates.
    const auto target_build_span = std::ranges::find_if(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "class_recovery.build")
            return false;
        const auto candidate_count = std::ranges::find(
            span.attributes, "class_recovery.static_dispatch_candidate_count", &telemetry::Field::key);
        return candidate_count != span.attributes.end() &&
               std::holds_alternative<std::int64_t>(candidate_count->value) &&
               std::get<std::int64_t>(candidate_count->value) >= 1;
    });
    ASSERT_NE(target_build_span, spans.spans().end());
    // These counters prove every graph-row directory in the evaluator uses the checked dense lookup view.
    for (const auto key : std::array<std::string_view, 3>{
             "class_recovery.static_dispatch_dense_value_lookup_rows_avoided",
             "class_recovery.static_dispatch_dense_operation_lookup_rows_avoided",
             "class_recovery.static_dispatch_dense_memory_access_lookup_rows_avoided"}) {
        const auto row_count = std::ranges::find(target_build_span->attributes, key, &telemetry::Field::key);
        ASSERT_NE(row_count, target_build_span->attributes.end()) << key;
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(row_count->value)) << key;
        EXPECT_GT(std::get<std::int64_t>(row_count->value), 0) << key;
    }
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" || !log.message.starts_with("Program Semantic Model build") ||
            log.fields.size() < 3U)
            return false;
        return std::ranges::all_of(
            std::array<std::string_view, 3>{
                "static_dispatch_dense_value_lookup_rows_avoided",
                "static_dispatch_dense_operation_lookup_rows_avoided",
                "static_dispatch_dense_memory_access_lookup_rows_avoided"},
            [&](std::string_view key) {
                const auto field = std::ranges::find(log.fields, key, &telemetry::Field::key);
                return field != log.fields.end() && std::holds_alternative<std::int64_t>(field->value) &&
                       std::get<std::int64_t>(field->value) > 0;
            });
    })) << "Completion logs must carry aggregate dense static-dispatch lookup counters.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "static_dispatch_candidate_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) >= 1;
               });
    })) << "Build logs should summarize bounded dispatch results using counts, never image payload bytes.";
}

/// Verifies a constructor-style vptr STORE supplies the later receiver LOAD before the image-backed slot lookup.
/// The fixture protects the rule that runtime-local writes supersede initial object bytes while the immutable
/// vtable slot remains eligible for exact relocation-based target recovery.
TEST(ClassRecoveryStaticDispatchIntegration, ResolvesCallindThroughLocallyStoredVptr) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    constexpr std::uint64_t function_entry = 0xa40000U;
    constexpr std::uint64_t initial_method_entry = 0xa50000U;
    constexpr std::uint64_t method_entry = 0xa51000U;
    constexpr std::uint64_t initial_object_image = 0xa5f000U;
    constexpr std::uint64_t initial_vtable = 0xa5f100U;
    constexpr std::uint64_t initial_method_slot = initial_vtable + 8U;
    constexpr std::uint64_t runtime_vtable = 0xa60000U;
    constexpr std::uint64_t method_slot = runtime_vtable + 8U;
    const std::string caller_name{"constructor_dispatch_caller"};
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    const StorageLocation receiver{"register", 0x08U, 8U};
    const auto vptr_address = storage("unique", function_entry + 0x100U, 8U);
    const auto loaded_vptr = storage("unique", function_entry + 0x108U, 8U);
    const auto method_address = storage("unique", function_entry + 0x110U, 8U);
    const auto loaded_method = storage("unique", function_entry + 0x118U, 8U);
    auto caller = function_input(caller_name, "ram", function_entry, {
        instruction(caller_name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, function_entry}, {
            operation(recode::core::PcodeOpcode::int_add, vptr_address,
                      {receiver, storage("const", 0U, 8U)}),
            operation(recode::core::PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), vptr_address,
                       storage("const", runtime_vtable, 8U)}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::load, loaded_vptr,
                      {storage("const", 1U, 8U), vptr_address}, memory_space("ram")),
            operation(recode::core::PcodeOpcode::int_add, method_address,
                      {loaded_vptr, storage("const", 8U, 8U)}),
            operation(recode::core::PcodeOpcode::load, loaded_method,
                      {storage("const", 1U, 8U), method_address}, memory_space("ram")),
        }),
        recode::services::global_dfg::tests::one_operation_instruction(
            caller_name, "ram", function_entry + 1U,
            operation(recode::core::PcodeOpcode::call_ind, std::nullopt, {loaded_method}),
            recode::core::FlowInfo{recode::core::FlowKind::indirect_call, std::nullopt,
                                   loaded_method, true, false}),
        recode::services::global_dfg::tests::one_operation_instruction(
            caller_name, "ram", function_entry + 2U,
            operation(recode::core::PcodeOpcode::return_op, std::nullopt,
                      {storage("const", 0U, 8U)}), return_flow()),
    });
    caller.calling_convention_profile = **profile_result;

    /// Creates two independently installed method bodies so the test can prove the pre-construction image target
    /// is excluded after the caller overwrites its vptr with a different table.
    /// @param method_name Stable identity used only to identify this machine function in the report.
    /// @param entry Exact code entry that a vtable relocation may name.
    /// @param field_offset Receiver-relative payload offset read by the method body.
    /// @return Profiled Low-P-code method that reads one payload field through RCX.
    const auto make_method = [&](std::string method_name, std::uint64_t entry, std::uint64_t field_offset) {
        const auto method_field_address = storage("unique", entry + 0x100U, 8U);
        const auto method_field_value = storage("unique", entry + 0x108U, 4U);
        auto result = function_input(method_name, "ram", entry, {
            recode::services::global_dfg::tests::one_operation_instruction(
                method_name, "ram", entry,
                operation(recode::core::PcodeOpcode::int_add, method_field_address,
                          {receiver, storage("const", field_offset, 8U)})),
            recode::services::global_dfg::tests::one_operation_instruction(
                method_name, "ram", entry + 1U,
                operation(recode::core::PcodeOpcode::load, method_field_value,
                          {storage("const", 1U, 8U), method_field_address}, memory_space("ram"))),
            recode::services::global_dfg::tests::one_operation_instruction(
                method_name, "ram", entry + 2U,
                operation(recode::core::PcodeOpcode::return_op, std::nullopt,
                          {storage("const", 0U, 8U)}), return_flow()),
        });
        result.calling_convention_profile = **profile_result;
        return result;
    };
    auto initial_method = make_method("initial_image_virtual_method", initial_method_entry, 0x18U);
    auto method = make_method("constructor_dispatch_method", method_entry, 0x20U);

    const auto caller_graph = global_dfg->build_function(caller);
    const auto initial_method_graph = global_dfg->build_function(initial_method);
    const auto method_graph = global_dfg->build_function(method);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;
    ASSERT_TRUE(initial_method_graph) << initial_method_graph.error().message;
    ASSERT_TRUE(method_graph) << method_graph.error().message;
    ASSERT_EQ((*caller_graph)->call_boundaries.size(), 1U);

    std::vector<GlobalDfgMachineDataRegion> image_regions{
        GlobalDfgMachineDataRegion{
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, initial_object_image},
            std::vector<std::uint8_t>(8U, 0U), true, false, false},
        GlobalDfgMachineDataRegion{
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, initial_method_slot},
            std::vector<std::uint8_t>(8U, 0U), true, false, false},
        GlobalDfgMachineDataRegion{
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, method_slot},
            std::vector<std::uint8_t>(8U, 0U), true, false, false}};
    const auto image_revision = global_dfg->replace_machine_data(
        std::move(image_regions),
        {{recode::core::Address{recode::core::AddressSpaceId{"ram"}, initial_object_image}, 8U,
          recode::core::Address{recode::core::AddressSpaceId{"ram"}, initial_vtable}, 0,
          GlobalDfgRelocationKind::absolute},
         {recode::core::Address{recode::core::AddressSpaceId{"ram"}, initial_method_slot}, 8U,
          recode::core::Address{recode::core::AddressSpaceId{"ram"}, initial_method_entry}, 0,
          GlobalDfgRelocationKind::absolute},
         {recode::core::Address{recode::core::AddressSpaceId{"ram"}, method_slot}, 8U,
          recode::core::Address{recode::core::AddressSpaceId{"ram"}, method_entry}, 0,
          GlobalDfgRelocationKind::absolute}});
    ASSERT_TRUE(image_revision) << image_revision.error().message;

    const auto model_result = service->build(*global_dfg, "constructor-local-vptr-fixture-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_EQ(model.indirect_call_targets.size(), 1U);
    const auto& target = model.indirect_call_targets.front();
    const auto store_operation = find_graph_operation(**caller_graph, recode::core::PcodeOpcode::store);
    const auto vptr_load_operation = find_graph_operation(
        **caller_graph, recode::core::PcodeOpcode::load, loaded_vptr);
    const auto method_load_operation = find_graph_operation(
        **caller_graph, recode::core::PcodeOpcode::load, loaded_method);
    const auto call_operation = find_graph_operation(**caller_graph, recode::core::PcodeOpcode::call_ind);
    ASSERT_NE(store_operation, nullptr);
    ASSERT_NE(vptr_load_operation, nullptr);
    ASSERT_NE(method_load_operation, nullptr);
    ASSERT_NE(call_operation, nullptr);
    const auto store_occurrence = find_model_occurrence(
        model, caller.function.key, SemanticNodeKind::operation, store_operation->id);
    const auto vptr_load_occurrence = find_model_occurrence(
        model, caller.function.key, SemanticNodeKind::operation, vptr_load_operation->id);
    const auto method_load_occurrence = find_model_occurrence(
        model, caller.function.key, SemanticNodeKind::operation, method_load_operation->id);
    const auto call_occurrence = find_model_occurrence(
        model, caller.function.key, SemanticNodeKind::operation, call_operation->id);
    ASSERT_TRUE(store_occurrence);
    ASSERT_TRUE(vptr_load_occurrence);
    ASSERT_TRUE(method_load_occurrence);
    ASSERT_TRUE(call_occurrence);
    ASSERT_EQ(target.candidate_entries.size(), 1U);
    EXPECT_EQ(target.candidate_entries.front().offset, method_entry)
        << "The current vptr comes from the reaching STORE; the initial image points to a different method.";
    ASSERT_EQ(target.candidate_function_indexes.size(), 1U);
    EXPECT_EQ(model.functions[target.candidate_function_indexes.front()].function, method.function.key);
    EXPECT_NE(model.functions[target.candidate_function_indexes.front()].function, initial_method.function.key)
        << "The pre-construction image method is not promoted to a known candidate.";
    EXPECT_TRUE(target.residual_unknown)
        << "A local constructor-style store and immutable slot relocation still leave unmodeled runtime paths open.";
    EXPECT_TRUE(std::ranges::any_of(target.value_flow_edges, [&](const auto& edge) {
        return edge.source_occurrence == *store_occurrence &&
               edge.destination_occurrence == *vptr_load_occurrence &&
               edge.kind == SemanticIndirectCallFlowKind::memory_store_to_load;
    })) << "The durable call-target route must retain the STORE that supplies the freshly loaded vptr.";
    EXPECT_TRUE(std::ranges::any_of(target.value_flow_edges, [&](const auto& edge) {
        return edge.source_occurrence == *method_load_occurrence &&
               edge.destination_occurrence == *call_occurrence &&
               edge.kind == SemanticIndirectCallFlowKind::target_to_call;
    })) << "The final slot LOAD must be linked to the CALLIND which consumes its target value.";
    ASSERT_EQ(model.machine_data_reads.size(), 1U);
    EXPECT_EQ(model.machine_data_reads.front().address.offset, method_slot)
        << "The report should show the vtable-slot read but no stale object-vptr image read.";
    const auto target_snapshot = global_dfg->get_call_site_snapshot((*caller_graph)->call_boundaries.front().id);
    ASSERT_TRUE(target_snapshot) << target_snapshot.error().message;
    EXPECT_TRUE(target_snapshot->targets.functions.empty())
        << "The constructed vptr target is retained by the PSM generation and must not leak into shared DFG state.";
    EXPECT_TRUE(target_snapshot->targets.residual_unknown);
    const auto encoded_model = service->encode_snapshot(model);
    ASSERT_TRUE(encoded_model) << encoded_model.error().message;
    const auto decoded_model = service->decode_snapshot(*encoded_model);
    ASSERT_TRUE(decoded_model) << decoded_model.error().message;
    ASSERT_EQ((*decoded_model)->indirect_call_targets.size(), 1U);
    ASSERT_EQ((*decoded_model)->indirect_call_targets.front().value_flow_edges.size(),
              target.value_flow_edges.size());
    EXPECT_TRUE(std::ranges::any_of((*decoded_model)->indirect_call_targets.front().value_flow_edges,
                                    [&](const auto& edge) {
        return edge.source_occurrence == *store_occurrence &&
               edge.destination_occurrence == *vptr_load_occurrence &&
               edge.kind == SemanticIndirectCallFlowKind::memory_store_to_load;
    })) << "Durable snapshots must preserve the local STORE-to-LOAD dispatch proof route.";

    const std::vector<SemanticReportFunction> functions{
        {caller, *caller_graph,
         "void construct_and_invoke(Object *object) {\n"
         "    object->vptr = runtime_vtable;\n"
         "    object->vptr[1](object);\n"
         "}"},
        {initial_method, *initial_method_graph,
         "unsigned initial_image_method(Object *object) { return object->old_payload; }"},
        {method, *method_graph,
         "unsigned method(Object *object) { return object->payload; }"}};
    verify_semantic_reports(*global_dfg, "ConstructorStoredVptrCallindResolution",
                            "The caller installs a runtime vptr with a local STORE, reloads it, then dispatches "
                            "through a read-only vtable slot. The initial object image points to a different method, "
                            "but the PSM query view must follow the reaching STORE and select only the new method. "
                            "The machine image is used only for the runtime vtable slot.",
                            functions,
                            model,
                            {"The candidate method is resolved through the vptr STORE, the subsequent LOAD, and "
                             "the exact absolute slot relocation.",
                             "The image report contains the vtable slot but does not claim the object vptr was "
                             "loaded from its initial image bytes."},
                            {"The pre-construction image method is not published as a known target; the model "
                             "keeps unresolved alternatives explicit where reaching-store certainty is conservative.",
                             "Residual unknown remains because later external writes and incomplete runtime "
                             "memory effects are not proven absent."},
                            {"The pre-store image target is not introduced as a stale CALLIND candidate."});
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_value_at" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.global_dfg.query.memory_contents" &&
                          std::holds_alternative<bool>(field.value) && std::get<bool>(field.value);
               });
    })) << "The analysis should use the bounded local reaching-memory resolver for the constructor vptr.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "static_dispatch_candidate_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) == 1;
               });
    }));
}

/// Verifies two vptr views resolve to separate code targets and an adjusting thunk returns to the complete object.
/// The second vptr lives at +0x10; its thunk subtracts 0x10 before the implementation reads health at +0x20.
TEST(ClassRecoveryStaticDispatchIntegration, SeparatesPrimaryAndSecondaryVptrAndRebasesHealthReceiver) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;
    constexpr std::uint64_t object_image = 0xc00000U;
    constexpr std::uint64_t primary_vtable = 0xc00100U;
    constexpr std::uint64_t secondary_vtable = 0xc00200U;
    constexpr std::uint64_t primary_call_entry = 0xc10000U;
    constexpr std::uint64_t secondary_call_entry = 0xc11000U;
    constexpr std::uint64_t primary_method_entry = 0xc20000U;
    constexpr std::uint64_t secondary_thunk_entry = 0xc21000U;
    constexpr std::uint64_t complete_method_entry = 0xc22000U;

    /// Creates one CALLIND body whose image-backed vptr lookup selects the primary or secondary table.
    /// @param name Stable function name used by the graph manifest and both generated reports.
    /// @param entry Function entry address used to qualify local unique-space identities.
    /// @param receiver_address Complete-object or secondary-view address supplied in the ABI receiver register.
    /// @param vptr_address Exact image address whose initial bytes contain the selected vptr relocation.
    /// @return ABI-profiled Low P-code body with one image-resolved indirect call and a return continuation.
    /// @invariants The table lookup and receiver actual describe the same selected object view.
    const auto make_dispatcher = [&](std::string name, std::uint64_t entry,
                                     std::uint64_t receiver_address, std::uint64_t vptr_address) {
        using recode::services::global_dfg::tests::function_input;
        using recode::services::global_dfg::tests::instruction;
        using recode::services::global_dfg::tests::memory_space;
        using recode::services::global_dfg::tests::operation;
        using recode::services::global_dfg::tests::return_flow;
        using recode::services::global_dfg::tests::storage;
        const auto vptr = storage("unique", entry + 0x100U, 8U);
        const auto slot = storage("unique", entry + 0x108U, 8U);
        const auto target = storage("unique", entry + 0x110U, 8U);
        auto input = function_input(name, "ram", entry, {
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", entry,
                operation(recode::core::PcodeOpcode::copy, storage("register", 0x08U, 8U),
                          {storage("const", receiver_address, 8U)})),
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", entry + 1U,
                operation(recode::core::PcodeOpcode::load, vptr,
                          {storage("const", 1U, 8U), storage("const", vptr_address, 8U)},
                          memory_space("ram"))),
            instruction(name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry + 2U}, {
                operation(recode::core::PcodeOpcode::int_add, slot, {vptr, storage("const", 0U, 8U)}),
                operation(recode::core::PcodeOpcode::load, target,
                          {storage("const", 1U, 8U), slot}, memory_space("ram")),
            }),
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", entry + 3U,
                operation(recode::core::PcodeOpcode::call_ind, std::nullopt, {target}),
                recode::core::FlowInfo{recode::core::FlowKind::indirect_call, std::nullopt, target, true, false}),
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", entry + 4U,
                operation(recode::core::PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
                return_flow()),
        });
        input.calling_convention_profile = profile;
        return input;
    };

    /// Creates a virtual implementation that reads one complete-object scalar field through RCX.
    /// @param name Stable implementation name retained in the function manifest.
    /// @param entry Function entry address used for its graph-local SSA identities.
    /// @param field_offset Byte offset of the scalar read relative to this implementation's incoming receiver.
    /// @return ABI-profiled Low P-code body returning the eight-byte field through RAX.
    const auto make_field_reader = [&](std::string name, std::uint64_t entry, std::uint64_t field_offset) {
        using recode::services::global_dfg::tests::function_input;
        using recode::services::global_dfg::tests::instruction;
        using recode::services::global_dfg::tests::memory_space;
        using recode::services::global_dfg::tests::operation;
        using recode::services::global_dfg::tests::return_flow;
        using recode::services::global_dfg::tests::storage;
        const auto field_address = storage("unique", entry + 0x100U, 8U);
        const auto field_value = storage("unique", entry + 0x108U, 8U);
        auto input = function_input(name, "ram", entry, {
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", entry,
                operation(recode::core::PcodeOpcode::int_add, field_address,
                          {storage("register", 0x08U, 8U), storage("const", field_offset, 8U)})),
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", entry + 1U,
                operation(recode::core::PcodeOpcode::load, field_value,
                          {storage("const", 1U, 8U), field_address}, memory_space("ram"))),
            instruction(name, recode::core::Address{recode::core::AddressSpaceId{"ram"}, entry + 2U}, {
                operation(recode::core::PcodeOpcode::copy, storage("register", 0U, 8U), {field_value}),
                operation(recode::core::PcodeOpcode::return_op, std::nullopt,
                          {storage("const", 0U, 8U)}),
            }, return_flow()),
        });
        input.calling_convention_profile = profile;
        return input;
    };

    /// Creates the secondary receiver thunk that rebases RCX before calling the complete-object implementation.
    /// @param entry Thunk entry address used to qualify local operations.
    /// @param target_entry Direct target entry for the complete-object implementation.
    /// @return ABI-profiled Low P-code preserving the exact -0x10 adjustment and direct call boundary.
    const auto make_secondary_thunk = [&](std::uint64_t entry, std::uint64_t target_entry) {
        using recode::services::global_dfg::tests::function_input;
        using recode::services::global_dfg::tests::instruction;
        using recode::services::global_dfg::tests::operation;
        using recode::services::global_dfg::tests::return_flow;
        using recode::services::global_dfg::tests::storage;
        const std::string name{"mi_secondary_get_health_thunk"};
        const auto complete_this = storage("unique", entry + 0x100U, 8U);
        auto input = function_input(name, "ram", entry, {
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", entry,
                operation(recode::core::PcodeOpcode::int_add, complete_this,
                          {storage("register", 0x08U, 8U),
                           storage("const", static_cast<std::uint64_t>(-0x10LL), 8U)})),
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", entry + 1U,
                operation(recode::core::PcodeOpcode::copy, storage("register", 0x08U, 8U), {complete_this})),
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", entry + 2U,
                operation(recode::core::PcodeOpcode::call, std::nullopt,
                          {storage("const", target_entry, 8U)})),
            recode::services::global_dfg::tests::one_operation_instruction(
                name, "ram", entry + 3U,
                operation(recode::core::PcodeOpcode::return_op, std::nullopt,
                          {storage("const", 0U, 8U)}), return_flow()),
        });
        input.calling_convention_profile = profile;
        return input;
    };

    auto primary_dispatch = make_dispatcher("mi_primary_virtual_call", primary_call_entry,
                                            object_image, object_image);
    auto secondary_dispatch = make_dispatcher("mi_secondary_virtual_call", secondary_call_entry,
                                              object_image + 0x10U, object_image + 0x10U);
    auto primary_method = make_field_reader("mi_get_id", primary_method_entry, 0x08U);
    auto secondary_thunk = make_secondary_thunk(secondary_thunk_entry, complete_method_entry);
    auto complete_method = make_field_reader("mi_get_health", complete_method_entry, 0x20U);
    const auto complete_graph = global_dfg->build_function(complete_method);
    ASSERT_TRUE(complete_graph) << complete_graph.error().message;
    const auto thunk_graph = global_dfg->build_function(secondary_thunk);
    ASSERT_TRUE(thunk_graph) << thunk_graph.error().message;
    const auto primary_method_graph = global_dfg->build_function(primary_method);
    ASSERT_TRUE(primary_method_graph) << primary_method_graph.error().message;
    const auto primary_graph = global_dfg->build_function(primary_dispatch);
    ASSERT_TRUE(primary_graph) << primary_graph.error().message;
    const auto secondary_graph = global_dfg->build_function(secondary_dispatch);
    ASSERT_TRUE(secondary_graph) << secondary_graph.error().message;

    /// Publishes the complete object and both vtable slots as one read-only image revision.
    /// @return New machine-data snapshot version, or a typed fixture error.
    const auto publish_image = [&]() {
        std::vector<std::uint8_t> bytes(0x300U, 0U);
        GlobalDfgMachineDataRegion region{
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, object_image},
            std::move(bytes), true, false, false};
        std::vector<GlobalDfgMachineDataRelocation> relocations{
            {recode::core::Address{recode::core::AddressSpaceId{"ram"}, object_image}, 8U,
             recode::core::Address{recode::core::AddressSpaceId{"ram"}, primary_vtable}, 0,
             GlobalDfgRelocationKind::absolute},
            {recode::core::Address{recode::core::AddressSpaceId{"ram"}, object_image + 0x10U}, 8U,
             recode::core::Address{recode::core::AddressSpaceId{"ram"}, secondary_vtable}, 0,
             GlobalDfgRelocationKind::absolute},
            {recode::core::Address{recode::core::AddressSpaceId{"ram"}, primary_vtable}, 8U,
             recode::core::Address{recode::core::AddressSpaceId{"ram"}, primary_method_entry}, 0,
             GlobalDfgRelocationKind::absolute},
            {recode::core::Address{recode::core::AddressSpaceId{"ram"}, secondary_vtable}, 8U,
             recode::core::Address{recode::core::AddressSpaceId{"ram"}, secondary_thunk_entry}, 0,
             GlobalDfgRelocationKind::absolute},
        };
        return global_dfg->replace_machine_data({std::move(region)}, std::move(relocations));
    };
    const auto image_revision = publish_image();
    ASSERT_TRUE(image_revision) << image_revision.error().message;

    const auto model_result = service->build(*global_dfg, "multiple-inheritance-secondary-vptr-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_EQ(model.machine_data_snapshot_version, *image_revision);

    /// Finds the static-dispatch fact for one function by its exact CALLIND operation occurrence.
    /// @param function Function input owning the indirect call.
    /// @param graph Immutable local graph containing that call.
    /// @return Matching target fact or null when no fact is indexed for the call.
    const auto find_target_fact = [&](const GlobalDfgFunctionInput& function,
                                      const std::shared_ptr<const GlobalDfgLocalGraph>& graph)
        -> const SemanticIndirectCallTargetFact* {
        const auto* call = find_graph_operation(*graph, recode::core::PcodeOpcode::call_ind);
        if (!call)
            return nullptr;
        const auto occurrence = find_model_occurrence(
            model, function.function.key, SemanticNodeKind::operation, call->id);
        if (!occurrence)
            return nullptr;
        const auto fact = std::ranges::find(model.indirect_call_targets, *occurrence,
                                            &SemanticIndirectCallTargetFact::call_occurrence);
        return fact == model.indirect_call_targets.end() ? nullptr : &*fact;
    };
    const auto* primary_target = find_target_fact(primary_dispatch, *primary_graph);
    const auto* secondary_target = find_target_fact(secondary_dispatch, *secondary_graph);
    ASSERT_NE(primary_target, nullptr);
    ASSERT_NE(secondary_target, nullptr);
    ASSERT_EQ(primary_target->candidate_entries.size(), 1U);
    EXPECT_EQ(primary_target->candidate_entries.front().offset, primary_method_entry);
    ASSERT_EQ(secondary_target->candidate_entries.size(), 1U);
    EXPECT_EQ(secondary_target->candidate_entries.front().offset, secondary_thunk_entry)
        << "The +0x10 vptr must resolve through its own table to the receiver-adjusting thunk.";
    EXPECT_TRUE(primary_target->residual_unknown);
    EXPECT_TRUE(secondary_target->residual_unknown)
        << "Read-only initial image bytes produce candidates but do not prove runtime table immutability.";
    EXPECT_TRUE(primary_target->expression_resolution_complete);
    EXPECT_TRUE(secondary_target->expression_resolution_complete);
    ASSERT_EQ(primary_target->candidate_function_indexes.size(), 1U);
    ASSERT_EQ(secondary_target->candidate_function_indexes.size(), 1U);
    EXPECT_EQ(model.functions[primary_target->candidate_function_indexes.front()].function,
              primary_method.function.key);
    EXPECT_EQ(model.functions[secondary_target->candidate_function_indexes.front()].function,
              secondary_thunk.function.key);

    EXPECT_EQ(model.machine_data_reads.size(), 4U)
        << "Each dispatch route must retain the object's vptr read and its distinct table-slot read.";
    EXPECT_TRUE(std::ranges::any_of(model.machine_data_reads, [](const SemanticMachineDataReadFact& read) {
        return read.address.offset == object_image && read.width_bytes == 8U &&
               read.resolution == SemanticMachineDataReadResolution::absolute_relocation;
    }));
    EXPECT_TRUE(std::ranges::any_of(model.machine_data_reads, [](const SemanticMachineDataReadFact& read) {
        return read.address.offset == object_image + 0x10U && read.width_bytes == 8U &&
               read.resolution == SemanticMachineDataReadResolution::absolute_relocation;
    })) << "The secondary vfptr is physically stored at complete-object offset +0x10.";

    const auto* input_receiver = find_graph_value(
        **thunk_graph, GlobalDfgValueKind::local_entry, StorageLocation{"register", 0x08U, 8U});
    const auto* complete_receiver = find_graph_value(
        **thunk_graph, GlobalDfgValueKind::operation_output,
        StorageLocation{"unique", secondary_thunk_entry + 0x100U, 8U});
    ASSERT_NE(input_receiver, nullptr);
    ASSERT_NE(complete_receiver, nullptr);
    const auto input_receiver_occurrence = find_model_occurrence(
        model, secondary_thunk.function.key, SemanticNodeKind::value, input_receiver->id);
    const auto complete_receiver_occurrence = find_model_occurrence(
        model, secondary_thunk.function.key, SemanticNodeKind::value, complete_receiver->id);
    ASSERT_TRUE(input_receiver_occurrence);
    ASSERT_TRUE(complete_receiver_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::subobject &&
               relation.source_occurrence == *complete_receiver_occurrence &&
               relation.destination_occurrence == *input_receiver_occurrence &&
               relation.byte_displacement == 0x10 &&
               relation.transformation == SemanticTransformationKind::address_calculation &&
               relation.strength == SemanticEvidenceStrength::may;
    })) << "The inverse thunk adjustment identifies a may-strength +0x10 view under residual CALLIND uncertainty.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        const bool endpoints_match =
            (relation.source_occurrence == *complete_receiver_occurrence &&
             relation.destination_occurrence == *input_receiver_occurrence) ||
            (relation.source_occurrence == *input_receiver_occurrence &&
             relation.destination_occurrence == *complete_receiver_occurrence);
        return endpoints_match && (relation.kind == SemanticRelationKind::exact_bits ||
                                   relation.kind == SemanticRelationKind::same_object);
    })) << "The complete pointer and its +0x10 adjusted view have different bits and are not one identity fact.";
    /// Finds the view group rooted at a pointer occurrence without treating the group ID as an allocation ID.
    /// @param occurrence Pointer value whose separately navigable object view is being located.
    /// @return Matching semantic view group, or null when the pointer did not receive an object view.
    const auto find_view_group = [&](std::uint32_t occurrence) -> const SemanticObjectGroup* {
        const auto found = std::ranges::find_if(model.object_groups, [&](const SemanticObjectGroup& group) {
            return std::ranges::find(group.root_occurrences, occurrence) != group.root_occurrences.end();
        });
        return found == model.object_groups.end() ? nullptr : &*found;
    };
    const auto* complete_view_group = find_view_group(*complete_receiver_occurrence);
    const auto* secondary_view_group = find_view_group(*input_receiver_occurrence);
    ASSERT_NE(complete_view_group, nullptr);
    ASSERT_NE(secondary_view_group, nullptr);
    EXPECT_NE(complete_view_group->id, secondary_view_group->id)
        << "Adjusted pointer views stay separately navigable instead of being merged by address arithmetic.";
    EXPECT_TRUE(std::ranges::find(complete_view_group->related_object_groups, secondary_view_group->id) !=
                complete_view_group->related_object_groups.end());
    EXPECT_TRUE(std::ranges::find(secondary_view_group->related_object_groups, complete_view_group->id) !=
                secondary_view_group->related_object_groups.end())
        << "The relation links the views for navigation; it does not state that they are different allocations.";

    const auto& complete_local_graph = **complete_graph;
    const auto health_load = std::ranges::find_if(complete_local_graph.memory_accesses,
        [](const GlobalDfgMemoryAccess& access) { return !access.is_write; });
    ASSERT_NE(health_load, complete_local_graph.memory_accesses.end());
    const auto health_operation = find_model_occurrence(
        model, complete_method.function.key, SemanticNodeKind::operation, health_load->operation);
    ASSERT_TRUE(health_operation);
    const auto health_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == *health_operation;
    });
    ASSERT_NE(health_field, model.fields.end());
    EXPECT_EQ(health_field->byte_offset, 0x20)
        << "The implementation receives the complete-object address after the -0x10 thunk adjustment.";
    EXPECT_EQ(health_field->access_width_bytes, 8U);

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_TRUE(std::ranges::any_of((*decoded)->relations, [](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::subobject && relation.byte_displacement == 0x10;
    })) << "The durable semantic snapshot preserves the adjusted receiver relation.";

    const std::vector<SemanticReportFunction> report_functions{
        {primary_dispatch, *primary_graph,
         "typedef unsigned long long (*codeptr)(void *);\n"
         "struct fx_PrimaryImage { codeptr *vptr; unsigned long long id; };\n"
         "struct fx_SecondaryImage { codeptr *vptr; unsigned int faction; unsigned int padding; };\n"
         "struct fx_MIEnemyImage { struct fx_PrimaryImage primary; struct fx_SecondaryImage secondary; "
         "unsigned long long health; };\n"
         "unsigned long long call_primary(fx_MIEnemyImage *complete) {\n"
         "    return complete->primary.vptr[0](complete);\n"
         "}"},
        {secondary_dispatch, *secondary_graph,
         "typedef unsigned long long (*codeptr)(void *);\n"
         "struct fx_SecondaryImage { codeptr *vptr; unsigned int faction; unsigned int padding; };\n"
         "unsigned long long call_secondary(fx_SecondaryImage *view) {\n"
         "    return view->vptr[0](view);\n"
         "}"},
        {primary_method, *primary_method_graph,
         "unsigned long long fx_enemy_get_id(unsigned char *complete_this) {\n"
         "    return *(unsigned long long *)(complete_this + 0x08);\n"
         "}"},
        {secondary_thunk, *thunk_graph,
         "unsigned long long fx_enemy_secondary_get_health_thunk(unsigned char *secondary_this) {\n"
         "    return fx_enemy_get_health(secondary_this - 0x10);\n"
         "}"},
        {complete_method, *complete_graph,
         "unsigned long long fx_enemy_get_health(unsigned char *complete_this) {\n"
         "    return *(unsigned long long *)(complete_this + 0x20);\n"
         "}"},
    };
    const auto* secondary_call = find_graph_operation(**secondary_graph, recode::core::PcodeOpcode::call_ind);
    ASSERT_NE(secondary_call, nullptr);
    ASSERT_FALSE(secondary_call->inputs.empty());
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{{
        secondary_dispatch.function.key, secondary_call->inputs.front(), false,
        (*secondary_graph)->graph_version}};
    verify_semantic_reports(
        *global_dfg, "MultipleInheritanceSecondaryVptrRebasesToCompleteObject",
        "A fixed machine-image object has a primary vptr at +0x00 and a secondary vptr at +0x10. The secondary "
        "table resolves to a thunk that subtracts 0x10 before the complete-object implementation reads health at "
        "+0x20. The report keeps both dispatch routes and pointer views separately navigable.",
        report_functions, model,
        {"The primary vptr resolves to the id implementation and the secondary vptr resolves to the health thunk.",
         "The health implementation locally reads an eight-byte field at receiver offset +0x20."},
        {"Each read-only image relocation remains a candidate while the call target keeps residual uncertainty.",
         "The -0x10 thunk arithmetic yields SubobjectAt(+0x10) with may strength because the indirect call retains "
         "a residual target path.",
         "Primary and secondary views remain linked as separate navigation groups without claiming separate "
         "allocations."},
        {"The +0x10 receiver view is not ExactBits or SameObject with the complete-object pointer.",
         "The health field is not unconditionally rebased to +0x10 on a separate allocation.",
         "Shared code or table shape alone does not merge the primary and secondary views."},
        {}, traversal_origins,
        {"The secondary CALLIND's vptr read, table-slot read, target candidate, receiver binding, -0x10 thunk, and "
         "complete-object +0x20 field read are retained as separate evidence."});

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "class_recovery.static_dispatch_candidate_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) >= 2;
               });
    })) << "The build span summarizes both resolved CALLIND candidates without recording image bytes.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "static_dispatch_candidate_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) >= 2;
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.type_constraints" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "class_recovery.subobject_view_relations_added" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) >= 1;
               });
    })) << "Type-constraint telemetry reports bounded adjusted-view facts without logging object bytes.";
}

/// Verifies transparent SIMD field analysis follows a 16-byte XMM load through extraction, arithmetic, lane
/// recomposition, and a distinct 16-byte memory store while retaining the canonical operations as provenance.
TEST(ClassRecoveryPackedIntegration, RecoversSecondFloatLaneAcrossXmmMemoryRoundTrip) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    auto input = xmm_lane_fixture(0x820000U);
    input.memory_big_endian = false;
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto graph = *graph_result;
    const auto wide_load = find_graph_operation(*graph, recode::core::PcodeOpcode::load,
                                                StorageLocation{"register", 0x100U, 16U});
    const auto multiply = find_graph_operation(*graph, recode::core::PcodeOpcode::float_mult);
    const auto wide_store = find_graph_operation(*graph, recode::core::PcodeOpcode::store);
    ASSERT_NE(wide_load, nullptr);
    ASSERT_NE(multiply, nullptr);
    ASSERT_NE(wide_store, nullptr);
    const auto loaded_value = find_operation_output(*graph, wide_load->id);
    const auto lane_extract = find_graph_operation(
        *graph, recode::core::PcodeOpcode::subpiece,
        StorageLocation{"unique", input.function.key.entry.offset + 0x40U, 4U});
    const auto multiplied_value = find_operation_output(*graph, multiply->id);
    ASSERT_TRUE(loaded_value);
    ASSERT_NE(lane_extract, nullptr);
    const auto lane_value = find_operation_output(*graph, lane_extract->id);
    ASSERT_TRUE(lane_value);
    ASSERT_TRUE(multiplied_value);

    const auto model_result = service->build(*global_dfg, "xmm-field-fixture-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    std::ostringstream incomplete_reasons;
    for (const auto& frontier : model.frontiers)
        incomplete_reasons << frontier.reason << ": " << frontier.explanation << '\n';
    EXPECT_TRUE(model.complete) << "The fixture has one fully specified read/compute/write path. Frontiers:\n"
                                << incomplete_reasons.str();
    const auto loaded_occurrence = find_model_occurrence(model, input.function.key, SemanticNodeKind::value,
                                                          *loaded_value);
    ASSERT_TRUE(loaded_occurrence);
    const auto lane_occurrence = find_model_occurrence(model, input.function.key, SemanticNodeKind::value,
                                                        *lane_value);
    ASSERT_TRUE(lane_occurrence);
    const auto multiplied_occurrence = find_model_occurrence(model, input.function.key, SemanticNodeKind::value,
                                                              *multiplied_value);
    ASSERT_TRUE(multiplied_occurrence);
    EXPECT_EQ(std::ranges::count_if(model.fields, [](const SemanticFieldObservation& field) {
        return !field.logical_bits;
    }), 2)
        << "The two physical 16-byte accesses remain visible independently of logical lane projections.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x20 && field.access_width_bytes == 16U &&
               !field.logical_bits;
    }));
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x20 && field.access_width_bytes == 16U &&
               field.logical_bits == SemanticBitRange{32U, 64U};
    })) << "The second float lane is the source interval [32,64) within the 16-byte loaded field.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return field.is_write && field.byte_offset == 0x40 && field.access_width_bytes == 16U;
    })) << "The recomposed XMM value is written as a separate 16-byte destination field.";
    EXPECT_TRUE(std::ranges::any_of(model.fields, [](const SemanticFieldObservation& field) {
        return field.is_write && field.byte_offset == 0x40 && field.access_width_bytes == 16U &&
               field.logical_bits == SemanticBitRange{32U, 64U};
    })) << "The store payload projection must identify the modified second lane inside the 16-byte write.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::computed_dependency &&
               relation.transformation == SemanticTransformationKind::computed &&
               relation.source_occurrence == *lane_occurrence &&
               relation.destination_occurrence == *multiplied_occurrence &&
               relation.source_bits == SemanticBitRange{0U, 32U} &&
               relation.destination_bits == SemanticBitRange{0U, 32U};
    })) << "FLOAT_MULT consumes the extracted lane and remains computed influence, never exact identity.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.transformation == SemanticTransformationKind::extraction &&
               relation.source_occurrence == *loaded_occurrence &&
               relation.destination_occurrence == *lane_occurrence &&
               relation.source_bits == SemanticBitRange{32U, 64U} &&
               relation.destination_bits == SemanticBitRange{0U, 32U};
    })) << "SUBPIECE exposes the selected source lane as a distinct exact transition.";
    EXPECT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.transformation == SemanticTransformationKind::composition &&
               relation.source_bits == SemanticBitRange{0U, 32U} &&
               relation.destination_bits == SemanticBitRange{32U, 64U};
    })) << "INSERT places the computed float result into lane Db with an exact range map.";

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded);
    const auto decoded = service->decode_snapshot(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_EQ((*decoded)->fields.size(), model.fields.size());
    EXPECT_EQ((*decoded)->relations.size(), model.relations.size());
    EXPECT_TRUE(std::ranges::any_of((*decoded)->fields, [](const SemanticFieldObservation& field) {
        return field.logical_bits == SemanticBitRange{32U, 64U};
    }));
    EXPECT_TRUE(std::ranges::any_of((*decoded)->relations, [](const SemanticRelationFact& relation) {
        return relation.transformation == SemanticTransformationKind::computed &&
               relation.source_bits == SemanticBitRange{0U, 32U} &&
               relation.destination_bits == SemanticBitRange{0U, 32U};
    })) << "The snapshot codec must preserve computation semantics and the non-zero source lane mapping.";

    const auto stable_lane = stable_node_reference(model, *lane_occurrence);
    ASSERT_TRUE(stable_lane);
    const auto explanation = service->explain(model, *stable_lane, SemanticQueryPage{0U, 16U});
    ASSERT_TRUE(explanation);
    EXPECT_TRUE(explanation->source_present);
    const auto reloaded_explanation = service->explain(**decoded, *stable_lane, SemanticQueryPage{0U, 16U});
    ASSERT_TRUE(reloaded_explanation);
    EXPECT_TRUE(reloaded_explanation->source_present)
        << "Reload must rebuild transient postings before serving the same stable node query.";
    EXPECT_TRUE(std::ranges::any_of(explanation->relations.rows, [](const SemanticRelationFact& relation) {
        return relation.transformation == SemanticTransformationKind::computed &&
               relation.source_bits == SemanticBitRange{0U, 32U};
    })) << "Node explanation must preserve the arithmetic edge from the extracted lane.";
    const auto computed_relations = service->query_relations(
        model, *lane_occurrence, SemanticRelationKind::computed_dependency, SemanticQueryPage{0U, 1U});
    ASSERT_TRUE(computed_relations);
    EXPECT_GE(computed_relations->total_count, 1U);
    EXPECT_LE(computed_relations->rows.size(), 1U)
        << "Relation queries must apply the client page limit after matching.";
    const auto logical_read = std::ranges::find_if(model.fields, [](const SemanticFieldObservation& field) {
        return !field.is_write && field.logical_bits == SemanticBitRange{32U, 64U};
    });
    ASSERT_NE(logical_read, model.fields.end());
    EXPECT_EQ(logical_read->content_occurrence, lane_occurrence)
        << "The logical +0x20 lane view must point at the extracted SSA lane, not the 16-byte LOAD container.";
    const auto group_view = service->get_group(model, logical_read->owner_group, SemanticQueryPage{0U, 1U});
    ASSERT_TRUE(group_view);
    EXPECT_EQ(group_view->fields.total_count, model.object_groups[logical_read->owner_group].field_indexes.size());
    EXPECT_LE(group_view->fields.rows.size(), 1U);
    const auto group_fields = service->query_fields(
        model, logical_read->owner_group, std::nullopt, SemanticQueryPage{0U, 1U});
    ASSERT_TRUE(group_fields);
    EXPECT_EQ(group_fields->total_count, group_view->fields.total_count);
    EXPECT_LE(group_fields->rows.size(), 1U);
    const auto full_group_view = service->get_group(model, logical_read->owner_group,
                                                     SemanticQueryPage{0U, 256U});
    ASSERT_TRUE(full_group_view);
    EXPECT_TRUE(std::ranges::any_of(full_group_view->type_evidence.rows, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *lane_occurrence &&
               evidence.kind == SemanticTypeKind::floating_point;
    })) << "A client querying the field owner must see the extracted lane's float-use evidence.";

    const std::vector<SemanticReportFunction> report_functions{{
        input, graph,
        "struct PackedVector { float lane_0; float lane_1; float lane_2; float lane_3; };\n"
        "void transform(PackedVector *source, PackedVector *destination) {\n"
        "    PackedVector value = load_16_bytes(source);\n"
        "    value.lane_1 = value.lane_1 * 2.0f;\n"
        "    store_16_bytes(destination, value);\n"
        "}"}};
    const std::vector flow_origins{
        GlobalDfgValueFlowOrigin{input.function.key, *loaded_value, graph->graph_version, {{32U, 64U}}},
        GlobalDfgValueFlowOrigin{input.function.key, *lane_value, graph->graph_version, {{0U, 32U}}},
        GlobalDfgValueFlowOrigin{input.function.key, *multiplied_value, graph->graph_version, {{0U, 32U}}}};
    verify_semantic_reports(*global_dfg, "SemanticXmmLaneClassRecovery",
                            "A packed field read selects the second 32-bit lane from a full XMM load, computes "
                            "that lane, and writes the recomposed 128-bit value to another object offset.",
                            report_functions, model,
                            {"The source access is 16 bytes at +0x20 and the destination access is 16 bytes at "
                             "+0x40.",
                             "Transparent value flow exposes the selected source lane [32,64) and retains SUBPIECE, "
                             "FLOAT_MULT, INSERT, LOAD, and STORE provenance."},
                            {"The second lane is a 32-bit floating-point candidate because FLOAT_MULT consumes it."},
                            {"The arithmetic result is not reported as an exact copy of the original lane.",
                             "The destination field is not falsely narrowed to a four-byte memory write."},
                            flow_origins);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.forward_value_flow";
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.build";
    }));
}

/// Verifies two static calls to one identity callee remain callsite-specific through both parameter and RAX return
/// resolution, preventing one invocation's register value from contaminating the other's continuation.
TEST(ClassRecoveryInterproceduralIntegration, KeepsRepeatedCallsiteArgumentsAndReturnsSeparate) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;
    auto callee = pass_through_callee(0x830100U, profile);
    auto caller = repeated_callsite_caller(0x830000U, 0x830100U, profile);
    const auto callee_graph = global_dfg->build_function(callee);
    ASSERT_TRUE(callee_graph) << callee_graph.error().message;
    const auto caller_graph = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;
    ASSERT_EQ((*caller_graph)->call_boundaries.size(), 2U);
    ASSERT_NE((*caller_graph)->call_boundaries[0].id, (*caller_graph)->call_boundaries[1].id);

    const auto model_result = service->build(*global_dfg, "two-callsite-identity-fixture-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_GE(model.statistics.call_input_queries, 2U);
    EXPECT_GE(model.statistics.call_output_queries, 2U);
    std::vector<std::uint32_t> call_argument_contexts;
    std::vector<std::uint32_t> call_return_contexts;
    for (const auto& relation : model.relations) {
        if (relation.kind == SemanticRelationKind::call_argument)
            call_argument_contexts.push_back(relation.context_id);
        if (relation.kind == SemanticRelationKind::call_return)
            call_return_contexts.push_back(relation.context_id);
    }
    EXPECT_GE(call_argument_contexts.size(), 2U);
    EXPECT_GE(call_return_contexts.size(), 2U);
    EXPECT_GE(std::ranges::count_if(model.contexts, [](const SemanticContextFact& context) {
        return context.predicate.starts_with("callsite(");
    }), 2);
    EXPECT_FALSE(std::ranges::any_of(model.relations, [](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object &&
               relation.source_occurrence != relation.destination_occurrence &&
               relation.boundary_occurrence == std::nullopt;
    })) << "Call connectivity does not prove the two caller inputs or invocation contexts are one object.";

    const std::vector<SemanticReportFunction> report_functions{
        {callee, *callee_graph,
         "struct Pair { unsigned long long left; unsigned long long right; };\n"
         "Pair *identity(Pair *value) { return value; }"},
        {caller, *caller_graph,
         "void use(Pair *first, Pair *second) {\n"
         "    Pair *a = identity(first);\n"
         "    Pair *b = identity(second);\n"
         "    observe(a->left);\n"
         "    observe(b->right);\n"
         "}"}};
    verify_semantic_reports(*global_dfg, "SemanticRepeatedCallsiteClassRecovery",
                            "The same local callee body is invoked twice with distinct RCX inputs; each call's RAX "
                            "return must resume only its matching caller continuation.",
                            report_functions, model,
                            {"Both callsites resolve their own caller argument into the callee RCX entry.",
                             "Both callsites resolve the callee RAX definition into their own call effect and "
                             "continuation."},
                            {"The callee entry has one static node with multiple callsite context alternatives."},
                            {"The two actual object values are not merged by sharing a callee body.",
                             "The first RAX result is not used as the second invocation's return."});

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_call_input";
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_call_output";
    }));
}

/// Verifies that two scalar calls share one increment body but keep distinct arguments and matched RAX results.
/// The caller has no source-level temporary between calls except the real Low P-code result reads, so the test
/// catches accidental return reuse or context merging at the actual call boundaries.
TEST(ClassRecoveryInterproceduralIntegration, KeepsRepeatedScalarCallsiteInputsAndComputedReturnsSeparate) {
    telemetry::SpanCaptureScope spans;
    using recode::core::FunctionKey;
    using recode::core::PcodeOpcode;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    constexpr std::uint64_t callee_entry = 0x832100U;
    auto callee = scalar_increment_callee(callee_entry, profile);
    auto caller = repeated_scalar_callsite_caller(0x832000U, callee_entry, profile);
    const auto callee_graph = global_dfg->build_function(callee);
    ASSERT_TRUE(callee_graph) << callee_graph.error().message;
    const auto caller_graph = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;
    ASSERT_EQ((*caller_graph)->call_boundaries.size(), 2U);
    const auto& first_call = (*caller_graph)->call_boundaries[0];
    const auto& second_call = (*caller_graph)->call_boundaries[1];
    ASSERT_NE(first_call.id, second_call.id);
    ASSERT_EQ(first_call.direct_target, std::optional<std::uint64_t>{callee_entry});
    ASSERT_EQ(second_call.direct_target, std::optional<std::uint64_t>{callee_entry});

    FixtureOracleManifest scalar_call_manifest;
    scalar_call_manifest.case_id = "s1-2-scalar-repeated-callsite-matching";
    scalar_call_manifest.abi_profile_id = profile.id;
    scalar_call_manifest.pointer_width_bits = 64U;
    scalar_call_manifest.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{caller.function.key, Address{AddressSpaceId{"ram"}, 0x832000U}, 1U},
            GlobalDfgCallKind::direct, callee_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{caller.function.key, Address{AddressSpaceId{"ram"}, 0x832000U}, 4U},
            GlobalDfgCallKind::direct, callee_entry},
    };
    const std::vector<FixtureOracleFunctionGraph> scalar_call_graphs{
        {callee.function.key, *callee_graph}, {caller.function.key, *caller_graph}};
    ASSERT_TRUE(verify_fixture_machine_manifest(scalar_call_manifest, scalar_call_graphs));

    const auto model_result = service->build(*global_dfg, "two-scalar-callsite-fixture-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_GE(std::ranges::count_if(model.use_observations, [&](const SemanticUseObservation& use) {
        return use.role == SemanticUseRole::call_argument && use.relation_index &&
               *use.relation_index < model.relations.size() &&
               model.relations[*use.relation_index].kind == SemanticRelationKind::call_argument;
    }), 2);
    EXPECT_GE(std::ranges::count_if(model.use_observations, [&](const SemanticUseObservation& use) {
        return use.role == SemanticUseRole::returned_value && use.relation_index &&
               *use.relation_index < model.relations.size() &&
               model.relations[*use.relation_index].kind == SemanticRelationKind::call_return;
    }), 2);
    const auto direct_call = std::ranges::find_if((*caller_graph)->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::call;
    });
    ASSERT_NE(direct_call, (*caller_graph)->operations.end());
    const auto call_occurrence = find_model_occurrence(
        model, caller.function.key, SemanticNodeKind::operation, direct_call->id);
    ASSERT_TRUE(call_occurrence);
    EXPECT_TRUE(std::ranges::any_of(model.use_observations, [&](const SemanticUseObservation& use) {
        return use.provenance_occurrence == *call_occurrence && use.role == SemanticUseRole::call_target &&
               use.operation_input_ordinal == 0U;
    })) << "A direct-call target has a role even though it is a Low P-code input rather than an ABI argument.";
    const StorageLocation rcx = recode::services::global_dfg::tests::storage("register", 0x08U, 8U);
    const StorageLocation rax = recode::services::global_dfg::tests::storage("register", 0U, 8U);
    const auto first_input = global_dfg->resolve_call_input(first_call.id, GlobalDfgLocation{rcx, false, {}});
    const auto second_input = global_dfg->resolve_call_input(second_call.id, GlobalDfgLocation{rcx, false, {}});
    const auto first_output = global_dfg->resolve_call_output(first_call.id, GlobalDfgLocation{rax, false, {}});
    const auto second_output = global_dfg->resolve_call_output(second_call.id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(first_input);
    ASSERT_TRUE(second_input);
    ASSERT_TRUE(first_output);
    ASSERT_TRUE(second_output);
    EXPECT_FALSE(first_input->has_unresolved_remainder) << first_input->incomplete_reason;
    EXPECT_FALSE(second_input->has_unresolved_remainder) << second_input->incomplete_reason;
    EXPECT_FALSE(first_output->has_unresolved_remainder) << first_output->incomplete_reason;
    EXPECT_FALSE(second_output->has_unresolved_remainder) << second_output->incomplete_reason;
    ASSERT_EQ(first_input->alternatives.size(), 1U);
    ASSERT_EQ(second_input->alternatives.size(), 1U);
    ASSERT_EQ(first_output->alternatives.size(), 1U);
    ASSERT_EQ(second_output->alternatives.size(), 1U);
    ASSERT_TRUE(first_input->alternatives.front().value.value_id);
    ASSERT_TRUE(second_input->alternatives.front().value.value_id);

    // Follow each resolved RCX value to its actual COPY producer so the test checks machine constants, not names.
    const auto input_constant = [&](const GlobalDfgResolutionAlternative& alternative) {
        if (alternative.value.function != std::optional<FunctionKey>{caller.function.key} ||
            alternative.value.graph_version != (*caller_graph)->graph_version || !alternative.value.value_id)
            return std::optional<std::uint64_t>{};
        const auto value = std::ranges::find((*caller_graph)->values, *alternative.value.value_id,
                                             &GlobalDfgValue::id);
        if (value == (*caller_graph)->values.end() || !value->defining_operation)
            return std::optional<std::uint64_t>{};
        const auto definition = std::ranges::find((*caller_graph)->operations, *value->defining_operation,
                                                  &GlobalDfgOperation::id);
        if (definition == (*caller_graph)->operations.end() || definition->low_pcode.opcode != PcodeOpcode::copy ||
            definition->inputs.size() != 1U)
            return std::optional<std::uint64_t>{};
        const auto source = std::ranges::find((*caller_graph)->values, definition->inputs.front(),
                                              &GlobalDfgValue::id);
        return source == (*caller_graph)->values.end() ? std::optional<std::uint64_t>{}
                                                       : source->constant_value;
    };
    EXPECT_EQ(input_constant(first_input->alternatives.front()), std::optional<std::uint64_t>{0x111U});
    EXPECT_EQ(input_constant(second_input->alternatives.front()), std::optional<std::uint64_t>{0x222U});
    EXPECT_NE(first_input->alternatives.front().value.value_id,
              second_input->alternatives.front().value.value_id)
        << "The same static formal must retain separate actual input values for its two invocations.";
    EXPECT_EQ(first_output->alternatives.front().value.function,
              std::optional<FunctionKey>{callee.function.key});
    EXPECT_EQ(second_output->alternatives.front().value.function,
              std::optional<FunctionKey>{callee.function.key});
    EXPECT_EQ(first_output->alternatives.front().value.value_id,
              second_output->alternatives.front().value.value_id)
        << "Both results originate at the shared callee's one static INT_ADD output.";

    const auto first_effect = std::ranges::find_if((*caller_graph)->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == first_call.id &&
               value.storage == rax;
    });
    const auto second_effect = std::ranges::find_if((*caller_graph)->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == second_call.id &&
               value.storage == rax;
    });
    ASSERT_NE(first_effect, (*caller_graph)->values.end());
    ASSERT_NE(second_effect, (*caller_graph)->values.end());
    EXPECT_NE(first_effect->id, second_effect->id)
        << "Each CALL owns a different caller-side RAX effect even though both resolve to the same static body.";

    const auto* callee_formal = find_graph_value(**callee_graph, GlobalDfgValueKind::local_entry, rcx);
    ASSERT_NE(callee_formal, nullptr);
    ASSERT_TRUE(first_input->alternatives.front().value.value_id);
    ASSERT_TRUE(second_input->alternatives.front().value.value_id);
    ASSERT_TRUE(first_output->alternatives.front().value.value_id);
    ASSERT_TRUE(second_output->alternatives.front().value.value_id);
    scalar_call_manifest.relations = {
        FixtureExpectedRelation{
            FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value,
                              first_input->alternatives.front().value.value_id.value()},
            FixtureNodeAnchor{callee.function.key, SemanticNodeKind::value, callee_formal->id},
            SemanticRelationKind::call_argument, FixtureOracleCertainty::must,
            SemanticEvidenceStrength::may, false, SemanticTransformationKind::call_argument},
        FixtureExpectedRelation{
            FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value,
                              second_input->alternatives.front().value.value_id.value()},
            FixtureNodeAnchor{callee.function.key, SemanticNodeKind::value, callee_formal->id},
            SemanticRelationKind::call_argument, FixtureOracleCertainty::must,
            SemanticEvidenceStrength::may, false, SemanticTransformationKind::call_argument},
        FixtureExpectedRelation{
            FixtureNodeAnchor{callee.function.key, SemanticNodeKind::value,
                              first_output->alternatives.front().value.value_id.value()},
            FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value, first_effect->id},
            SemanticRelationKind::call_return, FixtureOracleCertainty::must,
            SemanticEvidenceStrength::may, false, SemanticTransformationKind::call_return},
        FixtureExpectedRelation{
            FixtureNodeAnchor{callee.function.key, SemanticNodeKind::value,
                              second_output->alternatives.front().value.value_id.value()},
            FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value, second_effect->id},
            SemanticRelationKind::call_return, FixtureOracleCertainty::must,
            SemanticEvidenceStrength::may, false, SemanticTransformationKind::call_return},
        FixtureExpectedRelation{
            FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value,
                              first_input->alternatives.front().value.value_id.value()},
            FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value,
                              second_input->alternatives.front().value.value_id.value()},
            SemanticRelationKind::same_object, FixtureOracleCertainty::must_not,
            SemanticEvidenceStrength::must, true},
    };
    verify_fixture_semantic_manifest(scalar_call_manifest, model, scalar_call_graphs);

    // Starting from each actual independently checks that interprocedural traversal preserves callsite matching.
    const auto first_flow = global_dfg->forward_value_flow(
        GlobalDfgValueFlowOrigin{caller.function.key, first_input->alternatives.front().value.value_id.value(),
                                 (*caller_graph)->graph_version, {}}, {});
    const auto second_flow = global_dfg->forward_value_flow(
        GlobalDfgValueFlowOrigin{caller.function.key, second_input->alternatives.front().value.value_id.value(),
                                 (*caller_graph)->graph_version, {}}, {});
    EXPECT_FALSE(first_flow.incomplete) << first_flow.incomplete_reason;
    EXPECT_FALSE(second_flow.incomplete) << second_flow.incomplete_reason;
    const GlobalDfgNodeRef first_effect_ref{caller.function.key, (*caller_graph)->graph_version,
                                            first_effect->id, false};
    const GlobalDfgNodeRef second_effect_ref{caller.function.key, (*caller_graph)->graph_version,
                                             second_effect->id, false};
    EXPECT_TRUE(std::ranges::find(first_flow.nodes, first_effect_ref) != first_flow.nodes.end())
        << "The first scalar input must flow through its own CALL return effect.";
    EXPECT_FALSE(std::ranges::find(first_flow.nodes, second_effect_ref) != first_flow.nodes.end())
        << "A shared callee graph must not route the first invocation's value to the second callsite.";
    EXPECT_TRUE(std::ranges::find(second_flow.nodes, second_effect_ref) != second_flow.nodes.end())
        << "The second scalar input must flow through its own CALL return effect.";
    EXPECT_FALSE(std::ranges::find(second_flow.nodes, first_effect_ref) != second_flow.nodes.end())
        << "The second invocation must not reuse the first callsite's RAX effect.";

    std::set<std::uint32_t> argument_contexts;
    std::set<std::uint32_t> return_contexts;
    for (const auto& relation : model.relations) {
        if (relation.context_id == std::numeric_limits<std::uint32_t>::max())
            continue;
        if (relation.kind == SemanticRelationKind::call_argument)
            argument_contexts.insert(relation.context_id);
        else if (relation.kind == SemanticRelationKind::call_return)
            return_contexts.insert(relation.context_id);
    }
    EXPECT_GE(argument_contexts.size(), 2U);
    EXPECT_GE(return_contexts.size(), 2U)
        << "The semantic index must retain separate contextual argument and return relations.";

    const std::vector<SemanticReportFunction> report_functions{
        {callee, *callee_graph,
         "uint64_t fx_increment(uint64_t x) {\n"
         "    return x + 1;\n"
         "}"},
        {caller, *caller_graph,
         "void fx_two_calls(void) {\n"
         "    uint64_t first = fx_increment(0x111);\n"
         "    uint64_t second = fx_increment(0x222);\n"
         "    observe(first);\n"
         "    observe(second);\n"
         "}"}};
    const std::vector flow_origins{
        GlobalDfgValueFlowOrigin{caller.function.key, first_input->alternatives.front().value.value_id.value(),
                                 (*caller_graph)->graph_version, {}},
        GlobalDfgValueFlowOrigin{caller.function.key, second_effect->id, (*caller_graph)->graph_version, {}},
    };
    verify_semantic_reports(
        *global_dfg, "S1_2ScalarRepeatedCallsiteReturns",
        "Two callsites invoke the same scalar helper with distinct constants. The helper computes x+1 and returns it "
        "through RAX; input, result, and traversal relations must remain callsite-matched.",
        report_functions, model,
        {"The first call resolves RCX from constant 0x111 and the second resolves RCX from constant 0x222.",
         "Both calls resolve their RAX result to the same static INT_ADD operation in the shared callee."},
        {"The shared callee formal and arithmetic result appear under separate callsite contexts."},
        {"The first input never reaches the second call's RAX effect, and the second input never reaches the first."},
        flow_origins);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_call_input";
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_call_output";
    }));
}

/// Verifies pointer type evidence crosses exact call and return mappings while two actual objects stay distinct.
/// The callee's field read proves RCX is an object pointer; each caller site must receive a separate contextual
/// same-object route through RCX and the matching RAX continuation, without merging the two caller values.
TEST(ClassRecoveryInterproceduralIntegration, PropagatesObjectViewsAcrossDistinctCallsiteContexts) {
    telemetry::SpanCaptureScope spans;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;
    auto callee = pointer_touching_callee(0x840100U, profile);
    auto caller = repeated_callsite_caller(0x840000U, 0x840100U, profile);
    const auto callee_graph = global_dfg->build_function(callee);
    ASSERT_TRUE(callee_graph) << callee_graph.error().message;
    const auto caller_graph = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;
    ASSERT_EQ((*caller_graph)->call_boundaries.size(), 2U);
    const auto first_raw_call = (*caller_graph)->call_boundaries[0];
    const auto second_raw_call = (*caller_graph)->call_boundaries[1];
    ASSERT_EQ(first_raw_call.direct_target, std::optional<std::uint64_t>{0x840100U});
    ASSERT_EQ(second_raw_call.direct_target, std::optional<std::uint64_t>{0x840100U});

    FixtureOracleManifest contextual_pointer_manifest;
    contextual_pointer_manifest.case_id = "s1-2-pointer-repeated-callsite-contexts";
    contextual_pointer_manifest.abi_profile_id = profile.id;
    contextual_pointer_manifest.pointer_width_bits = 64U;
    contextual_pointer_manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{callee.function.key, Address{AddressSpaceId{"ram"}, 0x840100U}, 1U},
            4U, false, 0x10, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
    };
    contextual_pointer_manifest.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{caller.function.key, Address{AddressSpaceId{"ram"}, 0x840000U}, 1U},
            GlobalDfgCallKind::direct, 0x840100U},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{caller.function.key, Address{AddressSpaceId{"ram"}, 0x840000U}, 4U},
            GlobalDfgCallKind::direct, 0x840100U},
    };
    const std::vector<FixtureOracleFunctionGraph> contextual_pointer_graphs{
        {callee.function.key, *callee_graph}, {caller.function.key, *caller_graph}};
    ASSERT_TRUE(verify_fixture_machine_manifest(contextual_pointer_manifest, contextual_pointer_graphs));

    const auto operation_at = [](const GlobalDfgLocalGraph& graph, std::uint64_t address, std::uint32_t ordinal) {
        return std::ranges::find_if(graph.operations, [&](const GlobalDfgOperation& operation) {
            return operation.instruction_address == Address{AddressSpaceId{"ram"}, address} &&
                   operation.pcode_ordinal == ordinal;
        });
    };
    const auto first_argument_copy = operation_at(**caller_graph, 0x840000U, 0U);
    const auto second_argument_copy = operation_at(**caller_graph, 0x840000U, 3U);
    const auto callee_return_copy = operation_at(**callee_graph, 0x840100U, 2U);
    ASSERT_NE(first_argument_copy, (*caller_graph)->operations.end());
    ASSERT_NE(second_argument_copy, (*caller_graph)->operations.end());
    ASSERT_NE(callee_return_copy, (*callee_graph)->operations.end());
    ASSERT_EQ(first_argument_copy->low_pcode.opcode, PcodeOpcode::copy);
    ASSERT_EQ(second_argument_copy->low_pcode.opcode, PcodeOpcode::copy);
    ASSERT_EQ(callee_return_copy->low_pcode.opcode, PcodeOpcode::copy);
    ASSERT_TRUE(first_argument_copy->output);
    ASSERT_TRUE(second_argument_copy->output);
    ASSERT_TRUE(callee_return_copy->output);
    const StorageLocation rax_location = recode::services::global_dfg::tests::storage("register", 0U, 8U);
    const auto call_return_effect = [&](const GlobalDfgCallBoundary& call) {
        return std::ranges::find_if((*caller_graph)->values, [&](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax_location &&
                   value.call_site == call.id;
        });
    };
    const auto first_return_effect = call_return_effect(first_raw_call);
    const auto second_return_effect = call_return_effect(second_raw_call);
    ASSERT_NE(first_return_effect, (*caller_graph)->values.end());
    ASSERT_NE(second_return_effect, (*caller_graph)->values.end());

    const auto model_result = service->build(*global_dfg, "contextual-pointer-call-fixture-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto* callee_receiver = find_graph_value(
        **callee_graph, GlobalDfgValueKind::local_entry,
        recode::services::global_dfg::tests::storage("register", 0x08U, 8U));
    ASSERT_NE(callee_receiver, nullptr);
    contextual_pointer_manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{callee.function.key, Address{AddressSpaceId{"ram"}, 0x840100U}, 1U},
            0x10, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
    };
    contextual_pointer_manifest.relations = {
        FixtureExpectedRelation{
            FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value, *first_argument_copy->output},
            FixtureNodeAnchor{callee.function.key, SemanticNodeKind::value, callee_receiver->id},
            SemanticRelationKind::call_argument, FixtureOracleCertainty::must,
            SemanticEvidenceStrength::may, false, SemanticTransformationKind::call_argument},
        FixtureExpectedRelation{
            FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value, *second_argument_copy->output},
            FixtureNodeAnchor{callee.function.key, SemanticNodeKind::value, callee_receiver->id},
            SemanticRelationKind::call_argument, FixtureOracleCertainty::must,
            SemanticEvidenceStrength::may, false, SemanticTransformationKind::call_argument},
        FixtureExpectedRelation{
            FixtureNodeAnchor{callee.function.key, SemanticNodeKind::value, *callee_return_copy->output},
            FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value, first_return_effect->id},
            SemanticRelationKind::call_return, FixtureOracleCertainty::must,
            SemanticEvidenceStrength::may, false, SemanticTransformationKind::call_return},
        FixtureExpectedRelation{
            FixtureNodeAnchor{callee.function.key, SemanticNodeKind::value, *callee_return_copy->output},
            FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value, second_return_effect->id},
            SemanticRelationKind::call_return, FixtureOracleCertainty::must,
            SemanticEvidenceStrength::may, false, SemanticTransformationKind::call_return},
        FixtureExpectedRelation{
            FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value, *first_argument_copy->output},
            FixtureNodeAnchor{caller.function.key, SemanticNodeKind::value, *second_argument_copy->output},
            SemanticRelationKind::same_object, FixtureOracleCertainty::must_not,
            SemanticEvidenceStrength::must, true},
    };
    verify_fixture_semantic_manifest(contextual_pointer_manifest, model, contextual_pointer_graphs);
    EXPECT_FALSE(model.complete)
        << "The graph deliberately retains Global DFG's residual target/clobber uncertainty instead of hiding it.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "call_target_residual_unknown" ||
               frontier.reason == "storage_is_not_a_return_register";
    })) << "Partiality must be attached to the unresolved call route, not reported as unexplained global state.";

    std::vector<SemanticRelationFact> argument_identity;
    std::vector<SemanticRelationFact> return_identity;
    for (const auto& relation : model.relations) {
        if (relation.kind != SemanticRelationKind::same_object || !relation.boundary_occurrence)
            continue;
        const auto boundary = *relation.boundary_occurrence;
        if (boundary >= model.occurrences.size())
            continue;
        const auto& occurrence = model.occurrences[boundary];
        if (occurrence.function_index >= model.functions.size() ||
            model.functions[occurrence.function_index].function != caller.function.key)
            continue;
        const auto operation = std::ranges::find((*caller_graph)->operations, occurrence.local_id,
                                                 &GlobalDfgOperation::id);
        if (operation == (*caller_graph)->operations.end())
            continue;
        if (operation->low_pcode.opcode == recode::core::PcodeOpcode::call) {
            const auto matching_argument = std::ranges::any_of(model.relations, [&](
                const SemanticRelationFact& candidate) {
                return candidate.kind == SemanticRelationKind::call_argument &&
                       candidate.boundary_occurrence == relation.boundary_occurrence &&
                       candidate.source_occurrence == relation.source_occurrence &&
                       candidate.destination_occurrence == relation.destination_occurrence;
            });
            if (matching_argument)
                argument_identity.push_back(relation);
            const auto matching_return = std::ranges::any_of(model.relations, [&](
                const SemanticRelationFact& candidate) {
                return candidate.kind == SemanticRelationKind::call_return &&
                       candidate.boundary_occurrence == relation.boundary_occurrence &&
                       candidate.source_occurrence == relation.source_occurrence &&
                       candidate.destination_occurrence == relation.destination_occurrence;
            });
            if (matching_return)
                return_identity.push_back(relation);
        }
    }
    std::ostringstream argument_identity_details;
    for (const auto& relation : argument_identity)
        argument_identity_details << "source=" << relation.source_occurrence
                                  << ", destination=" << relation.destination_occurrence
                                  << ", boundary=" << relation.boundary_occurrence.value_or(0U)
                                  << ", context=" << relation.context_id << ", guard=" << relation.guard << '\n';
    ASSERT_EQ(argument_identity.size(), 2U)
        << "Each exact RCX argument transfer needs its own object-identity relation. Observed rows:\n"
        << argument_identity_details.str();
    ASSERT_EQ(return_identity.size(), 2U)
        << "Each exact RAX result transfer needs its own object-identity relation.";
    EXPECT_NE(argument_identity[0].context_id, argument_identity[1].context_id);
    EXPECT_NE(return_identity[0].context_id, return_identity[1].context_id);
    EXPECT_NE(argument_identity[0].source_occurrence, argument_identity[1].source_occurrence)
        << "The distinct RCX values at two callsites must remain separate roots.";
    EXPECT_EQ(argument_identity[0].destination_occurrence, argument_identity[1].destination_occurrence)
        << "The shared callee formal is one static node with two contextual incoming values.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_object && !relation.boundary_occurrence &&
               ((relation.source_occurrence == argument_identity[0].source_occurrence &&
                 relation.destination_occurrence == argument_identity[1].source_occurrence) ||
                (relation.source_occurrence == argument_identity[1].source_occurrence &&
                 relation.destination_occurrence == argument_identity[0].source_occurrence));
    })) << "Two alternative actual values must not become unconditionally identical through a shared callee.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.kind == SemanticTypeKind::data_pointer &&
               evidence.subject_occurrence == argument_identity.front().source_occurrence;
    })) << "The callee's pointer use should constrain the callsite-specific actual value.";
    std::ostringstream observed_spans;
    for (const auto& span : spans.spans())
        observed_spans << span.name << '\n';
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.type_constraints";
    })) << "Observed spans:\n" << observed_spans.str();

    const std::vector<SemanticReportFunction> report_functions{
        {callee, *callee_graph,
         "struct Record { unsigned int value; };\n"
         "Record *touch_and_return(Record *p) {\n"
         "    observe(p->value);\n"
         "    return p;\n"
         "}"},
        {caller, *caller_graph,
         "void use_two_records(Record *first, Record *second) {\n"
         "    Record *a = touch_and_return(first);\n"
         "    Record *b = touch_and_return(second);\n"
         "}"}};
    verify_semantic_reports(*global_dfg, "ContextualPointerCallsiteClassRecovery",
                            "A callee's memory use identifies a pointer interpretation that flows across two "
                            "separate call and return boundaries. The shared formal remains one static node, "
                            "while actual objects remain callsite-specific alternatives.",
                            report_functions, model,
                            {"Both RCX call inputs and RAX returns have exact, matched same-object routes.",
                             "The callee's field access is retained as a field of its pointer view."},
                            {"The shared callee formal has two invocation contexts."},
                            {"The two caller-side object values are not merged into one exact or same-object group.",
                             "A call transfer alone does not prove source-language inheritance."});
}

/// Verifies that produced alternatives flow into one helper while its integer-use requirement flows backward.
/// The callers place different machine interpretations in the same RCX ABI slot; both alternatives must survive at
/// the shared formal, and the helper requirement must return to each actual without leaking between call contexts.
TEST(ClassRecoveryTypeConstraintIntegration, KeepsScalarAlternativesContextualAcrossSharedHelper) {
    telemetry::SpanCaptureScope spans;
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::microsoft_x64_test_profile;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    constexpr std::uint64_t callee_entry = 0x842100U;
    constexpr std::uint64_t integer_caller_entry = 0x842000U;
    constexpr std::uint64_t floating_caller_entry = 0x842200U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto target = storage("const", callee_entry, 8U);

    // The COPY preserves a return route, while INT_ADD supplies an upper integer-use requirement on the same formal.
    auto callee = function_input(
        "typed_requirement_relay", "ram", callee_entry,
        {instruction("typed_requirement_relay", recode::core::Address{recode::core::AddressSpaceId{"ram"}, callee_entry},
                     {operation(PcodeOpcode::copy, rax, {rcx}),
                      operation(PcodeOpcode::int_add, storage("unique", callee_entry + 0x100U, 8U),
                                {rcx, storage("const", 1U, 8U)})},
                     return_flow())});
    auto integer_caller = function_input(
        "integer_type_caller", "ram", integer_caller_entry,
        {instruction("integer_type_caller",
                     recode::core::Address{recode::core::AddressSpaceId{"ram"}, integer_caller_entry},
                     {operation(PcodeOpcode::int_add, storage("unique", integer_caller_entry + 0x100U, 8U),
                                {storage("register", 0x10U, 8U), storage("const", 1U, 8U)}),
                      operation(PcodeOpcode::copy, rcx, {storage("unique", integer_caller_entry + 0x100U, 8U)}),
                      operation(PcodeOpcode::call, std::nullopt, {target})},
                     return_flow())});
    auto floating_caller = function_input(
        "floating_type_caller", "ram", floating_caller_entry,
        {instruction("floating_type_caller",
                     recode::core::Address{recode::core::AddressSpaceId{"ram"}, floating_caller_entry},
                     {operation(PcodeOpcode::float_add, storage("unique", floating_caller_entry + 0x100U, 8U),
                                {storage("register", 0x100U, 8U), storage("register", 0x100U, 8U)}),
                      operation(PcodeOpcode::copy, rcx, {storage("unique", floating_caller_entry + 0x100U, 8U)}),
                      operation(PcodeOpcode::call, std::nullopt, {target})},
                     return_flow())});
    for (auto* function : {&callee, &integer_caller, &floating_caller})
        function->calling_convention_profile = profile;

    const auto callee_graph = global_dfg->build_function(callee);
    ASSERT_TRUE(callee_graph) << callee_graph.error().message;
    const auto integer_graph = global_dfg->build_function(integer_caller);
    ASSERT_TRUE(integer_graph) << integer_graph.error().message;
    const auto floating_graph = global_dfg->build_function(floating_caller);
    ASSERT_TRUE(floating_graph) << floating_graph.error().message;
    const auto model_result = service->build(*global_dfg, "contextual-scalar-type-alternatives-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto* callee_formal = find_graph_value(**callee_graph, GlobalDfgValueKind::local_entry, rcx);
    ASSERT_NE(callee_formal, nullptr);
    const auto formal_occurrence = std::ranges::find_if(model.occurrences, [&](const auto& occurrence) {
        return occurrence.function_index < model.functions.size() &&
               model.functions[occurrence.function_index].function == callee.function.key &&
               occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == callee_formal->id;
    });
    ASSERT_NE(formal_occurrence, model.occurrences.end());
    const auto formal_index = static_cast<std::uint32_t>(formal_occurrence - model.occurrences.begin());

    std::optional<std::uint32_t> integer_context;
    std::optional<std::uint32_t> floating_context;
    for (const auto& relation : model.relations) {
        if (relation.kind != SemanticRelationKind::call_argument ||
            relation.destination_occurrence != formal_index || relation.context_id ==
                std::numeric_limits<std::uint32_t>::max() || relation.source_occurrence >= model.occurrences.size())
            continue;
        const auto& source = model.occurrences[relation.source_occurrence];
        if (source.function_index >= model.functions.size())
            continue;
        const auto& source_function = model.functions[source.function_index].function;
        if (source_function != integer_caller.function.key && source_function != floating_caller.function.key)
            continue;
        if (source_function == integer_caller.function.key)
            integer_context = relation.context_id;
        else
            floating_context = relation.context_id;
    }
    ASSERT_TRUE(integer_context);
    ASSERT_TRUE(floating_context);
    ASSERT_NE(*integer_context, *floating_context)
        << "A shared static formal must retain the two separate call contexts.";

    /// Checks one interpretation polarity at an exact model occurrence and invocation context.
    /// @param occurrence Value occurrence whose type bound is inspected.
    /// @param kind Machine-use category expected on that bound.
    /// @param context Callsite or local context that must remain attached to the fact.
    /// @param bound Lower alternative or upper requirement being asserted.
    /// @return True when the complete occurrence/type/context/polarity tuple is present.
    const auto has_type_at = [&](std::uint32_t occurrence, SemanticTypeKind kind, std::uint32_t context,
                                 SemanticTypeBoundKind bound) {
        return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == occurrence && evidence.kind == kind &&
                   evidence.context_id == context && evidence.bound_kind == bound;
        });
    };
    EXPECT_TRUE(has_type_at(formal_index, SemanticTypeKind::integer, *integer_context,
                            SemanticTypeBoundKind::lower_alternative))
        << "The integer caller's produced value must reach the shared formal in that call context.";
    EXPECT_TRUE(has_type_at(formal_index, SemanticTypeKind::floating_point, *floating_context,
                            SemanticTypeBoundKind::lower_alternative))
        << "The floating caller's produced value must reach the same formal in its own context.";
    EXPECT_TRUE(has_type_at(formal_index, SemanticTypeKind::integer,
                            std::numeric_limits<std::uint32_t>::max(),
                            SemanticTypeBoundKind::upper_requirement))
        << "INT_ADD constrains the formal as an integer consumer independently of caller alternatives.";
    /// Resolves one matched call's actual value from the shared formal and invocation context.
    /// @param function_key Durable identity of the caller expected to own the actual value.
    /// @param context Exact invocation context selected from the call-argument relation.
    /// @return Caller-side source occurrence, or no value if the model lacks that binding.
    const auto actual_for = [&](const auto& function_key, std::uint32_t context) -> std::optional<std::uint32_t> {
        const auto relation = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& candidate) {
            if (candidate.kind != SemanticRelationKind::call_argument ||
                candidate.destination_occurrence != formal_index || candidate.context_id != context ||
                candidate.source_occurrence >= model.occurrences.size())
                return false;
            const auto function_index = model.occurrences[candidate.source_occurrence].function_index;
            return function_index < model.functions.size() &&
                   model.functions[function_index].function == function_key;
        });
        return relation == model.relations.end() ? std::nullopt
                                                 : std::optional<std::uint32_t>{relation->source_occurrence};
    };
    const auto integer_actual = actual_for(integer_caller.function.key, *integer_context);
    const auto floating_actual = actual_for(floating_caller.function.key, *floating_context);
    ASSERT_TRUE(integer_actual);
    ASSERT_TRUE(floating_actual);
    EXPECT_TRUE(has_type_at(*integer_actual, SemanticTypeKind::integer, *integer_context,
                            SemanticTypeBoundKind::upper_requirement))
        << "The callee's integer use requirement must flow backward to the integer callsite actual.";
    EXPECT_TRUE(has_type_at(*floating_actual, SemanticTypeKind::integer, *floating_context,
                            SemanticTypeBoundKind::upper_requirement))
        << "The same generic requirement reaches the floating bit-pattern actual as a contextual conflict.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *floating_actual &&
               evidence.kind == SemanticTypeKind::floating_point &&
               evidence.bound_kind == SemanticTypeBoundKind::lower_alternative &&
               (evidence.context_id == std::numeric_limits<std::uint32_t>::max() ||
                evidence.context_id == *floating_context);
    })) << "The caller-local floating alternative remains on the actual while its integer requirement is contextual.";
    EXPECT_FALSE(has_type_at(formal_index, SemanticTypeKind::floating_point, *integer_context,
                             SemanticTypeBoundKind::lower_alternative))
        << "The floating interpretation must not leak across the other callsite's matched context.";
    EXPECT_FALSE(has_type_at(formal_index, SemanticTypeKind::integer, *floating_context,
                             SemanticTypeBoundKind::lower_alternative))
        << "The integer interpretation must not leak across the other callsite's matched context.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_type &&
               ((relation.source_occurrence == formal_index && relation.destination_occurrence != formal_index) ||
                (relation.destination_occurrence == formal_index && relation.source_occurrence != formal_index));
    })) << "Machine-use propagation provides contextual constraints, not nominal type equality.";
    /// Confirms an aggregate telemetry counter is present and nonzero on one solver pass.
    /// @param span Captured type-constraint span emitted while building the model.
    /// @param key Stable low-cardinality OpenTelemetry attribute name to inspect.
    /// @return True when the attribute is an integer count greater than zero.
    const auto has_positive_count = [](const auto& span, std::string_view key) {
        return std::ranges::any_of(span.attributes, [&](const telemetry::Field& attribute) {
            return attribute.key == key && std::holds_alternative<std::int64_t>(attribute.value) &&
                   std::get<std::int64_t>(attribute.value) > 0;
        });
    };
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [&](const auto& span) {
        return span.name == "class_recovery.value_type_constraints" &&
               has_positive_count(span, "class_recovery.type_transfer_evidence_added") &&
               has_positive_count(span, "class_recovery.type_transfer_lower_alternative_count") &&
               has_positive_count(span, "class_recovery.type_transfer_upper_requirement_count");
    })) << "The type-constraint pass reports bounded propagation without logging values or bytes.";

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":46"), std::string::npos);
    const auto current_model = service->decode_snapshot(*encoded);
    ASSERT_TRUE(current_model) << current_model.error().message;
    EXPECT_TRUE(std::ranges::any_of((*current_model)->type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.bound_kind == SemanticTypeBoundKind::lower_alternative;
    }));
    EXPECT_TRUE(std::ranges::any_of((*current_model)->type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.bound_kind == SemanticTypeBoundKind::upper_requirement;
    }));
    const auto legacy_snapshot = schema_v29_snapshot_from_v30(*encoded);
    ASSERT_TRUE(legacy_snapshot);
    const auto legacy_model = service->decode_snapshot(*legacy_snapshot);
    ASSERT_TRUE(legacy_model) << legacy_model.error().message;
    EXPECT_FALSE((*legacy_model)->type_evidence.empty());
    EXPECT_TRUE(std::ranges::all_of((*legacy_model)->type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.bound_kind == SemanticTypeBoundKind::legacy_symmetric;
    })) << "A v29 snapshot cannot invent directional bounds that were not present in its original schema.";

    const std::vector<SemanticReportFunction> report_functions{
        {callee, *callee_graph,
         "uint64_t typed_requirement_relay(uint64_t bits) {\n"
         "    uint64_t ignored = bits + 1;\n"
         "    return bits;\n"
         "}"},
        {integer_caller, *integer_graph,
         "uint64_t integer_type_caller(uint64_t x) {\n"
         "    uint64_t bits = x + 1;\n"
         "    return typed_requirement_relay(bits);\n"
         "}"},
        {floating_caller, *floating_graph,
         "uint64_t floating_type_caller(double x) {\n"
         "    double bits = x + x;\n"
         "    return typed_requirement_relay(bits);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "ContextualScalarTypeAlternativesAcrossSharedHelper",
        "Two callers transfer integer and floating-point bit patterns through one helper whose body also requires "
        "integer arithmetic. Lower alternatives flow into the formal; the upper use requirement flows back to each "
        "actual with its own invocation context.",
        report_functions, model,
        {"The shared RCX formal receives an integer interpretation from one caller and a floating interpretation "
         "from the other.",
         "The two alternatives remain context-qualified and do not establish source-level type equality."},
        {"The report distinguishes lower alternatives from upper requirements on the shared formal and its callers."},
        {"A type bound observed on one caller route is not propagated into the sibling invocation context."});
}

/// Verifies the S1.1 stress-plan relay where one object crosses two transit functions without a synthetic RAX copy.
/// The leaf reads +0x10, the top relay writes +0x18, and the final caller reads +0x08; matched call/return evidence
/// must connect context-qualified owner views while preserving all three access sites and their raw provenance.
TEST(ClassRecoveryInterproceduralIntegration, RelaysOneObjectAcrossThreeNestedCallsWithoutTransitCopies) {
    telemetry::SpanCaptureScope spans;
    using recode::services::global_dfg::tests::function_input;
    using recode::services::global_dfg::tests::instruction;
    using recode::services::global_dfg::tests::memory_space;
    using recode::services::global_dfg::tests::microsoft_x64_test_profile;
    using recode::services::global_dfg::tests::operation;
    using recode::services::global_dfg::tests::return_flow;
    using recode::services::global_dfg::tests::storage;
    using recode::core::Address;
    using recode::core::AddressSpaceId;
    using recode::core::FlowInfo;
    using recode::core::FlowKind;
    using recode::core::PcodeOpcode;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto profile = **profile_result;

    constexpr std::uint64_t user_entry = 0x851000U;
    constexpr std::uint64_t top_entry = 0x851100U;
    constexpr std::uint64_t middle_entry = 0x851200U;
    constexpr std::uint64_t leaf_entry = 0x851300U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto make_call = [&](std::string_view name, std::uint64_t address, std::uint64_t target) {
        // A direct call edge and its fallthrough are explicit; the return value remains an ABI register effect.
        FlowInfo flow;
        flow.kind = FlowKind::call;
        flow.target = Address{AddressSpaceId{"ram"}, target};
        flow.has_fallthrough = true;
        return recode::services::global_dfg::tests::one_operation_instruction(
            name, "ram", address, operation(PcodeOpcode::call, std::nullopt, {storage("const", target, 8U)}),
            std::move(flow));
    };

    auto leaf = function_input(
        "fx_relay_leaf", "ram", leaf_entry,
        {instruction("fx_relay_leaf", Address{AddressSpaceId{"ram"}, leaf_entry},
                     {operation(PcodeOpcode::int_add, storage("unique", leaf_entry + 0x100U, 8U),
                               {rcx, storage("const", 0x10U, 8U)})}),
         instruction("fx_relay_leaf", Address{AddressSpaceId{"ram"}, leaf_entry + 1U},
                     {operation(PcodeOpcode::load, storage("unique", leaf_entry + 0x108U, 8U),
                               {storage("const", 1U, 8U), storage("unique", leaf_entry + 0x100U, 8U)},
                               memory_space("ram"))}),
         instruction("fx_relay_leaf", Address{AddressSpaceId{"ram"}, leaf_entry + 2U},
                     {operation(PcodeOpcode::copy, rax, {rcx})}),
         recode::services::global_dfg::tests::one_operation_instruction(
             "fx_relay_leaf", "ram", leaf_entry + 3U,
             operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow())});

    auto middle = function_input(
        "fx_relay_middle", "ram", middle_entry,
        {make_call("fx_relay_middle", middle_entry, leaf_entry),
         recode::services::global_dfg::tests::one_operation_instruction(
             "fx_relay_middle", "ram", middle_entry + 1U,
             operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow())});

    auto top = function_input(
        "fx_relay_top", "ram", top_entry,
        {make_call("fx_relay_top", top_entry, middle_entry),
         instruction("fx_relay_top", Address{AddressSpaceId{"ram"}, top_entry + 1U},
                     {operation(PcodeOpcode::int_add, storage("unique", top_entry + 0x100U, 8U),
                               {rax, storage("const", 0x18U, 8U)})}),
         instruction("fx_relay_top", Address{AddressSpaceId{"ram"}, top_entry + 2U},
                     {operation(PcodeOpcode::store, std::nullopt,
                               {storage("const", 1U, 8U), storage("unique", top_entry + 0x100U, 8U),
                                storage("const", 0x777U, 8U)},
                               memory_space("ram"))}),
         recode::services::global_dfg::tests::one_operation_instruction(
             "fx_relay_top", "ram", top_entry + 3U,
             operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow())});

    auto user = function_input(
        "fx_relay_user", "ram", user_entry,
        {make_call("fx_relay_user", user_entry, top_entry),
         instruction("fx_relay_user", Address{AddressSpaceId{"ram"}, user_entry + 1U},
                     {operation(PcodeOpcode::int_add, storage("unique", user_entry + 0x100U, 8U),
                               {rax, storage("const", 0x08U, 8U)})}),
         instruction("fx_relay_user", Address{AddressSpaceId{"ram"}, user_entry + 2U},
                     {operation(PcodeOpcode::load, storage("unique", user_entry + 0x108U, 4U),
                               {storage("const", 1U, 8U), storage("unique", user_entry + 0x100U, 8U)},
                               memory_space("ram"))}),
         recode::services::global_dfg::tests::one_operation_instruction(
             "fx_relay_user", "ram", user_entry + 3U,
             operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow())});
    for (auto* function : {&leaf, &middle, &top, &user})
        function->calling_convention_profile = profile;

    const auto leaf_graph = global_dfg->build_function(leaf);
    const auto middle_graph = global_dfg->build_function(middle);
    const auto top_graph = global_dfg->build_function(top);
    const auto user_graph = global_dfg->build_function(user);
    ASSERT_TRUE(leaf_graph) << leaf_graph.error().message;
    ASSERT_TRUE(middle_graph) << middle_graph.error().message;
    ASSERT_TRUE(top_graph) << top_graph.error().message;
    ASSERT_TRUE(user_graph) << user_graph.error().message;
    EXPECT_EQ((*middle_graph)->operations.size(), 2U)
        << "The transit function must contain CALL and RETURN only, without a fake COPY to RAX.";
    EXPECT_EQ((*top_graph)->operations.size(), 4U)
        << "The second relay must use the call-produced RAX directly for its field store.";

    FixtureOracleManifest relay_manifest;
    relay_manifest.case_id = "s1-1-nested-pointer-return-relay";
    relay_manifest.plan_case_id = "S1.1";
    relay_manifest.abi_profile_id = profile.id;
    relay_manifest.pointer_width_bits = 64U;
    relay_manifest.machine_accesses = {
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{leaf.function.key, Address{AddressSpaceId{"ram"}, leaf_entry + 1U}, 0U},
            8U, false, 0x10, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{top.function.key, Address{AddressSpaceId{"ram"}, top_entry + 2U}, 0U},
            8U, true, 0x18, 0U, true, PcodeOpcode::store, AddressSpaceId{"ram"}},
        FixtureExpectedMachineAccess{
            FixtureOperationAnchor{user.function.key, Address{AddressSpaceId{"ram"}, user_entry + 2U}, 0U},
            4U, false, 0x08, 0U, true, PcodeOpcode::load, AddressSpaceId{"ram"}},
    };
    relay_manifest.machine_calls = {
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{middle.function.key, Address{AddressSpaceId{"ram"}, middle_entry}, 0U},
            GlobalDfgCallKind::direct, leaf_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{top.function.key, Address{AddressSpaceId{"ram"}, top_entry}, 0U},
            GlobalDfgCallKind::direct, middle_entry},
        FixtureExpectedMachineCall{
            FixtureOperationAnchor{user.function.key, Address{AddressSpaceId{"ram"}, user_entry}, 0U},
            GlobalDfgCallKind::direct, top_entry},
    };
    const std::vector<FixtureOracleFunctionGraph> relay_machine_graphs{
        {leaf.function.key, *leaf_graph}, {middle.function.key, *middle_graph},
        {top.function.key, *top_graph}, {user.function.key, *user_graph}};
    ASSERT_TRUE(verify_fixture_machine_manifest(relay_manifest, relay_machine_graphs));

    const auto model_result = service->build(*global_dfg, "stress-s1-1-return-relay-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_FALSE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "call_target_residual_unknown";
    })) << "Installed direct target bodies close these three call boundaries at the pinned query revision.";
    EXPECT_GE(model.statistics.call_output_queries, 2U)
        << "The top and user continuations each demand an RAX effect; the nested transit CALL is resolved inside "
           "the top query rather than fabricated as a third local return effect.";

    const auto* leaf_return_value =
        find_graph_value(**leaf_graph, GlobalDfgValueKind::operation_output, rax);
    ASSERT_NE(leaf_return_value, nullptr)
        << "The leaf's only machine return value is the explicit COPY into RAX.";
    const auto middle_to_leaf = std::ranges::find((*middle_graph)->call_boundaries, leaf_entry,
                                                   &GlobalDfgCallBoundary::direct_target);
    const auto top_to_middle = std::ranges::find((*top_graph)->call_boundaries, middle_entry,
                                                  &GlobalDfgCallBoundary::direct_target);
    const auto user_to_top = std::ranges::find((*user_graph)->call_boundaries, top_entry,
                                                &GlobalDfgCallBoundary::direct_target);
    ASSERT_NE(middle_to_leaf, (*middle_graph)->call_boundaries.end());
    ASSERT_NE(top_to_middle, (*top_graph)->call_boundaries.end());
    ASSERT_NE(user_to_top, (*user_graph)->call_boundaries.end());

    // Resolve each real call continuation independently so a report route cannot hide a bad value identity.
    const auto middle_return =
        global_dfg->resolve_call_output(middle_to_leaf->id, GlobalDfgLocation{rax, false, {}});
    const auto top_return = global_dfg->resolve_call_output(top_to_middle->id, GlobalDfgLocation{rax, false, {}});
    const auto user_return = global_dfg->resolve_call_output(user_to_top->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(middle_return);
    ASSERT_TRUE(top_return);
    ASSERT_TRUE(user_return);
    EXPECT_FALSE(middle_return->has_unresolved_remainder) << middle_return->incomplete_reason;
    EXPECT_FALSE(top_return->has_unresolved_remainder) << top_return->incomplete_reason;
    EXPECT_FALSE(user_return->has_unresolved_remainder) << user_return->incomplete_reason;
    const auto returns_leaf_value = [&](const GlobalDfgResolutionAlternative& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function && *alternative.value.function == leaf.function.key &&
               alternative.value.graph_version == (*leaf_graph)->graph_version &&
               alternative.value.value_id == leaf_return_value->id && alternative.value.storage == rax;
    };
    ASSERT_EQ(middle_return->alternatives.size(), 1U);
    ASSERT_EQ(top_return->alternatives.size(), 1U);
    ASSERT_EQ(user_return->alternatives.size(), 1U);
    EXPECT_TRUE(returns_leaf_value(middle_return->alternatives.front()))
        << "The call-only middle function must return the leaf's concrete RAX definition.";
    EXPECT_TRUE(returns_leaf_value(top_return->alternatives.front()))
        << "Top's store must use the value returned by its matching transit call.";
    EXPECT_TRUE(returns_leaf_value(user_return->alternatives.front()))
        << "The final caller must receive the same leaf value through both nested returns.";

    const auto leaf_read = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index < model.functions.size() &&
               model.functions[model.occurrences[field.operation_occurrence].function_index].function ==
                   leaf.function.key &&
               !field.is_write && field.byte_offset == 0x10;
    });
    const auto top_write = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index < model.functions.size() &&
               model.functions[model.occurrences[field.operation_occurrence].function_index].function ==
                   top.function.key &&
               field.is_write && field.byte_offset == 0x18;
    });
    const auto user_read = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index < model.functions.size() &&
               model.functions[model.occurrences[field.operation_occurrence].function_index].function ==
                   user.function.key &&
               !field.is_write && field.byte_offset == 0x08;
    });
    std::ostringstream field_diagnostics;
    for (const auto& field : model.fields) {
        const auto function_index = field.operation_occurrence < model.occurrences.size()
                                        ? model.occurrences[field.operation_occurrence].function_index
                                        : std::numeric_limits<std::uint32_t>::max();
        field_diagnostics << "offset=0x" << std::hex << field.byte_offset << std::dec
                          << ", width=" << field.access_width_bytes << ", write=" << field.is_write
                          << ", owner=" << field.owner_group << ", function_index=" << function_index << '\n';
    }
    for (const auto& frontier : model.frontiers)
        field_diagnostics << "frontier=" << frontier.reason << ": " << frontier.explanation << '\n';
    ASSERT_NE(leaf_read, model.fields.end()) << "The leaf's eight-byte field read must be indexed at +0x10.";
    ASSERT_NE(top_write, model.fields.end()) << "The top relay's write must be indexed at +0x18.\n"
                                             << field_diagnostics.str();
    ASSERT_NE(user_read, model.fields.end()) << "The user read must be indexed at +0x08 after two transit returns.";
    const auto owner_groups_connected = [&](std::uint32_t start, std::uint32_t target) {
        std::set<std::uint32_t> visited{start};
        std::vector<std::uint32_t> pending{start};
        while (!pending.empty()) {
            const auto current = pending.back();
            pending.pop_back();
            if (current == target)
                return true;
            if (current >= model.object_groups.size())
                continue;
            for (const auto related : model.object_groups[current].related_object_groups)
                if (visited.insert(related).second)
                    pending.push_back(related);
        }
        return false;
    };
    EXPECT_TRUE(owner_groups_connected(leaf_read->owner_group, top_write->owner_group))
        << "Context-specific owner views stay separate but must connect through their matched call-return path.";
    EXPECT_TRUE(owner_groups_connected(leaf_read->owner_group, user_read->owner_group))
        << "The user view must remain linked to the leaf object without merging access provenance.";
    EXPECT_EQ(leaf_read->access_width_bytes, 8U);
    EXPECT_EQ(top_write->access_width_bytes, 8U);
    EXPECT_EQ(user_read->access_width_bytes, 4U);
    EXPECT_NE(leaf_read->operation_occurrence, top_write->operation_occurrence);
    EXPECT_NE(top_write->operation_occurrence, user_read->operation_occurrence);

    const auto user_return_effect = find_graph_value(**user_graph, GlobalDfgValueKind::call_effect, rax);
    ASSERT_NE(user_return_effect, nullptr) << "The traversal starts at the user call's real RAX effect.";
    const auto* leaf_rcx_entry = find_graph_value(**leaf_graph, GlobalDfgValueKind::local_entry, rcx);
    ASSERT_NE(leaf_rcx_entry, nullptr) << "The leaf's pointer input is the RCX function-entry value.";
    relay_manifest.fields = {
        FixtureExpectedField{
            FixtureOperationAnchor{leaf.function.key, Address{AddressSpaceId{"ram"}, leaf_entry + 1U}, 0U},
            0x10, 8U, std::nullopt, false, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{top.function.key, Address{AddressSpaceId{"ram"}, top_entry + 2U}, 0U},
            0x18, 8U, std::nullopt, true, SemanticEvidenceStrength::must},
        FixtureExpectedField{
            FixtureOperationAnchor{user.function.key, Address{AddressSpaceId{"ram"}, user_entry + 2U}, 0U},
            0x08, 4U, std::nullopt, false, SemanticEvidenceStrength::must},
    };
    relay_manifest.relations = {
        FixtureExpectedRelation{
            FixtureNodeAnchor{leaf.function.key, SemanticNodeKind::value, leaf_return_value->id},
            FixtureNodeAnchor{user.function.key, SemanticNodeKind::value, user_return_effect->id},
            SemanticRelationKind::same_object, FixtureOracleCertainty::must,
            SemanticEvidenceStrength::may, false, SemanticTransformationKind::call_return},
    };
    verify_fixture_semantic_manifest(relay_manifest, model, relay_machine_graphs);
    const GlobalDfgNodeRef leaf_rax_ref{leaf.function.key, (*leaf_graph)->graph_version,
                                        leaf_return_value->id, false};
    const GlobalDfgNodeRef leaf_rcx_ref{leaf.function.key, (*leaf_graph)->graph_version,
                                        leaf_rcx_entry->id, false};
    const GlobalDfgNodeRef user_effect_ref{user.function.key, (*user_graph)->graph_version,
                                           user_return_effect->id, false};
    const auto backward_value_flow = global_dfg->backward_value_flow(
        GlobalDfgValueFlowOrigin{user.function.key, user_return_effect->id, (*user_graph)->graph_version, {}});
    EXPECT_TRUE(backward_value_flow.incomplete)
        << "The user fixture has no installed caller for its root RCX argument; the route must show that frontier.";
    EXPECT_EQ(backward_value_flow.incomplete_reason, "call_boundary_value_unmaterialized");
    std::ostringstream value_flow_diagnostics;
    for (const auto& transition : backward_value_flow.transitions) {
        if (transition.source)
            value_flow_diagnostics << transition.source->function.entity.value() << "/V"
                                   << transition.source->id;
        else
            value_flow_diagnostics << "external";
        value_flow_diagnostics << " -> " << transition.destination.function.entity.value() << "/V"
                               << transition.destination.id << " ("
                               << recode::core::pcode_opcode_name(transition.operation) << ", calls="
                               << transition.call_chain.size() << ")\n";
    }
    EXPECT_TRUE(std::ranges::any_of(backward_value_flow.transitions, [&](const auto& transition) {
        return transition.source == std::optional<GlobalDfgNodeRef>{leaf_rax_ref} &&
               transition.destination == user_effect_ref && !transition.call_chain.empty();
    })) << "The canonical leaf-to-user return transition must be present; routes:\n"
       << value_flow_diagnostics.str();
    EXPECT_TRUE(std::ranges::any_of(backward_value_flow.transitions, [&](const auto& transition) {
        return transition.source == std::optional<GlobalDfgNodeRef>{leaf_rcx_ref} &&
               transition.destination == leaf_rax_ref && transition.operation == PcodeOpcode::copy;
    })) << "The leaf's local COPY is a canonical RCX-to-RAX value transition; routes:\n"
       << value_flow_diagnostics.str();
    EXPECT_FALSE(std::ranges::any_of(backward_value_flow.transitions, [&](const auto& transition) {
        return transition.source == std::optional<GlobalDfgNodeRef>{leaf_rax_ref} &&
               transition.destination == leaf_rcx_ref && transition.call_chain.size() > 1U;
    })) << "A collapsed return route must not reverse the canonical RCX-to-RAX value relationship; routes:\n"
       << value_flow_diagnostics.str();
    ASSERT_EQ(backward_value_flow.transitions.size(), 3U)
        << "The transparent route is one nested return, one local COPY, and one explicit external-input frontier.";
    EXPECT_EQ(std::ranges::count_if(backward_value_flow.transitions, [](const auto& transition) {
                  return transition.precision == GlobalDfgValueFlowPrecision::unresolved;
              }), 1U);
    EXPECT_TRUE(std::ranges::any_of(backward_value_flow.transitions, [&](const auto& transition) {
        return !transition.source && transition.destination == leaf_rcx_ref &&
               transition.semantics == GlobalDfgValueFlowSemantics::unresolved_dependency;
    })) << "An implicit ABI argument without a persistent caller SSA value remains an explicit frontier.";
    const std::vector<SemanticReportFunction> report_functions{
        {leaf, *leaf_graph,
         "struct fx_RelayThing { unsigned long long id; unsigned int flags; unsigned int padding; "
         "unsigned long long energy; unsigned long long last_tick; };\n"
         "fx_RelayThing *fx_relay_leaf(fx_RelayThing *p) { observe64(read64((addr)p + 0x10)); return p; }"},
        {middle, *middle_graph,
         "fx_RelayThing *fx_relay_middle(fx_RelayThing *p) { return fx_relay_leaf(p); }"},
        {top, *top_graph,
         "fx_RelayThing *fx_relay_top(fx_RelayThing *p) { fx_RelayThing *r = fx_relay_middle(p); "
         "write64((addr)r + 0x18, 0x777); return r; }"},
        {user, *user_graph,
         "void fx_relay_user(fx_RelayThing *p) { fx_RelayThing *q = fx_relay_top(p); "
         "observe32(read32((addr)q + 0x08)); }"}};
    verify_semantic_reports(
        *global_dfg, "S1_1NestedReturnRelayAndFieldFlow",
        "One RCX object is read, returned through two call-only relay functions, written by the top caller, and "
        "read again by the user. The report exposes matched call/return movement and keeps the three field access "
        "provenance sites separate.",
        report_functions, model,
        {"The same candidate object views connect the leaf read at +0x10, top write at +0x18, and user read at +0x08 "
         "through the matched nested RAX returns.",
         "Each access keeps its own context-qualified owner group and distinct operation provenance.",
         "Transit functions have no RAX self-copy; call-output resolution carries their nested callee result."},
        {"The owner is a pointer-based aggregate candidate; source-language class identity remains an interpretation."},
        {"RETURN's control-address operand is not used as a returned object value.",
         "The three access sites are not collapsed into one observation."},
        {GlobalDfgValueFlowOrigin{user.function.key, user_return_effect->id, (*user_graph)->graph_version, {}}},
        {GlobalDfgSliceOrigin{user.function.key, user_return_effect->id, false, (*user_graph)->graph_version}});

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_call_output";
    })) << "Nested RAX return demand must remain visible in the captured Global DFG trace.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.type_constraints";
    })) << "The recovered owner and field observations must pass through the type-constraint stage.";
}

} // namespace recode::services::class_recovery::tests
