// Module purpose: This test-only module defines independent machine expectations shared by Program Semantic Model
// integration fixtures. It validates the real ABI and raw memory operations before checking recovered relations,
// fields, and explicit uncertainty, so a report cannot make incorrect analysis look self-consistent.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.fixture_oracle;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.function;
import recode.core.pcode_opcode;

export namespace recode::services::class_recovery::tests::fixture_oracle {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::FunctionKey;

/// Supplies only the immutable machine graph and its owning function identity to a fixture oracle.
/// Keeping report-renderer types out of this value prevents a module cycle and ensures the oracle can be used by
/// integration tests before any explanatory source sketch or report construction exists.
struct FixtureOracleFunctionGraph final {
    /// Function whose local graph is being validated.
    FunctionKey function;
    /// Immutable Low P-code graph built from the fixture's raw machine input.
    std::shared_ptr<const GlobalDfgLocalGraph> graph;
};

/// Names how strongly the independent fixture oracle constrains one semantic result.
enum class FixtureOracleCertainty : std::uint8_t {
    /// Machine facts require the expected relation or observation on every represented route.
    must,
    /// Machine facts permit the relation, but open alternatives prevent a universal guarantee.
    may,
    /// The analyzer must not publish the relation as supported evidence.
    must_not,
};

/// Identifies one exact source Low P-code operation without using source-language names.
struct FixtureOperationAnchor final {
    /// Function graph that owns the machine operation.
    FunctionKey function;
    /// Address of the instruction that emitted this Low P-code operation.
    Address instruction_address;
    /// Original Low P-code ordinal within the instruction.
    std::uint32_t pcode_ordinal{};
};

/// Identifies one exact local graph node for a typed semantic expectation.
struct FixtureNodeAnchor final {
    /// Function graph that owns the local node.
    FunctionKey function;
    /// Node namespace that prevents equal value and operation IDs from aliasing.
    SemanticNodeKind kind{SemanticNodeKind::value};
    /// Stable local identity assigned to the raw machine node by Global DFG.
    GlobalDfgId local_id{};
};

/// States one expected raw memory operation before semantic recovery is evaluated.
struct FixtureExpectedMachineAccess final {
    /// Exact source-operation anchor selected from the canonical Low P-code body.
    FixtureOperationAnchor operation;
    /// Number of bytes read or written by the original operation.
    std::uint32_t width_bytes{};
    /// Whether this operation changes memory contents.
    bool is_write{};
    /// Expected receiver-relative byte offset when raw machine normalization proves one.
    std::optional<std::int64_t> normalized_offset;
    /// ABI pointer argument ordinal used by this exact access when a fixture has multiple pointer roles.
    std::optional<std::uint32_t> pointer_argument_ordinal;
    /// False for accesses rooted in a local object or other non-argument storage rather than an ABI pointer port.
    bool verify_abi_pointer_argument{true};
    /// Optional exact opcode requirement; absent keeps existing access-only manifests source-compatible.
    std::optional<recode::core::PcodeOpcode> opcode;
    /// Optional memory-space requirement when address-space identity is part of the machine precondition.
    std::optional<recode::core::AddressSpaceId> memory_space;
    /// False only when this raw address is intentionally checked through explicit operand identities instead.
    bool verify_normalized_offset{true};
};

/// States one exact raw call boundary whose direct target or transfer kind must be present before analysis.
struct FixtureExpectedMachineCall final {
    /// Exact source-operation anchor in the fixture's Low P-code graph.
    FixtureOperationAnchor operation;
    /// Expected direct, indirect, tail, or unresolved call-boundary classification.
    GlobalDfgCallKind kind{GlobalDfgCallKind::direct};
    /// Exact constant target address when the fixture encodes a direct call.
    std::optional<std::uint64_t> direct_target;
};

/// States one required semantic field observation independently of the generated report.
struct FixtureExpectedField final {
    /// Exact machine operation whose observation must own this field row.
    FixtureOperationAnchor operation;
    /// Signed byte displacement from the candidate object view.
    std::int64_t byte_offset{};
    /// Physical width of the machine memory access, in bytes.
    std::uint32_t width_bytes{};
    /// Optional logical bit range selected from the physical memory access.
    std::optional<SemanticBitRange> logical_bits;
    /// Whether the access writes or reads the represented bytes.
    bool is_write{};
    /// Evidence strength required for this observation to count as a machine-grounded fact.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
};

/// States a positive, uncertain, or prohibited relation between exact machine node anchors.
struct FixtureExpectedRelation final {
    /// Source machine node in the expected directed relation.
    FixtureNodeAnchor source;
    /// Destination machine node in the expected directed relation.
    FixtureNodeAnchor destination;
    /// Relation category checked independently from source-language interpretation.
    SemanticRelationKind kind{SemanticRelationKind::computed_dependency};
    /// Whether this relation must, may, or must not be published by the analyzer.
    FixtureOracleCertainty certainty{FixtureOracleCertainty::must};
    /// Required strength for positive relations; ignored for prohibited relations.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
    /// True when endpoint reversal preserves meaning, as with a symmetric type hypothesis.
    bool symmetric{};
    /// Optional transformation semantics required for a positive relation.
    std::optional<SemanticTransformationKind> transformation;
    /// Optional exact source bit interval required by this relation.
    std::optional<SemanticBitRange> source_bits;
    /// Optional exact destination bit interval required by this relation.
    std::optional<SemanticBitRange> destination_bits;
};

/// States one explicit uncertainty reason that the semantic result must retain.
struct FixtureExpectedFrontier final {
    /// Stable reason code exposed to service clients.
    std::string reason;
    /// Function owning the frontier, or no value for a program-wide frontier.
    std::optional<FunctionKey> function;
};

/// Collects independent raw-machine prerequisites and semantic expectations for one fixture.
struct FixtureOracleManifest final {
    /// Stable scenario identifier shared by the test and generated reports.
    std::string case_id;
    /// Explicit ABI profile installed on the fixture's machine graphs.
    std::string abi_profile_id;
    /// Argument ordinal expected to carry the pointer whose width is recorded below.
    std::uint32_t pointer_argument_ordinal{};
    /// Pointer width derived from the installed integer/pointer argument slot.
    std::uint32_t pointer_width_bits{};
    /// Raw memory operations that must be present before semantic facts are checked.
    std::vector<FixtureExpectedMachineAccess> machine_accesses;
    /// Raw call boundaries that must be present before contextual semantic relations are checked.
    std::vector<FixtureExpectedMachineCall> machine_calls;
    /// Field observations required from the whole-program semantic model.
    std::vector<FixtureExpectedField> fields;
    /// Positive, uncertain, and negative relation expectations.
    std::vector<FixtureExpectedRelation> relations;
    /// Unresolved dependencies that must remain explicit in the model.
    std::vector<FixtureExpectedFrontier> frontiers;
};

/// Resolves one fixture-local node identity into a durable model occurrence.
/// @param model Immutable semantic model that owns the occurrence table.
/// @param anchor Exact function, node kind, and local identity from the raw Global DFG graph.
/// @return Dense occurrence index when the machine node is indexed; otherwise no value.
[[nodiscard]] std::optional<std::uint32_t> fixture_occurrence(
    const ProgramSemanticModel& model, const FixtureNodeAnchor& anchor) {
    const auto function = std::ranges::find(model.functions, anchor.function, &SemanticFunctionManifest::function);
    if (function == model.functions.end())
        return std::nullopt;
    const auto function_index = static_cast<std::uint32_t>(function - model.functions.begin());
    const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& candidate) {
        return candidate.function_index == function_index && candidate.kind == anchor.kind &&
               candidate.local_id == anchor.local_id;
    });
    if (occurrence == model.occurrences.end())
        return std::nullopt;
    return static_cast<std::uint32_t>(occurrence - model.occurrences.begin());
}

