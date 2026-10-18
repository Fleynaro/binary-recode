// Module purpose: This module isolates memory-epoch invalidation fixtures from the broader stress suite. It checks
// byte-overlap kills, conditional aliases, volatile accesses, and atomic accesses using canonical Low P-code, then
// writes paired semantic and raw Global DFG reports so uncertainty remains directly inspectable.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.memory_epoch_tests;

import std;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.function;
import recode.core.flow;
import recode.core.instruction;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.runtime.telemetry;
import recode.service.class_recovery;
import recode.service.class_recovery.tests;
import recode.service.global_dfg;
import global_dfg.report_generator;
import global_dfg.test_support;

namespace recode::services::class_recovery::memory_epoch_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::FlowInfo;
using recode::core::FlowKind;
using recode::core::FunctionKey;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using recode::services::global_dfg::tests::conditional_flow;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::one_operation_instruction;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;
namespace telemetry = recode::runtime::telemetry;

/// Builds a tag-mutation fixture whose address, byte width, path guard, and access annotations are explicit.
/// @param entry Unique code entry used to qualify function and temporary identities.
/// @param width_bytes Number of bytes written to the discriminator.
/// @param unknown_value True when the STORE value comes from an unconstrained register input.
/// @param offset_bytes Byte offset from the discriminator start; nonzero values use explicit pointer arithmetic.
/// @param volatile_store True when the STORE is externally observable or externally mutable.
/// @param atomic_store True when the STORE is atomic but concurrent ordering is not modeled.
/// @param name Stable function identity used in paired report output.
/// @return Low P-code with a historical tag branch, a mutation, and guarded payload reads before and after it.
[[nodiscard]] recode::core::contracts::GlobalDfgFunctionInput tag_memory_epoch_fixture(
    std::uint64_t entry, std::uint32_t width_bytes, bool unknown_value, std::uint64_t offset_bytes,
    bool volatile_store, bool atomic_store, std::string name) {
    const auto receiver = storage("register", 0x08U, 8U);
    const auto tag_address = storage("unique", entry + 0x100U, 8U);
    const auto initial_tag = storage("unique", entry + 0x108U, 4U);
    const auto initial_condition = storage("unique", entry + 0x10cU, 1U);
    const auto first_payload_address = storage("unique", entry + 0x110U, 8U);
    const auto first_payload = storage("unique", entry + 0x118U, 8U);
    const auto current_tag = storage("unique", entry + 0x120U, 4U);
    const auto current_condition = storage("unique", entry + 0x124U, 1U);
    const auto second_payload_address = storage("unique", entry + 0x128U, 8U);
    const auto second_payload = storage("unique", entry + 0x130U, 8U);
    auto write_address = tag_address;
    std::vector<recode::core::PcodeOp> mutation_operations;
    if (offset_bytes != 0U) {
        // Keep the displacement as Low P-code so overlap queries can verify the exact physical byte interval.
        write_address = storage("unique", entry + 0x138U, 8U);
        mutation_operations.push_back(operation(
            PcodeOpcode::int_add, write_address, {tag_address, storage("const", offset_bytes, 8U)}));
    }
    const auto written_value = unknown_value ? storage("register", 0x50U, width_bytes)
                                             : storage("const", 2U, width_bytes);
    mutation_operations.push_back(operation(
        PcodeOpcode::store, std::nullopt,
        {storage("const", 1U, 8U), write_address, written_value}, memory_space("ram"), volatile_store,
        atomic_store));
    mutation_operations.push_back(operation(
        PcodeOpcode::int_add, first_payload_address, {receiver, storage("const", 0x08U, 8U)}));
    mutation_operations.push_back(operation(
        PcodeOpcode::load, first_payload, {storage("const", 1U, 8U), first_payload_address}, memory_space("ram")));
    mutation_operations.push_back(operation(
        PcodeOpcode::load, current_tag, {storage("const", 1U, 8U), tag_address}, memory_space("ram")));
    mutation_operations.push_back(operation(
        PcodeOpcode::int_equal, current_condition, {current_tag, storage("const", 2U, 4U)}));
    mutation_operations.push_back(operation(
        PcodeOpcode::cbranch, std::nullopt, {storage("const", entry + 6U, 8U), current_condition}));

    return function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, tag_address, {receiver, storage("const", 0U, 8U)}),
            operation(PcodeOpcode::load, initial_tag,
                      {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
            operation(PcodeOpcode::int_equal, initial_condition,
                      {initial_tag, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 3U, 8U), initial_condition}),
        }, conditional_flow("ram", entry + 3U)),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 3U}, std::move(mutation_operations),
                    conditional_flow("ram", entry + 6U)),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 6U}, {
            operation(PcodeOpcode::int_add, second_payload_address,
                      {receiver, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, second_payload,
                      {storage("const", 1U, 8U), second_payload_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
}

/// Returns the two payload reads that must survive an unknown discriminator update.
/// @param model Whole-program semantic model produced from the test's exact Global DFG snapshot.
/// @param function_index Dense manifest index of the fixture function being checked.
/// @param offset Expected owner-relative byte offset of one machine-observed payload read.
/// @return True if a read observation for this fixture and offset remains indexed.
[[nodiscard]] bool retains_payload_read(const ProgramSemanticModel& model, std::uint32_t function_index,
                                        std::int64_t offset) {
    return std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == function_index &&
               field.byte_offset == offset && !field.is_write;
    });
}

/// Verifies unaligned one-, two-, and four-byte writes all invalidate a unique four-byte current discriminator.
/// The report compares physical overlap widths side by side and preserves historical branch and payload evidence.
TEST(ClassRecoveryStress, PartialTagOverlapWidthsKeepCurrentDiscriminatorOpen) {
    telemetry::SpanCaptureScope spans;
    struct OverlapCase final {
        /// Unique code entry for this machine graph.
        std::uint64_t entry{};
        /// Physical width of the partial STORE.
        std::uint32_t width{};
        /// Stable function label shown in the report.
        std::string name;
    };
    const std::vector<OverlapCase> cases{
        {0xA20C00U, 1U, "partial_tag_overlap_1_byte"},
        {0xA20D00U, 2U, "partial_tag_overlap_2_bytes"},
        {0xA20E00U, 4U, "partial_tag_overlap_4_bytes"},
    };
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    std::vector<SemanticReportFunction> report_functions;
    std::vector<FunctionKey> function_keys;

    for (const auto& overlap_case : cases) {
        auto input = tag_memory_epoch_fixture(overlap_case.entry, overlap_case.width, true, 1U, false, false,
                                              overlap_case.name);
        const auto graph_result = global_dfg->build_function(input);
        ASSERT_TRUE(graph_result) << graph_result.error().message;
        const auto graph = *graph_result;
        ASSERT_FALSE(graph->cfg_incomplete);
        const auto store = std::ranges::find_if(graph->memory_accesses, [](const auto& access) {
            return access.is_write;
        });
        ASSERT_NE(store, graph->memory_accesses.end());
        EXPECT_EQ(store->normalized_offset, std::optional<std::int64_t>{1});
        EXPECT_EQ(store->size_bytes, overlap_case.width);

        const auto receiver = storage("register", 0x08U, 8U);
        const auto discriminator = global_dfg->analyze_discriminator(
            GlobalDfgObjectFamilyCandidate{input.function.key, receiver, 8, 0x18, graph->graph_version});
        EXPECT_TRUE(discriminator.incomplete) << overlap_case.name;
        EXPECT_EQ(discriminator.incomplete_reason, "stale_local_discriminator_evidence") << overlap_case.name;
        EXPECT_FALSE(std::ranges::any_of(discriminator.evidence, [](const auto& evidence) {
            return evidence.kind == GlobalDfgDiscriminatorEvidenceKind::exact_reaching_store &&
                   evidence.state_certainty == GlobalDfgProofState::must;
        })) << "A misaligned " << overlap_case.width
            << "-byte write cannot prove the current four-byte discriminator value.";

        const auto payload_access = std::ranges::find_if(graph->memory_accesses, [](const auto& access) {
            return !access.is_write && access.normalized_offset == std::optional<std::int64_t>{8};
        });
        ASSERT_NE(payload_access, graph->memory_accesses.end());
        const auto state = global_dfg->resolve_value_at(
            input.function.key,
            GlobalDfgProgramPoint{payload_access->operation, GlobalDfgPointPosition::before, graph->graph_version},
            GlobalDfgLocation{storage("unique", 0U, 4U), true, AddressSpaceId{"ram"}, receiver, 0});
        ASSERT_TRUE(state) << state.error().message;
        EXPECT_TRUE(state->has_unresolved_remainder);
        EXPECT_TRUE(std::ranges::any_of(state->alternatives, [](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::unknown;
        }));

        const auto source_sketch =
            "struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long a; unsigned long long b; };\n"
            "void " + overlap_case.name + "(MutableTag *p) {\n"
            "    unsigned int observed = p->kind;\n"
            "    if (observed == 1) {\n"
            "        write_unknown(" + std::to_string(overlap_case.width) +
            " bytes, (unsigned char *)&p->kind + 1);\n"
            "        observe64(p->a);\n"
            "        if (p->kind == 2) observe64(p->b);\n"
            "    }\n"
            "}";
        function_keys.push_back(input.function.key);
        report_functions.push_back(SemanticReportFunction{input, graph, source_sketch});
    }

    const auto model_result = semantic_service->build(*global_dfg, "stress-partial-tag-overlap-widths-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_FALSE(model.complete);
    for (const auto& key : function_keys) {
        const auto function = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        ASSERT_NE(function, model.functions.end());
        const auto function_index = static_cast<std::uint32_t>(function - model.functions.begin());
        EXPECT_TRUE(retains_payload_read(model, function_index, 8));
        EXPECT_TRUE(retains_payload_read(model, function_index, 16));
    }
    EXPECT_FALSE(std::ranges::any_of(model.memory_state_facts, [](const SemanticMemoryStateFact& fact) {
        return fact.byte_offset == 0U && fact.complete && fact.strength == SemanticEvidenceStrength::must &&
               std::ranges::any_of(fact.alternatives, [](const auto& alternative) {
                   return alternative.constant_value.has_value();
               });
    })) << "No unaligned partial overlap can publish a unique current discriminator value.";

    verify_semantic_reports(
        *global_dfg, "S3_9PartialTagOverlapWidthsKeepCurrentDiscriminatorOpen",
        "Three independent fixtures write one, two, or four bytes beginning at tag byte +1. Each write overlaps the "
        "four-byte discriminator without covering it exactly, so the previous kind == 1 branch remains historical "
        "context while the current tag state stays unresolved. The payload reads remain ordinary machine evidence.",
        report_functions, model,
        {"The report shows one-, two-, and four-byte STORE widths at the same unaligned +1 discriminator offset.",
         "Each current tag query remains incomplete and has no exact must-reaching STORE."},
        {"The earlier `kind == 1` guard remains attached to its historical route.",
         "The independent +0x08 and +0x10 payload reads remain present in every fixture."},
        {"An unaligned partial overlap is widened into a complete exact four-byte discriminator value.",
         "A partial overwrite removes unrelated payload memory observations."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);
}

/// Verifies volatile and atomic writes remain state barriers while retaining distinct machine annotations and reasons.
/// A constant write is intentionally insufficient to prove a current discriminator when external or concurrent
/// memory changes are outside the sequential resolver model.
TEST(ClassRecoveryStress, VolatileAndAtomicTagStoresKeepCurrentStateOpen) {
    telemetry::SpanCaptureScope spans;
    struct AccessCase final {
        /// Unique machine entry for one annotated operation.
        std::uint64_t entry{};
        /// Function label shown in the paired report.
        std::string name;
        /// Whether the STORE is externally observable and externally mutable.
        bool is_volatile{};
        /// Whether the STORE is atomic with unmodeled concurrent ordering.
        bool is_atomic{};
        /// Incomplete reason returned by the Global DFG resolver.
        std::string reason;
    };
    const std::vector<AccessCase> cases{
        {0xA20F00U, "volatile_tag_store", true, false, "volatile_memory_access"},
        {0xA21000U, "atomic_tag_store", false, true, "atomic_memory_access"},
    };
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    std::vector<SemanticReportFunction> report_functions;
    std::vector<FunctionKey> function_keys;

    for (const auto& access_case : cases) {
        auto input = tag_memory_epoch_fixture(access_case.entry, 4U, false, 0U, access_case.is_volatile,
                                              access_case.is_atomic, access_case.name);
        const auto graph_result = global_dfg->build_function(input);
        ASSERT_TRUE(graph_result) << graph_result.error().message;
        const auto graph = *graph_result;
        const auto store = std::ranges::find_if(graph->memory_accesses, [](const auto& access) {
            return access.is_write;
        });
        ASSERT_NE(store, graph->memory_accesses.end());
        EXPECT_EQ(store->size_bytes, 4U);
        EXPECT_EQ(store->volatile_access, access_case.is_volatile);
        EXPECT_EQ(store->atomic_access, access_case.is_atomic);

        const auto receiver = storage("register", 0x08U, 8U);
        const auto payload_access = std::ranges::find_if(graph->memory_accesses, [](const auto& access) {
            return !access.is_write && access.normalized_offset == std::optional<std::int64_t>{8};
        });
        ASSERT_NE(payload_access, graph->memory_accesses.end());
        const auto state = global_dfg->resolve_value_at(
            input.function.key,
            GlobalDfgProgramPoint{payload_access->operation, GlobalDfgPointPosition::before, graph->graph_version},
            GlobalDfgLocation{storage("unique", 0U, 4U), true, AddressSpaceId{"ram"}, receiver, 0});
        ASSERT_TRUE(state) << state.error().message;
        EXPECT_TRUE(state->has_unresolved_remainder);
        EXPECT_EQ(state->incomplete_reason, access_case.reason);
        EXPECT_TRUE(std::ranges::any_of(spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
            return span.name == "global_dfg.query.resolve_value_at" &&
                   std::ranges::any_of(span.attributes, [&](const telemetry::Field& field) {
                       return field.key == "recode.global_dfg.incomplete_reason" &&
                              std::holds_alternative<std::string>(field.value) &&
                              std::get<std::string>(field.value) == access_case.reason;
                   });
        })) << "The memory query span must expose the reason the state proof stopped.";

        const auto discriminator = global_dfg->analyze_discriminator(
            GlobalDfgObjectFamilyCandidate{input.function.key, receiver, 8, 0x18, graph->graph_version});
        EXPECT_TRUE(discriminator.incomplete);
        EXPECT_EQ(discriminator.incomplete_reason, "stale_local_discriminator_evidence");
        EXPECT_FALSE(std::ranges::any_of(discriminator.evidence, [](const auto& evidence) {
            return evidence.kind == GlobalDfgDiscriminatorEvidenceKind::exact_reaching_store &&
                   evidence.state_certainty == GlobalDfgProofState::must;
        }));

        const auto access_name = access_case.is_atomic ? "atomic" : "volatile";
        const auto source_sketch =
            "struct MutableTag { unsigned int kind; unsigned int pad; unsigned long long payload; };\n"
            "void " + access_case.name + "(MutableTag *p) {\n"
            "    unsigned int observed = p->kind;\n"
            "    if (observed == 1) {\n"
            "        " + access_name + "_store(&p->kind, 2);\n"
            "        observe64(p->payload);\n"
            "        if (p->kind == 2) observe64(p->payload);\n"
            "    }\n"
            "}";
        function_keys.push_back(input.function.key);
        report_functions.push_back(SemanticReportFunction{input, graph, source_sketch});
    }

    const auto model_result = semantic_service->build(*global_dfg, "stress-volatile-atomic-tag-stores-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_FALSE(model.complete);
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "stale_local_discriminator_evidence";
    }));
    for (const auto& key : function_keys) {
        const auto function = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        ASSERT_NE(function, model.functions.end());
        const auto function_index = static_cast<std::uint32_t>(function - model.functions.begin());
        EXPECT_TRUE(retains_payload_read(model, function_index, 8));
    }

    verify_semantic_reports(
        *global_dfg, "S3_9VolatileAndAtomicTagStoresKeepCurrentStateOpen",
        "The volatile and atomic fixtures each store the constant tag value 2 after a historical kind == 1 guard. "
        "Since externally mutable volatile memory and concurrent atomic memory are not modeled as stable sequential "
        "state, a later tag read remains unresolved. The raw graph labels the exact access annotation explicitly.",
        report_functions, model,
        {"The volatile and atomic access attributes remain distinct in the machine graph.",
         "Neither known constant STORE becomes a unique must-current tag across its external-state boundary."},
        {"The earlier branch and payload read remain represented independently of the current-state frontier."},
        {"Volatile or atomic memory is silently treated as an ordinary, stable local value.",
         "The access annotation is dropped while constructing the Global DFG or portable snapshot."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);
}

} // namespace recode::services::class_recovery::memory_epoch_tests
