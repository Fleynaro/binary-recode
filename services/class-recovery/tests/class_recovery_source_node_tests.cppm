// Module purpose: Verify content-qualified source-node provenance resolves through evicted Global DFG bodies.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.source_node_tests;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.diagnostics;
import recode.core.instruction;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.service.class_recovery;
import recode.service.global_dfg;
import recode.observability.telemetry;
import global_dfg.test_support;

namespace recode::services::class_recovery::source_node_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::DiagnosticCode;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
namespace telemetry = recode::observability::telemetry;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Builds one receiver-relative read whose exact local operation identity can be durably indexed.
/// @param entry Stable code address used by both body revisions.
/// @param profile Explicit ABI facts that identify RCX as this function's receiver input.
/// @param revision Caller-assigned graph body revision.
/// @param field_offset Receiver-relative byte offset encoded by the pointer arithmetic.
/// @return Low-P-code-only graph input with a four-byte field read and a terminal return.
[[nodiscard]] GlobalDfgFunctionInput make_field_reader(
    std::uint64_t entry, const recode::core::AbiCallingConventionProfile& profile,
    std::uint64_t revision, std::uint64_t field_offset) {
    const std::string name{"content_qualified_field_reader"};
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::int_add, storage("unique", entry + 0x100U, 8U),
                     {storage("register", 0x08U, 8U), storage("const", field_offset, 8U)}),
            operation(PcodeOpcode::load, storage("unique", entry + 0x108U, 4U),
                     {storage("const", 1U, 8U), storage("unique", entry + 0x100U, 8U)}, memory_space("ram")),
            operation(PcodeOpcode::copy, storage("register", 0x00U, 4U),
                     {storage("unique", entry + 0x108U, 4U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    input.body_revision = revision;
    input.calling_convention_profile = profile;
    return input;
}

/// Proves source provenance survives model persistence and cold graph-body eviction, then rejects a changed body.
/// @return No value; exact reload, node lookup, changed-content rejection, and span evidence are asserted.
TEST(ClassRecoverySourceNodeTest, ResolvesExactNodeAfterEvictionAndRejectsChangedBody) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x925a00U;
    const auto profile_result = recode::services::global_dfg::tests::microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());

    const auto original_input = make_field_reader(entry, **profile_result, 1U, 0x20U);
    std::string encoded_graph_snapshot;
    {
        // Dropping the producer before loading ensures no builder-owned graph handle warms the test service.
        auto graph_producer = recode::services::global_dfg::make_global_dfg_service();
        const auto built = graph_producer->build_function(original_input);
        ASSERT_TRUE(built) << built.error().message;
        const auto snapshot = graph_producer->save_portable_snapshot();
        ASSERT_TRUE(snapshot) << snapshot.error().message;
        encoded_graph_snapshot = *snapshot;
    }

    recode::core::contracts::GlobalDfgServiceOptions graph_options;
    graph_options.maximum_resident_graph_body_bytes = 0U;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service(std::move(graph_options));
    ASSERT_TRUE(global_dfg->load_portable_snapshot(encoded_graph_snapshot));

    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto model_result = semantic_service->build(*global_dfg, "source-node-eviction-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto field = std::ranges::find_if(model.fields, [](const SemanticFieldObservation& row) {
        return !row.is_write && row.byte_offset == 0x20 && row.access_width_bytes == 4U;
    });
    ASSERT_NE(field, model.fields.end()) << "The fixture must yield exact receiver-relative field evidence.";
    ASSERT_LT(field->operation_occurrence, model.occurrences.size());
    const auto stable_reference = stable_node_reference(model, field->operation_occurrence);
    ASSERT_TRUE(stable_reference) << stable_reference.error().message;
    ASSERT_EQ(stable_reference->kind, SemanticNodeKind::operation);
    std::optional<std::uint32_t> value_occurrence;
    for (std::size_t index = 0U; index < model.occurrences.size(); ++index) {
        const auto occurrence = model.occurrences.view(index);
        if (occurrence.kind == SemanticNodeKind::value) {
            value_occurrence = occurrence.occurrence_index;
            break;
        }
    }
    ASSERT_TRUE(value_occurrence) << "The fixture must include at least one persisted local value identity.";
    const auto stable_value_reference = stable_node_reference(model, *value_occurrence);
    ASSERT_TRUE(stable_value_reference) << stable_value_reference.error().message;
    ASSERT_EQ(stable_value_reference->kind, SemanticNodeKind::value);

    // Decode the model before resolution to prove the durable reference and source manifest are self-contained.
    const auto encoded_model = semantic_service->encode_snapshot(model);
    ASSERT_TRUE(encoded_model) << encoded_model.error().message;
    auto restored_semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto restored_model = restored_semantic_service->decode_snapshot(*encoded_model);
    ASSERT_TRUE(restored_model) << restored_model.error().message;
    EXPECT_EQ((*restored_model)->model_id, model.model_id);

    const auto restored_group = restored_semantic_service->get_group(**restored_model, field->owner_group);
    ASSERT_TRUE(restored_group) << restored_group.error().message;
    EXPECT_EQ(restored_group->fields.total_count, 1U);
    EXPECT_GT(restored_group->type_evidence.total_count, 0U)
        << "The decoded model must retain queryable machine type evidence after source-body eviction.";
    const std::array semantic_tag_seed{SemanticTagSeed{
        "SourceBodyFreeTag", *value_occurrence, std::numeric_limits<std::uint32_t>::max()}};
    const auto tag_overlay = restored_semantic_service->build_tag_overlay(**restored_model, semantic_tag_seed);
    ASSERT_TRUE(tag_overlay) << tag_overlay.error().message;
    EXPECT_TRUE(std::ranges::any_of(tag_overlay->bindings, [&](const SemanticTagBinding& binding) {
        return binding.tag == "SourceBodyFreeTag" && binding.occurrence == *value_occurrence;
    })) << "Tag propagation must be queryable from the detached semantic generation.";

    const auto resolved = restored_semantic_service->resolve_source_node(
        **restored_model, *stable_reference, *global_dfg);
    ASSERT_TRUE(resolved) << resolved.error().message;
    EXPECT_EQ(resolved->function, original_input.function.key);
    EXPECT_EQ(resolved->graph_version, 1U);
    EXPECT_TRUE(resolved->is_operation);
    EXPECT_EQ(resolved->id, stable_reference->local_id);

    const auto resolved_value = restored_semantic_service->resolve_source_node(
        **restored_model, *stable_value_reference, *global_dfg);
    ASSERT_TRUE(resolved_value) << resolved_value.error().message;
    EXPECT_EQ(resolved_value->function, original_input.function.key);
    EXPECT_EQ(resolved_value->graph_version, 1U);
    EXPECT_FALSE(resolved_value->is_operation);
    EXPECT_EQ(resolved_value->id, stable_value_reference->local_id);

    {
        const auto exact_graph = global_dfg->lease_local_graph(resolved->function, resolved->graph_version);
        ASSERT_TRUE(exact_graph) << exact_graph.error().message;
        const auto operation_row = (*exact_graph)->operation_index.find(resolved->id);
        ASSERT_NE(operation_row, (*exact_graph)->operation_index.end());
        ASSERT_LT(operation_row->second, (*exact_graph)->operations.size());
        EXPECT_EQ((*exact_graph)->operations[operation_row->second].low_pcode.opcode, PcodeOpcode::load);
        const auto value_row = (*exact_graph)->value_index.find(resolved_value->id);
        ASSERT_NE(value_row, (*exact_graph)->value_index.end());
        EXPECT_LT(value_row->second, (*exact_graph)->values.size());
    }

    // The old semantic generation stays queryable, while source resolution must fail closed after body replacement.
    const auto replacement_input = make_field_reader(entry, **profile_result, 2U, 0x28U);
    {
        const auto replaced = global_dfg->build_function(replacement_input);
        ASSERT_TRUE(replaced) << replaced.error().message;
        EXPECT_EQ((*replaced)->graph_version, 2U);
    }
    const auto stale_resolution = restored_semantic_service->resolve_source_node(
        **restored_model, *stable_reference, *global_dfg);
    ASSERT_FALSE(stale_resolution);
    EXPECT_EQ(stale_resolution.error().code, DiagnosticCode::conflict);
    EXPECT_TRUE(std::ranges::any_of((*restored_model)->fields, [](const SemanticFieldObservation& row) {
        return !row.is_write && row.byte_offset == 0x20 && row.access_width_bytes == 4U;
    })) << "Changing source content must not mutate an already published semantic generation.";

    const auto captured_spans = spans.spans();
    ASSERT_EQ(std::ranges::count_if(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.resolve_source_node";
    }), 3);
    EXPECT_EQ(std::ranges::count_if(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        if (span.name != "class_recovery.resolve_source_node" || span.outcome != "ok")
            return false;
        return std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
            return attribute.key == "class_recovery.source_node.content_verified" &&
                   std::get_if<bool>(&attribute.value) && *std::get_if<bool>(&attribute.value);
        });
    }), 2) << "Successful operation and value reloads must expose content verification in telemetry.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.resolve_source_node" && span.outcome != "ok";
    })) << "Changed source content must be observable as a failed resolution span.";
}

} // namespace recode::services::class_recovery::source_node_tests