/// Validates the fixture's ABI, exact raw memory accesses, and call boundaries before semantic expectations are interpreted.
/// @param manifest Independent typed expectations for this scenario.
/// @param functions Machine graphs built solely from Low P-code, CFG facts, and declared ABI profiles.
/// @return GoogleTest success only when every raw prerequisite is present; callers must assert this result before
///         constructing or checking the semantic model so a failed machine oracle cannot be silently bypassed.
[[nodiscard]] ::testing::AssertionResult verify_fixture_machine_manifest(
    const FixtureOracleManifest& manifest, std::span<const FixtureOracleFunctionGraph> functions) {
    if (manifest.case_id.empty())
        return ::testing::AssertionFailure() << "Fixture machine manifest needs a stable case identifier.";
    if (manifest.abi_profile_id.empty())
        return ::testing::AssertionFailure() << "Fixture machine manifest needs an explicit ABI profile ID.";
    if (manifest.pointer_width_bits == 0U)
        return ::testing::AssertionFailure() << "Fixture machine manifest needs a nonzero pointer width.";
    if (manifest.machine_accesses.empty() && manifest.machine_calls.empty())
        return ::testing::AssertionFailure() << "Fixture machine manifest needs at least one independent raw access or call.";
    for (const auto& expected : manifest.machine_accesses) {
        const auto function = std::ranges::find_if(functions, [&](const FixtureOracleFunctionGraph& candidate) {
            return candidate.function == expected.operation.function;
        });
        if (function == functions.end())
            return ::testing::AssertionFailure() << "Machine manifest names an absent function graph.";
        if (function->graph == nullptr)
            return ::testing::AssertionFailure() << "Machine manifest function has no raw Global DFG graph.";
        if (!function->graph->calling_convention_profile)
            return ::testing::AssertionFailure() << "The machine precondition requires an explicit ABI profile.";
        if (function->graph->calling_convention_profile->id != manifest.abi_profile_id)
            return ::testing::AssertionFailure() << "Raw graph ABI profile "
                                                 << function->graph->calling_convention_profile->id
                                                 << " differs from expected " << manifest.abi_profile_id << ".";
        // Stack-local or absolute-memory observations still need raw validation but have no argument ordinal to assert.
        if (expected.verify_abi_pointer_argument) {
            const auto argument_ordinal = expected.pointer_argument_ordinal.value_or(
                manifest.pointer_argument_ordinal);
            const auto pointer_slot = std::ranges::find_if(
                function->graph->calling_convention_profile->argument_register_slots,
                [&](const recode::core::AbiRegisterSlot& slot) {
                    return slot.ordinal == argument_ordinal &&
                           slot.value_class == recode::core::AbiValueClass::integer_or_pointer;
                });
            if (pointer_slot == function->graph->calling_convention_profile->argument_register_slots.end())
                return ::testing::AssertionFailure() << "ABI pointer argument ordinal " << argument_ordinal
                                                     << " is absent from the declared profile.";
            if (pointer_slot->storage.size * 8U != manifest.pointer_width_bits)
                return ::testing::AssertionFailure() << "ABI pointer argument ordinal " << argument_ordinal
                                                     << " has " << pointer_slot->storage.size * 8U
                                                     << " bits; expected " << manifest.pointer_width_bits << ".";
        }

        const auto operation = std::ranges::find_if(function->graph->operations, [&](const auto& candidate) {
            return candidate.instruction_address == expected.operation.instruction_address &&
                   candidate.pcode_ordinal == expected.operation.pcode_ordinal;
        });
        if (operation == function->graph->operations.end())
            return ::testing::AssertionFailure()
                   << "The expected source operation is absent from the actual Low P-code graph.";
        if (expected.opcode && operation->low_pcode.opcode != *expected.opcode)
            return ::testing::AssertionFailure() << "Raw Low P-code opcode does not match the machine oracle.";
        if (!operation->memory_access)
            return ::testing::AssertionFailure()
                   << "The expected source operation must retain a raw memory-access record.";
        const auto access = std::ranges::find(function->graph->memory_accesses, *operation->memory_access,
                                             &GlobalDfgMemoryAccess::id);
        if (access == function->graph->memory_accesses.end())
            return ::testing::AssertionFailure() << "The raw memory-access ID is absent from its owning graph.";
        if (access->size_bytes != expected.width_bytes)
            return ::testing::AssertionFailure() << "Raw access width is " << access->size_bytes
                                                 << " bytes; expected " << expected.width_bytes << ".";
        if (access->is_write != expected.is_write)
            return ::testing::AssertionFailure() << "Raw access write flag does not match the machine oracle.";
        if (expected.memory_space && access->memory_space != expected.memory_space)
            return ::testing::AssertionFailure() << "Raw access memory space does not match the machine oracle.";
        if (expected.verify_normalized_offset && access->normalized_offset != expected.normalized_offset)
            return ::testing::AssertionFailure()
                   << "Raw receiver-relative offset does not match the machine oracle (expected "
                   << (expected.normalized_offset ? std::to_string(*expected.normalized_offset) : "unresolved")
                   << ", observed "
                   << (access->normalized_offset ? std::to_string(*access->normalized_offset) : "unresolved")
                   << ").";
    }
    for (const auto& expected : manifest.machine_calls) {
        const auto function = std::ranges::find_if(functions, [&](const FixtureOracleFunctionGraph& candidate) {
            return candidate.function == expected.operation.function;
        });
        if (function == functions.end())
            return ::testing::AssertionFailure() << "Call manifest names an absent function graph.";
        if (function->graph == nullptr)
            return ::testing::AssertionFailure() << "Call manifest function has no raw Global DFG graph.";
        if (!function->graph->calling_convention_profile)
            return ::testing::AssertionFailure() << "The raw call precondition requires an explicit ABI profile.";
        if (function->graph->calling_convention_profile->id != manifest.abi_profile_id)
            return ::testing::AssertionFailure() << "Raw call graph ABI profile differs from the fixture manifest.";
        const auto pointer_slot = std::ranges::find_if(
            function->graph->calling_convention_profile->argument_register_slots,
            [&](const recode::core::AbiRegisterSlot& slot) {
                return slot.ordinal == manifest.pointer_argument_ordinal &&
                       slot.value_class == recode::core::AbiValueClass::integer_or_pointer;
            });
        if (pointer_slot == function->graph->calling_convention_profile->argument_register_slots.end())
            return ::testing::AssertionFailure() << "The raw call ABI profile lacks the expected pointer argument.";
        if (pointer_slot->storage.size * 8U != manifest.pointer_width_bits)
            return ::testing::AssertionFailure() << "The raw call ABI pointer width differs from the fixture manifest.";
        const auto operation = std::ranges::find_if(function->graph->operations, [&](const auto& candidate) {
            return candidate.instruction_address == expected.operation.instruction_address &&
                   candidate.pcode_ordinal == expected.operation.pcode_ordinal;
        });
        if (operation == function->graph->operations.end())
            return ::testing::AssertionFailure() << "The expected Low P-code call operation is absent.";
        if (operation->low_pcode.opcode != recode::core::PcodeOpcode::call &&
            operation->low_pcode.opcode != recode::core::PcodeOpcode::call_ind)
            return ::testing::AssertionFailure() << "The expected source operation is not a Low P-code call.";
        const auto boundary = std::ranges::find(function->graph->call_boundaries, operation->id,
                                                 &GlobalDfgCallBoundary::operation);
        if (boundary == function->graph->call_boundaries.end())
            return ::testing::AssertionFailure() << "The raw Low P-code call has no retained call boundary.";
        if (boundary->kind != expected.kind)
            return ::testing::AssertionFailure() << "Raw call-boundary kind differs from the fixture manifest.";
        if (expected.direct_target && boundary->direct_target != expected.direct_target)
            return ::testing::AssertionFailure() << "Raw direct-call target differs from the fixture manifest.";
    }
    return ::testing::AssertionSuccess();
}

/// Checks required and forbidden semantic facts against exact operations and value/operation anchors.
/// @param manifest Independent typed expectations for the fixture.
/// @param model Whole-program semantic index produced from the fixture's machine graphs.
/// @param functions Raw machine inputs and immutable local graphs used to resolve operation anchors.
/// @return No value; GoogleTest assertions report missing facts without rewriting the oracle.
void verify_fixture_semantic_manifest(
    const FixtureOracleManifest& manifest, const ProgramSemanticModel& model,
    std::span<const FixtureOracleFunctionGraph> functions) {
    for (const auto& expected : manifest.fields) {
        const auto fixture_function = std::ranges::find_if(functions, [&](const FixtureOracleFunctionGraph& candidate) {
            return candidate.function == expected.operation.function;
        });
        ASSERT_NE(fixture_function, functions.end());
        const auto source_operation = std::ranges::find_if(
            fixture_function->graph->operations, [&](const GlobalDfgOperation& candidate) {
                return candidate.instruction_address == expected.operation.instruction_address &&
                       candidate.pcode_ordinal == expected.operation.pcode_ordinal;
            });
        ASSERT_NE(source_operation, fixture_function->graph->operations.end());
        const auto occurrence = fixture_occurrence(
            model, FixtureNodeAnchor{expected.operation.function, SemanticNodeKind::operation, source_operation->id});
        ASSERT_TRUE(occurrence) << "The expected source operation was not indexed as a durable occurrence.";
        const auto field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& candidate) {
            if (candidate.byte_offset != expected.byte_offset ||
                candidate.access_width_bytes != expected.width_bytes ||
                candidate.logical_bits != expected.logical_bits || candidate.is_write != expected.is_write ||
                candidate.strength != expected.strength)
                return false;
            return candidate.operation_occurrence == *occurrence;
        });
        ASSERT_NE(field, model.fields.end()) << "The expected logical field observation was not indexed.";
    }
    for (const auto& expected : manifest.relations) {
        const auto source = fixture_occurrence(model, expected.source);
        const auto destination = fixture_occurrence(model, expected.destination);
        ASSERT_TRUE(source) << "A relation source anchor was not indexed.";
        ASSERT_TRUE(destination) << "A relation destination anchor was not indexed.";
        const auto relation = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& candidate) {
            const bool endpoints_match = candidate.source_occurrence == *source &&
                                         candidate.destination_occurrence == *destination;
            const bool reverse_match = expected.symmetric && candidate.source_occurrence == *destination &&
                                      candidate.destination_occurrence == *source;
            return candidate.kind == expected.kind && (endpoints_match || reverse_match) &&
                   (!expected.source_bits || candidate.source_bits == expected.source_bits) &&
                   (!expected.destination_bits || candidate.destination_bits == expected.destination_bits) &&
                   (expected.certainty == FixtureOracleCertainty::must_not ||
                    (candidate.strength == expected.strength &&
                     (!expected.transformation || candidate.transformation == *expected.transformation)));
        });
        if (expected.certainty == FixtureOracleCertainty::must) {
            EXPECT_NE(relation, model.relations.end()) << "A required relation was not published.";
        } else if (expected.certainty == FixtureOracleCertainty::may) {
            EXPECT_TRUE(relation != model.relations.end() || std::ranges::any_of(
                model.frontiers, [&](const SemanticFrontier& frontier) {
                    return frontier.occurrence == source || frontier.occurrence == destination;
                })) << "An unresolved MAY relation needs either a represented edge or an explicit frontier.";
        } else {
            EXPECT_EQ(relation, model.relations.end()) << "A prohibited relation was inferred from insufficient evidence.";
        }
    }
    for (const auto& expected : manifest.frontiers) {
        EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const SemanticFrontier& candidate) {
            if (candidate.reason != expected.reason)
                return false;
            if (!expected.function || !candidate.occurrence || *candidate.occurrence >= model.occurrences.size())
                return !expected.function;
            const auto& occurrence = model.occurrences[*candidate.occurrence];
            return occurrence.function_index < model.functions.size() &&
                   model.functions[occurrence.function_index].function == *expected.function;
        })) << "A required incompleteness reason was not retained.";
    }
}

} // namespace recode::services::class_recovery::tests::fixture_oracle
