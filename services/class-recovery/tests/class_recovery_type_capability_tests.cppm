// Module purpose: This integration suite verifies that pointee read/write requirements are inferred from Low P-code
// dereferences and propagated backward across real ABI call bindings without merging different invocation contexts.
// Its report oracle explains the fixture, while only the three machine-built function graphs enter analysis.
module;

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

export module recode.service.class_recovery.type_capability_tests;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.flow;
import recode.core.instruction;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.observability.telemetry;
import recode.service.class_recovery;
import recode.service.class_recovery.tests;
import recode.service.class_recovery.type_constraints;
import recode.service.global_dfg;
import global_dfg.test_support;

namespace recode::services::class_recovery::type_capability_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::FlowInfo;
using recode::core::FlowKind;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
namespace telemetry = recode::observability::telemetry;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::conditional_flow;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::microsoft_x64_test_profile;
using recode::services::global_dfg::tests::one_operation_instruction;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Propagates pointee reads and writes from separate helper functions to one shared caller value.
/// The fixture uses only ABI register state and memory operations; matching contextual evidence proves that access
/// capabilities cross address arithmetic and call boundaries without leaking from one call to the other.
TEST(ClassRecoveryTypeCapabilityIntegration, PropagatesReadAndWriteRequirementsThroughMatchedCalls) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    constexpr std::uint64_t reader_entry = 0x846100U;
    constexpr std::uint64_t writer_entry = 0x846200U;
    constexpr std::uint64_t caller_entry = 0x846000U;
    constexpr std::uint64_t object_address = 0x910000U;
    const std::string reader_name{"read_record_value"};
    const std::string writer_name{"write_record_value"};
    const std::string caller_name{"use_record_capabilities"};
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rdx = storage("register", 0x10U, 8U);
    const auto reader_address = storage("unique", reader_entry + 0x100U, 8U);
    const auto reader_value = storage("unique", reader_entry + 0x108U, 8U);
    const auto writer_address = storage("unique", writer_entry + 0x100U, 8U);

    // The read helper's only memory effect is an eight-byte LOAD through its receiver pointer.
    auto reader = function_input(reader_name, "ram", reader_entry, {
        one_operation_instruction(reader_name, "ram", reader_entry,
            operation(PcodeOpcode::int_add, reader_address, {rcx, storage("const", 0x08U, 8U)})),
        one_operation_instruction(reader_name, "ram", reader_entry + 1U,
            operation(PcodeOpcode::load, reader_value,
                      {storage("const", 1U, 8U), reader_address},
                      recode::services::global_dfg::tests::memory_space("ram"))),
        one_operation_instruction(reader_name, "ram", reader_entry + 2U,
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {reader_value})),
        one_operation_instruction(reader_name, "ram", reader_entry + 3U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });

    // The write helper consumes a second ABI parameter and stores it to the same field offset.
    auto writer = function_input(writer_name, "ram", writer_entry, {
        one_operation_instruction(writer_name, "ram", writer_entry,
            operation(PcodeOpcode::int_add, writer_address, {rcx, storage("const", 0x08U, 8U)})),
        one_operation_instruction(writer_name, "ram", writer_entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), writer_address, storage("register", 0x10U, 8U)},
                      recode::services::global_dfg::tests::memory_space("ram"))),
        one_operation_instruction(writer_name, "ram", writer_entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });

    const auto object_pointer = storage("unique", caller_entry + 0x100U, 8U);
    const auto caller_target_reader = storage("const", reader_entry, 8U);
    const auto caller_target_writer = storage("const", writer_entry, 8U);
    auto caller = function_input(caller_name, "ram", caller_entry, {
        one_operation_instruction(caller_name, "ram", caller_entry,
            operation(PcodeOpcode::copy, object_pointer, {storage("const", object_address, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 1U,
            operation(PcodeOpcode::copy, rcx, {object_pointer})),
        one_operation_instruction(caller_name, "ram", caller_entry + 2U,
            operation(PcodeOpcode::call, std::nullopt, {caller_target_reader})),
        one_operation_instruction(caller_name, "ram", caller_entry + 3U,
            operation(PcodeOpcode::copy, rcx, {object_pointer})),
        one_operation_instruction(caller_name, "ram", caller_entry + 4U,
            operation(PcodeOpcode::copy, rdx, {storage("const", 0x2aU, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 5U,
            operation(PcodeOpcode::call, std::nullopt, {caller_target_writer})),
        one_operation_instruction(caller_name, "ram", caller_entry + 6U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    reader.calling_convention_profile = profile;
    writer.calling_convention_profile = profile;
    caller.calling_convention_profile = profile;

    const auto reader_graph = global_dfg->build_function(reader);
    ASSERT_TRUE(reader_graph) << reader_graph.error().message;
    const auto writer_graph = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph) << writer_graph.error().message;
    const auto caller_graph = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;
    const auto model_result = service->build(
        *global_dfg, "pointee-read-write-capabilities-v1",
        recode::services::class_recovery::tests::schema_migration_uncapped_build_policy());
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    /// Resolves one storage value to its durable model occurrence without depending on graph-local ID order.
    /// @param function Function input that owns the local graph value.
    /// @param graph Immutable graph whose SSA values are being inspected.
    /// @param kind Exact value category, such as local entry or operation output.
    /// @param location Register or unique storage identity expected on that value.
    /// @return Dense occurrence handle when the value is indexed, or no value when the fixture is malformed.
    const auto occurrence_for = [&](const auto& function, const GlobalDfgLocalGraph& graph,
                                    GlobalDfgValueKind kind, const StorageLocation& location)
        -> std::optional<std::uint32_t> {
        const auto value = std::ranges::find_if(graph.values, [&](const GlobalDfgValue& candidate) {
            return candidate.kind == kind && candidate.storage == location;
        });
        if (value == graph.values.end())
            return std::nullopt;
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const auto& candidate) {
            return candidate.function_index < model.functions.size() &&
                   model.functions[candidate.function_index].function == function.function.key &&
                   candidate.kind == SemanticNodeKind::value && candidate.local_id == value->id;
        });
        return occurrence == model.occurrences.end()
            ? std::nullopt
            : std::optional<std::uint32_t>{static_cast<std::uint32_t>(occurrence - model.occurrences.begin())};
    };

    const auto reader_formal = occurrence_for(reader, **reader_graph, GlobalDfgValueKind::local_entry, rcx);
    const auto writer_formal = occurrence_for(writer, **writer_graph, GlobalDfgValueKind::local_entry, rcx);
    const auto reader_effect_address = occurrence_for(
        reader, **reader_graph, GlobalDfgValueKind::operation_output, reader_address);
    const auto writer_effect_address = occurrence_for(
        writer, **writer_graph, GlobalDfgValueKind::operation_output, writer_address);
    const auto reader_actual = occurrence_for(caller, **caller_graph, GlobalDfgValueKind::operation_output, rcx);
    const auto writer_actual = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        if (relation.kind != SemanticRelationKind::call_argument ||
            !reader_formal || relation.destination_occurrence == *reader_formal ||
            relation.destination_occurrence >= model.occurrences.size() ||
            relation.source_occurrence >= model.occurrences.size())
            return false;
        const auto destination_function = model.occurrences[relation.destination_occurrence].function_index;
        const auto source_function = model.occurrences[relation.source_occurrence].function_index;
        return destination_function < model.functions.size() && source_function < model.functions.size() &&
               model.functions[destination_function].function == writer.function.key &&
               model.functions[source_function].function == caller.function.key;
    });
    ASSERT_TRUE(reader_formal);
    ASSERT_TRUE(writer_formal);
    ASSERT_TRUE(reader_effect_address);
    ASSERT_TRUE(writer_effect_address);
    ASSERT_TRUE(reader_actual);
    ASSERT_NE(writer_actual, model.relations.end());
    const auto reader_call_context = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.destination_occurrence == *reader_formal && relation.source_occurrence == *reader_actual;
    });
    ASSERT_NE(reader_call_context, model.relations.end());
    const auto writer_actual_occurrence = writer_actual->source_occurrence;
    const auto writer_call_context = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.destination_occurrence == *writer_formal &&
               relation.source_occurrence == writer_actual_occurrence;
    });
    ASSERT_NE(writer_call_context, model.relations.end());
    ASSERT_NE(reader_call_context->context_id, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(writer_call_context->context_id, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(reader_call_context->context_id, writer_call_context->context_id);

    /// Checks one context-qualified pointer effect without treating absence as proof of immutability.
    /// @param occurrence Pointer value expected to carry the inferred capability.
    /// @param context Exact callsite context whose effect must remain isolated.
    /// @param capability Pointee read or write operation being verified.
    /// @return True when a data-pointer upper requirement with that capability is present.
    const auto has_capability = [&](std::uint32_t occurrence, std::uint32_t context,
                                    SemanticPointerAccessCapability capability) {
        return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == occurrence && evidence.kind == SemanticTypeKind::data_pointer &&
                   evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
                   evidence.pointer_capability == capability && evidence.context_id == context;
        });
    };
    /// Checks whether a direct memory-effect seed reached its formal without changing the local evidence context.
    /// @param effect_address Occurrence that supplies the address operand to LOAD or STORE.
    /// @param formal Pointer formal whose interpretation must satisfy the effect.
    /// @param capability Read or write requirement emitted by the memory operation.
    /// @return True when seed and formal evidence share at least one exact semantic context.
    const auto has_local_capability_flow = [&](std::uint32_t effect_address, std::uint32_t formal,
                                               SemanticPointerAccessCapability capability) {
        return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& seed) {
            if (seed.subject_occurrence != effect_address || seed.pointer_capability != capability ||
                seed.bound_kind != SemanticTypeBoundKind::upper_requirement)
                return false;
            return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& propagated) {
                return propagated.subject_occurrence == formal && propagated.pointer_capability == capability &&
                       propagated.bound_kind == SemanticTypeBoundKind::upper_requirement &&
                       propagated.context_id == seed.context_id;
            });
        });
    };
    /// Formats compact occurrence coordinates when a fixture's expected SSA endpoint does not receive a fact.
    /// @return Function-index/local-ID/context tuples for every inferred pointee-access capability.
    const auto capability_diagnostics = [&] {
        std::string result;
        for (const auto& evidence : model.type_evidence) {
            if (evidence.pointer_capability == SemanticPointerAccessCapability::none ||
                evidence.subject_occurrence >= model.occurrences.size())
                continue;
            const auto& occurrence = model.occurrences[evidence.subject_occurrence];
            result += " [occ=" + std::to_string(evidence.subject_occurrence) + ",f=" +
                      std::to_string(occurrence.function_index) + ",local=" + std::to_string(occurrence.local_id) +
                      ",context=" + std::to_string(evidence.context_id) + ",cap=" +
                      std::to_string(std::to_underlying(evidence.pointer_capability)) + "]";
        }
        return result;
    };
    EXPECT_TRUE(has_local_capability_flow(*reader_effect_address, *reader_formal,
                                          SemanticPointerAccessCapability::read_pointee))
        << "Reader formal missing capability." << capability_diagnostics();
    EXPECT_TRUE(has_local_capability_flow(*writer_effect_address, *writer_formal,
                                          SemanticPointerAccessCapability::write_pointee))
        << "Writer formal missing capability." << capability_diagnostics();
    EXPECT_TRUE(has_capability(*reader_actual, reader_call_context->context_id,
                               SemanticPointerAccessCapability::read_pointee))
        << "The LOAD's read requirement must flow backward to the matching caller actual.";
    EXPECT_TRUE(has_capability(writer_actual_occurrence, writer_call_context->context_id,
                               SemanticPointerAccessCapability::write_pointee))
        << "The STORE's write requirement must flow backward to the matching caller actual.";
    EXPECT_FALSE(has_capability(*reader_actual, reader_call_context->context_id,
                                SemanticPointerAccessCapability::write_pointee))
        << "The sibling writer call cannot donate a write requirement to the reader invocation.";
    EXPECT_FALSE(has_capability(writer_actual_occurrence, writer_call_context->context_id,
                                SemanticPointerAccessCapability::read_pointee))
        << "The sibling reader call cannot donate a read requirement to the writer invocation.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.type_constraints" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.pointer_read_pointee_requirement_state_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) > 0;
               }) &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.pointer_write_pointee_requirement_state_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) > 0;
               });
    })) << "The pointer pass reports bounded read and write capability propagation counts.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Propagated pointer pointee-access requirements";
    })) << "Capability propagation emits one aggregate lifecycle record without pointer payloads.";

    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":57"), std::string::npos);
    const auto restored = service->decode_snapshot(*encoded);
    ASSERT_TRUE(restored) << restored.error().message;
    EXPECT_TRUE(std::ranges::any_of((*restored)->type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.pointer_capability == SemanticPointerAccessCapability::read_pointee;
    }));
    EXPECT_TRUE(std::ranges::any_of((*restored)->type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.pointer_capability == SemanticPointerAccessCapability::write_pointee;
    }));
    // Exercise the schema-v30 pointer-capability migration on a local arithmetic-only model. The primary fixture
    // intentionally creates newer interprocedural and memory-state rows, which legacy schemas must reject rather
    // than silently discard.
    auto legacy_global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto legacy_class_recovery = recode::services::class_recovery::make_class_recovery_service();
    constexpr std::uint64_t legacy_entry = 0x846300U;
    const std::string legacy_name{"schema_v30_scalar_migration"};
    const auto legacy_value = storage("unique", legacy_entry + 0x100U, 8U);
    auto legacy_scalar = function_input(legacy_name, "ram", legacy_entry, {
        one_operation_instruction(legacy_name, "ram", legacy_entry,
            operation(PcodeOpcode::int_add, legacy_value,
                      {storage("register", 0x10U, 8U), storage("const", 1U, 8U)})),
        one_operation_instruction(legacy_name, "ram", legacy_entry + 1U,
            operation(PcodeOpcode::copy, storage("register", 0U, 8U), {legacy_value})),
        one_operation_instruction(legacy_name, "ram", legacy_entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    const auto legacy_graph = legacy_global_dfg->build_function(legacy_scalar);
    ASSERT_TRUE(legacy_graph) << legacy_graph.error().message;
    const auto legacy_model = legacy_class_recovery->build(
        *legacy_global_dfg, "schema-v30-pointer-capability-v1",
        recode::services::class_recovery::tests::schema_migration_uncapped_build_policy());
    ASSERT_TRUE(legacy_model) << legacy_model.error().message;
    EXPECT_TRUE((**legacy_model).memory_state_facts.empty());
    const auto legacy_encoded = legacy_class_recovery->encode_snapshot(**legacy_model);
    ASSERT_TRUE(legacy_encoded) << legacy_encoded.error().message;
    auto legacy_capability_document = nlohmann::json::parse(*legacy_encoded, nullptr, false);
    ASSERT_TRUE(legacy_capability_document.is_object());
    ASSERT_TRUE(legacy_capability_document.contains("type_evidence"));
    ASSERT_TRUE(legacy_capability_document["type_evidence"].is_array());
    ASSERT_FALSE(legacy_capability_document["type_evidence"].empty());
    auto legacy_capability_evidence = legacy_capability_document["type_evidence"].front();
    legacy_capability_evidence["kind"] = std::to_underlying(SemanticTypeKind::data_pointer);
    legacy_capability_evidence["bound"] = std::to_underlying(SemanticTypeBoundKind::upper_requirement);
    legacy_capability_evidence["pointer_capability"] =
        std::to_underlying(SemanticPointerAccessCapability::read_pointee);
    legacy_capability_document["type_evidence"].push_back(std::move(legacy_capability_evidence));
    const auto schema_v30 = recode::services::class_recovery::tests::schema_v30_snapshot_from_v31(
        legacy_capability_document.dump());
    ASSERT_TRUE(schema_v30) << "The isolated local-only pointer-access fixture must remain representable by the "
                              "schema-v30 migration path; current composed contexts="
                            << std::ranges::count_if((**legacy_model).contexts, [](const auto& context) {
                                   return !context.conjunctive_contexts.empty();
                               })
                            << ", implicit entry ports=" << (**legacy_model).implicit_entry_ports.size()
                            << ", implicit entry address spaces="
                            << (**legacy_model).implicit_entry_port_address_spaces.size();
    const auto restored_v30 = legacy_class_recovery->decode_snapshot(*schema_v30);
    ASSERT_TRUE(restored_v30) << restored_v30.error().message;
    EXPECT_TRUE(std::ranges::any_of((*restored_v30)->type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.bound_kind == SemanticTypeBoundKind::lower_alternative;
    })) << "Schema v30 must retain directional lower alternatives introduced before pointer capabilities.";
    EXPECT_TRUE(std::ranges::any_of((*restored_v30)->type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.bound_kind == SemanticTypeBoundKind::upper_requirement;
    })) << "Schema v30 must retain directional upper requirements introduced before pointer capabilities.";
    EXPECT_TRUE(std::ranges::all_of((*restored_v30)->type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.pointer_capability == SemanticPointerAccessCapability::none;
    })) << "Schema v30 predates pointee capability metadata and must not invent it during migration.";

    const std::vector<SemanticReportFunction> report_functions{
        {reader, *reader_graph,
         "uint64_t read_record_value(const Record *p) {\n"
         "    return p->field_0x08;\n"
         "}"},
        {writer, *writer_graph,
         "void write_record_value(Record *p, uint64_t value) {\n"
         "    p->field_0x08 = value;\n"
         "}"},
        {caller, *caller_graph,
         "void use_record_capabilities(Record *p) {\n"
         "    read_record_value(p);\n"
         "    write_record_value(p, 0x2a);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "PointeeReadWriteCapabilitiesAcrossMatchedCalls",
        "One caller passes the same pointer through a read-only helper and a write helper. Each memory requirement "
        "must travel backward to its matched call actual while retaining a distinct invocation context.",
        report_functions, model,
        {"The LOAD in read_record_value produces a read-pointee upper requirement on its RCX formal.",
         "The STORE in write_record_value produces a write-pointee upper requirement on its RCX formal.",
         "Both requirements flow back through their own call-argument bindings to the shared caller pointer."},
        {"The shared caller value is read in one call context and written in another."},
        {"A read requirement is not copied into the writer call context, and a write requirement is not copied into "
         "the reader call context.",
         "No absent capability is interpreted as a proof that the memory cannot be accessed in that way."});
}

/// Carries a floating consumer requirement backward through an exact local STORE-to-LOAD memory version.
/// The fixture ensures the durable memory fact, rather than an artificial COPY edge, justifies the value transfer.
TEST(ClassRecoveryTypeCapabilityIntegration, PropagatesTypeUseAcrossExactLocalMemoryRoundTrip) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();

    constexpr std::uint64_t entry = 0x846400U;
    const std::string function_name{"store_load_float_round_trip"};
    const auto rcx = storage("register", 0x08U, 8U);
    const auto xmm0 = storage("register", 0x100U, 4U);
    const auto address = storage("unique", entry + 0x100U, 8U);
    const auto loaded_value = storage("unique", entry + 0x108U, 4U);
    const auto multiplied_value = storage("unique", entry + 0x110U, 4U);
    auto fixture = function_input(function_name, "ram", entry, {
        one_operation_instruction(function_name, "ram", entry,
            operation(PcodeOpcode::int_add, address, {rcx, storage("const", 0x08U, 8U)})),
        one_operation_instruction(function_name, "ram", entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), address, xmm0},
                      recode::services::global_dfg::tests::memory_space("ram"))),
        one_operation_instruction(function_name, "ram", entry + 2U,
            operation(PcodeOpcode::load, loaded_value,
                      {storage("const", 1U, 8U), address},
                      recode::services::global_dfg::tests::memory_space("ram"))),
        one_operation_instruction(function_name, "ram", entry + 3U,
            operation(PcodeOpcode::float_mult, multiplied_value,
                      {loaded_value, storage("const", 0x40000000U, 4U)})),
        one_operation_instruction(function_name, "ram", entry + 4U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    fixture.memory_big_endian = false;
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    fixture.calling_convention_profile = **profile_result;

    const auto graph = global_dfg->build_function(fixture);
    ASSERT_TRUE(graph) << graph.error().message;
    const auto model_result = service->build(*global_dfg, "local-memory-type-flow-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto store_operation = std::ranges::find_if((**graph).operations, [](const GlobalDfgOperation& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::store;
    });
    const auto load_operation = std::ranges::find_if((**graph).operations, [](const GlobalDfgOperation& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    const auto float_operation = std::ranges::find_if((**graph).operations, [](const GlobalDfgOperation& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::float_mult;
    });
    ASSERT_NE(store_operation, (**graph).operations.end());
    ASSERT_NE(load_operation, (**graph).operations.end());
    ASSERT_NE(float_operation, (**graph).operations.end());
    ASSERT_EQ(store_operation->inputs.size(), 3U);
    ASSERT_TRUE(load_operation->output);
    ASSERT_EQ(float_operation->inputs.front(), *load_operation->output);

    /// Resolves one local graph node to the model's durable occurrence handle.
    /// @param kind Node namespace to match, keeping operation IDs separate from value IDs.
    /// @param local_id Graph-local ID assigned to the selected Low P-code node.
    /// @return The model occurrence index, or no value when the builder omitted the node.
    const auto occurrence_for = [&](SemanticNodeKind kind, GlobalDfgId local_id)
        -> std::optional<std::uint32_t> {
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const auto& candidate) {
            return candidate.kind == kind && candidate.local_id == local_id &&
                   candidate.function_index < model.functions.size() &&
                   model.functions[candidate.function_index].function == fixture.function.key;
        });
        return occurrence == model.occurrences.end()
            ? std::nullopt
            : std::optional<std::uint32_t>{static_cast<std::uint32_t>(occurrence - model.occurrences.begin())};
    };
    const auto store_occurrence = occurrence_for(SemanticNodeKind::operation, store_operation->id);
    const auto load_occurrence = occurrence_for(SemanticNodeKind::operation, load_operation->id);
    const auto source_occurrence = occurrence_for(SemanticNodeKind::value, store_operation->inputs[2]);
    const auto destination_occurrence = occurrence_for(SemanticNodeKind::value, *load_operation->output);
    ASSERT_TRUE(store_occurrence);
    ASSERT_TRUE(load_occurrence);
    ASSERT_TRUE(source_occurrence);
    ASSERT_TRUE(destination_occurrence);

    const auto memory_relation = std::ranges::find_if(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *source_occurrence &&
               relation.destination_occurrence == *destination_occurrence &&
               relation.transformation == SemanticTransformationKind::memory_load &&
               relation.boundary_occurrence == *load_occurrence &&
               std::ranges::any_of(relation.support_bundles, [](const auto& bundle) {
                   return bundle.rule_id == SemanticRelationRuleId::memory_reaching_definition;
               });
    });
    ASSERT_NE(memory_relation, model.relations.end())
        << "The exact local memory version must create a provenance-backed STORE-to-LOAD relation.";
    EXPECT_EQ(memory_relation->source_bits, (std::optional<SemanticBitRange>{{0U, 32U}}));
    EXPECT_EQ(memory_relation->destination_bits, (std::optional<SemanticBitRange>{{0U, 32U}}));
    EXPECT_EQ(memory_relation->strength, SemanticEvidenceStrength::must);
    EXPECT_TRUE(std::ranges::find(memory_relation->support_occurrences, *store_occurrence) !=
                memory_relation->support_occurrences.end());
    EXPECT_TRUE(std::ranges::find(memory_relation->support_occurrences, *load_occurrence) !=
                memory_relation->support_occurrences.end());

    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *source_occurrence &&
               evidence.kind == SemanticTypeKind::floating_point && evidence.bit_width == 32U &&
               evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
               evidence.provenance_occurrence == *load_occurrence;
    })) << "The FLOAT_MULT consumer's f32 requirement must reach the value written before the LOAD.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.memory_state_type_transfers" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.memory_state_type_transfer.accepted_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 1;
               });
    })) << "The stage span reports one exact memory-to-type relation without per-node telemetry.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Projected exact local memory value transfers into type constraints";
    }));

    const std::vector<SemanticReportFunction> report_functions{
        {fixture, *graph,
         "struct Sample { float field_0x08; };\n"
         "float store_load_float_round_trip(Sample *p, float input) {\n"
         "    p->field_0x08 = input;\n"
         "    return p->field_0x08 * 2.0f;\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "ExactLocalMemoryRoundTripCarriesTypeUse",
        "A four-byte value is stored to a receiver field, read back from the same current-memory version, and used "
        "by floating multiplication. The report shows the exact memory provenance and the propagated f32 use.",
        report_functions, model,
        {"The STORE source and subsequent LOAD result are related only because the current-memory resolver proves "
         "one exact full-width byte mapping.",
         "The FLOAT_MULT f32 upper requirement propagates backward from the LOAD result to the stored SSA value."},
        {"This test covers one same-function, full-width byte transfer with matching path context."},
        {"Packed partial ranges and interprocedural memory routes remain in their canonical fact forms and are not "
         "claimed as full-width type identity by this projection."});
}

/// Carries an f32 consumer requirement through a proven caller-memory STORE-to-callee-LOAD route.
/// The rule accepts only complete, single-source, full-width memory paths with exact invocation bindings.
TEST(ClassRecoveryTypeCapabilityIntegration, PropagatesTypeUseAcrossExactInterproceduralMemoryRoute) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();

    constexpr std::uint64_t caller_entry = 0x846a00U;
    constexpr std::uint64_t writer_entry = 0x846b00U;
    const std::string caller_name{"call_writer_then_consume_field"};
    const std::string writer_name{"write_float_field"};
    const auto rcx = storage("register", 0x08U, 8U);
    const auto xmm0 = storage("register", 0x100U, 4U);
    const auto caller_address = storage("unique", caller_entry + 0x100U, 8U);
    const auto saved_pointer = storage("unique", caller_entry + 0x108U, 8U);
    const auto loaded_value = storage("unique", caller_entry + 0x110U, 4U);
    const auto multiplied_value = storage("unique", caller_entry + 0x118U, 4U);
    const auto writer_address = storage("unique", writer_entry + 0x100U, 8U);

    auto writer = function_input(writer_name, "ram", writer_entry, {
        one_operation_instruction(writer_name, "ram", writer_entry,
            operation(PcodeOpcode::int_add, writer_address, {rcx, storage("const", 0x10U, 8U)})),
        one_operation_instruction(writer_name, "ram", writer_entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), writer_address, xmm0},
                      recode::services::global_dfg::tests::memory_space("ram"))),
        one_operation_instruction(writer_name, "ram", writer_entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    writer.memory_big_endian = false;

    const auto writer_target = storage("const", writer_entry, 8U);
    auto caller = function_input(caller_name, "ram", caller_entry, {
        one_operation_instruction(caller_name, "ram", caller_entry,
            operation(PcodeOpcode::copy, saved_pointer, {rcx})),
        one_operation_instruction(caller_name, "ram", caller_entry + 1U,
            operation(PcodeOpcode::call, std::nullopt, {writer_target}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, writer_entry}, std::nullopt, true, false}),
        one_operation_instruction(caller_name, "ram", caller_entry + 2U,
            operation(PcodeOpcode::int_add, caller_address, {saved_pointer, storage("const", 0x10U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 3U,
            operation(PcodeOpcode::load, loaded_value,
                      {storage("const", 1U, 8U), caller_address},
                      recode::services::global_dfg::tests::memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 4U,
            operation(PcodeOpcode::float_mult, multiplied_value,
                      {loaded_value, storage("const", 0x40000000U, 4U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 5U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    caller.memory_big_endian = false;
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    writer.calling_convention_profile = **profile_result;
    caller.calling_convention_profile = **profile_result;

    const auto writer_graph = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph) << writer_graph.error().message;
    const auto caller_graph = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;
    const auto direct_writer_call = std::ranges::find_if((**caller_graph).call_boundaries, [&](const auto& boundary) {
        return boundary.direct_target == writer_entry;
    });
    ASSERT_NE(direct_writer_call, (**caller_graph).call_boundaries.end());
    EXPECT_EQ(direct_writer_call->kind, GlobalDfgCallKind::direct);
    const auto model_result = service->build(*global_dfg, "interprocedural-memory-type-flow-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto caller_load = std::ranges::find_if((**caller_graph).operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    const auto writer_store = std::ranges::find_if((**writer_graph).operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::store;
    });
    const auto float_operation = std::ranges::find_if((**caller_graph).operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::float_mult;
    });
    ASSERT_NE(caller_load, (**caller_graph).operations.end());
    ASSERT_NE(writer_store, (**writer_graph).operations.end());
    ASSERT_NE(float_operation, (**caller_graph).operations.end());
    ASSERT_TRUE(caller_load->output);
    ASSERT_EQ(writer_store->inputs.size(), 3U);
    ASSERT_EQ(float_operation->inputs.front(), *caller_load->output);

    /// Resolves a graph-local node to the model's durable occurrence handle.
    /// @param input Function owning the node identity.
    /// @param graph Local graph containing the node.
    /// @param kind Namespace distinguishing operation and value IDs.
    /// @param local_id Function-local Global DFG identifier.
    /// @return Durable occurrence index, or no value when the model omitted the node.
    const auto occurrence_for = [&](const auto& input, const GlobalDfgLocalGraph& graph,
                                    SemanticNodeKind kind, GlobalDfgId local_id)
        -> std::optional<std::uint32_t> {
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const auto& candidate) {
            return candidate.kind == kind && candidate.local_id == local_id &&
                   candidate.function_index < model.functions.size() &&
                   model.functions[candidate.function_index].function == input.function.key;
        });
        return occurrence == model.occurrences.end()
            ? std::nullopt
            : std::optional<std::uint32_t>{static_cast<std::uint32_t>(occurrence - model.occurrences.begin())};
    };
    const auto store_occurrence = occurrence_for(writer, **writer_graph, SemanticNodeKind::operation,
                                                 writer_store->id);
    const auto load_occurrence = occurrence_for(caller, **caller_graph, SemanticNodeKind::operation,
                                                caller_load->id);
    const auto source_occurrence = occurrence_for(writer, **writer_graph, SemanticNodeKind::value,
                                                  writer_store->inputs[2]);
    const auto destination_occurrence = occurrence_for(caller, **caller_graph, SemanticNodeKind::value,
                                                       *caller_load->output);
    ASSERT_TRUE(store_occurrence);
    ASSERT_TRUE(load_occurrence);
    ASSERT_TRUE(source_occurrence);
    ASSERT_TRUE(destination_occurrence);

    const auto memory_fact = std::ranges::find_if(model.memory_state_facts, [&](const auto& fact) {
        return fact.access_operation_occurrence == *load_occurrence;
    });
    ASSERT_NE(memory_fact, model.memory_state_facts.end());
    ASSERT_EQ(memory_fact->alternatives.size(), 1U);
    ASSERT_EQ(memory_fact->alternatives.front().sources.size(), 1U);
    ASSERT_EQ(memory_fact->alternatives.front().invocation_routes.size(), 1U);
    EXPECT_TRUE(memory_fact->complete);
    EXPECT_TRUE(memory_fact->alternatives.front().invocation_routes_complete);
    EXPECT_EQ(memory_fact->alternatives.front().sources.front().source_operation_occurrence, *store_occurrence);
    EXPECT_EQ(memory_fact->alternatives.front().sources.front().value_occurrence, *source_occurrence);
    EXPECT_TRUE(memory_fact->alternatives.front().invocation_routes.front().binding_complete);
    ASSERT_FALSE(memory_fact->alternatives.front().invocation_routes.front().argument_relation_indexes.empty());

    const auto exact_memory_relation = std::ranges::find_if(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *source_occurrence &&
               relation.destination_occurrence == *destination_occurrence &&
               relation.transformation == SemanticTransformationKind::memory_load &&
               relation.boundary_occurrence == *load_occurrence &&
               std::ranges::any_of(relation.support_bundles, [](const auto& bundle) {
                   return bundle.rule_id == SemanticRelationRuleId::memory_reaching_definition &&
                          bundle.premise_composition == SemanticPremiseComposition::all_of;
               });
    });
    const auto transfer_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.interprocedural_memory_type_transfers";
    });
    const auto span_count = [&](std::string_view key) -> std::int64_t {
        if (transfer_span == spans.spans().end())
            return -1;
        const auto attribute = std::ranges::find_if(transfer_span->attributes, [&](const telemetry::Field& field) {
            return field.key == key && std::holds_alternative<std::int64_t>(field.value);
        });
        return attribute == transfer_span->attributes.end() ? -1 : std::get<std::int64_t>(attribute->value);
    };
    const auto& invocation_route = memory_fact->alternatives.front().invocation_routes.front();
    ASSERT_NE(exact_memory_relation, model.relations.end())
        << "The exact callee STORE-to-caller LOAD route must create a provenance-backed value relation. guard='"
        << memory_fact->alternatives.front().guard << "' route_guard='"
        << memory_fact->alternatives.front().invocation_routes.front().guard << "' fact_must="
        << (memory_fact->strength == SemanticEvidenceStrength::must) << " alternative_must="
        << (memory_fact->alternatives.front().strength == SemanticEvidenceStrength::must) << " route_complete="
        << memory_fact->alternatives.front().invocation_routes_complete << " binding="
        << memory_fact->alternatives.front().invocation_routes.front().binding_complete << " caller_context="
        << memory_fact->alternatives.front().invocation_routes.front().caller_context_id.value_or(
               std::numeric_limits<std::uint32_t>::max())
        << " accepted=" << span_count("class_recovery.interprocedural_memory_type_transfer.accepted_count")
        << " rejected_route="
        << span_count("class_recovery.interprocedural_memory_type_transfer.rejected_route_count")
        << " rejected_source="
        << span_count("class_recovery.interprocedural_memory_type_transfer.rejected_source_count")
        << " rejected_mapping="
        << span_count("class_recovery.interprocedural_memory_type_transfer.rejected_mapping_count");
    ASSERT_EQ(invocation_route.argument_relation_indexes.size(), 1U);
    const auto& pointer_binding = model.relations[invocation_route.argument_relation_indexes.front()];
    const auto expected_transfer_strength = static_cast<SemanticEvidenceStrength>(std::max(
        std::to_underlying(memory_fact->strength),
        std::max(std::to_underlying(memory_fact->alternatives.front().strength),
                 std::to_underlying(pointer_binding.strength))));
    EXPECT_EQ(expected_transfer_strength, pointer_binding.strength);
    EXPECT_EQ(exact_memory_relation->strength, expected_transfer_strength);
    EXPECT_EQ(exact_memory_relation->guard,
              memory_fact->alternatives.front().guard == "true"
                  ? pointer_binding.guard
                  : memory_fact->alternatives.front().guard);
    EXPECT_EQ(exact_memory_relation->context_id, pointer_binding.context_id);
    EXPECT_TRUE(std::ranges::find(exact_memory_relation->support_occurrences, *store_occurrence) !=
                exact_memory_relation->support_occurrences.end());
    EXPECT_TRUE(std::ranges::find(exact_memory_relation->support_occurrences, *load_occurrence) !=
                exact_memory_relation->support_occurrences.end());
    for (const auto& route : memory_fact->alternatives.front().invocation_routes) {
        ASSERT_TRUE(route.call_occurrence);
        EXPECT_TRUE(std::ranges::find(exact_memory_relation->support_occurrences, *route.call_occurrence) !=
                    exact_memory_relation->support_occurrences.end());
        for (const auto argument_relation_index : route.argument_relation_indexes) {
            ASSERT_LT(argument_relation_index, model.relations.size());
            const auto& argument_relation = model.relations[argument_relation_index];
            EXPECT_EQ(argument_relation.kind, SemanticRelationKind::call_argument);
            EXPECT_TRUE(std::ranges::find(exact_memory_relation->support_occurrences,
                                          argument_relation.source_occurrence) !=
                        exact_memory_relation->support_occurrences.end());
            EXPECT_TRUE(std::ranges::find(exact_memory_relation->support_occurrences,
                                          argument_relation.destination_occurrence) !=
                        exact_memory_relation->support_occurrences.end());
        }
    }

    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *source_occurrence &&
               evidence.kind == SemanticTypeKind::floating_point && evidence.bit_width == 32U &&
               evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
               evidence.provenance_occurrence == *load_occurrence &&
               evidence.strength == expected_transfer_strength &&
               evidence.context_id == exact_memory_relation->context_id;
    })) << "The caller FLOAT_MULT f32 requirement must reach the callee value stored in memory.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.interprocedural_memory_type_transfers" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.interprocedural_memory_type_transfer.accepted_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 1;
               }) &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.interprocedural_memory_type_transfer.accepted_may_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 1;
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Projected exact interprocedural memory value transfers into type constraints";
    }));

    const std::vector<SemanticReportFunction> report_functions{
        {caller, *caller_graph,
         "struct Sample { float field_0x10; };\n"
         "void write_float_field(Sample *p, float value);\n"
         "float call_writer_then_consume_field(Sample *p, float value) {\n"
         "    write_float_field(p, value);\n"
         "    return p->field_0x10 * 2.0f;\n"
         "}"},
        {writer, *writer_graph,
         "struct Sample { float field_0x10; };\n"
         "void write_float_field(Sample *p, float value) {\n"
         "    p->field_0x10 = value;\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "InterproceduralMemoryRouteCarriesTypeUse",
        "A callee writes one f32 field and returns; the caller then loads the same full-width field and uses it in "
        "floating multiplication. The report shows the memory-state route and exact value transfer across the "
        "matched call boundary.",
        report_functions, model,
        {"The memory-state fact has one complete must source, one full-width mapping, and a verified invocation "
         "binding.",
         "The caller FLOAT_MULT f32 upper requirement reaches the callee STORE value through a provenance-backed "
         "memory_load exact-bits relation whose certainty is capped by every call-binding premise."},
        {"The ABI call-argument route is MAY, so the projected exact-bits relation and propagated f32 requirement "
         "remain MAY and retain the callsite context.",
         "This case is restricted to one full-width callee-to-caller memory route with an exact ABI memory-base "
         "binding."},
        {"Guarded, partial, multi-source, ambiguous-target, or incomplete memory paths remain excluded from "
         "unconditional exact-bits transfer."});
}

/// Carries an exact memory value and its type use only under the same complete caller-side branch guard.
/// A guard on the call and load must remain attached to the derived relation instead of being widened away.
TEST(ClassRecoveryTypeCapabilityIntegration, PreservesMatchingGuardOnInterproceduralMemoryTypeFlow) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    constexpr std::uint64_t caller_entry = 0x846c00U;
    constexpr std::uint64_t guarded_call = caller_entry + 0x10U;
    constexpr std::uint64_t writer_entry = 0x846d00U;
    const std::string caller_name{"guarded_memory_field_consumer"};
    const std::string writer_name{"guarded_memory_field_writer"};
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rdx = storage("register", 0x10U, 8U);
    const auto xmm0 = storage("register", 0x100U, 4U);
    const auto guard_condition = storage("unique", caller_entry + 0x100U, 1U);
    const auto saved_pointer = storage("unique", caller_entry + 0x108U, 8U);
    const auto caller_address = storage("unique", caller_entry + 0x110U, 8U);
    const auto loaded_value = storage("unique", caller_entry + 0x118U, 4U);
    const auto multiplied_value = storage("unique", caller_entry + 0x120U, 4U);
    const auto writer_address = storage("unique", writer_entry + 0x100U, 8U);

    auto writer = function_input(writer_name, "ram", writer_entry, {
        one_operation_instruction(writer_name, "ram", writer_entry,
            operation(PcodeOpcode::int_add, writer_address, {rcx, storage("const", 0x10U, 8U)})),
        one_operation_instruction(writer_name, "ram", writer_entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), writer_address, xmm0}, memory_space("ram"))),
        one_operation_instruction(writer_name, "ram", writer_entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    writer.calling_convention_profile = profile;
    writer.memory_big_endian = false;

    auto caller = function_input(caller_name, "ram", caller_entry, {
        instruction(caller_name, Address{AddressSpaceId{"ram"}, caller_entry}, {
            operation(PcodeOpcode::copy, saved_pointer, {rcx}),
            operation(PcodeOpcode::int_equal, guard_condition, {rdx, storage("const", 1U, 8U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", guarded_call, 8U), guard_condition}),
        }, conditional_flow("ram", guarded_call)),
        one_operation_instruction(caller_name, "ram", caller_entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        one_operation_instruction(caller_name, "ram", guarded_call,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", writer_entry, 8U)}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, writer_entry}, std::nullopt, true, false}),
        one_operation_instruction(caller_name, "ram", guarded_call + 1U,
            operation(PcodeOpcode::int_add, caller_address,
                      {saved_pointer, storage("const", 0x10U, 8U)})),
        one_operation_instruction(caller_name, "ram", guarded_call + 2U,
            operation(PcodeOpcode::load, loaded_value,
                      {storage("const", 1U, 8U), caller_address}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", guarded_call + 3U,
            operation(PcodeOpcode::float_mult, multiplied_value,
                      {loaded_value, storage("const", 0x40000000U, 4U)})),
        one_operation_instruction(caller_name, "ram", guarded_call + 4U,
            operation(PcodeOpcode::return_op, std::nullopt, {multiplied_value}), return_flow()),
    });
    caller.calling_convention_profile = profile;
    caller.memory_big_endian = false;

    const auto writer_graph = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph) << writer_graph.error().message;
    const auto caller_graph = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;
    const auto model_result = service->build(*global_dfg, "guarded-interprocedural-memory-type-flow-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto caller_load = std::ranges::find_if((**caller_graph).operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::load;
    });
    const auto writer_store = std::ranges::find_if((**writer_graph).operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::store;
    });
    const auto caller_float_use = std::ranges::find_if((**caller_graph).operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::float_mult;
    });
    ASSERT_NE(caller_load, (**caller_graph).operations.end());
    ASSERT_NE(writer_store, (**writer_graph).operations.end());
    ASSERT_NE(caller_float_use, (**caller_graph).operations.end());
    ASSERT_TRUE(caller_load->output);
    ASSERT_EQ(writer_store->inputs.size(), 3U);

    const auto occurrence_for = [&](const auto& input, SemanticNodeKind kind, GlobalDfgId local_id)
        -> std::optional<std::uint32_t> {
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const auto& candidate) {
            return candidate.kind == kind && candidate.local_id == local_id &&
                   candidate.function_index < model.functions.size() &&
                   model.functions[candidate.function_index].function == input.function.key;
        });
        return occurrence == model.occurrences.end()
            ? std::nullopt
            : std::optional<std::uint32_t>{static_cast<std::uint32_t>(occurrence - model.occurrences.begin())};
    };
    const auto load_occurrence = occurrence_for(caller, SemanticNodeKind::operation, caller_load->id);
    const auto store_occurrence = occurrence_for(writer, SemanticNodeKind::operation, writer_store->id);
    const auto source_occurrence = occurrence_for(writer, SemanticNodeKind::value, writer_store->inputs[2]);
    const auto destination_occurrence = occurrence_for(caller, SemanticNodeKind::value, *caller_load->output);
    ASSERT_TRUE(load_occurrence);
    ASSERT_TRUE(store_occurrence);
    ASSERT_TRUE(source_occurrence);
    ASSERT_TRUE(destination_occurrence);

    const auto memory_fact = std::ranges::find_if(model.memory_state_facts, [&](const auto& fact) {
        return fact.access_operation_occurrence == *load_occurrence;
    });
    ASSERT_NE(memory_fact, model.memory_state_facts.end());
    ASSERT_EQ(memory_fact->alternatives.size(), 1U);
    ASSERT_EQ(memory_fact->alternatives.front().sources.size(), 1U);
    ASSERT_EQ(memory_fact->alternatives.front().invocation_routes.size(), 1U);
    const auto& route = memory_fact->alternatives.front().invocation_routes.front();
    ASSERT_TRUE(route.caller_context_id);
    EXPECT_TRUE(memory_fact->complete);
    EXPECT_EQ(memory_fact->strength, SemanticEvidenceStrength::must);
    EXPECT_EQ(memory_fact->alternatives.front().strength, SemanticEvidenceStrength::must);
    EXPECT_EQ(memory_fact->alternatives.front().sources.front().source_operation_occurrence, *store_occurrence);
    EXPECT_TRUE(route.binding_complete);
    ASSERT_EQ(route.argument_relation_indexes.size(), 1U);
    const auto describe_context = [&](std::uint32_t context_id) {
        const auto context = model.contexts.view(context_id);
        std::string description = std::format(
            "id={} function={} predicate='{}' typed={} alternatives={} conjunctions={} routes={}",
            context.id, context.function_index, context.predicate, context.typed_predicates.size(),
            context.alternative_contexts.size(), context.conjunctive_contexts.size(), context.guard_routes.size());
        for (const auto child : context.conjunctive_contexts)
            description += std::format(" conjunct={}", child);
        for (const auto child : context.alternative_contexts)
            description += std::format(" alternative={}", child);
        for (std::size_t index = 0U; index < context.guard_routes.size(); ++index) {
            const auto guard = context.guard_alternative(index);
            description += std::format(" guard-route[{}]:complete={},predicates={}",
                                       index, guard.complete, guard.predicates.size());
            for (const auto& predicate : guard.predicates)
                description += std::format(
                    " [left={},right={},branch={},compare={},edge={},group={},op={},strength={},widths={}/{}]",
                    predicate.left_occurrence,
                    predicate.right_occurrence.value_or(std::numeric_limits<std::uint32_t>::max()),
                    predicate.branch_condition_occurrence,
                    predicate.comparison_operation_occurrence.value_or(std::numeric_limits<std::uint32_t>::max()),
                    predicate.controlling_edge, predicate.alternative_group,
                    static_cast<unsigned>(predicate.predicate), std::to_underlying(predicate.strength),
                    predicate.left_width_bits, predicate.right_width_bits);
        }
        return description;
    };
    const auto load_guard_context = model.contexts.view(memory_fact->context_id);
    const auto call_guard_context = model.contexts.view(*route.caller_context_id);
    ASSERT_EQ(load_guard_context.guard_routes.size(), 1U);
    ASSERT_EQ(call_guard_context.guard_routes.size(), 1U);
    const auto load_guard = load_guard_context.guard_alternative(0U);
    const auto call_guard = call_guard_context.guard_alternative(0U);
    const auto same_guard_atom = [](const SemanticGuardPredicate& left, const SemanticGuardPredicate& right) {
        return left.left_occurrence == right.left_occurrence && left.right_occurrence == right.right_occurrence &&
            left.branch_condition_occurrence == right.branch_condition_occurrence &&
            left.comparison_operation_occurrence == right.comparison_operation_occurrence &&
            left.alternative_group == right.alternative_group && left.controlling_edge == right.controlling_edge &&
            left.predicate == right.predicate && left.strength == right.strength &&
            left.left_width_bits == right.left_width_bits && left.right_width_bits == right.right_width_bits &&
            left.left_operand_mask == right.left_operand_mask && left.right_operand_mask == right.right_operand_mask;
    };
    EXPECT_TRUE(load_guard.complete && call_guard.complete && !load_guard.predicates.empty() &&
                std::ranges::equal(load_guard.predicates, call_guard.predicates, same_guard_atom))
        << "memory fact context: " << describe_context(memory_fact->context_id)
        << "; caller route context: " << describe_context(*route.caller_context_id);

    const auto exact_memory_relation = std::ranges::find_if(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               relation.source_occurrence == *source_occurrence &&
               relation.destination_occurrence == *destination_occurrence &&
               relation.transformation == SemanticTransformationKind::memory_load &&
               relation.boundary_occurrence == *load_occurrence;
    });
    const auto describe_transfer_span = [&] {
        const auto span = std::ranges::find_if(spans.spans(), [](const auto& candidate) {
            return candidate.name == "class_recovery.interprocedural_memory_type_transfers";
        });
        if (span == spans.spans().end())
            return std::string{"<transfer span missing>"};
        std::string description;
        for (const auto& attribute : span->attributes) {
            if (std::holds_alternative<std::int64_t>(attribute.value))
                description += std::format(" {}={}", attribute.key, std::get<std::int64_t>(attribute.value));
        }
        return description;
    };
    ASSERT_NE(exact_memory_relation, model.relations.end())
        << "Matching guarded memory route was not projected; fact context: "
        << describe_context(memory_fact->context_id) << "; call context: "
        << describe_context(route.caller_context_id.value_or(std::numeric_limits<std::uint32_t>::max()))
        << "; alternative guard='" << memory_fact->alternatives.front().guard << "' route guard='"
        << route.guard << "' route complete=" << memory_fact->alternatives.front().invocation_routes_complete
        << " binding=" << route.binding_complete << "; transfer metrics:" << describe_transfer_span();
    EXPECT_NE(exact_memory_relation->context_id, std::numeric_limits<std::uint32_t>::max());
    EXPECT_EQ(exact_memory_relation->context_id, memory_fact->context_id);
    EXPECT_EQ(exact_memory_relation->strength, SemanticEvidenceStrength::may);
    EXPECT_TRUE(std::ranges::find(exact_memory_relation->support_occurrences, *store_occurrence) !=
                exact_memory_relation->support_occurrences.end());
    EXPECT_TRUE(std::ranges::find(exact_memory_relation->support_occurrences, *load_occurrence) !=
                exact_memory_relation->support_occurrences.end());

    const auto caller_index = std::ranges::find_if(model.functions, [&](const auto& candidate) {
        return candidate.function == caller.function.key;
    });
    ASSERT_NE(caller_index, model.functions.end());
    const auto guarded_context = model.contexts.view(exact_memory_relation->context_id);
    EXPECT_EQ(guarded_context.function_index,
              static_cast<std::uint32_t>(caller_index - model.functions.begin()));
    ASSERT_EQ(guarded_context.guard_routes.size(), 1U);
    const auto guard_route = guarded_context.guard_alternative(0U);
    EXPECT_TRUE(guard_route.complete);
    ASSERT_FALSE(guard_route.predicates.empty());
    EXPECT_TRUE(std::ranges::all_of(guard_route.predicates, [](const SemanticGuardPredicate& predicate) {
        return predicate.strength == SemanticEvidenceStrength::must ||
               predicate.strength == SemanticEvidenceStrength::may;
    }));

    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *source_occurrence &&
               evidence.kind == SemanticTypeKind::floating_point && evidence.bit_width == 32U &&
               evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
               evidence.provenance_occurrence == *load_occurrence &&
               evidence.strength == SemanticEvidenceStrength::may &&
               evidence.context_id == exact_memory_relation->context_id;
    })) << "The f32 requirement must propagate without dropping the matching branch context.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.interprocedural_memory_type_transfers" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.interprocedural_memory_type_transfer.accepted_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 1;
               }) &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key ==
                              "class_recovery.interprocedural_memory_type_transfer.accepted_may_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 1;
               }) &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key ==
                              "class_recovery.interprocedural_memory_type_transfer.matching_guarded_context_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 1;
               }) &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key ==
                              "class_recovery.interprocedural_memory_type_transfer.rejected_guard_context_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 0;
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Projected exact interprocedural memory value transfers into type constraints";
    }));

    const std::vector<SemanticReportFunction> report_functions{
        {caller, *caller_graph,
         "struct Sample { float field_0x10; };\n"
         "void guarded_memory_field_writer(Sample *p, float value);\n"
         "float guarded_memory_field_consumer(Sample *p, int enabled) {\n"
         "    if (enabled == 1) {\n"
         "        guarded_memory_field_writer(p, 2.0f);\n"
         "        return p->field_0x10 * 2.0f;\n"
         "    }\n"
         "    return 0.0f;\n"
         "}"},
        {writer, *writer_graph,
         "struct Sample { float field_0x10; };\n"
         "void guarded_memory_field_writer(Sample *p, float value) {\n"
         "    p->field_0x10 = value;\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "InterproceduralMemoryRoutePreservesCallPathGuard",
        "The caller invokes a direct field writer and then loads the field only on the same complete branch path. "
        "The derived exact bit mapping and f32 use must retain that local caller guard and remain MAY because the "
        "ABI argument relation is MAY.",
        report_functions, model,
        {"The caller CALL and LOAD share one complete typed branch context, and the reaching memory fact has one "
         "complete STORE source and one exact full-width invocation route.",
         "The f32 upper requirement reaches the stored value through a provenance-backed `memory_load` mapping."},
        {"The relation retains the exact caller path guard and stays MAY under the ABI argument contract."},
        {"The type-use evidence is widened to an unconditional context.",
         "A MAY ABI binding or incomplete memory path is promoted to MUST."});
}

/// Propagates scalar type constraints between two functions that access one exact caller-owned field slot.
/// The relation is a compatibility constraint derived from the projected owner view, not an exact value-flow edge.
TEST(ClassRecoveryTypeCapabilityIntegration, PropagatesTypeUseAcrossSharedCrossFunctionFieldSlot) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    constexpr std::uint64_t caller_entry = 0x846700U;
    constexpr std::uint64_t reader_entry = 0x846800U;
    constexpr std::uint64_t writer_entry = 0x846900U;
    constexpr std::uint64_t object_address = 0x920000U;
    const std::string caller_name{"use_shared_float_field"};
    const std::string reader_name{"read_shared_float_field"};
    const std::string writer_name{"write_shared_float_field"};
    const auto rcx = storage("register", 0x08U, 8U);
    const auto xmm0 = storage("register", 0x100U, 4U);
    const auto xmm1 = storage("register", 0x108U, 4U);
    const auto reader_address = storage("unique", reader_entry + 0x100U, 8U);
    const auto loaded_value = storage("unique", reader_entry + 0x108U, 4U);
    const auto multiplied_value = storage("unique", reader_entry + 0x110U, 4U);
    const auto writer_address = storage("unique", writer_entry + 0x100U, 8U);
    const auto caller_object = storage("unique", caller_entry + 0x100U, 8U);

    auto reader = function_input(reader_name, "ram", reader_entry, {
        one_operation_instruction(reader_name, "ram", reader_entry,
            operation(PcodeOpcode::int_add, reader_address, {rcx, storage("const", 0x10U, 8U)})),
        one_operation_instruction(reader_name, "ram", reader_entry + 1U,
            operation(PcodeOpcode::load, loaded_value,
                      {storage("const", 1U, 8U), reader_address},
                      recode::services::global_dfg::tests::memory_space("ram"))),
        one_operation_instruction(reader_name, "ram", reader_entry + 2U,
            operation(PcodeOpcode::float_mult, multiplied_value,
                      {loaded_value, storage("const", 0x40000000U, 4U)})),
        one_operation_instruction(reader_name, "ram", reader_entry + 3U,
            operation(PcodeOpcode::copy, xmm0, {multiplied_value})),
        one_operation_instruction(reader_name, "ram", reader_entry + 4U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    reader.memory_big_endian = false;

    auto writer = function_input(writer_name, "ram", writer_entry, {
        one_operation_instruction(writer_name, "ram", writer_entry,
            operation(PcodeOpcode::int_add, writer_address, {rcx, storage("const", 0x10U, 8U)})),
        one_operation_instruction(writer_name, "ram", writer_entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), writer_address, xmm1},
                      recode::services::global_dfg::tests::memory_space("ram"))),
        one_operation_instruction(writer_name, "ram", writer_entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    writer.memory_big_endian = false;

    const auto reader_target = storage("const", reader_entry, 8U);
    const auto writer_target = storage("const", writer_entry, 8U);
    auto caller = function_input(caller_name, "ram", caller_entry, {
        one_operation_instruction(caller_name, "ram", caller_entry,
            operation(PcodeOpcode::copy, caller_object, {storage("const", object_address, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 1U,
            operation(PcodeOpcode::copy, rcx, {caller_object})),
        one_operation_instruction(caller_name, "ram", caller_entry + 2U,
            operation(PcodeOpcode::call, std::nullopt, {reader_target})),
        one_operation_instruction(caller_name, "ram", caller_entry + 3U,
            operation(PcodeOpcode::copy, rcx, {caller_object})),
        one_operation_instruction(caller_name, "ram", caller_entry + 4U,
            operation(PcodeOpcode::copy, xmm1, {storage("const", 0x3f800000U, 4U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 5U,
            operation(PcodeOpcode::call, std::nullopt, {writer_target})),
        one_operation_instruction(caller_name, "ram", caller_entry + 6U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    caller.memory_big_endian = false;
    reader.calling_convention_profile = profile;
    writer.calling_convention_profile = profile;
    caller.calling_convention_profile = profile;

    const auto reader_graph = global_dfg->build_function(reader);
    ASSERT_TRUE(reader_graph) << reader_graph.error().message;
    const auto writer_graph = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph) << writer_graph.error().message;
    const auto caller_graph = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;
    const auto model_result = service->build(*global_dfg, "shared-cross-function-field-type-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto reader_load = std::ranges::find_if((**reader_graph).operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    const auto writer_store = std::ranges::find_if((**writer_graph).operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::store;
    });
    ASSERT_NE(reader_load, (**reader_graph).operations.end());
    ASSERT_NE(writer_store, (**writer_graph).operations.end());
    ASSERT_TRUE(reader_load->output);
    ASSERT_EQ(writer_store->inputs.size(), 3U);
    const auto reader_loaded_value = std::ranges::find_if((**reader_graph).values, [&](const auto& candidate) {
        return candidate.kind == GlobalDfgValueKind::operation_output && candidate.storage == loaded_value;
    });
    ASSERT_NE(reader_loaded_value, (**reader_graph).values.end());
    EXPECT_EQ(*reader_load->output, reader_loaded_value->id);

    /// Resolves one graph node into the model's durable value occurrence.
    /// @param function Function input that owns the node identity.
    /// @param graph Built local graph containing the selected node.
    /// @param kind Value classification that distinguishes entry parameters from operation outputs.
    /// @param location Register or unique storage expected on that value.
    /// @return Durable occurrence handle, or no value when the source node was not indexed.
    const auto occurrence_for = [&](const auto& function, const GlobalDfgLocalGraph& graph,
                                    GlobalDfgValueKind kind, const StorageLocation& location)
        -> std::optional<std::uint32_t> {
        const auto value = std::ranges::find_if(graph.values, [&](const GlobalDfgValue& candidate) {
            return candidate.kind == kind && candidate.storage == location;
        });
        if (value == graph.values.end())
            return std::nullopt;
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& candidate) {
            return candidate.kind == SemanticNodeKind::value && candidate.local_id == value->id &&
                   candidate.function_index < model.functions.size() &&
                   model.functions[candidate.function_index].function == function.function.key;
        });
        return occurrence == model.occurrences.end()
            ? std::nullopt
            : std::optional<std::uint32_t>{static_cast<std::uint32_t>(occurrence - model.occurrences.begin())};
    };
    const auto writer_formal = occurrence_for(writer, **writer_graph, GlobalDfgValueKind::local_entry, xmm1);
    const auto reader_value = occurrence_for(reader, **reader_graph, GlobalDfgValueKind::operation_output,
                                             storage("unique", reader_entry + 0x108U, 4U));
    ASSERT_TRUE(writer_formal);
    ASSERT_TRUE(reader_value);

    const auto slot_relation = std::ranges::find_if(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::type_assignability &&
               relation.source_occurrence == *writer_formal &&
               relation.destination_occurrence == *reader_value &&
               relation.context_id == std::numeric_limits<std::uint32_t>::max() &&
               std::ranges::any_of(relation.support_bundles, [](const auto& bundle) {
                   return bundle.rule_id == SemanticRelationRuleId::field_slot_type_assignability &&
                          bundle.premise_composition == SemanticPremiseComposition::all_of;
               });
    });
    ASSERT_NE(slot_relation, model.relations.end())
        << "The shared projected field slot must carry a provenance-backed type constraint.";
    ASSERT_GT(model.fields.size(), 1U)
        << "The synthetic bounded scan must have a second row whose omission can be observed.";
    auto bounded_model = model;
    const std::vector<std::uint32_t> unknown_widths(bounded_model.occurrences.size());
    const std::vector<std::uint8_t> nonconstant_values(bounded_model.occurrences.size());
    const auto bounded_summary = recode::services::class_recovery::detail::derive_field_slot_type_constraints(
        bounded_model, unknown_widths, nonconstant_values, 10U, 1U);
    EXPECT_EQ(bounded_summary.scanned_field_count, 1U);
    EXPECT_TRUE(bounded_summary.budget_exhausted);
    EXPECT_FALSE(bounded_model.complete);
    EXPECT_TRUE(std::ranges::any_of(bounded_model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "field_slot_type_constraint_budget";
    })) << "The pass must mark an explicit frontier when the scanned-row budget leaves fields unexamined.";
    EXPECT_FALSE(slot_relation->source_bits.has_value());
    EXPECT_FALSE(slot_relation->destination_bits.has_value());
    EXPECT_EQ(slot_relation->transformation, SemanticTransformationKind::unspecified);
    EXPECT_EQ(slot_relation->strength, SemanticEvidenceStrength::may);
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return (relation.kind == SemanticRelationKind::exact_bits ||
                relation.kind == SemanticRelationKind::same_type) &&
               std::min(relation.source_occurrence, relation.destination_occurrence) ==
                   std::min(*writer_formal, *reader_value) &&
               std::max(relation.source_occurrence, relation.destination_occurrence) ==
                   std::max(*writer_formal, *reader_value);
    })) << "A shared field-type constraint must not become exact bit identity or nominal type equality.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *reader_value &&
               evidence.kind == SemanticTypeKind::floating_point && evidence.bit_width == 32U &&
               evidence.bound_kind == SemanticTypeBoundKind::upper_requirement;
    })) << "The LOAD result receives its f32 upper requirement from FLOAT_MULT before slot propagation.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == *writer_formal &&
               evidence.kind == SemanticTypeKind::floating_point && evidence.bit_width == 32U &&
               evidence.bound_kind == SemanticTypeBoundKind::upper_requirement;
    })) << "The reader's FLOAT_MULT use must constrain the writer's XMM1 field value through the shared slot.";

    // Schema v51 introduces directional slot assignability; preserve it and reject it under schema v50.
    const auto encoded = service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_NE(encoded->find("\"schema\":57"), std::string::npos);
    const auto restored = service->decode_snapshot(*encoded);
    ASSERT_TRUE(restored) << restored.error().message;
    EXPECT_TRUE(std::ranges::any_of((*restored)->relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::type_assignability &&
               relation.source_occurrence == slot_relation->source_occurrence &&
               relation.destination_occurrence == slot_relation->destination_occurrence &&
               std::ranges::any_of(relation.support_bundles, [](const SemanticRelationSupportBundle& bundle) {
                   return bundle.rule_id == SemanticRelationRuleId::field_slot_type_assignability &&
                          bundle.premise_composition == SemanticPremiseComposition::all_of;
               });
    })) << "Schema v51 must preserve directional slot semantics and its proof bundle.";
    auto mislabeled_v49 = *encoded;
    const auto current_schema = mislabeled_v49.find("\"schema\":57");
    ASSERT_NE(current_schema, std::string::npos);
    mislabeled_v49.replace(current_schema, std::string_view{"\"schema\":57"}.size(), "\"schema\":50");
    EXPECT_FALSE(service->decode_snapshot(mislabeled_v49))
        << "Schema v50 predates directed field-slot assignability and must reject its rule identifier.";

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.field_slot_type_constraints" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.field_slot_type_relation_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) > 0;
               }) &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.field_slot_type_scanned_field_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) > 0;
               });
    })) << "The aggregate span reports bounded shared-slot type propagation.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Derived context-safe type constraints for shared memory field slots";
    }));

    const std::vector<SemanticReportFunction> report_functions{
        {reader, *reader_graph,
         "float read_shared_float_field(const Record *p) {\n"
         "    return p->field_0x10 * 2.0f;\n"
         "}"},
        {writer, *writer_graph,
         "void write_shared_float_field(Record *p, float value) {\n"
         "    p->field_0x10 = value;\n"
         "}"},
        {caller, *caller_graph,
         "void use_shared_float_field(Record *p) {\n"
         "    (void)read_shared_float_field(p);\n"
         "    write_shared_float_field(p, 1.0f);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "SharedCrossFunctionFieldSlotCarriesTypeUse",
        "Two separate helpers access the same exact unguarded field through one caller-owned object view. The slot "
        "constraint carries the reader's floating-point use to the writer value while preserving separate machine "
        "values and operation provenance.",
        report_functions, model,
        {"The reader loads four bytes from offset +0x10 and uses the result in FLOAT_MULT.",
         "The writer stores its four-byte XMM1 value to the same projected field slot.",
         "The model emits a MAY compatible-type relation supported by the two memory operations; no ExactBits or "
         "SameType relation is introduced."},
        {"The fixture has no branch guard on either field access, so both callsite projections describe one "
         "unconditional field-slot interpretation."},
        {"The field-slot relation is a type constraint only. It does not claim that the reader observes the writer's "
         "particular runtime value or that the two source values have nominally equal types."});
}

/// Groups homogeneous 2D-array element types across independently selected row/column coordinates.
/// @invariants Stride shape is retained as layout provenance while runtime indices stay distinct values and never
///             become exact-copy, SameObject, or SameType evidence.
TEST(ClassRecoveryTypeCapabilityIntegration, RelatesTwoDimensionalArrayElementTypesAcrossIndices) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());

    constexpr std::uint64_t entry = 0x847000U;
    const std::string name{"read_two_dimensional_grid"};
    const auto row_address_a = storage("unique", entry + 0x100U, 8U);
    const auto element_address_a = storage("unique", entry + 0x108U, 8U);
    const auto value_a = storage("unique", entry + 0x110U, 4U);
    const auto integer_result = storage("unique", entry + 0x118U, 4U);
    const auto row_address_b = storage("unique", entry + 0x120U, 8U);
    const auto element_address_b = storage("unique", entry + 0x128U, 8U);
    const auto value_b = storage("unique", entry + 0x130U, 4U);
    const auto floating_result = storage("unique", entry + 0x138U, 4U);
    auto function = function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::ptradd, row_address_a,
                      {storage("register", 0x08U, 8U), storage("register", 0x10U, 4U),
                       storage("const", 16U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::ptradd, element_address_a,
                      {row_address_a, storage("register", 0x40U, 4U), storage("const", 4U, 8U)})),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::load, value_a,
                      {storage("const", 1U, 8U), element_address_a},
                      recode::services::global_dfg::tests::memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::int_add, integer_result,
                      {value_a, storage("const", 1U, 4U)})),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::ptradd, row_address_b,
                      {storage("register", 0x08U, 8U), storage("register", 0x40U, 4U),
                       storage("const", 16U, 8U)})),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::ptradd, element_address_b,
                      {row_address_b, storage("register", 0x10U, 4U), storage("const", 4U, 8U)})),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::load, value_b,
                      {storage("const", 1U, 8U), element_address_b},
                      recode::services::global_dfg::tests::memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 7U,
            operation(PcodeOpcode::float_add, floating_result,
                      {value_b, storage("const", 0x3f800000U, 4U)})),
        one_operation_instruction(name, "ram", entry + 8U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
    function.calling_convention_profile = **profile_result;

    const auto graph_result = global_dfg->build_function(function);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto model_result = service->build(*global_dfg, "two-dimensional-array-element-type-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    std::vector<std::uint32_t> array_field_indexes;
    for (std::uint32_t index = 0U; index < model.fields.size(); ++index) {
        const auto field = model.fields.view(index);
        if (!field.is_write && field.byte_offset == 0 && field.access_width_bytes == 4U &&
            field.address_terms.size() == 2U)
            array_field_indexes.push_back(index);
    }
    ASSERT_EQ(array_field_indexes.size(), 2U)
        << "Both Low P-code address equations must survive as indexed field observations.";
    const auto first_field = model.fields.view(array_field_indexes[0]);
    const auto second_field = model.fields.view(array_field_indexes[1]);
    ASSERT_TRUE(first_field.content_occurrence);
    ASSERT_TRUE(second_field.content_occurrence);
    const auto stride_shape = [](const SemanticFieldObservationView& field) {
        std::vector<std::int64_t> strides;
        for (const auto& term : field.address_terms)
            strides.push_back(term.stride_bytes);
        std::ranges::sort(strides);
        return strides;
    };
    EXPECT_EQ(stride_shape(first_field), (std::vector<std::int64_t>{4, 16}));
    EXPECT_EQ(stride_shape(second_field), (std::vector<std::int64_t>{4, 16}));

    const auto slot_relation = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::compatible_type &&
               ((relation.source_occurrence == *first_field.content_occurrence &&
                 relation.destination_occurrence == *second_field.content_occurrence) ||
                (relation.source_occurrence == *second_field.content_occurrence &&
                 relation.destination_occurrence == *first_field.content_occurrence));
    });
    ASSERT_NE(slot_relation, model.relations.end())
        << "Homogeneous element reads with the same owner/base/width/stride shape need a type-only relation.";
    for (const auto& field : {first_field, second_field})
        for (const auto& term : field.address_terms)
            EXPECT_TRUE(std::ranges::find(slot_relation->support_occurrences, term.index_occurrence) !=
                        slot_relation->support_occurrences.end())
                << "Every row/column index remains visible as relation provenance.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        const bool connects_values =
            (relation.source_occurrence == *first_field.content_occurrence &&
             relation.destination_occurrence == *second_field.content_occurrence) ||
            (relation.source_occurrence == *second_field.content_occurrence &&
             relation.destination_occurrence == *first_field.content_occurrence);
        return connects_values && (relation.kind == SemanticRelationKind::same_type ||
                                   relation.kind == SemanticRelationKind::exact_bits ||
                                   relation.kind == SemanticRelationKind::same_object);
    })) << "Array index shape compatibility is not a value or object identity proof.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.field_slot_type_constraints" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.field_slot_type_affine_candidate_count" &&
                          std::get_if<std::int64_t>(&attribute.value) &&
                          *std::get_if<std::int64_t>(&attribute.value) >= 2;
               });
    })) << "Telemetry must report bounded affine candidates.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Derived context-safe type constraints for shared memory field slots" &&
               std::ranges::any_of(record.fields, [](const telemetry::Field& field) {
                   return field.key == "affine_candidate_count" &&
                          std::get_if<std::int64_t>(&field.value) && *std::get_if<std::int64_t>(&field.value) >= 2;
               });
    }));

    const std::vector<SemanticReportFunction> report_functions{
        {function, *graph_result,
         "uint32_t grid[rows][columns];\n"
         "void read_two_dimensional_grid(uint32_t grid[][columns], uint32_t row, uint32_t column) {\n"
         "    uint32_t integer_use = grid[row][column];\n"
         "    float floating_use = reinterpret_as_float(grid[column][row]);\n"
         "    consume(integer_use, floating_use);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "TwoDimensionalArrayElementTypeShapeAcrossIndices",
        "Two Low P-code loads select the same scalar element type through independent two-dimensional address "
        "equations. The model may relate their element type uses by owner, base, width, and stride shape while keeping "
        "the row/column values as separate runtime indices.",
        report_functions, model,
        {"Both LOAD addresses contain independent row and column terms with byte strides 16 and 4.",
         "The model emits a MAY compatible-type relation between the loaded values and retains all index occurrences "
         "as provenance.",
         "The relation does not claim ExactBits, SameType, or SameObject."},
        {"The selected runtime element differs between the two formulas because row and column inputs are swapped."},
        {"Stride-shape equality supports an element-type view only; it proves neither bounds nor a particular "
         "runtime array element."});
}

/// Uses a Low P-code discriminator load to qualify only payload accesses from the same array element.
/// @invariants The tag and two payload reads use index i and may share a contextual type relation; an otherwise
///             identical payload read at index j remains outside that guard even though its stride is the same.
TEST(ClassRecoveryTypeCapabilityIntegration, GuardsOnlyTheSelectedAffineArrayElement) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());

    constexpr std::uint64_t entry = 0x848000U;
    const std::string name{"guarded_affine_array_element"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto index_i = storage("register", 0x10U, 4U);
    const auto index_j = storage("register", 0x40U, 4U);
    const auto tag_element = storage("unique", entry + 0x100U, 8U);
    const auto tag_address = storage("unique", entry + 0x108U, 8U);
    const auto tag_value = storage("unique", entry + 0x110U, 4U);
    const auto condition = storage("unique", entry + 0x118U, 1U);
    const auto first_element_i = storage("unique", entry + 0x120U, 8U);
    const auto first_address_i = storage("unique", entry + 0x128U, 8U);
    const auto first_value_i = storage("unique", entry + 0x130U, 4U);
    const auto first_integer_use = storage("unique", entry + 0x138U, 4U);
    const auto second_element_i = storage("unique", entry + 0x140U, 8U);
    const auto second_address_i = storage("unique", entry + 0x148U, 8U);
    const auto second_value_i = storage("unique", entry + 0x150U, 4U);
    const auto second_float_use = storage("unique", entry + 0x158U, 4U);
    const auto element_j = storage("unique", entry + 0x160U, 8U);
    const auto address_j = storage("unique", entry + 0x168U, 8U);
    const auto value_j = storage("unique", entry + 0x170U, 4U);
    const auto integer_use_j = storage("unique", entry + 0x178U, 4U);
    auto function = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::ptradd, tag_element, {receiver, index_i, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::int_add, tag_address, {tag_element, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, tag_value,
                      {storage("const", 1U, 8U), tag_address},
                      recode::services::global_dfg::tests::memory_space("ram")),
            operation(PcodeOpcode::int_equal, condition, {tag_value, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 4U, 8U), condition}),
        }, recode::services::global_dfg::tests::conditional_flow("ram", entry + 4U)),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 4U}, {
            operation(PcodeOpcode::ptradd, first_element_i, {receiver, index_i, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::int_add, first_address_i,
                      {first_element_i, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, first_value_i,
                      {storage("const", 1U, 8U), first_address_i},
                      recode::services::global_dfg::tests::memory_space("ram")),
            operation(PcodeOpcode::int_add, first_integer_use, {first_value_i, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::ptradd, second_element_i, {receiver, index_i, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::int_add, second_address_i,
                      {second_element_i, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, second_value_i,
                      {storage("const", 1U, 8U), second_address_i},
                      recode::services::global_dfg::tests::memory_space("ram")),
            operation(PcodeOpcode::float_add, second_float_use,
                      {second_value_i, storage("const", 0x3f800000U, 4U)}),
            operation(PcodeOpcode::ptradd, element_j, {receiver, index_j, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::int_add, address_j, {element_j, storage("const", 0x10U, 8U)}),
            operation(PcodeOpcode::load, value_j,
                      {storage("const", 1U, 8U), address_j},
                      recode::services::global_dfg::tests::memory_space("ram")),
            operation(PcodeOpcode::int_add, integer_use_j, {value_j, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}),
        }, return_flow()),
    });
    function.calling_convention_profile = **profile_result;

    const auto graph_result = global_dfg->build_function(function);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto model_result = service->build(*global_dfg, "guarded-affine-array-element-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto local_function = std::ranges::find_if(model.functions, [&](const auto& candidate) {
        return candidate.function == function.function.key;
    });
    ASSERT_NE(local_function, model.functions.end());
    const auto function_index = static_cast<std::uint32_t>(local_function - model.functions.begin());
    const auto graph_index_for = [&](const StorageLocation& location) -> std::optional<std::uint32_t> {
        const auto value = std::ranges::find_if((*graph_result)->values, [&](const GlobalDfgValue& candidate) {
            return candidate.kind == GlobalDfgValueKind::local_entry && candidate.storage == location;
        });
        if (value == (*graph_result)->values.end())
            return std::nullopt;
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const auto& candidate) {
            return candidate.function_index == function_index && candidate.kind == SemanticNodeKind::value &&
                   candidate.local_id == value->id;
        });
        return occurrence == model.occurrences.end()
            ? std::nullopt
            : std::optional<std::uint32_t>{static_cast<std::uint32_t>(occurrence - model.occurrences.begin())};
    };
    const auto occurrence_i = graph_index_for(index_i);
    const auto occurrence_j = graph_index_for(index_j);
    ASSERT_TRUE(occurrence_i);
    ASSERT_TRUE(occurrence_j);

    std::vector<std::uint32_t> values_i;
    std::optional<std::uint32_t> value_at_j;
    for (const auto field : model.fields) {
        if (field.is_write || field.byte_offset != 0x10 || field.access_width_bytes != 4U ||
            field.address_terms.size() != 1U || !field.content_occurrence)
            continue;
        if (field.address_terms.front().index_occurrence == *occurrence_i)
            values_i.push_back(*field.content_occurrence);
        else if (field.address_terms.front().index_occurrence == *occurrence_j)
            value_at_j = *field.content_occurrence;
    }
    ASSERT_EQ(values_i.size(), 2U) << "Both guarded payload reads at index i must be retained.";
    ASSERT_TRUE(value_at_j) << "The guarded payload read at index j must remain visible as raw field evidence.";
    const auto is_field_slot_type_relation = [](const SemanticRelationFact& relation) {
        return std::ranges::any_of(relation.support_bundles, [](const auto& bundle) {
            return bundle.rule_id == SemanticRelationRuleId::field_slot_type_compatibility ||
                   bundle.rule_id == SemanticRelationRuleId::field_slot_type_assignability;
        });
    };
    const auto same_element_relation = std::ranges::find_if(model.relations, [&](const auto& relation) {
        return is_field_slot_type_relation(relation) &&
            ((relation.source_occurrence == values_i[0] && relation.destination_occurrence == values_i[1]) ||
             (relation.source_occurrence == values_i[1] && relation.destination_occurrence == values_i[0]));
    });
    ASSERT_NE(same_element_relation, model.relations.end())
        << "The tag[i] guard must preserve the type-only relation between payload[i] reads.";
    EXPECT_EQ(same_element_relation->strength, SemanticEvidenceStrength::may);
    EXPECT_NE(same_element_relation->guard, "true");
    EXPECT_NE(same_element_relation->guard.find("const:1:4"), std::string::npos);
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return is_field_slot_type_relation(relation) &&
            (relation.source_occurrence == *value_at_j || relation.destination_occurrence == *value_at_j);
    })) << "The same stride does not allow tag[i] to qualify payload[j].";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.field_slot_type_constraints" &&
            std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                return attribute.key == "class_recovery.field_slot_type_unrelated_guard_rejection_count" &&
                       std::get_if<std::int64_t>(&attribute.value) &&
                       *std::get_if<std::int64_t>(&attribute.value) >= 1;
            });
    })) << "Telemetry must report rejection of a field guard from a different runtime array element.";

    const std::vector<SemanticReportFunction> report_functions{{
        function, *graph_result,
        "struct Element { unsigned int type; unsigned int payload; };\n"
        "unsigned int inspect(Element *items, unsigned int i, unsigned int j) {\n"
        "    if (items[i].type != 1) return 0;\n"
        "    unsigned int integer_use = items[i].payload;\n"
        "    float floating_use = as_float(items[i].payload);\n"
        "    unsigned int other = items[j].payload;\n"
        "    return integer_use + floating_use + other;\n"
        "}"}};
    verify_semantic_reports(
        *global_dfg, "GuardedAffineArrayElementKeepsIndexContextExact",
        "The Low P-code reads Element[i].type, branches on type == 1, then reads payload at both i and j. Only the "
        "same-element reads may share a guarded type view; equal stride does not transfer the discriminator guard "
        "to the distinct runtime element j.",
        report_functions, model,
        {"The discriminator LOAD is indexed by i and its typed guard is preserved on the taken CFG edge.",
         "The two payload LOADs indexed by i share a MAY type-compatibility relation under that guard.",
         "The payload LOAD indexed by j remains in field evidence but is rejected from the i-qualified relation."},
        {"The fixture does not establish array bounds or prove that i and j are unequal at runtime."},
        {"The result concerns guarded type compatibility only; it does not assert value equality, exact bits, or "
         "nominal type identity."});
}

/// Keeps field-slot type use inside one typed guard route and separates sibling branches and array elements.
/// Matching same-element contexts may share a MAY constraint; a same-stride, different-index element must not.
TEST(ClassRecoveryTypeCapabilityConstraints, KeepsGuardedFieldSlotTypeUseWithinTheExactContext) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    ProgramSemanticModel model;
    model.functions.push_back(SemanticFunctionManifest{});
    SemanticObjectGroup owner;
    owner.id = 0U;
    model.object_groups.push_back(std::move(owner));

    std::vector<std::uint32_t> value_widths;
    std::vector<std::uint8_t> constant_values;
    /// Appends one function-local semantic occurrence and the parallel width/constant metadata used by the solver.
    /// @param kind Whether this stable handle denotes a value or its defining operation.
    /// @param local_id Synthetic graph-local identity unique within the one function.
    /// @param width_bits Value width, or zero for an operation occurrence.
    /// @param is_constant Whether a value is a constant and therefore ineligible as a field payload candidate.
    /// @return Dense model occurrence assigned to this fact.
    const auto append_occurrence = [&](SemanticNodeKind kind, GlobalDfgId local_id,
                                       std::uint32_t width_bits = 0U, bool is_constant = false) {
        const auto index = static_cast<std::uint32_t>(model.occurrences.size());
        if (is_constant) {
            model.occurrences.push_back(SemanticNodeIndexEntry{
                0U, kind, local_id, index, {}, "constant-bit-vector:synthetic:" + std::to_string(local_id),
                SemanticIdentityStability::canonical});
        } else {
            model.occurrences.push_back(SemanticOccurrence{0U, kind, local_id});
        }
        value_widths.push_back(width_bits);
        constant_values.push_back(static_cast<std::uint8_t>(is_constant));
        return index;
    };

    const auto tag_value = append_occurrence(SemanticNodeKind::value, 1U, 8U);
    const auto branch_value = append_occurrence(SemanticNodeKind::value, 2U, 1U);
    const auto first_constant = append_occurrence(SemanticNodeKind::value, 3U, 8U, true);
    const auto second_constant = append_occurrence(SemanticNodeKind::value, 4U, 8U, true);
    const auto first_comparison = append_occurrence(SemanticNodeKind::operation, 5U);
    const auto second_comparison = append_occurrence(SemanticNodeKind::operation, 6U);
    const auto first_load = append_occurrence(SemanticNodeKind::operation, 7U);
    const auto first_loaded_value = append_occurrence(SemanticNodeKind::value, 8U, 32U);
    const auto first_store = append_occurrence(SemanticNodeKind::operation, 9U);
    const auto first_stored_value = append_occurrence(SemanticNodeKind::value, 10U, 32U);
    const auto sibling_store = append_occurrence(SemanticNodeKind::operation, 11U);
    const auto sibling_value = append_occurrence(SemanticNodeKind::value, 12U, 32U);
    const auto tag_load = append_occurrence(SemanticNodeKind::operation, 13U);
    const auto unrelated_guard_value = append_occurrence(SemanticNodeKind::value, 14U, 32U);
    const auto unrelated_branch_value = append_occurrence(SemanticNodeKind::value, 15U, 1U);
    const auto unrelated_constant = append_occurrence(SemanticNodeKind::value, 16U, 32U, true);
    const auto unrelated_comparison = append_occurrence(SemanticNodeKind::operation, 17U);
    const auto unrelated_load = append_occurrence(SemanticNodeKind::operation, 18U);
    const auto unrelated_loaded_value = append_occurrence(SemanticNodeKind::value, 19U, 32U);
    const auto unrelated_store = append_occurrence(SemanticNodeKind::operation, 20U);
    const auto unrelated_stored_value = append_occurrence(SemanticNodeKind::value, 21U, 32U);
    const auto array_index = append_occurrence(SemanticNodeKind::value, 22U, 32U);
    const auto different_array_index = append_occurrence(SemanticNodeKind::value, 23U, 32U);
    const auto different_element_load = append_occurrence(SemanticNodeKind::operation, 24U);
    const auto different_element_value = append_occurrence(SemanticNodeKind::value, 25U, 32U);
    const auto different_element_store = append_occurrence(SemanticNodeKind::operation, 26U);
    const auto different_element_stored_value = append_occurrence(SemanticNodeKind::value, 27U, 32U);
    const auto selector_entry_port = append_occurrence(SemanticNodeKind::implicit_entry_port, 28U, 32U);
    const auto selector_branch_value = append_occurrence(SemanticNodeKind::value, 29U, 1U);
    const auto selector_constant = append_occurrence(SemanticNodeKind::value, 30U, 32U, true);
    const auto selector_comparison = append_occurrence(SemanticNodeKind::operation, 31U);

    /// Adds one complete edge-qualified equality context to the fact model.
    /// @param id Dense context ID shared by the field rows in this route.
    /// @param constant Occurrence compared with the loaded discriminator.
    /// @param comparison Operation that computes the route condition.
    /// @param edge Stable local edge identity that distinguishes sibling alternatives.
    /// @return No value; context storage owns the flattened predicate and route records.
    const auto append_guard_context = [&](std::uint32_t id, std::uint32_t subject,
                                          std::uint32_t constant, std::uint32_t comparison,
                                          std::uint32_t condition, GlobalDfgId edge) {
        SemanticGuardPredicate predicate;
        predicate.left_occurrence = subject;
        predicate.right_occurrence = constant;
        predicate.branch_condition_occurrence = condition;
        predicate.comparison_operation_occurrence = comparison;
        predicate.alternative_group = 20U;
        predicate.controlling_edge = edge;
        predicate.predicate = GlobalDfgPredicateOperator::equal;
        predicate.strength = SemanticEvidenceStrength::may;
        predicate.left_width_bits = id < 2U ? 8U : 32U;
        predicate.right_width_bits = id < 2U ? 8U : 32U;

        SemanticContextFact context;
        context.id = id;
        context.subject_occurrence = subject;
        context.predicate = id == 0U ? "type == 1" : id == 1U ? "type == 2" : "unrelated_limit == 5";
        context.strength = SemanticEvidenceStrength::may;
        context.function_index = 0U;
        context.typed_predicates.push_back(predicate);
        SemanticGuardAlternative route{{predicate}, true};
        if (id < 2U) {
            // The local field discriminator is accompanied by a scalar condition on an ABI input. The symbolic
            // entry port is a semantic value in this function even though it has no local graph value node.
            SemanticGuardPredicate selector_predicate;
            selector_predicate.left_occurrence = selector_entry_port;
            selector_predicate.right_occurrence = selector_constant;
            selector_predicate.branch_condition_occurrence = selector_branch_value;
            selector_predicate.comparison_operation_occurrence = selector_comparison;
            selector_predicate.alternative_group = 21U;
            selector_predicate.controlling_edge = 24U + id;
            selector_predicate.predicate = GlobalDfgPredicateOperator::equal;
            selector_predicate.strength = SemanticEvidenceStrength::may;
            selector_predicate.left_width_bits = 32U;
            selector_predicate.right_width_bits = 32U;
            context.typed_predicates.push_back(selector_predicate);
            route.predicates.push_back(selector_predicate);
        }
        context.guard_alternatives.push_back(std::move(route));
        model.contexts.push_back(std::move(context));
    };
    append_guard_context(0U, tag_value, first_constant, first_comparison, branch_value, 21U);
    append_guard_context(1U, tag_value, second_constant, second_comparison, branch_value, 22U);
    append_guard_context(2U, unrelated_guard_value, unrelated_constant, unrelated_comparison,
                         unrelated_branch_value, 23U);

    /// Adds one exact byte-slot observation with its source-local guard context.
    /// @param operation Occurrence of the LOAD or STORE that observed this slot.
    /// @param value Occurrence carrying the loaded or stored bits.
    /// @param context_id Typed execution context that qualifies the access.
    /// @param is_write Whether the operation stores the value to memory.
    /// @return No value; the field table retains the compact owner, coordinate, and provenance handles.
    const auto append_field = [&](std::uint32_t operation, std::uint32_t value,
                                  std::uint32_t context_id, bool is_write, std::int64_t byte_offset = 0x10,
                                  std::optional<std::uint32_t> element_index = std::nullopt,
                                  std::optional<SemanticBitRange> logical_bits = std::nullopt,
                                  std::vector<SemanticBitRangeMapping> bit_mappings = {}) {
        SemanticFieldObservation field;
        field.owner_group = 0U;
        field.byte_offset = byte_offset;
        field.access_width_bytes = 4U;
        field.operation_occurrence = operation;
        field.content_occurrence = value;
        field.guard = context_id == std::numeric_limits<std::uint32_t>::max()
            ? "true" : context_id == 0U ? "type == 1" : context_id == 1U ? "type == 2"
                                                                           : "unrelated_limit == 5";
        field.strength = SemanticEvidenceStrength::may;
        field.context_id = context_id;
        field.is_write = is_write;
        field.logical_bits = logical_bits;
        field.bit_mappings = std::move(bit_mappings);
        if (element_index) {
            field.array_stride_bytes = 0x20;
            field.address_terms.push_back(SemanticAddressIndexTerm{*element_index, 0x20});
        }
        model.fields.push_back(std::move(field));
    };
    // The tag LOAD and same-element accesses establish that type predicates constrain this array element.
    append_field(tag_load, tag_value, std::numeric_limits<std::uint32_t>::max(), false, 0x08, array_index,
                 SemanticBitRange{8U, 16U},
                 {SemanticBitRangeMapping{SemanticBitRange{0U, 8U}, SemanticBitRange{8U, 16U}}});
    append_field(first_load, first_loaded_value, 0U, false, 0x10, array_index);
    append_field(first_store, first_stored_value, 0U, true, 0x10, array_index);
    append_field(sibling_store, sibling_value, 1U, true, 0x10, array_index);
    // Equal stride and owner are not enough: these accesses select another runtime element.
    append_field(different_element_load, different_element_value, 0U, false, 0x10, different_array_index);
    append_field(different_element_store, different_element_stored_value, 0U, true, 0x10,
                 different_array_index);
    // This read/write pair shares a complete local guard, but that guard reads no value from the owner.
    append_field(unrelated_load, unrelated_loaded_value, 2U, false, 0x18);
    append_field(unrelated_store, unrelated_stored_value, 2U, true, 0x18);

    model.type_evidence.push_back(SemanticTypeEvidence{
        first_loaded_value, SemanticTypeKind::floating_point, 32U, first_load,
        SemanticEvidenceStrength::may, 0U, SemanticTypeBoundKind::upper_requirement});

    const auto summary = recode::services::class_recovery::detail::derive_field_slot_type_constraints(
        model, value_widths, constant_values, 8U, 8U);
    const auto qualified_context = model.contexts.view(0U);
    ASSERT_EQ(qualified_context.guard_routes.size(), 1U);
    const auto qualified_route = qualified_context.guard_alternative(0U);
    ASSERT_EQ(qualified_route.predicates.size(), 2U);
    EXPECT_EQ(qualified_route.predicates.back().left_occurrence, selector_entry_port)
        << "The test guard must retain its scalar ABI operand as part of the same DNF route.";
    ASSERT_EQ(summary.candidate_count, 4U)
        << "scanned=" << summary.scanned_field_count
        << " unsupported=" << summary.unsupported_rejection_count
        << " packed=" << summary.packed_candidate_count
        << " affine=" << summary.affine_candidate_count
        << " guarded=" << summary.guarded_rejection_count
        << " unrelated=" << summary.unrelated_guard_rejection_count
        << " budget=" << summary.budget_exhausted;
    EXPECT_EQ(summary.packed_candidate_count, 1U);
    EXPECT_EQ(summary.affine_candidate_count, 6U);
    ASSERT_EQ(summary.shared_slot_count, 1U);
    ASSERT_EQ(summary.relation_count, 1U);
    ASSERT_EQ(summary.assignability_relation_count, 1U);
    EXPECT_EQ(summary.guarded_rejection_count, 4U);
    EXPECT_EQ(summary.unrelated_guard_rejection_count, 4U);
    const auto relation = std::ranges::find_if(model.relations, [](const auto& candidate) {
        return candidate.kind == SemanticRelationKind::type_assignability &&
            std::ranges::any_of(candidate.support_bundles, [](const auto& bundle) {
                return bundle.rule_id == SemanticRelationRuleId::field_slot_type_assignability;
            });
    });
    ASSERT_NE(relation, model.relations.end());
    EXPECT_EQ(relation->context_id, 0U);
    EXPECT_EQ(relation->guard, "type == 1");
    EXPECT_EQ(relation->strength, SemanticEvidenceStrength::may);
    EXPECT_EQ(relation->source_occurrence, first_stored_value);
    EXPECT_EQ(relation->destination_occurrence, first_loaded_value);
    EXPECT_EQ(model.occurrences[selector_entry_port].kind, SemanticNodeKind::implicit_entry_port);
    EXPECT_FALSE(relation->source_bits.has_value());
    EXPECT_FALSE(relation->destination_bits.has_value());
    EXPECT_NE(std::min(relation->source_occurrence, relation->destination_occurrence), sibling_value);
    EXPECT_NE(std::max(relation->source_occurrence, relation->destination_occurrence), sibling_value);
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& candidate) {
        return (candidate.kind == SemanticRelationKind::same_type ||
                candidate.kind == SemanticRelationKind::exact_bits) &&
            (candidate.source_occurrence == first_stored_value ||
             candidate.destination_occurrence == first_stored_value ||
             candidate.source_occurrence == sibling_value || candidate.destination_occurrence == sibling_value);
    }));

    recode::services::class_recovery::detail::propagate_type_use_constraints(model, value_widths, 8U);
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == first_stored_value && evidence.context_id == 0U &&
            evidence.kind == SemanticTypeKind::floating_point && evidence.bit_width == 32U &&
            evidence.bound_kind == SemanticTypeBoundKind::upper_requirement;
    })) << "The matched route carries the f32 use while preserving its typed guard context.";
    EXPECT_FALSE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == sibling_value;
    })) << "The type requirement must not leak into the distinct `type == 2` alternative.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& candidate) {
        return candidate.source_occurrence == unrelated_loaded_value ||
            candidate.destination_occurrence == unrelated_loaded_value ||
            candidate.source_occurrence == unrelated_stored_value ||
            candidate.destination_occurrence == unrelated_stored_value;
    })) << "An unrelated local condition cannot establish a guarded type relation for this object field.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& candidate) {
        return candidate.source_occurrence == different_element_value ||
            candidate.destination_occurrence == different_element_value ||
            candidate.source_occurrence == different_element_stored_value ||
            candidate.destination_occurrence == different_element_stored_value;
    })) << "A discriminator read from element i cannot constrain payload accesses to element j.";

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.field_slot_type_constraints" &&
            std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                return attribute.key == "class_recovery.field_slot_type_relation_count" &&
                    std::get_if<std::int64_t>(&attribute.value) &&
                    *std::get_if<std::int64_t>(&attribute.value) == 1;
            });
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.field_slot_type_constraints" &&
            std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                return attribute.key == "class_recovery.field_slot_type_unrelated_guard_rejection_count" &&
                    std::get_if<std::int64_t>(&attribute.value) &&
                    *std::get_if<std::int64_t>(&attribute.value) == 4;
            });
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
            record.message == "Derived context-safe type constraints for shared memory field slots";
    }));

    auto formula_bounded_model = model;
    const auto relation_count_before_formula_budget = formula_bounded_model.relations.size();
    const auto formula_budget_summary =
        recode::services::class_recovery::detail::derive_field_slot_type_constraints(
            formula_bounded_model, value_widths, constant_values, 8U, 8U, 8U, 0U);
    EXPECT_TRUE(formula_budget_summary.budget_exhausted);
    EXPECT_EQ(formula_budget_summary.scanned_guard_formula_token_count, 0U);
    EXPECT_EQ(formula_bounded_model.relations.size(), relation_count_before_formula_budget)
        << "Exhausting the guard-key budget must not publish a partial conditional slot relation.";
    EXPECT_FALSE(formula_bounded_model.complete);
    EXPECT_TRUE(std::ranges::any_of(formula_bounded_model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "field_slot_type_constraint_budget";
    }));
}

/// Relates repeated unguarded observations of one field slot inside a single function.
/// @test Distinct LOAD values from the same owner-relative slot share type constraints without value identity.
/// @invariants The relation remains MAY, keeps both access operations as provenance, and never adds ExactBits or
///             SameType; type alternatives and requirements remain independently represented.
TEST(ClassRecoveryTypeCapabilityConstraints, RelatesRepeatedUnguardedFieldReadsWithinOneFunction) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    ProgramSemanticModel model;
    model.model_id = "synthetic-local-unguarded-field-slot-types";
    model.complete = true;
    SemanticObjectGroup owner;
    owner.id = 0U;
    model.object_groups.push_back(std::move(owner));

    std::vector<std::uint32_t> value_widths;
    std::vector<std::uint8_t> constant_values;
    /// Adds one local DFG occurrence and its parallel solver metadata.
    /// @param kind Whether the handle denotes a LOAD operation or its SSA value.
    /// @param local_id Stable synthetic local identity.
    /// @param width_bits Storage width for a value; zero for an operation.
    /// @return Dense occurrence handle used by field and type evidence rows.
    const auto append_occurrence = [&](SemanticNodeKind kind, GlobalDfgId local_id,
                                       std::uint32_t width_bits = 0U) {
        const auto index = static_cast<std::uint32_t>(model.occurrences.size());
        model.occurrences.push_back(SemanticOccurrence{0U, kind, local_id});
        value_widths.push_back(width_bits);
        constant_values.push_back(0U);
        return index;
    };
    const auto first_load = append_occurrence(SemanticNodeKind::operation, 0x100U);
    const auto first_value = append_occurrence(SemanticNodeKind::value, 0x101U, 32U);
    const auto second_load = append_occurrence(SemanticNodeKind::operation, 0x200U);
    const auto second_value = append_occurrence(SemanticNodeKind::value, 0x201U, 32U);

    /// Adds an unguarded full-width read from the same owner-relative slot.
    /// @param operation LOAD occurrence supporting this read.
    /// @param value Loaded SSA value whose type interpretation is constrained.
    /// @return No value; appends one machine-grounded field observation.
    const auto append_read = [&](std::uint32_t operation, std::uint32_t value) {
        SemanticFieldObservation field;
        field.owner_group = 0U;
        field.byte_offset = 0x10;
        field.access_width_bytes = 4U;
        field.operation_occurrence = operation;
        field.content_occurrence = value;
        field.guard = "true";
        field.strength = SemanticEvidenceStrength::must;
        field.context_id = std::numeric_limits<std::uint32_t>::max();
        model.fields.push_back(std::move(field));
    };
    append_read(first_load, first_value);
    append_read(second_load, second_value);
    model.type_evidence.push_back(SemanticTypeEvidence{
        first_value, SemanticTypeKind::integer, 32U, first_load, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});
    model.type_evidence.push_back(SemanticTypeEvidence{
        second_value, SemanticTypeKind::floating_point, 32U, second_load, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::upper_requirement});

    const auto summary = recode::services::class_recovery::detail::derive_field_slot_type_constraints(
        model, value_widths, constant_values, 8U);
    EXPECT_EQ(summary.candidate_count, 2U);
    EXPECT_EQ(summary.same_function_unguarded_slot_count, 1U);
    EXPECT_EQ(summary.shared_slot_count, 1U);
    EXPECT_EQ(summary.relation_count, 1U);
    ASSERT_EQ(model.relations.size(), 1U);
    const auto& relation = model.relations[0U];
    EXPECT_EQ(relation.kind, SemanticRelationKind::compatible_type);
    EXPECT_EQ(relation.source_occurrence, first_value);
    EXPECT_EQ(relation.destination_occurrence, second_value);
    EXPECT_EQ(relation.context_id, std::numeric_limits<std::uint32_t>::max());
    EXPECT_EQ(relation.strength, SemanticEvidenceStrength::may);
    EXPECT_TRUE(std::ranges::find(relation.support_occurrences, first_load) != relation.support_occurrences.end());
    EXPECT_TRUE(std::ranges::find(relation.support_occurrences, second_load) != relation.support_occurrences.end());
    EXPECT_FALSE(std::ranges::any_of(model.relations, [](const SemanticRelationFact& candidate) {
        return candidate.kind == SemanticRelationKind::exact_bits ||
               candidate.kind == SemanticRelationKind::same_type;
    }));

    recode::services::class_recovery::detail::propagate_type_use_constraints(model, value_widths, 8U);
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == second_value && evidence.kind == SemanticTypeKind::integer &&
               evidence.bound_kind == SemanticTypeBoundKind::lower_alternative &&
               evidence.strength == SemanticEvidenceStrength::may;
    })) << "The first read's produced interpretation contributes an alternative for the same field slot.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == first_value && evidence.kind == SemanticTypeKind::floating_point &&
               evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
               evidence.strength == SemanticEvidenceStrength::may;
    })) << "The second read's consumer requirement constrains the same slot without erasing other alternatives.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [](const SemanticRelationFact& candidate) {
        return candidate.kind == SemanticRelationKind::exact_bits ||
               candidate.kind == SemanticRelationKind::same_type;
    }));

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.field_slot_type_constraints" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.field_slot_type_same_function_unguarded_slot_count" &&
                          std::get_if<std::int64_t>(&attribute.value) &&
                          *std::get_if<std::int64_t>(&attribute.value) == 1;
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Derived context-safe type constraints for shared memory field slots" &&
               std::ranges::any_of(record.fields, [](const telemetry::Field& field) {
                   return field.key == "same_function_unguarded_slot_count" &&
                          std::get_if<std::int64_t>(&field.value) &&
                          *std::get_if<std::int64_t>(&field.value) == 1;
               });
    }));

}

/// Transports field-slot type constraints across machine-derived SameType owner views and matching layouts.
/// @invariants SameType never merges runtime object groups; mismatched offsets, widths, and ambiguous roots cannot
///             create cross-owner field constraints.
TEST(ClassRecoveryTypeCapabilityConstraints, TransportsFieldSlotTypesAcrossMachineSameTypeOwnerViews) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    ProgramSemanticModel model;
    model.model_id = "synthetic-same-type-field-slot-transport";
    model.complete = true;

    std::vector<std::uint32_t> value_widths;
    std::vector<std::uint8_t> constant_values;
    const auto append_occurrence = [&](std::uint32_t function_index, SemanticNodeKind kind,
                                       GlobalDfgId local_id, std::uint32_t width_bits = 0U) {
        const auto occurrence_index = static_cast<std::uint32_t>(model.occurrences.size());
        SemanticOccurrence occurrence;
        occurrence.function_index = function_index;
        occurrence.kind = kind;
        occurrence.local_id = local_id;
        occurrence.value_width_bits = width_bits;
        model.occurrences.push_back(occurrence);
        value_widths.push_back(width_bits);
        constant_values.push_back(0U);
        return occurrence_index;
    };
    struct OwnerFixture final {
        std::uint32_t root{};
        std::vector<std::uint32_t> load_operations;
        std::vector<std::uint32_t> loaded_values;
    };
    const auto append_owner = [&](std::uint32_t group_index, std::uint32_t function_index,
                                  std::optional<std::uint32_t> shared_root, std::int64_t byte_offset,
                                  std::uint32_t access_width_bytes, std::uint32_t read_count = 1U) {
        const auto root = shared_root.value_or(append_occurrence(
            function_index, SemanticNodeKind::value, 0x10U + group_index, 64U));
        SemanticObjectGroup group;
        group.id = group_index;
        group.root_occurrences.push_back(root);
        model.object_groups.push_back(std::move(group));
        OwnerFixture result;
        result.root = root;
        for (std::uint32_t read_index = 0U; read_index < read_count; ++read_index) {
            const auto operation = append_occurrence(
                function_index, SemanticNodeKind::operation,
                0x1000U + group_index * 0x10U + read_index);
            const auto value = append_occurrence(
                function_index, SemanticNodeKind::value,
                0x1001U + group_index * 0x10U + read_index,
                access_width_bytes * 8U);
            SemanticFieldObservation field;
            field.owner_group = group_index;
            field.byte_offset = byte_offset;
            field.access_width_bytes = access_width_bytes;
            field.operation_occurrence = operation;
            field.content_occurrence = value;
            field.guard = "true";
            field.strength = SemanticEvidenceStrength::must;
            field.context_id = std::numeric_limits<std::uint32_t>::max();
            model.fields.push_back(std::move(field));
            result.load_operations.push_back(operation);
            result.loaded_values.push_back(value);
        }
        return result;
    };

    const auto owner_a = append_owner(0U, 0U, std::nullopt, 0x08, 4U, 2U);
    const auto owner_b = append_owner(1U, 1U, std::nullopt, 0x08, 4U);
    const auto offset_mismatch_a = append_owner(2U, 2U, std::nullopt, 0x08, 4U);
    const auto offset_mismatch_b = append_owner(3U, 3U, std::nullopt, 0x10, 4U);
    const auto width_mismatch_a = append_owner(4U, 4U, std::nullopt, 0x08, 4U);
    const auto width_mismatch_b = append_owner(5U, 5U, std::nullopt, 0x08, 8U);
    const auto ambiguous_a = append_owner(6U, 6U, std::nullopt, 0x08, 4U);
    const auto ambiguous_b = append_owner(7U, 7U, std::nullopt, 0x08, 4U);
    static_cast<void>(append_owner(8U, 8U, ambiguous_b.root, 0x08, 4U));
    const auto machine_same_type_a = append_owner(9U, 9U, std::nullopt, 0x08, 4U);
    const auto machine_same_type_b = append_owner(10U, 10U, std::nullopt, 0x08, 4U);

    const auto append_same_type = [&](std::uint32_t left, std::uint32_t right) {
        SemanticRelationFact relation;
        relation.kind = SemanticRelationKind::same_type;
        relation.source_occurrence = std::min(left, right);
        relation.destination_occurrence = std::max(left, right);
        relation.strength = SemanticEvidenceStrength::must;
        relation.support_occurrences = {relation.source_occurrence, relation.destination_occurrence};
        model.relations.push_back(std::move(relation));
    };
    append_same_type(owner_a.root, owner_b.root);
    append_same_type(offset_mismatch_a.root, offset_mismatch_b.root);
    append_same_type(width_mismatch_a.root, width_mismatch_b.root);
    append_same_type(ambiguous_a.root, ambiguous_b.root);
    append_same_type(machine_same_type_a.root, machine_same_type_b.root);

    model.type_evidence.push_back(SemanticTypeEvidence{
        owner_a.loaded_values.front(), SemanticTypeKind::integer, 32U,
        owner_a.load_operations.front(), SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});
    model.type_evidence.push_back(SemanticTypeEvidence{
        owner_b.loaded_values.front(), SemanticTypeKind::floating_point, 32U,
        owner_b.load_operations.front(), SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::upper_requirement});

    const auto summary = recode::services::class_recovery::detail::derive_field_slot_type_constraints(
        model, value_widths, constant_values, 32U,
        recode::services::class_recovery::detail::semantic_field_slot_type_scan_budget,
        recode::services::class_recovery::detail::semantic_field_slot_type_mapping_scan_budget,
        recode::services::class_recovery::detail::semantic_field_slot_type_guard_formula_token_budget,
        recode::services::class_recovery::detail::semantic_field_slot_type_affine_term_budget);

    EXPECT_EQ(summary.same_type_owner_link_count, 2U);
    EXPECT_EQ(summary.same_type_field_relation_count, 2U);
    EXPECT_EQ(summary.same_type_owner_rejection_count, 1U)
        << "A SameType endpoint shared by two candidate owner groups is ambiguous and must not transport fields.";
    EXPECT_EQ(summary.relation_count, 3U)
        << "One local repeated-slot constraint and two SameType-linked owner constraints are emitted.";
    EXPECT_FALSE(model.complete)
        << "Ambiguous SameType owner membership is recorded as an explicit incompleteness frontier.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const auto& frontier) {
        return frontier.reason == "same_type_field_owner_ambiguous";
    }));
    ASSERT_EQ(model.object_groups.size(), 11U);
    ASSERT_EQ(model.relations.size(), 8U);
    const auto transported = std::ranges::find_if(model.relations, [](const auto& relation) {
        return std::ranges::any_of(relation.support_bundles, [](const auto& bundle) {
                   return bundle.rule_id == SemanticRelationRuleId::same_type_field_slot_type_transport;
               });
    });
    ASSERT_NE(transported, model.relations.end());
    EXPECT_EQ(transported->kind, SemanticRelationKind::compatible_type);
    EXPECT_EQ(transported->strength, SemanticEvidenceStrength::may);
    EXPECT_TRUE(std::ranges::find(transported->support_occurrences, owner_a.root) !=
                transported->support_occurrences.end());
    EXPECT_TRUE(std::ranges::find(transported->support_occurrences, owner_b.root) !=
                transported->support_occurrences.end());
    EXPECT_TRUE(std::ranges::find(transported->support_occurrences, owner_a.load_operations.front()) !=
                transported->support_occurrences.end());
    EXPECT_TRUE(std::ranges::find(transported->support_occurrences, owner_b.load_operations.front()) !=
                transported->support_occurrences.end());
    EXPECT_EQ(transported->support_bundles.front().premise_composition, SemanticPremiseComposition::all_of);
    EXPECT_NE(owner_a.root, owner_b.root);
    EXPECT_TRUE(std::ranges::none_of(model.relations, [](const auto& relation) {
        return relation.kind == SemanticRelationKind::same_object ||
               relation.kind == SemanticRelationKind::exact_bits;
    })) << "Field type compatibility must not be promoted to object identity or exact bit equality.";
    EXPECT_EQ(std::ranges::count_if(model.relations, [](const auto& relation) {
        return std::ranges::any_of(relation.support_bundles, [](const auto& bundle) {
            return bundle.rule_id == SemanticRelationRuleId::same_type_field_slot_type_transport;
        });
    }), 2U) << "Only the exact positive field slots emit SameType-dependent constraints; mismatched coordinates are "
               "rejected and ambiguous owner roots remain separate.";

    recode::services::class_recovery::detail::propagate_type_use_constraints(model, value_widths, 16U);
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const auto& evidence) {
        return evidence.subject_occurrence == owner_b.loaded_values.front() &&
               evidence.kind == SemanticTypeKind::integer &&
               evidence.bound_kind == SemanticTypeBoundKind::lower_alternative &&
               evidence.strength == SemanticEvidenceStrength::may;
    })) << "The same field-slot type interpretation reaches the other read without claiming exact value identity.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const auto& evidence) {
        return evidence.subject_occurrence == owner_a.loaded_values.front() &&
               evidence.kind == SemanticTypeKind::floating_point &&
               evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
               evidence.strength == SemanticEvidenceStrength::may;
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        if (span.name != "class_recovery.field_slot_type_constraints")
            return false;
        const auto relations = std::ranges::find(span.attributes,
            "class_recovery.field_slot_type_same_type_field_relation_count", &telemetry::Field::key);
        return relations != span.attributes.end() &&
               std::get_if<std::int64_t>(&relations->value) && *std::get_if<std::int64_t>(&relations->value) == 2;
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Derived context-safe type constraints for shared memory field slots" &&
               std::ranges::any_of(record.fields, [](const auto& field) {
                   return field.key == "same_type_field_relation_count" &&
                          std::get_if<std::int64_t>(&field.value) &&
                          *std::get_if<std::int64_t>(&field.value) == 2;
               });
    }));
}

/// Relates element type uses of one affine array while keeping a distinct stride as a separate shape.
/// @invariants Index occurrences identify dynamic instances and are retained as support, never as SameObject or
///             ExactBits evidence; only equal owner/base/width/stride shapes share an element type constraint.
TEST(ClassRecoveryTypeCapabilityConstraints, RelatesAffineArrayElementTypesByStride) {
    recode::observability::telemetry::SpanCaptureScope spans;
    recode::observability::telemetry::DiagnosticCaptureScope logs;
    ProgramSemanticModel model;
    model.model_id = "synthetic-affine-array-element-types";
    model.complete = true;
    SemanticObjectGroup owner;
    owner.id = 0U;
    model.object_groups.push_back(std::move(owner));

    std::vector<std::uint32_t> value_widths;
    std::vector<std::uint8_t> constant_values;
    const auto append_occurrence = [&](SemanticNodeKind kind, GlobalDfgId local_id,
                                       std::uint32_t width_bits = 0U) {
        const auto index = static_cast<std::uint32_t>(model.occurrences.size());
        model.occurrences.push_back(SemanticOccurrence{0U, kind, local_id});
        value_widths.push_back(width_bits);
        constant_values.push_back(0U);
        return index;
    };
    const auto first_index = append_occurrence(SemanticNodeKind::value, 0x10U, 32U);
    const auto second_index = append_occurrence(SemanticNodeKind::value, 0x20U, 32U);
    const auto first_load = append_occurrence(SemanticNodeKind::operation, 0x100U);
    const auto first_value = append_occurrence(SemanticNodeKind::value, 0x101U, 32U);
    const auto second_load = append_occurrence(SemanticNodeKind::operation, 0x200U);
    const auto second_value = append_occurrence(SemanticNodeKind::value, 0x201U, 32U);
    const auto different_stride_load = append_occurrence(SemanticNodeKind::operation, 0x300U);
    const auto different_stride_value = append_occurrence(SemanticNodeKind::value, 0x301U, 32U);
    const auto two_dimensional_load_a = append_occurrence(SemanticNodeKind::operation, 0x400U);
    const auto two_dimensional_value_a = append_occurrence(SemanticNodeKind::value, 0x401U, 32U);
    const auto two_dimensional_load_b = append_occurrence(SemanticNodeKind::operation, 0x500U);
    const auto two_dimensional_value_b = append_occurrence(SemanticNodeKind::value, 0x501U, 32U);

    const auto append_array_read = [&](std::uint32_t operation, std::uint32_t value,
                                       std::uint32_t index, std::int64_t stride) {
        SemanticFieldObservation field;
        field.owner_group = 0U;
        field.byte_offset = 0x40;
        field.access_width_bytes = 4U;
        field.operation_occurrence = operation;
        field.content_occurrence = value;
        field.guard = "true";
        field.strength = SemanticEvidenceStrength::must;
        field.context_id = std::numeric_limits<std::uint32_t>::max();
        field.array_stride_bytes = stride;
        field.address_terms.push_back(SemanticAddressIndexTerm{index, stride});
        model.fields.push_back(std::move(field));
    };
    append_array_read(first_load, first_value, first_index, 4);
    append_array_read(second_load, second_value, second_index, 4);
    append_array_read(different_stride_load, different_stride_value, first_index, 8);
    const auto append_two_dimensional_array_read = [&](std::uint32_t operation, std::uint32_t value,
                                                        std::vector<SemanticAddressIndexTerm> terms) {
        SemanticFieldObservation field;
        field.owner_group = 0U;
        field.byte_offset = 0x80;
        field.access_width_bytes = 4U;
        field.operation_occurrence = operation;
        field.content_occurrence = value;
        field.guard = "true";
        field.strength = SemanticEvidenceStrength::must;
        field.context_id = std::numeric_limits<std::uint32_t>::max();
        field.address_terms = std::move(terms);
        model.fields.push_back(std::move(field));
    };
    append_two_dimensional_array_read(two_dimensional_load_a, two_dimensional_value_a,
                                      {{first_index, 4}, {second_index, 16}});
    append_two_dimensional_array_read(two_dimensional_load_b, two_dimensional_value_b,
                                      {{second_index, 16}, {first_index, 4}});
    model.type_evidence.push_back(SemanticTypeEvidence{
        first_value, SemanticTypeKind::integer, 32U, first_load, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});
    model.type_evidence.push_back(SemanticTypeEvidence{
        second_value, SemanticTypeKind::floating_point, 32U, second_load, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::upper_requirement});
    model.type_evidence.push_back(SemanticTypeEvidence{
        two_dimensional_value_a, SemanticTypeKind::integer, 32U, two_dimensional_load_a,
        SemanticEvidenceStrength::must, std::numeric_limits<std::uint32_t>::max(),
        SemanticTypeBoundKind::lower_alternative});
    model.type_evidence.push_back(SemanticTypeEvidence{
        two_dimensional_value_b, SemanticTypeKind::floating_point, 32U, two_dimensional_load_b,
        SemanticEvidenceStrength::must, std::numeric_limits<std::uint32_t>::max(),
        SemanticTypeBoundKind::upper_requirement});

    const auto summary = recode::services::class_recovery::detail::derive_field_slot_type_constraints(
        model, value_widths, constant_values, 8U);
    EXPECT_EQ(summary.candidate_count, 5U);
    EXPECT_EQ(summary.affine_candidate_count, 5U);
    EXPECT_EQ(summary.scanned_affine_term_count, 7U);
    EXPECT_EQ(summary.shared_slot_count, 2U);
    EXPECT_EQ(summary.relation_count, 2U);
    ASSERT_EQ(model.relations.size(), 2U);
    const auto relation = model.relations.view(0U);
    EXPECT_EQ(relation.kind, SemanticRelationKind::compatible_type);
    EXPECT_EQ(relation.source_occurrence, first_value);
    EXPECT_EQ(relation.destination_occurrence, second_value);
    EXPECT_TRUE(std::ranges::find(relation.support_occurrences, first_index) != relation.support_occurrences.end());
    EXPECT_TRUE(std::ranges::find(relation.support_occurrences, second_index) != relation.support_occurrences.end());
    const auto two_dimensional_relation = model.relations.view(1U);
    EXPECT_EQ(two_dimensional_relation.kind, SemanticRelationKind::compatible_type);
    EXPECT_EQ(two_dimensional_relation.source_occurrence, two_dimensional_value_a);
    EXPECT_EQ(two_dimensional_relation.destination_occurrence, two_dimensional_value_b);
    EXPECT_TRUE(std::ranges::find(two_dimensional_relation.support_occurrences, first_index) !=
                two_dimensional_relation.support_occurrences.end());
    EXPECT_TRUE(std::ranges::find(two_dimensional_relation.support_occurrences, second_index) !=
                two_dimensional_relation.support_occurrences.end());
    EXPECT_FALSE(std::ranges::find(relation.support_occurrences, different_stride_value) !=
                 relation.support_occurrences.end());
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& candidate) {
        return (candidate.source_occurrence == different_stride_value ||
                candidate.destination_occurrence == different_stride_value) &&
            (candidate.kind == SemanticRelationKind::compatible_type ||
             candidate.kind == SemanticRelationKind::type_assignability ||
             candidate.kind == SemanticRelationKind::same_type ||
             candidate.kind == SemanticRelationKind::exact_bits);
    })) << "A different affine stride remains a separate element shape.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [](const SemanticRelationFact& candidate) {
        return candidate.kind == SemanticRelationKind::exact_bits || candidate.kind == SemanticRelationKind::same_type;
    })) << "Array-element type compatibility does not assert value or nominal identity.";

    recode::services::class_recovery::detail::propagate_type_use_constraints(model, value_widths, 8U);
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == second_value && evidence.kind == SemanticTypeKind::integer &&
               evidence.bound_kind == SemanticTypeBoundKind::lower_alternative &&
               evidence.strength == SemanticEvidenceStrength::may;
    }));
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == first_value && evidence.kind == SemanticTypeKind::floating_point &&
               evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
               evidence.strength == SemanticEvidenceStrength::may;
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.field_slot_type_constraints" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.field_slot_type_affine_candidate_count" &&
                          std::get_if<std::int64_t>(&attribute.value) &&
                          *std::get_if<std::int64_t>(&attribute.value) == 5;
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Derived context-safe type constraints for shared memory field slots" &&
               std::ranges::any_of(record.fields, [](const telemetry::Field& field) {
                   return field.key == "affine_candidate_count" &&
                          std::get_if<std::int64_t>(&field.value) && *std::get_if<std::int64_t>(&field.value) == 5;
               });
    }));

    auto bounded_model = model;
    bounded_model.relations.clear();
    bounded_model.frontiers.clear();
    bounded_model.complete = true;
    const auto bounded = recode::services::class_recovery::detail::derive_field_slot_type_constraints(
        bounded_model, value_widths, constant_values, 8U, 10U, 2'000'000U,
        1'000'000U, 1U);
    EXPECT_EQ(bounded.scanned_affine_term_count, 1U);
    EXPECT_TRUE(bounded.budget_exhausted);
    EXPECT_FALSE(bounded_model.complete);
    EXPECT_TRUE(std::ranges::any_of(bounded_model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "field_slot_type_constraint_budget";
    })) << "Affine shape indexing stops at its independent work budget with an explicit frontier.";
}

/// Verifies slot assignability polarity while preserving older symmetric compatible-type rules.
/// @test A field write is the source and a field read is the destination of a type constraint, not a value equality.
/// @invariants Lower alternatives move from write to read, upper requirements move back, and legacy compatibility
///             constraints remain symmetric without acquiring exact-bit or nominal-type semantics.
TEST(ClassRecoveryTypeCapabilityConstraints, PropagatesTypeBoundsByStoreToLoadDirection) {
    ProgramSemanticModel model;
    model.model_id = "synthetic-directed-slot-type-bounds";
    model.complete = true;
    for (GlobalDfgId local_id = 0U; local_id < 4U; ++local_id)
        model.occurrences.push_back(SemanticOccurrence{0U, SemanticNodeKind::value, local_id});

    /// Adds one compatible-type relation with an explicit producer rule.
    /// @param source Value that supplies a lower alternative or receives a backward upper requirement.
    /// @param destination Value constrained by the relation's directed interpretation.
    /// @param rule Rule that selects directional slot semantics or legacy symmetric compatibility.
    /// @return No value; the synthetic fact model owns the proof recipe.
    const auto append_type_relation = [&](std::uint32_t source, std::uint32_t destination,
                                          SemanticRelationRuleId rule) {
        SemanticRelationFact relation;
        relation.kind = rule == SemanticRelationRuleId::field_slot_type_assignability
            ? SemanticRelationKind::type_assignability : SemanticRelationKind::compatible_type;
        relation.source_occurrence = source;
        relation.destination_occurrence = destination;
        relation.strength = SemanticEvidenceStrength::may;
        relation.guard = "true";
        relation.support_occurrences = {source, destination};
        relation.support_bundles.push_back(SemanticRelationSupportBundle{
            relation.support_occurrences, rule, 1U, SemanticPremiseComposition::all_of,
            relation.support_occurrences});
        model.relations.push_back(std::move(relation));
    };
    append_type_relation(0U, 1U, SemanticRelationRuleId::field_slot_type_assignability);
    append_type_relation(2U, 3U, SemanticRelationRuleId::field_slot_type_compatibility);

    model.type_evidence.push_back(SemanticTypeEvidence{
        0U, SemanticTypeKind::code_pointer, 64U, 0U, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});
    model.type_evidence.push_back(SemanticTypeEvidence{
        1U, SemanticTypeKind::data_pointer, 64U, 1U, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::upper_requirement,
        SemanticPointerAccessCapability::read_pointee});
    model.type_evidence.push_back(SemanticTypeEvidence{
        1U, SemanticTypeKind::integer, 64U, 1U, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});
    model.type_evidence.push_back(SemanticTypeEvidence{
        0U, SemanticTypeKind::boolean_value, 64U, 0U, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::upper_requirement});
    model.type_evidence.push_back(SemanticTypeEvidence{
        2U, SemanticTypeKind::integer, 32U, 2U, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});

    const std::array<std::uint32_t, 4U> value_widths{64U, 64U, 32U, 32U};
    recode::services::class_recovery::detail::propagate_type_use_constraints(model, value_widths, 8U);

    /// Checks whether a bound with the selected semantic role exists at one occurrence.
    /// @param occurrence Durable value occurrence expected to carry the bound.
    /// @param kind Interpretation category whose lower/upper evidence is queried.
    /// @param bound Whether the evidence is a produced alternative or a consumer requirement.
    /// @param capability Pointee effect required by this pointer interpretation.
    /// @return True when the exact contextual fact is present in the propagated model.
    const auto has_evidence = [&](std::uint32_t occurrence, SemanticTypeKind kind,
                                  SemanticTypeBoundKind bound,
                                  SemanticPointerAccessCapability capability =
                                      SemanticPointerAccessCapability::none) {
        return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == occurrence && evidence.kind == kind &&
                   evidence.bound_kind == bound && evidence.pointer_capability == capability;
        });
    };
    EXPECT_TRUE(has_evidence(1U, SemanticTypeKind::code_pointer, SemanticTypeBoundKind::lower_alternative))
        << "A stored value's lower alternative flows forward to the value read from the field slot.";
    EXPECT_TRUE(has_evidence(0U, SemanticTypeKind::data_pointer, SemanticTypeBoundKind::upper_requirement,
                             SemanticPointerAccessCapability::read_pointee))
        << "A loaded pointer's read-pointee requirement constrains possible values written into the slot.";
    EXPECT_FALSE(has_evidence(0U, SemanticTypeKind::integer, SemanticTypeBoundKind::lower_alternative))
        << "An alternative observed after a load cannot flow backward and be fabricated as a stored value.";
    EXPECT_FALSE(has_evidence(1U, SemanticTypeKind::boolean_value, SemanticTypeBoundKind::upper_requirement))
        << "A producer-side upper requirement does not flow forward to a later read.";
    EXPECT_TRUE(has_evidence(3U, SemanticTypeKind::integer, SemanticTypeBoundKind::lower_alternative))
        << "Historical symmetric compatible-type relations retain their documented bidirectional behavior.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_type || relation.kind == SemanticRelationKind::exact_bits;
    })) << "Field-slot assignability is a type constraint, not machine identity or nominal type equality.";
}

/// Carries type evidence across exact subvalue mappings without widening it to the full register or vector.
/// @test A scalar lane relation maps one vector slice to one scalar, while an adjacent lane remains independent.
/// @invariants Range coordinates, type polarity, and weakest certainty survive; out-of-bounds and computed edges
///             cannot carry the evidence.
TEST(ClassRecoveryTypeCapabilityConstraints, PropagatesTypeEvidenceAcrossExactBitRangesWithoutWidening) {
    telemetry::SpanCaptureScope spans;
    ProgramSemanticModel model;
    model.model_id = "synthetic-range-qualified-type-evidence";
    model.complete = true;
    constexpr std::uint32_t wide_value = 0U;
    constexpr std::uint32_t first_lane = 1U;
    constexpr std::uint32_t second_lane = 2U;
    constexpr std::uint32_t invalid_lane = 3U;
    for (GlobalDfgId local_id = 0U; local_id < 4U; ++local_id)
        model.occurrences.push_back(SemanticOccurrence{0U, SemanticNodeKind::value, local_id});

    const auto append_transfer = [&](const SemanticRelationKind kind, const std::uint32_t destination,
                                     const SemanticBitRange source_bits,
                                     const SemanticBitRange destination_bits) {
        SemanticRelationFact relation;
        relation.kind = kind;
        relation.source_occurrence = wide_value;
        relation.destination_occurrence = destination;
        relation.source_bits = source_bits;
        relation.destination_bits = destination_bits;
        relation.strength = SemanticEvidenceStrength::may;
        relation.guard = "true";
        relation.transformation = kind == SemanticRelationKind::exact_bits
            ? SemanticTransformationKind::memory_load : SemanticTransformationKind::computed;
        relation.support_occurrences = {wide_value, destination};
        model.relations.push_back(std::move(relation));
    };
    append_transfer(SemanticRelationKind::exact_bits, first_lane, {32U, 64U}, {0U, 32U});
    append_transfer(SemanticRelationKind::exact_bits, second_lane, {64U, 96U}, {0U, 32U});
    append_transfer(SemanticRelationKind::exact_bits, invalid_lane, {128U, 160U}, {0U, 32U});
    append_transfer(SemanticRelationKind::computed_dependency, invalid_lane, {32U, 64U}, {0U, 32U});

    const auto no_context = std::numeric_limits<std::uint32_t>::max();
    model.type_evidence.push_back(SemanticTypeEvidence{
        wide_value, SemanticTypeKind::integer, 128U, wide_value, SemanticEvidenceStrength::must,
        no_context, SemanticTypeBoundKind::lower_alternative});
    model.type_evidence.push_back(SemanticTypeEvidence{
        first_lane, SemanticTypeKind::floating_point, 32U, first_lane, SemanticEvidenceStrength::must,
        no_context, SemanticTypeBoundKind::upper_requirement});
    model.type_evidence.push_back(SemanticTypeEvidence{
        second_lane, SemanticTypeKind::integer, 32U, second_lane, SemanticEvidenceStrength::must,
        no_context, SemanticTypeBoundKind::upper_requirement});
    model.type_evidence.push_back(SemanticTypeEvidence{
        invalid_lane, SemanticTypeKind::boolean_value, 32U, invalid_lane, SemanticEvidenceStrength::must,
        no_context, SemanticTypeBoundKind::upper_requirement});

    const std::array<std::uint32_t, 4U> value_widths{128U, 32U, 32U, 32U};
    recode::services::class_recovery::detail::propagate_type_use_constraints(model, value_widths, 8U);

    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == wide_value && evidence.kind == SemanticTypeKind::floating_point &&
               evidence.bit_width == 32U && evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
               evidence.subject_bits == SemanticBitRange{32U, 64U} &&
               evidence.strength == SemanticEvidenceStrength::may;
    })) << "The first lane's upper use reaches only bits [32,64) of the 128-bit carrier.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == wide_value && evidence.kind == SemanticTypeKind::integer &&
               evidence.bit_width == 32U && evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
               evidence.subject_bits == SemanticBitRange{64U, 96U} &&
               evidence.strength == SemanticEvidenceStrength::may;
    })) << "The second lane's integer requirement remains separate from the first lane.";
    EXPECT_FALSE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == wide_value && evidence.kind == SemanticTypeKind::floating_point &&
               !evidence.has_explicit_subject_bits();
    })) << "A 32-bit lane use cannot become a whole-vector floating-point claim.";
    EXPECT_FALSE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == wide_value && evidence.kind == SemanticTypeKind::boolean_value;
    })) << "Out-of-bounds bit ranges and computed dependencies do not transfer type evidence.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_type;
    })) << "Range-aware type propagation does not invent nominal equality.";
    const auto solver_span = std::ranges::find(spans.spans(), "class_recovery.value_type_constraints",
                                                &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(solver_span, spans.spans().end());
    const auto range_count = std::ranges::find(solver_span->attributes,
        "class_recovery.type_transfer_range_qualified_evidence_count", &telemetry::Field::key);
    ASSERT_NE(range_count, solver_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&range_count->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&range_count->value), 4)
        << "Telemetry counts two reverse-projected lane requirements and two logical lane views; rejected or "
           "widened transitions are excluded.";
    const auto logical_view_count = std::ranges::find(solver_span->attributes,
        "class_recovery.type_transfer_logical_view_derived_evidence_count", &telemetry::Field::key);
    ASSERT_NE(logical_view_count, solver_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&logical_view_count->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&logical_view_count->value), 2)
        << "The two forward-projected lane interpretations retain distinct logical-view anchors.";
}

/// Verifies explicit type equality transfers whole-value bounds symmetrically but never claims runtime value identity.
/// @test A hypothesis-strength SameType edge shares alternatives/requirements only at equal known widths and compatible contexts.
/// @invariants Width-mismatched or context-conflicting edges stay closed, and type flow creates no ExactBits/SameObject fact.
TEST(ClassRecoveryTypeCapabilityConstraints, PropagatesTypeBoundsAcrossExplicitSameTypeOnlyWhenSound) {
    telemetry::SpanCaptureScope spans;
    ProgramSemanticModel model;
    model.model_id = "synthetic-same-type-type-use-flow";
    model.complete = true;
    constexpr std::array<std::uint32_t, 6U> widths{32U, 32U, 32U, 32U, 32U, 0U};
    for (std::uint32_t occurrence = 0U; occurrence < widths.size(); ++occurrence)
        model.occurrences.push_back(SemanticOccurrence{
            0U, SemanticNodeKind::value, occurrence,
            std::numeric_limits<std::uint32_t>::max(), std::numeric_limits<std::uint32_t>::max(), widths[occurrence]});

    /// Adds an explicit whole-type relation without declaring that endpoint values are bit-identical.
    /// @param source First endpoint of the symmetric type constraint.
    /// @param destination Second endpoint of the symmetric type constraint.
    /// @param context Context that must match any context-qualified type seed.
    const auto append_same_type = [&](std::uint32_t source, std::uint32_t destination, std::uint32_t context) {
        SemanticRelationFact relation;
        relation.kind = SemanticRelationKind::same_type;
        relation.source_occurrence = source;
        relation.destination_occurrence = destination;
        relation.strength = SemanticEvidenceStrength::hypothesis;
        relation.context_id = context;
        relation.guard = "true";
        relation.support_occurrences = {source, destination};
        model.relations.push_back(std::move(relation));
    };
    constexpr auto no_context = std::numeric_limits<std::uint32_t>::max();
    append_same_type(0U, 1U, no_context);
    append_same_type(2U, 3U, 22U);
    append_same_type(4U, 5U, no_context);
    model.type_evidence.push_back(SemanticTypeEvidence{
        0U, SemanticTypeKind::integer, 32U, 0U, SemanticEvidenceStrength::must,
        no_context, SemanticTypeBoundKind::lower_alternative});
    model.type_evidence.push_back(SemanticTypeEvidence{
        1U, SemanticTypeKind::floating_point, 32U, 1U, SemanticEvidenceStrength::must,
        no_context, SemanticTypeBoundKind::upper_requirement});
    model.type_evidence.push_back(SemanticTypeEvidence{
        2U, SemanticTypeKind::boolean_value, 32U, 2U, SemanticEvidenceStrength::must,
        11U, SemanticTypeBoundKind::lower_alternative});
    model.type_evidence.push_back(SemanticTypeEvidence{
        4U, SemanticTypeKind::code_pointer, 32U, 4U, SemanticEvidenceStrength::must,
        no_context, SemanticTypeBoundKind::lower_alternative});

    recode::services::class_recovery::detail::propagate_type_use_constraints(model, widths, 8U);

    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == 1U && evidence.kind == SemanticTypeKind::integer &&
               evidence.bound_kind == SemanticTypeBoundKind::lower_alternative &&
               evidence.strength == SemanticEvidenceStrength::hypothesis;
    })) << "The lower alternative crosses the explicit type-equality edge while retaining its hypothesis certainty.";
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == 0U && evidence.kind == SemanticTypeKind::floating_point &&
               evidence.bound_kind == SemanticTypeBoundKind::upper_requirement &&
               evidence.strength == SemanticEvidenceStrength::hypothesis;
    })) << "The upper requirement flows symmetrically across SameType.";
    EXPECT_FALSE(std::ranges::any_of(model.type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == 3U && evidence.kind == SemanticTypeKind::boolean_value;
    })) << "A context-qualified seed does not cross a conflicting SameType context.";
    EXPECT_FALSE(std::ranges::any_of(model.type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == 5U && evidence.kind == SemanticTypeKind::code_pointer;
    })) << "An unknown-width endpoint cannot transport a type interpretation.";
    EXPECT_EQ(model.relations.size(), 3U);
    EXPECT_FALSE(std::ranges::any_of(model.relations, [](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits || relation.kind == SemanticRelationKind::same_object;
    })) << "Type interpretation flow never synthesizes value or object identity.";

    const auto captured = spans.spans();
    const auto solver_span = std::ranges::find(captured, "class_recovery.value_type_constraints",
                                                &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(solver_span, captured.end());
    const auto same_type_count = std::ranges::find(solver_span->attributes,
        "class_recovery.type_transfer_same_type_relation_count", &telemetry::Field::key);
    ASSERT_NE(same_type_count, solver_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&same_type_count->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&same_type_count->value), 2)
        << "Telemetry counts both equal-width SameType rows before the context-conflicting route is rejected.";
}

/// Checks lower and upper type bounds reach a fixed point through a cyclic assignability component.
/// @test A grounded three-value cycle propagates only along the relation direction and a disconnected cycle stays empty.
/// @invariants Revisited states terminate the worklist; cycles do not create SameType, ExactBits, or unsupported type facts.
TEST(ClassRecoveryTypeCapabilityConstraints, ConvergesDirectionalBoundsAcrossRecursiveAssignabilityCycle) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    ProgramSemanticModel model;
    model.model_id = "synthetic-cyclic-type-assignability";
    model.complete = true;
    for (GlobalDfgId local_id = 0U; local_id < 6U; ++local_id)
        model.occurrences.push_back(SemanticOccurrence{0U, SemanticNodeKind::value, local_id});

    /// Adds one directed may-assignability edge inside a synthetic recursive type constraint SCC.
    /// @param source Value whose produced lower alternatives may reach the destination.
    /// @param destination Value whose upper requirements may flow back to the source.
    /// @return No value; retains a minimal producer bundle for the constraint.
    const auto append_assignability = [&](std::uint32_t source, std::uint32_t destination) {
        SemanticRelationFact relation;
        relation.kind = SemanticRelationKind::type_assignability;
        relation.source_occurrence = source;
        relation.destination_occurrence = destination;
        relation.strength = SemanticEvidenceStrength::may;
        relation.guard = "true";
        relation.support_occurrences = {source, destination};
        relation.support_bundles.push_back(SemanticRelationSupportBundle{
            relation.support_occurrences, SemanticRelationRuleId::field_slot_type_assignability, 1U,
            SemanticPremiseComposition::all_of, relation.support_occurrences});
        model.relations.push_back(std::move(relation));
    };
    append_assignability(0U, 1U);
    append_assignability(1U, 2U);
    append_assignability(2U, 0U);
    append_assignability(3U, 4U);
    append_assignability(4U, 5U);
    append_assignability(5U, 3U);
    model.type_evidence.push_back(SemanticTypeEvidence{
        0U, SemanticTypeKind::integer, 32U, 0U, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});
    model.type_evidence.push_back(SemanticTypeEvidence{
        0U, SemanticTypeKind::floating_point, 32U, 0U, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::upper_requirement});

    const std::array<std::uint32_t, 6U> value_widths{32U, 32U, 32U, 32U, 32U, 32U};
    recode::services::class_recovery::detail::propagate_type_use_constraints(model, value_widths, 8U);

    /// Finds a type bound only when its subject, interpretation, and polarity match the expected fixed-point member.
    /// @param occurrence Value occurrence expected to carry the propagated type fact.
    /// @param kind Type interpretation carried around the SCC.
    /// @param bound Produced alternative or consumer requirement.
    /// @return True when the exact lower/upper fact exists in the model.
    const auto has_bound = [&](std::uint32_t occurrence, SemanticTypeKind kind, SemanticTypeBoundKind bound) {
        return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == occurrence && evidence.kind == kind &&
                   evidence.bound_kind == bound;
        });
    };
    for (std::uint32_t occurrence = 0U; occurrence < 3U; ++occurrence) {
        EXPECT_TRUE(has_bound(occurrence, SemanticTypeKind::integer,
                              SemanticTypeBoundKind::lower_alternative));
        EXPECT_TRUE(has_bound(occurrence, SemanticTypeKind::floating_point,
                              SemanticTypeBoundKind::upper_requirement));
    }
    for (std::uint32_t occurrence = 3U; occurrence < 6U; ++occurrence) {
        EXPECT_FALSE(has_bound(occurrence, SemanticTypeKind::integer,
                               SemanticTypeBoundKind::lower_alternative));
        EXPECT_FALSE(has_bound(occurrence, SemanticTypeKind::floating_point,
                               SemanticTypeBoundKind::upper_requirement));
    }
    EXPECT_TRUE(model.complete);
    EXPECT_EQ(model.type_evidence.size(), 6U);
    EXPECT_FALSE(std::ranges::any_of(model.relations, [](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_type || relation.kind == SemanticRelationKind::exact_bits;
    })) << "Constraint-cycle convergence must preserve the distinction between type use and value identity.";

    const auto captured_spans = spans.spans();
    const auto span = std::ranges::find_if(captured_spans, [](const auto& record) {
        return record.name == "class_recovery.value_type_constraints";
    });
    ASSERT_NE(span, captured_spans.end());
    /// Reads one aggregate integer metric emitted for the bounded type-use worklist.
    /// @param name Fully qualified span attribute key.
    /// @return Captured metric, or no value when the attribute is absent or has the wrong representation.
    const auto metric = [&](std::string_view name) -> std::optional<std::int64_t> {
        const auto found = std::ranges::find_if(span->attributes, [&](const telemetry::Field& attribute) {
            return attribute.key == name;
        });
        if (found == span->attributes.end())
            return std::nullopt;
        if (const auto* value = std::get_if<std::int64_t>(&found->value))
            return *value;
        return std::nullopt;
    };
    EXPECT_EQ(metric("class_recovery.type_transfer_processed_state_count"), 6);
    EXPECT_EQ(metric("class_recovery.type_transfer_candidate_transition_count"), 6);
    EXPECT_EQ(metric("class_recovery.type_transfer_deduplicated_transition_count"), 2);
    EXPECT_EQ(metric("class_recovery.type_transfer_depth_frontier_count"), 0);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Propagated machine type uses through exact value and call alternatives" &&
               std::ranges::any_of(record.fields, [](const telemetry::Field& field) {
                   return field.key == "deduplicated_transition_count" &&
                          std::get_if<std::int64_t>(&field.value) &&
                          *std::get_if<std::int64_t>(&field.value) == 2;
               });
    })) << "The aggregate log exposes cycle/convergence deduplication without per-edge logging.";
}

/// Keeps already-supported direct type facts out of the bounded propagation-state budget.
/// @test A three-value exact-transfer chain has direct evidence at every endpoint and therefore needs no worklist states.
/// @invariants Local evidence remains queryable, duplicate direct rows retain their facts, and a zero state budget does
///             not mark a fully covered component partial.
TEST(ClassRecoveryTypeCapabilityConstraints, PrunesDirectSeedsWhoseExactDestinationsAreAlreadyCovered) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    ProgramSemanticModel model;
    model.model_id = "synthetic-covered-direct-type-seeds";
    model.complete = true;
    for (GlobalDfgId local_id = 0U; local_id < 3U; ++local_id)
        model.occurrences.push_back(SemanticOccurrence{0U, SemanticNodeKind::value, local_id});

    /// Adds one full-width exact value transfer.
    /// @param source Producer value occurrence.
    /// @param destination Value occurrence with the same exact machine bits.
    /// @return No value; appends canonical exact-bit relation evidence.
    const auto append_exact_transfer = [&](const std::uint32_t source, const std::uint32_t destination) {
        SemanticRelationFact relation;
        relation.kind = SemanticRelationKind::exact_bits;
        relation.source_occurrence = source;
        relation.destination_occurrence = destination;
        relation.source_bits = SemanticBitRange{0U, 32U};
        relation.destination_bits = SemanticBitRange{0U, 32U};
        relation.transformation = SemanticTransformationKind::exact_identity;
        relation.strength = SemanticEvidenceStrength::must;
        relation.guard = "true";
        relation.support_occurrences = {source, destination};
        model.relations.push_back(std::move(relation));
    };
    append_exact_transfer(0U, 1U);
    append_exact_transfer(1U, 2U);
    for (std::uint32_t occurrence = 0U; occurrence < 3U; ++occurrence) {
        model.type_evidence.push_back(SemanticTypeEvidence{
            occurrence, SemanticTypeKind::integer, 32U, occurrence, SemanticEvidenceStrength::must,
            std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});
    }
    // Preserve a weaker duplicate in the model while requiring the compact direct index to prefer the MUST row.
    model.type_evidence.push_back(SemanticTypeEvidence{
        1U, SemanticTypeKind::integer, 32U, 1U, SemanticEvidenceStrength::may,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});

    const std::array<std::uint32_t, 3U> value_widths{32U, 32U, 32U};
    recode::services::class_recovery::detail::SemanticTypeTransferWorkBudget work_budget;
    work_budget.states = 0U;
    work_budget.transitions = 8U;
    recode::services::class_recovery::detail::propagate_type_use_constraints(model, value_widths, 8U, work_budget);

    EXPECT_TRUE(model.complete);
    EXPECT_EQ(model.type_evidence.size(), 4U)
        << "A covered local type fact is retained as-is; propagation must not append a redundant copy.";
    EXPECT_TRUE(std::ranges::none_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "type_transfer_state_budget" ||
               frontier.reason == "type_transfer_transition_budget";
    }));

    const auto captured_spans = spans.spans();
    const auto span = std::ranges::find_if(captured_spans, [](const auto& record) {
        return record.name == "class_recovery.value_type_constraints";
    });
    ASSERT_NE(span, captured_spans.end());
    const auto metric = [&](const std::string_view name) -> std::optional<std::int64_t> {
        const auto found = std::ranges::find_if(span->attributes, [&](const telemetry::Field& attribute) {
            return attribute.key == name;
        });
        if (found == span->attributes.end())
            return std::nullopt;
        if (const auto* value = std::get_if<std::int64_t>(&found->value))
            return *value;
        return std::nullopt;
    };
    EXPECT_EQ(metric("class_recovery.type_transfer_direct_seed_evidence_row_count"), 4);
    EXPECT_EQ(metric("class_recovery.type_transfer_direct_seed_state_count"), 3);
    EXPECT_EQ(metric("class_recovery.type_transfer_seed_without_uncovered_transfer_count"), 3);
    EXPECT_EQ(metric("class_recovery.type_transfer_seed_count"), 0);
    EXPECT_EQ(metric("class_recovery.type_transfer_unique_state_count"), 0);
    EXPECT_EQ(metric("class_recovery.type_transfer_processed_state_count"), 0);
    EXPECT_EQ(metric("class_recovery.type_transfer_candidate_transition_count"), 0);
    EXPECT_EQ(metric("class_recovery.type_transfer_seed_pruning_transition_check_count"), 4);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Propagated machine type uses through exact value and call alternatives" &&
               std::ranges::any_of(record.fields, [](const telemetry::Field& field) {
                   return field.key == "seed_without_uncovered_transfer_count" &&
                          std::get_if<std::int64_t>(&field.value) &&
                          *std::get_if<std::int64_t>(&field.value) == 3;
               });
    })) << "The one aggregate log records when direct type evidence avoided propagation work.";
}

/// Keeps whole-model relation and direct-seed scan caps above the documented L11 density projection.
/// @test Twenty repetitions of the 10k density fixture's measured inventories fit below each hard cap.
/// @invariants Resource bounds remain finite while the required 200k density fixture is not truncated by solver caps.
TEST(ClassRecoveryTypeCapabilityConstraints, DensityCapsCoverTheTwoHundredThousandFunctionTier) {
    constexpr std::uint64_t representative_density_function_count{10'000U};
    constexpr std::uint64_t dense_release_function_count{200'000U};
    constexpr std::uint64_t representative_relation_rows{1'040'000U};
    constexpr std::uint64_t representative_type_evidence_rows{510'000U};
    constexpr auto scale = dense_release_function_count / representative_density_function_count;
    constexpr auto projected_relation_rows = representative_relation_rows * scale;
    constexpr auto projected_type_evidence_rows = representative_type_evidence_rows * scale;

    EXPECT_EQ(scale, 20U);
    EXPECT_EQ(projected_relation_rows, 20'800'000U);
    EXPECT_EQ(projected_type_evidence_rows, 10'200'000U);
    const auto projected_budget = recode::services::class_recovery::detail::
        semantic_type_transfer_work_budget_for_inventory(
            dense_release_function_count, dense_release_function_count, projected_relation_rows,
            projected_type_evidence_rows);
    EXPECT_GE(recode::services::class_recovery::detail::semantic_type_transfer_relation_row_hard_cap,
              projected_relation_rows);
    EXPECT_GE(recode::services::class_recovery::detail::semantic_type_transfer_seed_row_hard_cap,
              projected_type_evidence_rows);
    EXPECT_LE(recode::services::class_recovery::detail::semantic_type_transfer_relation_row_hard_cap, 25'000'000U);
    EXPECT_LE(recode::services::class_recovery::detail::semantic_type_transfer_seed_row_hard_cap, 15'000'000U);
    EXPECT_EQ(projected_budget.relation_rows, projected_relation_rows);
    EXPECT_EQ(projected_budget.relations, projected_relation_rows);
    EXPECT_EQ(projected_budget.transitions, 41'600'000U);
    EXPECT_EQ(projected_budget.seed_pruning_transitions, 41'600'000U);
    EXPECT_EQ(projected_budget.seed_rows, projected_type_evidence_rows);
    EXPECT_EQ(projected_budget.states,
              recode::services::class_recovery::detail::semantic_type_transfer_scaled_state_hard_cap);

    const auto clipped_budget = recode::services::class_recovery::detail::
        semantic_type_transfer_work_budget_for_inventory(
            dense_release_function_count, dense_release_function_count, 40'000'000U, 30'000'000U);
    EXPECT_EQ(clipped_budget.relation_rows, 25'000'000U);
    EXPECT_EQ(clipped_budget.relations, 25'000'000U);
    EXPECT_EQ(clipped_budget.transitions, 50'000'000U);
    EXPECT_EQ(clipped_budget.seed_rows, 15'000'000U);
    EXPECT_EQ(clipped_budget.states,
              recode::services::class_recovery::detail::semantic_type_transfer_scaled_state_hard_cap);
}

/// Ensures a recursive type-use path stops at its configured bound and exposes the omitted continuation.
/// @test A three-value assignability chain with depth one derives one bound and reports the unresolved next value.
/// @invariants A work limit cannot silently make a partial constraint component appear complete.
TEST(ClassRecoveryTypeCapabilityConstraints, ReportsFrontierWhenRecursiveConstraintPathExceedsBound) {
    ProgramSemanticModel model;
    model.model_id = "synthetic-bounded-type-assignability";
    model.complete = true;
    for (GlobalDfgId local_id = 0U; local_id < 3U; ++local_id)
        model.occurrences.push_back(SemanticOccurrence{0U, SemanticNodeKind::value, local_id});

    /// Adds a directed assignability edge used by the bounded-path regression.
    /// @param source Producer value occurrence.
    /// @param destination Consumer value occurrence.
    /// @return No value; appends one supported type constraint.
    const auto append_assignability = [&](std::uint32_t source, std::uint32_t destination) {
        SemanticRelationFact relation;
        relation.kind = SemanticRelationKind::type_assignability;
        relation.source_occurrence = source;
        relation.destination_occurrence = destination;
        relation.strength = SemanticEvidenceStrength::may;
        relation.guard = "true";
        relation.support_occurrences = {source, destination};
        relation.support_bundles.push_back(SemanticRelationSupportBundle{
            relation.support_occurrences, SemanticRelationRuleId::field_slot_type_assignability, 1U,
            SemanticPremiseComposition::all_of, relation.support_occurrences});
        model.relations.push_back(std::move(relation));
    };
    append_assignability(0U, 1U);
    append_assignability(1U, 2U);
    model.type_evidence.push_back(SemanticTypeEvidence{
        0U, SemanticTypeKind::integer, 32U, 0U, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});
    const std::array<std::uint32_t, 3U> value_widths{32U, 32U, 32U};

    recode::services::class_recovery::detail::propagate_type_use_constraints(model, value_widths, 1U);

    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == 1U && evidence.kind == SemanticTypeKind::integer &&
               evidence.bound_kind == SemanticTypeBoundKind::lower_alternative;
    }));
    EXPECT_FALSE(std::ranges::any_of(model.type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == 2U && evidence.kind == SemanticTypeKind::integer &&
               evidence.bound_kind == SemanticTypeBoundKind::lower_alternative;
    }));
    EXPECT_FALSE(model.complete);
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "type_transfer_depth" && frontier.occurrence == std::optional<std::uint32_t>{2U};
    }));
}

/// Enforces independent cardinality limits for relation indexing, solver states, and edge visits.
/// @test Small fact models exhaust each limit while a disconnected local seed remains outside the transfer worklist.
/// @invariants Every exhausted limit marks the model partial, names the first omitted occurrence, and reports bounded
///             work in one aggregate span/log; no ExactBits or SameType relation is synthesized.
TEST(ClassRecoveryTypeCapabilityConstraints, BoundsTypeUseTransferWorkAndReportsFrontiers) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;

    /// Creates a model with dense value occurrences for one isolated work-budget scenario.
    /// @param value_count Number of synthetic SSA values.
    /// @return Complete model whose rows contain no source-language identity claims.
    const auto make_model = [](std::uint32_t value_count) {
        ProgramSemanticModel model;
        model.model_id = "synthetic-type-transfer-work-budget";
        model.complete = true;
        for (GlobalDfgId local_id = 0U; local_id < value_count; ++local_id)
            model.occurrences.push_back(SemanticOccurrence{0U, SemanticNodeKind::value, local_id});
        return model;
    };

    /// Adds a MAY shared-type constraint between two exact-width values.
    /// @param model Model that owns both values.
    /// @param source First endpoint.
    /// @param destination Second endpoint.
    /// @return No value; appends the relation row to the model.
    const auto append_compatibility = [](ProgramSemanticModel& model, std::uint32_t source,
                                         std::uint32_t destination) {
        SemanticRelationFact relation;
        relation.kind = SemanticRelationKind::compatible_type;
        relation.source_occurrence = source;
        relation.destination_occurrence = destination;
        relation.strength = SemanticEvidenceStrength::may;
        relation.guard = "true";
        model.relations.push_back(std::move(relation));
    };

    /// Adds a grounded integer lower alternative to one value.
    /// @param model Model that owns the value.
    /// @param occurrence Value receiving the seed.
    /// @return No value; appends one exact-width type-use fact.
    const auto append_integer_seed = [](ProgramSemanticModel& model, std::uint32_t occurrence) {
        model.type_evidence.push_back(SemanticTypeEvidence{
            occurrence, SemanticTypeKind::integer, 32U, occurrence, SemanticEvidenceStrength::must,
            std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});
    };
    const auto has_integer_lower = [](const ProgramSemanticModel& model, std::uint32_t occurrence) {
        return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == occurrence && evidence.kind == SemanticTypeKind::integer &&
                evidence.bound_kind == SemanticTypeBoundKind::lower_alternative;
        });
    };
    const std::array<std::uint32_t, 4U> widths{32U, 32U, 32U, 32U};

    // Relation-row truncation still solves the complete indexed prefix and identifies the next row.
    auto relation_limited = make_model(4U);
    append_compatibility(relation_limited, 0U, 1U);
    append_compatibility(relation_limited, 2U, 3U);
    append_integer_seed(relation_limited, 0U);
    recode::services::class_recovery::detail::SemanticTypeTransferWorkBudget relation_budget;
    relation_budget.relation_rows = 1U;
    recode::services::class_recovery::detail::propagate_type_use_constraints(
        relation_limited, widths, 8U, relation_budget);
    EXPECT_TRUE(has_integer_lower(relation_limited, 1U));
    EXPECT_FALSE(has_integer_lower(relation_limited, 3U));
    EXPECT_FALSE(relation_limited.complete);
    EXPECT_TRUE(std::ranges::any_of(relation_limited.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "type_transfer_relation_row_budget" &&
            frontier.occurrence == std::optional<std::uint32_t>{2U};
    }));

    // Eligible-relation truncation limits the duplicated worklist adjacency independently of row scanning.
    auto transfer_relation_limited = make_model(4U);
    append_compatibility(transfer_relation_limited, 0U, 1U);
    append_compatibility(transfer_relation_limited, 2U, 3U);
    append_integer_seed(transfer_relation_limited, 0U);
    recode::services::class_recovery::detail::SemanticTypeTransferWorkBudget transfer_relation_budget;
    transfer_relation_budget.relations = 1U;
    recode::services::class_recovery::detail::propagate_type_use_constraints(
        transfer_relation_limited, widths, 8U, transfer_relation_budget);
    EXPECT_TRUE(has_integer_lower(transfer_relation_limited, 1U));
    EXPECT_FALSE(has_integer_lower(transfer_relation_limited, 3U));
    EXPECT_FALSE(transfer_relation_limited.complete);
    EXPECT_TRUE(std::ranges::any_of(transfer_relation_limited.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "type_transfer_relation_budget" &&
            frontier.occurrence == std::optional<std::uint32_t>{2U};
    }));

    // Duplicate or numerous type-use seeds cannot make solver initialization scan an unbounded evidence table.
    auto seed_limited = make_model(4U);
    append_compatibility(seed_limited, 0U, 1U);
    append_compatibility(seed_limited, 2U, 3U);
    append_integer_seed(seed_limited, 0U);
    append_integer_seed(seed_limited, 2U);
    recode::services::class_recovery::detail::SemanticTypeTransferWorkBudget seed_budget;
    seed_budget.seed_rows = 1U;
    recode::services::class_recovery::detail::propagate_type_use_constraints(
        seed_limited, widths, 8U, seed_budget);
    EXPECT_TRUE(has_integer_lower(seed_limited, 1U));
    EXPECT_FALSE(has_integer_lower(seed_limited, 3U));
    EXPECT_FALSE(seed_limited.complete);
    EXPECT_TRUE(std::ranges::any_of(seed_limited.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "type_transfer_seed_row_budget" &&
            frontier.occurrence == std::optional<std::uint32_t>{2U};
    }));

    // The distinct-state cap retains a seed but refuses the first state beyond the fixed budget.
    auto state_limited = make_model(4U);
    append_compatibility(state_limited, 0U, 1U);
    append_integer_seed(state_limited, 0U);
    recode::services::class_recovery::detail::SemanticTypeTransferWorkBudget state_budget;
    state_budget.states = 1U;
    recode::services::class_recovery::detail::propagate_type_use_constraints(
        state_limited, widths, 8U, state_budget);
    EXPECT_FALSE(has_integer_lower(state_limited, 1U));
    EXPECT_FALSE(state_limited.complete);
    EXPECT_TRUE(std::ranges::any_of(state_limited.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "type_transfer_state_budget" &&
            frontier.occurrence == std::optional<std::uint32_t>{1U};
    }));

    // Transition truncation preserves the first deterministic branch but leaves the second explicitly open.
    auto transition_limited = make_model(4U);
    append_compatibility(transition_limited, 0U, 1U);
    append_compatibility(transition_limited, 0U, 2U);
    append_integer_seed(transition_limited, 0U);
    recode::services::class_recovery::detail::SemanticTypeTransferWorkBudget transition_budget;
    transition_budget.transitions = 1U;
    recode::services::class_recovery::detail::propagate_type_use_constraints(
        transition_limited, widths, 8U, transition_budget);
    EXPECT_TRUE(has_integer_lower(transition_limited, 1U));
    EXPECT_FALSE(has_integer_lower(transition_limited, 2U));
    EXPECT_FALSE(transition_limited.complete);
    EXPECT_TRUE(std::ranges::any_of(transition_limited.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "type_transfer_transition_budget" &&
            frontier.occurrence == std::optional<std::uint32_t>{2U};
    }));

    // Disconnected local type evidence is still retained on the model but does not consume propagated-state budget.
    auto isolated_seed_model = make_model(3U);
    append_compatibility(isolated_seed_model, 1U, 2U);
    append_integer_seed(isolated_seed_model, 0U);
    append_integer_seed(isolated_seed_model, 1U);
    recode::services::class_recovery::detail::SemanticTypeTransferWorkBudget isolated_seed_budget;
    isolated_seed_budget.states = 2U;
    recode::services::class_recovery::detail::propagate_type_use_constraints(
        isolated_seed_model, widths, 8U, isolated_seed_budget);
    EXPECT_TRUE(isolated_seed_model.complete);
    EXPECT_TRUE(has_integer_lower(isolated_seed_model, 0U));
    EXPECT_TRUE(has_integer_lower(isolated_seed_model, 2U));
    EXPECT_TRUE(std::ranges::none_of(isolated_seed_model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "type_transfer_state_budget" ||
            frontier.reason == "type_transfer_seed_row_budget";
    }));

    EXPECT_FALSE(std::ranges::any_of(transition_limited.relations, [](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_type || relation.kind == SemanticRelationKind::exact_bits;
    }));

    const auto captured_spans = spans.spans();
    const auto has_boolean_attribute = [&](std::string_view name) {
        return std::ranges::any_of(captured_spans, [&](const auto& record) {
            return record.name == "class_recovery.value_type_constraints" &&
                std::ranges::any_of(record.attributes, [&](const telemetry::Field& attribute) {
                    const auto* value = std::get_if<bool>(&attribute.value);
                    return attribute.key == name && value && *value;
                });
        });
    };
    EXPECT_TRUE(has_boolean_attribute("class_recovery.type_transfer_relation_row_budget_exhausted"));
    EXPECT_TRUE(has_boolean_attribute("class_recovery.type_transfer_relation_budget_exhausted"));
    EXPECT_TRUE(has_boolean_attribute("class_recovery.type_transfer_seed_row_budget_exhausted"));
    EXPECT_TRUE(has_boolean_attribute("class_recovery.type_transfer_state_budget_exhausted"));
    EXPECT_TRUE(has_boolean_attribute("class_recovery.type_transfer_transition_budget_exhausted"));
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const auto& record) {
        return record.name == "class_recovery.value_type_constraints" &&
            std::ranges::any_of(record.attributes, [](const telemetry::Field& attribute) {
                const auto* value = std::get_if<std::int64_t>(&attribute.value);
                return attribute.key == "class_recovery.type_transfer_isolated_seed_evidence_count" &&
                    value && *value == 1;
            });
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
            record.message == "Propagated machine type uses through exact value and call alternatives" &&
            std::ranges::any_of(record.fields, [](const telemetry::Field& field) {
                const auto* value = std::get_if<bool>(&field.value);
                return field.key == "transition_budget_exhausted" && value && *value;
            });
    }));
}

/// Propagates type requirements through one exact packed lane while keeping an adjacent bitfield independent.
/// Exact coordinate equality is required before the shared-slot solver may connect a STORE value to a LOAD value.
TEST(ClassRecoveryTypeCapabilityConstraints, PropagatesTypeUseAcrossMatchingPackedFieldCoordinates) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    ProgramSemanticModel model;
    model.model_id = "synthetic-packed-field-type-constraints";
    model.complete = true;
    SemanticObjectGroup owner;
    owner.id = 0U;
    model.object_groups.push_back(std::move(owner));
    std::vector<std::uint32_t> value_widths;
    std::vector<std::uint8_t> constant_values;
    /// Adds an operation/value occurrence and its parallel machine metadata.
    /// @param function_index Function-local identity for this occurrence.
    /// @param kind Whether this row represents an operation or an SSA value.
    /// @param local_id Synthetic graph-local handle unique inside its function.
    /// @param width_bits Value width, or zero for an operation.
    /// @return Dense semantic occurrence index assigned to the new row.
    const auto append_occurrence = [&](std::uint32_t function_index, SemanticNodeKind kind,
                                       GlobalDfgId local_id, std::uint32_t width_bits = 0U) {
        const auto index = static_cast<std::uint32_t>(model.occurrences.size());
        model.occurrences.push_back(SemanticOccurrence{function_index, kind, local_id});
        value_widths.push_back(width_bits);
        constant_values.push_back(0U);
        return index;
    };
    const auto store_operation = append_occurrence(0U, SemanticNodeKind::operation, 10U);
    const auto stored_value = append_occurrence(0U, SemanticNodeKind::value, 11U, 8U);
    const auto load_operation = append_occurrence(1U, SemanticNodeKind::operation, 20U);
    const auto loaded_value = append_occurrence(1U, SemanticNodeKind::value, 21U, 8U);
    const auto adjacent_load = append_occurrence(2U, SemanticNodeKind::operation, 30U);
    const auto adjacent_value = append_occurrence(2U, SemanticNodeKind::value, 31U, 8U);
    /// Adds one packed field observation and its exact logical-to-physical map.
    /// @param operation Supporting LOAD or STORE operation occurrence.
    /// @param value Logical eight-bit value carrying the selected field.
    /// @param write Whether the memory observation stores this value.
    /// @param memory_bits Physical lane selected from the two-byte container.
    /// @return No value; appends a canonical owner-relative packed field fact.
    const auto append_packed_field = [&](std::uint32_t operation, std::uint32_t value, bool write,
                                         SemanticBitRange memory_bits) {
        SemanticFieldObservation field;
        field.owner_group = 0U;
        field.byte_offset = 0x10;
        field.access_width_bytes = 2U;
        field.logical_bits = memory_bits;
        field.bit_mappings.push_back(SemanticBitRangeMapping{{0U, 4U}, memory_bits});
        field.operation_occurrence = operation;
        field.content_occurrence = value;
        field.guard = "true";
        field.is_write = write;
        model.fields.push_back(std::move(field));
    };
    const SemanticBitRange stored_lane{4U, 8U};
    const SemanticBitRange adjacent_lane{8U, 12U};
    append_packed_field(store_operation, stored_value, true, stored_lane);
    append_packed_field(load_operation, loaded_value, false, stored_lane);
    append_packed_field(adjacent_load, adjacent_value, false, adjacent_lane);
    model.type_evidence.push_back(SemanticTypeEvidence{
        stored_value, SemanticTypeKind::integer, 8U, store_operation, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});
    model.type_evidence.push_back(SemanticTypeEvidence{
        loaded_value, SemanticTypeKind::floating_point, 8U, load_operation, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::upper_requirement});
    auto bounded_input = model;

    const auto summary = recode::services::class_recovery::detail::derive_field_slot_type_constraints(
        model, value_widths, constant_values, 16U);
    ASSERT_EQ(summary.candidate_count, 3U);
    EXPECT_EQ(summary.packed_candidate_count, 3U);
    EXPECT_EQ(summary.scanned_bit_mapping_count, 3U);
    EXPECT_EQ(summary.shared_slot_count, 1U);
    EXPECT_EQ(summary.relation_count, 1U);
    EXPECT_EQ(summary.assignability_relation_count, 1U);
    ASSERT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& candidate) {
        return candidate.kind == SemanticRelationKind::type_assignability &&
               candidate.source_occurrence == stored_value && candidate.destination_occurrence == loaded_value &&
               std::ranges::any_of(candidate.support_bundles, [](const SemanticRelationSupportBundle& bundle) {
                   return bundle.rule_id == SemanticRelationRuleId::field_slot_type_assignability;
               });
    })) << "Only the matching packed read/write coordinate pair creates the directed relation.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& candidate) {
        return candidate.source_occurrence == adjacent_value || candidate.destination_occurrence == adjacent_value;
    })) << "The adjacent lane in the same word must remain a different logical field slot.";

    recode::services::class_recovery::detail::propagate_type_use_constraints(model, value_widths, 8U);
    const auto has_type = [&](std::uint32_t value, SemanticTypeKind kind, SemanticTypeBoundKind bound) {
        return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == value && evidence.kind == kind && evidence.bound_kind == bound;
        });
    };
    EXPECT_TRUE(has_type(loaded_value, SemanticTypeKind::integer, SemanticTypeBoundKind::lower_alternative));
    EXPECT_TRUE(has_type(stored_value, SemanticTypeKind::floating_point, SemanticTypeBoundKind::upper_requirement));
    EXPECT_FALSE(has_type(adjacent_value, SemanticTypeKind::integer, SemanticTypeBoundKind::lower_alternative));
    EXPECT_FALSE(std::ranges::any_of(model.relations, [](const SemanticRelationFact& candidate) {
        return candidate.kind == SemanticRelationKind::exact_bits || candidate.kind == SemanticRelationKind::same_type;
    })) << "Packed type compatibility does not assert exact value identity or nominal type equality.";

    const auto budget = recode::services::class_recovery::detail::derive_field_slot_type_constraints(
        bounded_input, value_widths, constant_values, 16U, 64U, 2U);
    EXPECT_TRUE(budget.budget_exhausted);
    EXPECT_EQ(budget.scanned_bit_mapping_count, 2U);
    EXPECT_EQ(budget.packed_candidate_count, 2U);
    EXPECT_FALSE(bounded_input.complete);
    EXPECT_TRUE(std::ranges::any_of(bounded_input.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "field_slot_type_constraint_budget";
    })) << "The packed-coordinate work cap leaves an explicit incomplete frontier.";

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.field_slot_type_constraints" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.field_slot_type_packed_candidate_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 3;
               }) &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.field_slot_type_scanned_bit_mapping_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 3;
               });
    })) << "Aggregate telemetry exposes accepted packed rows and mapping work.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Derived context-safe type constraints for shared memory field slots";
    }));
}

/// Carries distinct pointee read and write requirements backward across a directed field-slot assignment.
/// The requirements constrain the pointer stored in the slot without merging its memory identity or effect roles.
TEST(ClassRecoveryTypeCapabilityConstraints, CarriesPointeeRequirementsAcrossFieldAssignability) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    ProgramSemanticModel model;
    model.model_id = "synthetic-field-pointer-capability-constraints";
    model.complete = true;
    SemanticObjectGroup owner;
    owner.id = 0U;
    model.object_groups.push_back(std::move(owner));

    std::vector<std::uint32_t> value_widths;
    std::vector<std::uint8_t> constant_values;
    /// Adds one synthetic graph occurrence and its parallel storage metadata.
    /// @param function_index Function-local identity for the occurrence.
    /// @param kind Operation or SSA value row kind.
    /// @param local_id Graph-local identity unique in the selected function.
    /// @param width_bits Exact machine width, or zero for an operation.
    /// @return Dense model occurrence index assigned to this row.
    const auto append_occurrence = [&](std::uint32_t function_index, SemanticNodeKind kind,
                                       GlobalDfgId local_id, std::uint32_t width_bits = 0U) {
        const auto index = static_cast<std::uint32_t>(model.occurrences.size());
        model.occurrences.push_back(SemanticOccurrence{function_index, kind, local_id});
        value_widths.push_back(width_bits);
        constant_values.push_back(0U);
        return index;
    };
    const auto store_operation = append_occurrence(0U, SemanticNodeKind::operation, 10U);
    const auto stored_pointer = append_occurrence(0U, SemanticNodeKind::value, 11U, 64U);
    const auto load_operation = append_occurrence(1U, SemanticNodeKind::operation, 20U);
    const auto loaded_pointer = append_occurrence(1U, SemanticNodeKind::value, 21U, 64U);

    /// Adds a full-width memory observation of the shared eight-byte pointer slot.
    /// @param operation Operation establishing the observation.
    /// @param value Pointer value stored or loaded at that operation.
    /// @param is_write True for STORE and false for LOAD.
    /// @return No value; appends one exact-width field fact.
    const auto append_pointer_field = [&](std::uint32_t operation, std::uint32_t value, bool is_write) {
        SemanticFieldObservation field;
        field.owner_group = 0U;
        field.byte_offset = 0x20;
        field.access_width_bytes = 8U;
        field.operation_occurrence = operation;
        field.content_occurrence = value;
        field.guard = "true";
        field.is_write = is_write;
        model.fields.push_back(std::move(field));
    };
    append_pointer_field(store_operation, stored_pointer, true);
    append_pointer_field(load_operation, loaded_pointer, false);

    model.type_evidence.push_back(SemanticTypeEvidence{
        stored_pointer, SemanticTypeKind::data_pointer, 64U, store_operation, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});
    model.type_evidence.push_back(SemanticTypeEvidence{
        loaded_pointer, SemanticTypeKind::data_pointer, 64U, load_operation, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::upper_requirement,
        SemanticPointerAccessCapability::read_pointee});
    model.type_evidence.push_back(SemanticTypeEvidence{
        loaded_pointer, SemanticTypeKind::data_pointer, 64U, load_operation, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::upper_requirement,
        SemanticPointerAccessCapability::write_pointee});

    const auto summary = recode::services::class_recovery::detail::derive_field_slot_type_constraints(
        model, value_widths, constant_values, 8U);
    ASSERT_EQ(summary.assignability_relation_count, 1U);
    ASSERT_TRUE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::type_assignability &&
               relation.source_occurrence == stored_pointer && relation.destination_occurrence == loaded_pointer;
    }));

    recode::services::class_recovery::detail::propagate_type_use_constraints(model, value_widths, 8U);
    /// Finds one pointer bound without collapsing its pointee access capability.
    /// @param occurrence Value occurrence expected to carry the bound.
    /// @param bound Directional lower or upper type constraint.
    /// @param capability Exact pointee effect retained by the evidence.
    /// @return True when the requested bound survives on the selected value.
    const auto has_pointer_evidence = [&](std::uint32_t occurrence, SemanticTypeBoundKind bound,
                                          SemanticPointerAccessCapability capability) {
        return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == occurrence && evidence.kind == SemanticTypeKind::data_pointer &&
                   evidence.bound_kind == bound && evidence.pointer_capability == capability;
        });
    };
    EXPECT_TRUE(has_pointer_evidence(loaded_pointer, SemanticTypeBoundKind::lower_alternative,
                                     SemanticPointerAccessCapability::none))
        << "The stored pointer alternative flows forward to the loaded slot value.";
    EXPECT_TRUE(has_pointer_evidence(stored_pointer, SemanticTypeBoundKind::upper_requirement,
                                     SemanticPointerAccessCapability::read_pointee))
        << "A read requirement on the loaded pointer constrains the stored pointer.";
    EXPECT_TRUE(has_pointer_evidence(stored_pointer, SemanticTypeBoundKind::upper_requirement,
                                     SemanticPointerAccessCapability::write_pointee))
        << "A write requirement remains a distinct constraint on the stored pointer.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits || relation.kind == SemanticRelationKind::same_type;
    })) << "Pointer-effect propagation is a type constraint, not exact value or nominal type identity.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.field_slot_type_constraints";
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Propagated machine type uses through exact value and call alternatives";
    }));
}

/// Transfers an unsized code-pointer interpretation through known-width exact edges without inventing its type width.
/// The use requirement travels backward, a produced lower alternative travels forward, and neither a zero-width data
/// pointer fact nor a computed dependency is accepted as an exact type-preserving route.
TEST(ClassRecoveryTypeCapabilityConstraints, PropagatesUnsizedCodePointerEvidenceAcrossExactTransfers) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    ProgramSemanticModel model;
    model.model_id = "synthetic-unsized-code-pointer-transfer";
    model.complete = true;
    for (GlobalDfgId local_id = 0U; local_id < 8U; ++local_id)
        model.occurrences.push_back(SemanticOccurrence{0U, SemanticNodeKind::value, local_id});

    /// Adds one full-width transfer with explicit relation kind and provenance endpoints.
    /// @param kind Exact value identity or a computed dependency used as a negative control.
    /// @param source Source occurrence whose value may reach the destination.
    /// @param destination Destination occurrence reached by the relation.
    /// @return No value; the staged model owns the relation row.
    const auto append_relation = [&](SemanticRelationKind kind, std::uint32_t source,
                                     std::uint32_t destination) {
        SemanticRelationFact relation;
        relation.kind = kind;
        relation.source_occurrence = source;
        relation.destination_occurrence = destination;
        relation.strength = SemanticEvidenceStrength::must;
        relation.guard = "true";
        relation.support_occurrences = {source, destination};
        if (kind == SemanticRelationKind::exact_bits) {
            relation.source_bits = SemanticBitRange{0U, 64U};
            relation.destination_bits = SemanticBitRange{0U, 64U};
            relation.transformation = SemanticTransformationKind::exact_identity;
        }
        model.relations.push_back(std::move(relation));
    };
    append_relation(SemanticRelationKind::exact_bits, 0U, 1U);
    append_relation(SemanticRelationKind::exact_bits, 2U, 3U);
    append_relation(SemanticRelationKind::exact_bits, 4U, 5U);
    append_relation(SemanticRelationKind::computed_dependency, 6U, 7U);

    model.type_evidence.push_back(SemanticTypeEvidence{
        1U, SemanticTypeKind::code_pointer, 0U, 7U, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::upper_requirement});
    model.type_evidence.push_back(SemanticTypeEvidence{
        2U, SemanticTypeKind::code_pointer, 0U, 7U, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::lower_alternative});
    model.type_evidence.push_back(SemanticTypeEvidence{
        5U, SemanticTypeKind::data_pointer, 0U, 7U, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::upper_requirement});
    model.type_evidence.push_back(SemanticTypeEvidence{
        7U, SemanticTypeKind::code_pointer, 0U, 7U, SemanticEvidenceStrength::must,
        std::numeric_limits<std::uint32_t>::max(), SemanticTypeBoundKind::upper_requirement});

    const std::array<std::uint32_t, 8U> machine_widths{64U, 64U, 64U, 64U, 64U, 64U, 64U, 64U};
    recode::services::class_recovery::detail::propagate_type_use_constraints(model, machine_widths, 8U);

    /// Finds one exact semantic type-use fact without mistaking the transfer width for evidence width.
    /// @param occurrence Value occurrence expected to carry the type fact.
    /// @param kind Type interpretation to find.
    /// @param bound Constraint direction that must be preserved.
    /// @return True when an unsized fact of the requested type and polarity exists.
    const auto has_unsized_type = [&](std::uint32_t occurrence, SemanticTypeKind kind,
                                      SemanticTypeBoundKind bound) {
        return std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
            return evidence.subject_occurrence == occurrence && evidence.kind == kind &&
                   evidence.bit_width == 0U && evidence.bound_kind == bound;
        });
    };
    EXPECT_TRUE(has_unsized_type(0U, SemanticTypeKind::code_pointer,
                                 SemanticTypeBoundKind::upper_requirement))
        << "The indirect-call target's use requirement reaches its exact producer without gaining a pointee width.";
    EXPECT_TRUE(has_unsized_type(3U, SemanticTypeKind::code_pointer,
                                 SemanticTypeBoundKind::lower_alternative))
        << "A produced code-pointer interpretation follows the exact transfer in value-flow direction.";
    EXPECT_FALSE(has_unsized_type(4U, SemanticTypeKind::data_pointer,
                                  SemanticTypeBoundKind::upper_requirement))
        << "An unsized data-pointer fact remains unknown and cannot borrow a machine width to become transferable.";
    EXPECT_FALSE(has_unsized_type(6U, SemanticTypeKind::code_pointer,
                                  SemanticTypeBoundKind::upper_requirement))
        << "A computed dependency is not an identity-preserving route for a code-pointer use.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_type;
    })) << "Type-use propagation never upgrades exact value flow into nominal type equality.";

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.value_type_constraints" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.type_transfer_code_pointer_count" &&
                          std::get_if<std::int64_t>(&attribute.value) &&
                          *std::get_if<std::int64_t>(&attribute.value) == 2;
               });
    })) << "The aggregate solver span reports code-pointer propagation separately.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Propagated machine type uses through exact value and call alternatives";
    })) << "The type-transfer lifecycle log records the solver's bounded outcome.";
}

/// Rebases a scalar guard through a call-only ABI formal, exact aliases, and a supported affine selector while
/// rejecting stale or width-changing computed values. The affine actual remains a computed value and contributes
/// only a bounded equality proof with explicit arithmetic provenance.
TEST(ClassRecoveryTypeCapabilityIntegration, RebasesScalarGuardAcrossCallOnlyRelayByExactAndAffineActuals) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t reader_entry = 0x847100U;
    constexpr std::uint64_t relay_entry = 0x847200U;
    constexpr std::uint64_t matching_caller_entry = 0x847300U;
    constexpr std::uint64_t changed_caller_entry = 0x847400U;
    constexpr std::uint64_t computed_caller_entry = 0x847500U;
    constexpr std::uint64_t affine_caller_entry = 0x847600U;
    constexpr std::uint64_t wrapping_affine_caller_entry = 0x847700U;
    constexpr std::uint64_t subtractive_affine_caller_entry = 0x847800U;
    constexpr std::uint64_t reversed_affine_caller_entry = 0x847900U;
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    /// Creates a guarded Low P-code reader with an object discriminator and a scalar RDX selector.
    const auto make_reader = [&] {
        const std::string name{"scalar_guarded_payload_reader"};
        const auto receiver = storage("register", 0x08U, 8U);
        const auto selector = storage("register", 0x10U, 4U);
        const auto tag_address = storage("unique", reader_entry + 0x100U, 8U);
        const auto tag = storage("unique", reader_entry + 0x108U, 4U);
        const auto tag_condition = storage("unique", reader_entry + 0x110U, 1U);
        const auto selector_condition = storage("unique", reader_entry + 0x118U, 1U);
        const auto payload_address = storage("unique", reader_entry + 0x120U, 8U);
        const auto payload = storage("unique", reader_entry + 0x128U, 4U);
        auto input = function_input(name, "ram", reader_entry, {
            instruction(name, Address{AddressSpaceId{"ram"}, reader_entry}, {
                operation(PcodeOpcode::int_add, tag_address, {receiver, storage("const", 0x08U, 8U)}),
                operation(PcodeOpcode::load, tag,
                          {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
                operation(PcodeOpcode::int_equal, tag_condition, {tag, storage("const", 1U, 4U)}),
                operation(PcodeOpcode::cbranch, std::nullopt,
                          {storage("const", reader_entry + 2U, 8U), tag_condition}),
            }, conditional_flow("ram", reader_entry + 2U)),
            one_operation_instruction(name, "ram", reader_entry + 1U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
            instruction(name, Address{AddressSpaceId{"ram"}, reader_entry + 2U}, {
                operation(PcodeOpcode::int_equal, selector_condition, {selector, storage("const", 7U, 4U)}),
                operation(PcodeOpcode::cbranch, std::nullopt,
                          {storage("const", reader_entry + 4U, 8U), selector_condition}),
            }, conditional_flow("ram", reader_entry + 4U)),
            one_operation_instruction(name, "ram", reader_entry + 3U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
            instruction(name, Address{AddressSpaceId{"ram"}, reader_entry + 4U}, {
                operation(PcodeOpcode::int_add, payload_address, {receiver, storage("const", 0x10U, 8U)}),
                operation(PcodeOpcode::load, payload,
                          {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
                operation(PcodeOpcode::return_op, std::nullopt, {payload}),
            }, return_flow()),
        });
        input.memory_big_endian = false;
        input.calling_convention_profile = profile;
        return input;
    };

    /// Creates an ABI-transparent relay whose register inputs are demand-created from the reader call.
    const auto make_relay = [&] {
        const std::string name{"scalar_guarded_payload_relay"};
        auto input = function_input(name, "ram", relay_entry, {
            one_operation_instruction(name, "ram", relay_entry,
                operation(PcodeOpcode::call, std::nullopt, {storage("const", reader_entry, 8U)})),
            one_operation_instruction(name, "ram", relay_entry + 1U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
        });
        input.calling_convention_profile = profile;
        return input;
    };

    enum class SelectorActual : std::uint8_t {
        exact_copy,
        changed_constant,
        affine_plus_one,
        affine_wrap_plus_eight,
        affine_minus_one,
        constant_minus_selector,
        truncated_then_zero_extended,
    };

    /// Creates a caller guarded by tag and the original RDX value, then prepares the call actual in RDX.
    const auto make_caller = [&](std::string name, std::uint64_t entry, SelectorActual actual_kind,
                                 std::uint32_t guarded_selector) {
        const auto receiver = storage("register", 0x08U, 8U);
        const auto selector = storage("register", 0x10U, 4U);
        const auto tag_address = storage("unique", entry + 0x100U, 8U);
        const auto tag = storage("unique", entry + 0x108U, 4U);
        const auto tag_condition = storage("unique", entry + 0x110U, 1U);
        const auto selector_condition = storage("unique", entry + 0x118U, 1U);
        const auto payload_address = storage("unique", entry + 0x120U, 8U);
        const auto stored_value = storage("unique", entry + 0x128U, 4U);
        std::vector<recode::core::Instruction> instructions{
            instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
                operation(PcodeOpcode::int_add, tag_address, {receiver, storage("const", 0x08U, 8U)}),
                operation(PcodeOpcode::load, tag,
                          {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
                operation(PcodeOpcode::int_equal, tag_condition, {tag, storage("const", 1U, 4U)}),
                operation(PcodeOpcode::cbranch, std::nullopt,
                          {storage("const", entry + 2U, 8U), tag_condition}),
            }, conditional_flow("ram", entry + 2U)),
            one_operation_instruction(name, "ram", entry + 1U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
            instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
                operation(PcodeOpcode::int_equal, selector_condition,
                          {selector, storage("const", guarded_selector, 4U)}),
                operation(PcodeOpcode::cbranch, std::nullopt,
                          {storage("const", entry + 4U, 8U), selector_condition}),
            }, conditional_flow("ram", entry + 4U)),
            one_operation_instruction(name, "ram", entry + 3U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
            one_operation_instruction(name, "ram", entry + 4U,
                operation(PcodeOpcode::int_add, stored_value, {selector, storage("const", 1U, 4U)})),
            instruction(name, Address{AddressSpaceId{"ram"}, entry + 5U}, {
                operation(PcodeOpcode::int_add, payload_address, {receiver, storage("const", 0x10U, 8U)}),
                operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U, 8U), payload_address, stored_value}, memory_space("ram")),
            }),
        };
        const auto call_selector = storage("register", 0x10U, 4U);
        std::uint64_t call_address{};
        if (actual_kind == SelectorActual::truncated_then_zero_extended) {
            const auto selector_copy = storage("unique", entry + 0x134U, 4U);
            const auto low_byte = storage("unique", entry + 0x130U, 1U);
            instructions.push_back(one_operation_instruction(name, "ram", entry + 6U,
                operation(PcodeOpcode::copy, selector_copy, {selector})));
            instructions.push_back(one_operation_instruction(name, "ram", entry + 7U,
                operation(PcodeOpcode::subpiece, low_byte, {selector_copy, storage("const", 1U, 4U)})));
            instructions.push_back(one_operation_instruction(name, "ram", entry + 8U,
                operation(PcodeOpcode::int_zext, call_selector, {low_byte})));
            call_address = entry + 9U;
        } else if (actual_kind == SelectorActual::affine_plus_one ||
                   actual_kind == SelectorActual::affine_wrap_plus_eight ||
                   actual_kind == SelectorActual::affine_minus_one ||
                   actual_kind == SelectorActual::constant_minus_selector) {
            // Keep the source COPY exact while each call-site ABI result remains a distinct computed value.
            const auto selector_copy = storage("unique", entry + 0x13CU, 4U);
            instructions.push_back(one_operation_instruction(name, "ram", entry + 6U,
                operation(PcodeOpcode::copy, selector_copy, {selector})));
            const bool subtract = actual_kind == SelectorActual::affine_minus_one ||
                actual_kind == SelectorActual::constant_minus_selector;
            const bool reverse_operands = actual_kind == SelectorActual::constant_minus_selector;
            const auto affine_constant = actual_kind == SelectorActual::affine_wrap_plus_eight ? 8U : 1U;
            const auto affine_left = reverse_operands ? storage("const", affine_constant, 4U) : selector_copy;
            const auto affine_right = reverse_operands ? selector_copy : storage("const", affine_constant, 4U);
            instructions.push_back(one_operation_instruction(name, "ram", entry + 7U,
                operation(subtract ? PcodeOpcode::int_sub : PcodeOpcode::int_add,
                          call_selector, {affine_left, affine_right})));
            call_address = entry + 8U;
        } else {
            const auto replacement = actual_kind == SelectorActual::changed_constant
                ? storage("const", 9U, 4U)
                : selector;
            instructions.push_back(one_operation_instruction(name, "ram", entry + 6U,
                operation(PcodeOpcode::copy, call_selector, {replacement})));
            call_address = entry + 7U;
        }
        instructions.push_back(one_operation_instruction(name, "ram", call_address,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", relay_entry, 8U)})));
        instructions.push_back(one_operation_instruction(name, "ram", call_address + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()));
        auto input = function_input(name, "ram", entry, std::move(instructions));
        input.calling_convention_profile = profile;
        return input;
    };

    auto reader = make_reader();
    auto relay = make_relay();
    auto matching_caller = make_caller("scalar_guard_matching_caller", matching_caller_entry,
                                       SelectorActual::exact_copy, 7U);
    auto changed_caller = make_caller("scalar_guard_changed_actual_caller", changed_caller_entry,
                                      SelectorActual::changed_constant, 7U);
    auto computed_caller = make_caller("scalar_guard_computed_actual_caller", computed_caller_entry,
                                       SelectorActual::truncated_then_zero_extended, 7U);
    auto affine_caller = make_caller("scalar_guard_affine_actual_caller", affine_caller_entry,
                                     SelectorActual::affine_plus_one, 6U);
    auto wrapping_affine_caller = make_caller("scalar_guard_wrapping_affine_actual_caller",
                                              wrapping_affine_caller_entry,
                                              SelectorActual::affine_wrap_plus_eight,
                                              std::numeric_limits<std::uint32_t>::max());
    auto subtractive_affine_caller = make_caller("scalar_guard_subtractive_affine_actual_caller",
                                                 subtractive_affine_caller_entry,
                                                 SelectorActual::affine_minus_one, 8U);
    auto reversed_affine_caller = make_caller("scalar_guard_reversed_affine_actual_caller",
                                              reversed_affine_caller_entry,
                                              SelectorActual::constant_minus_selector,
                                              0xffff'fffaU);
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const std::vector<GlobalDfgFunctionInput> inputs{
        reader, relay, matching_caller, changed_caller, computed_caller, affine_caller,
        wrapping_affine_caller, subtractive_affine_caller, reversed_affine_caller};
    const auto graphs_result = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graphs_result) << graphs_result.error().message;
    ASSERT_EQ(graphs_result->size(), inputs.size());
    const auto model_result = semantic_service->build(*global_dfg, "scalar-guard-exact-call-rebase-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto function_index_for = [&](const auto& key) {
        const auto found = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        return found == model.functions.end()
            ? std::numeric_limits<std::uint32_t>::max()
            : static_cast<std::uint32_t>(found - model.functions.begin());
    };
    const auto reader_function = function_index_for(reader.function.key);
    const auto relay_function = function_index_for(relay.function.key);
    const auto matching_function = function_index_for(matching_caller.function.key);
    const auto changed_function = function_index_for(changed_caller.function.key);
    const auto computed_function = function_index_for(computed_caller.function.key);
    const auto affine_function = function_index_for(affine_caller.function.key);
    const auto wrapping_affine_function = function_index_for(wrapping_affine_caller.function.key);
    const auto subtractive_affine_function = function_index_for(subtractive_affine_caller.function.key);
    const auto reversed_affine_function = function_index_for(reversed_affine_caller.function.key);
    ASSERT_NE(reader_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(relay_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(matching_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(changed_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(computed_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(affine_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(wrapping_affine_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(subtractive_affine_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(reversed_affine_function, std::numeric_limits<std::uint32_t>::max());
    const auto graph_for = [&](const auto& key) {
        const auto found = std::ranges::find_if(*graphs_result, [&](const auto& graph) {
            return graph->function == key;
        });
        return found == graphs_result->end() ? std::shared_ptr<const GlobalDfgLocalGraph>{} : *found;
    };
    const auto reader_graph = graph_for(reader.function.key);
    ASSERT_TRUE(reader_graph);
    const auto selector_entry = std::ranges::find_if(reader_graph->values, [](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
               *value.storage == storage("register", 0x10U, 4U);
    });
    ASSERT_NE(selector_entry, reader_graph->values.end());
    const auto reader_selector = std::ranges::find_if(model.occurrences, [&](const auto& occurrence) {
        return occurrence.function_index == reader_function && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == selector_entry->id;
    });
    ASSERT_NE(reader_selector, model.occurrences.end());
    const auto reader_selector_occurrence = static_cast<std::uint32_t>(reader_selector - model.occurrences.begin());

    std::optional<std::uint32_t> relay_selector_occurrence;
    for (std::size_t index = 0U; index < model.implicit_entry_ports.size(); ++index) {
        const auto port = model.implicit_entry_ports.read(index);
        ASSERT_TRUE(port) << port.error().message;
        if (port->occurrence_index < model.occurrences.size() &&
            model.occurrences[port->occurrence_index].function_index == relay_function &&
            semantic_implicit_entry_port_storage(model, port->occurrence_index) ==
                std::optional<StorageLocation>{storage("register", 0x10U, 4U)}) {
            relay_selector_occurrence = port->occurrence_index;
            break;
        }
    }
    ASSERT_TRUE(relay_selector_occurrence)
        << "The call-only relay must expose the reader's exact RDX selector as a symbolic ABI formal.";

    const auto function_for_occurrence = [&](std::uint32_t occurrence) {
        return occurrence < model.occurrences.size()
            ? model.occurrences[occurrence].function_index
            : std::numeric_limits<std::uint32_t>::max();
    };
    std::optional<SemanticRelationFact> relay_selector_binding;
    for (const auto& relation : model.relations) {
        if (relation.kind == SemanticRelationKind::call_argument && relation.boundary_occurrence &&
            relation.destination_occurrence == reader_selector_occurrence &&
            function_for_occurrence(*relation.boundary_occurrence) == relay_function &&
            function_for_occurrence(relation.source_occurrence) == relay_function) {
            relay_selector_binding = relation;
            break;
        }
    }
    ASSERT_TRUE(relay_selector_binding);
    EXPECT_EQ(relay_selector_binding->source_occurrence, *relay_selector_occurrence)
        << "The relay forwards its symbolic selector unchanged to the reader.";

    const auto caller_selector_binding = [&](std::uint32_t caller_function) {
        return std::ranges::find_if(model.relations, [&](const auto& relation) {
            return relation.kind == SemanticRelationKind::call_argument && relation.boundary_occurrence &&
                relation.destination_occurrence == *relay_selector_occurrence &&
                function_for_occurrence(*relation.boundary_occurrence) == caller_function;
        });
    };
    const auto matching_selector_binding = caller_selector_binding(matching_function);
    const auto changed_selector_binding = caller_selector_binding(changed_function);
    const auto computed_selector_binding = caller_selector_binding(computed_function);
    const auto affine_selector_binding = caller_selector_binding(affine_function);
    const auto wrapping_affine_selector_binding = caller_selector_binding(wrapping_affine_function);
    const auto subtractive_affine_selector_binding = caller_selector_binding(subtractive_affine_function);
    const auto reversed_affine_selector_binding = caller_selector_binding(reversed_affine_function);
    ASSERT_NE(matching_selector_binding, model.relations.end());
    ASSERT_NE(changed_selector_binding, model.relations.end());
    ASSERT_NE(computed_selector_binding, model.relations.end());
    ASSERT_NE(affine_selector_binding, model.relations.end());
    ASSERT_NE(wrapping_affine_selector_binding, model.relations.end());
    ASSERT_NE(subtractive_affine_selector_binding, model.relations.end());
    ASSERT_NE(reversed_affine_selector_binding, model.relations.end());
    EXPECT_NE(matching_selector_binding->source_occurrence, changed_selector_binding->source_occurrence)
        << "The second caller changes the actual after testing the original selector.";
    const auto matching_graph = graph_for(matching_caller.function.key);
    ASSERT_TRUE(matching_graph);
    const auto matching_selector_entry_node = std::ranges::find_if(matching_graph->values, [](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
               *value.storage == storage("register", 0x10U, 4U);
    });
    ASSERT_NE(matching_selector_entry_node, matching_graph->values.end());
    const auto matching_selector_entry = std::ranges::find_if(model.occurrences, [&](const auto& occurrence) {
        return occurrence.function_index == matching_function && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == matching_selector_entry_node->id;
    });
    ASSERT_NE(matching_selector_entry, model.occurrences.end());
    ASSERT_LT(matching_selector_binding->source_occurrence, model.occurrences.size());
    EXPECT_NE((*matching_selector_entry).exact_value_group, std::numeric_limits<std::uint32_t>::max());
    EXPECT_EQ((*matching_selector_entry).exact_value_group,
              model.occurrences[matching_selector_binding->source_occurrence].exact_value_group)
        << "The full-width COPY call actual must retain the guarded input's exact-value group.";
    const auto& matching_actual_identity = model.occurrences[matching_selector_binding->source_occurrence];
    EXPECT_TRUE(std::ranges::any_of(matching_graph->operations, [&](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::copy && operation.output &&
            *operation.output == matching_actual_identity.local_id;
    })) << "The call actual must be the Low P-code COPY result whose exact-value group is being checked.";

    const auto computed_graph = graph_for(computed_caller.function.key);
    ASSERT_TRUE(computed_graph);
    ASSERT_LT(computed_selector_binding->source_occurrence, model.occurrences.size());
    const auto& computed_actual_identity = model.occurrences[computed_selector_binding->source_occurrence];
    const auto computed_selector_entry_node = std::ranges::find_if(computed_graph->values, [](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
               *value.storage == storage("register", 0x10U, 4U);
    });
    ASSERT_NE(computed_selector_entry_node, computed_graph->values.end());
    const auto computed_selector_entry = std::ranges::find_if(model.occurrences, [&](const auto& occurrence) {
        return occurrence.function_index == computed_function && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == computed_selector_entry_node->id;
    });
    ASSERT_NE(computed_selector_entry, model.occurrences.end());
    ASSERT_NE((*computed_selector_entry).exact_value_group, std::numeric_limits<std::uint32_t>::max());
    const auto computed_exact_copy = std::ranges::find_if(computed_graph->operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::copy && operation.output.has_value();
    });
    ASSERT_NE(computed_exact_copy, computed_graph->operations.end());
    const auto computed_copy_identity = std::ranges::find_if(model.occurrences, [&](const auto& occurrence) {
        return occurrence.function_index == computed_function && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == *computed_exact_copy->output;
    });
    ASSERT_NE(computed_copy_identity, model.occurrences.end());
    EXPECT_EQ((*computed_copy_identity).exact_value_group, (*computed_selector_entry).exact_value_group)
        << "The full-width local COPY is an exact alias of the guarded entry selector.";
    EXPECT_NE(computed_actual_identity.exact_value_group, (*computed_selector_entry).exact_value_group)
        << "SUBPIECE followed by INT_ZEXT is a computed value route, not an exact-value alias.";
    EXPECT_TRUE(std::ranges::any_of(computed_graph->operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::subpiece;
    })) << "The fixture must preserve the byte extraction in its canonical local graph.";
    EXPECT_TRUE(std::ranges::any_of(computed_graph->operations, [&](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::int_zext && operation.output &&
            *operation.output == computed_actual_identity.local_id;
    })) << "The call actual must be the zero-extended computed value.";

    const auto affine_graph = graph_for(affine_caller.function.key);
    ASSERT_TRUE(affine_graph);
    ASSERT_LT(affine_selector_binding->source_occurrence, model.occurrences.size());
    const auto& affine_actual_identity = model.occurrences[affine_selector_binding->source_occurrence];
    const auto affine_selector_entry_node = std::ranges::find_if(affine_graph->values, [](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
               *value.storage == storage("register", 0x10U, 4U);
    });
    ASSERT_NE(affine_selector_entry_node, affine_graph->values.end());
    const auto affine_selector_entry = std::ranges::find_if(model.occurrences, [&](const auto& occurrence) {
        return occurrence.function_index == affine_function && occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == affine_selector_entry_node->id;
    });
    ASSERT_NE(affine_selector_entry, model.occurrences.end());
    EXPECT_NE(affine_actual_identity.exact_value_group, (*affine_selector_entry).exact_value_group)
        << "INT_ADD remains computed and must not be promoted to an exact-value alias.";
    const auto affine_definition = std::ranges::find_if(affine_graph->operations, [&](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::int_add && operation.output &&
            *operation.output == affine_actual_identity.local_id;
    });
    ASSERT_NE(affine_definition, affine_graph->operations.end());
    const auto affine_operation_occurrence = std::ranges::find_if(model.occurrences, [&](const auto& occurrence) {
        return occurrence.function_index == affine_function && occurrence.kind == SemanticNodeKind::operation &&
               occurrence.local_id == affine_definition->id;
    });
    ASSERT_NE(affine_operation_occurrence, model.occurrences.end());

    const auto affine_operation_occurrence_for = [&](const auto& function_key,
                                                     const auto& binding,
                                                     std::uint32_t function_index,
                                                     PcodeOpcode opcode)
        -> std::optional<std::uint32_t> {
        const auto graph = graph_for(function_key);
        if (!graph || binding.source_occurrence >= model.occurrences.size())
            return std::nullopt;
        const auto definition = std::ranges::find_if(graph->operations, [&](const auto& operation) {
            return operation.low_pcode.opcode == opcode && operation.output &&
                *operation.output == model.occurrences[binding.source_occurrence].local_id;
        });
        if (definition == graph->operations.end())
            return std::nullopt;
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const auto& candidate) {
            return candidate.function_index == function_index && candidate.kind == SemanticNodeKind::operation &&
                candidate.local_id == definition->id;
        });
        if (occurrence == model.occurrences.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(occurrence - model.occurrences.begin());
    };
    const auto wrapping_affine_operation_occurrence = affine_operation_occurrence_for(
        wrapping_affine_caller.function.key, *wrapping_affine_selector_binding,
        wrapping_affine_function, PcodeOpcode::int_add);
    const auto subtractive_affine_operation_occurrence = affine_operation_occurrence_for(
        subtractive_affine_caller.function.key, *subtractive_affine_selector_binding,
        subtractive_affine_function, PcodeOpcode::int_sub);
    const auto reversed_affine_operation_occurrence = affine_operation_occurrence_for(
        reversed_affine_caller.function.key, *reversed_affine_selector_binding,
        reversed_affine_function, PcodeOpcode::int_sub);
    ASSERT_TRUE(wrapping_affine_operation_occurrence)
        << "The wrapping call actual must be defined by its same-width INT_ADD.";
    ASSERT_TRUE(subtractive_affine_operation_occurrence)
        << "The supported subtraction actual must be defined by x - constant.";
    ASSERT_TRUE(reversed_affine_operation_occurrence)
        << "The deliberately unsupported constant - x actual must remain visible in the DFG.";
    const auto selector_entry_group_for = [&](const auto& function_key, std::uint32_t function_index)
        -> std::optional<std::uint32_t> {
        const auto graph = graph_for(function_key);
        if (!graph)
            return std::nullopt;
        const auto entry_value = std::ranges::find_if(graph->values, [](const auto& value) {
            return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
                *value.storage == storage("register", 0x10U, 4U);
        });
        if (entry_value == graph->values.end())
            return std::nullopt;
        const auto entry_occurrence = std::ranges::find_if(model.occurrences, [&](const auto& occurrence) {
            return occurrence.function_index == function_index && occurrence.kind == SemanticNodeKind::value &&
                occurrence.local_id == entry_value->id;
        });
        if (entry_occurrence == model.occurrences.end())
            return std::nullopt;
        return (*entry_occurrence).exact_value_group;
    };
    const auto wrapping_selector_entry_group = selector_entry_group_for(
        wrapping_affine_caller.function.key, wrapping_affine_function);
    const auto subtractive_selector_entry_group = selector_entry_group_for(
        subtractive_affine_caller.function.key, subtractive_affine_function);
    const auto reversed_selector_entry_group = selector_entry_group_for(
        reversed_affine_caller.function.key, reversed_affine_function);
    ASSERT_TRUE(wrapping_selector_entry_group);
    ASSERT_TRUE(subtractive_selector_entry_group);
    ASSERT_TRUE(reversed_selector_entry_group);
    EXPECT_NE(model.occurrences[wrapping_affine_selector_binding->source_occurrence].exact_value_group,
              *wrapping_selector_entry_group)
        << "The wrapping INT_ADD remains computed, not an exact alias.";
    EXPECT_NE(model.occurrences[subtractive_affine_selector_binding->source_occurrence].exact_value_group,
              *subtractive_selector_entry_group)
        << "The supported INT_SUB remains computed, not an exact alias.";
    EXPECT_NE(model.occurrences[reversed_affine_selector_binding->source_occurrence].exact_value_group,
              *reversed_selector_entry_group)
        << "The unsupported reversed subtraction remains a computed, separate value.";

    const auto field_for = [&](std::uint32_t function_index, bool is_write) {
        return std::ranges::find_if(model.fields, [&](const auto& field) {
            return !field.projection_source_field && field.is_write == is_write && field.byte_offset == 0x10 &&
                field.access_width_bytes == 4U && field.content_occurrence &&
                field.operation_occurrence < model.occurrences.size() &&
                model.occurrences[field.operation_occurrence].function_index == function_index;
        });
    };
    const auto reader_payload = field_for(reader_function, false);
    const auto matching_store = field_for(matching_function, true);
    const auto changed_store = field_for(changed_function, true);
    const auto computed_store = field_for(computed_function, true);
    const auto affine_store = field_for(affine_function, true);
    const auto wrapping_affine_store = field_for(wrapping_affine_function, true);
    const auto subtractive_affine_store = field_for(subtractive_affine_function, true);
    const auto reversed_affine_store = field_for(reversed_affine_function, true);
    ASSERT_NE(reader_payload, model.fields.end());
    ASSERT_NE(matching_store, model.fields.end());
    ASSERT_NE(changed_store, model.fields.end());
    ASSERT_NE(computed_store, model.fields.end());
    ASSERT_NE(affine_store, model.fields.end());
    ASSERT_NE(wrapping_affine_store, model.fields.end());
    ASSERT_NE(subtractive_affine_store, model.fields.end());
    ASSERT_NE(reversed_affine_store, model.fields.end());
    const auto reader_payload_index = static_cast<std::uint32_t>(reader_payload - model.fields.begin());
    const auto relay_payload = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{reader_payload_index} &&
            field.projection_call_occurrence &&
            function_for_occurrence(*field.projection_call_occurrence) == relay_function;
    });
    ASSERT_NE(relay_payload, model.fields.end())
        << "The reader field must project through the call-only relay before reaching either caller.";
    const auto relay_payload_index = static_cast<std::uint32_t>(relay_payload - model.fields.begin());
    const auto projected_payload_for = [&](std::uint32_t caller_function) {
        return std::ranges::find_if(model.fields, [&](const auto& field) {
            return field.projection_source_field == std::optional<std::uint32_t>{relay_payload_index} &&
                field.projection_call_occurrence &&
                function_for_occurrence(*field.projection_call_occurrence) == caller_function;
        });
    };
    const auto matching_projection = projected_payload_for(matching_function);
    const auto changed_projection = projected_payload_for(changed_function);
    const auto computed_projection = projected_payload_for(computed_function);
    const auto affine_projection = projected_payload_for(affine_function);
    const auto wrapping_affine_projection = projected_payload_for(wrapping_affine_function);
    const auto subtractive_affine_projection = projected_payload_for(subtractive_affine_function);
    const auto reversed_affine_projection = projected_payload_for(reversed_affine_function);
    ASSERT_NE(matching_projection, model.fields.end());
    ASSERT_NE(changed_projection, model.fields.end());
    ASSERT_NE(computed_projection, model.fields.end());
    ASSERT_NE(affine_projection, model.fields.end());
    ASSERT_NE(wrapping_affine_projection, model.fields.end());
    ASSERT_NE(subtractive_affine_projection, model.fields.end());
    ASSERT_NE(reversed_affine_projection, model.fields.end());

    const auto type_relation = [&](std::uint32_t stored, std::uint32_t loaded) {
        return std::ranges::find_if(model.relations, [&](const auto& relation) {
            return relation.kind == SemanticRelationKind::type_assignability &&
                relation.source_occurrence == stored && relation.destination_occurrence == loaded &&
                relation.strength == SemanticEvidenceStrength::may;
        });
    };
    const auto scalar_guard_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.field_slot_type_constraints";
    });
    ASSERT_NE(scalar_guard_span, spans.spans().end());
    const auto span_count = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find_if(scalar_guard_span->attributes, [&](const auto& value) {
            return value.key == key;
        });
        if (attribute == scalar_guard_span->attributes.end())
            return std::nullopt;
        const auto* number = std::get_if<std::int64_t>(&attribute->value);
        return number ? std::optional<std::int64_t>{*number} : std::nullopt;
    };
    const auto matching_relation = type_relation(*matching_store->content_occurrence,
                                                 *reader_payload->content_occurrence);
    ASSERT_NE(matching_relation, model.relations.end())
        << "Exact caller selector and discriminator guards match after rebasing through both call hops.";
    const auto relay_call = *relay_payload->projection_call_occurrence;
    const auto matching_call = *matching_projection->projection_call_occurrence;
    for (const auto occurrence : {*matching_selector_binding->boundary_occurrence,
                                  matching_selector_binding->source_occurrence,
                                  *relay_selector_occurrence,
                                  *relay_selector_binding->boundary_occurrence,
                                  relay_selector_binding->source_occurrence,
                                  reader_selector_occurrence}) {
        EXPECT_TRUE(std::ranges::contains(matching_relation->support_occurrences, occurrence))
            << "The MAY relation must retain scalar guard call/formal/actual provenance for occurrence "
            << occurrence;
    }
    EXPECT_TRUE(std::ranges::contains(matching_relation->support_occurrences, matching_call));
    EXPECT_TRUE(std::ranges::contains(matching_relation->support_occurrences, relay_call));
    const auto affine_relation = type_relation(*affine_store->content_occurrence,
                                               *reader_payload->content_occurrence);
    ASSERT_NE(affine_relation, model.relations.end())
        << "selector == 6 implies the reader's selector + 1 == 7 after exact-width modular rebasing. "
        << "binding hops="
        << span_count("class_recovery.field_slot_type_scalar_guard_call_binding_hop_count").value_or(-1)
        << "; missing="
        << span_count("class_recovery.field_slot_type_scalar_guard_call_binding_missing_count").value_or(-1)
        << "; key misses="
        << span_count("class_recovery.field_slot_type_scalar_guard_call_binding_key_miss_count").value_or(-1)
        << "; affine steps="
        << span_count("class_recovery.field_slot_type_scalar_guard_affine_expression_step_count").value_or(-1)
        << "; affine depth="
        << span_count("class_recovery.field_slot_type_scalar_guard_affine_expression_max_depth").value_or(-1)
        << "; guarded rejects="
        << span_count("class_recovery.field_slot_type_guarded_rejection_count").value_or(-1)
        << "; caller/reader guard: " << affine_store->guard << " / " << reader_payload->guard
        << "; contexts: " << affine_store->context_id << '/' << reader_payload->context_id;
    EXPECT_TRUE(std::ranges::contains(affine_relation->support_occurrences,
                                      static_cast<std::uint32_t>(affine_operation_occurrence - model.occurrences.begin())))
        << "The MAY relation must retain the INT_ADD occurrence as proof provenance.";
    EXPECT_TRUE(std::ranges::contains(affine_relation->support_occurrences,
                                      *affine_projection->projection_call_occurrence));
    const auto wrapping_affine_relation = type_relation(*wrapping_affine_store->content_occurrence,
                                                       *reader_payload->content_occurrence);
    ASSERT_NE(wrapping_affine_relation, model.relations.end())
        << "UINT32_MAX + 8 wraps to 7, matching the reader's selector == 7 guard.";
    EXPECT_TRUE(std::ranges::contains(wrapping_affine_relation->support_occurrences,
                                      *wrapping_affine_operation_occurrence))
        << "The wraparound proof must retain its INT_ADD occurrence.";
    EXPECT_TRUE(std::ranges::contains(wrapping_affine_relation->support_occurrences,
                                      *wrapping_affine_selector_binding->boundary_occurrence));
    EXPECT_TRUE(std::ranges::contains(wrapping_affine_relation->support_occurrences,
                                      *wrapping_affine_projection->projection_call_occurrence));

    const auto subtractive_affine_relation = type_relation(*subtractive_affine_store->content_occurrence,
                                                           *reader_payload->content_occurrence);
    ASSERT_NE(subtractive_affine_relation, model.relations.end())
        << "8 - 1 matches the reader's selector == 7 guard through the call-only relay.";
    EXPECT_TRUE(std::ranges::contains(subtractive_affine_relation->support_occurrences,
                                      *subtractive_affine_operation_occurrence))
        << "The subtraction proof must retain its INT_SUB occurrence.";
    EXPECT_TRUE(std::ranges::contains(subtractive_affine_relation->support_occurrences,
                                      *subtractive_affine_selector_binding->boundary_occurrence));
    EXPECT_TRUE(std::ranges::contains(subtractive_affine_relation->support_occurrences,
                                      *subtractive_affine_projection->projection_call_occurrence));

    EXPECT_EQ(type_relation(*reversed_affine_store->content_occurrence, *reader_payload->content_occurrence),
              model.relations.end())
        << "The deliberately unsupported constant - selector expression must not borrow affine x - constant rules.";
    EXPECT_EQ(type_relation(*changed_store->content_occurrence, *reader_payload->content_occurrence),
              model.relations.end())
        << "A caller that overwrites RDX after checking selector == 7 cannot reuse that stale guard.";
    EXPECT_EQ(type_relation(*computed_store->content_occurrence, *reader_payload->content_occurrence),
              model.relations.end())
        << "A width-changing SUBPIECE/INT_ZEXT route is not covered by affine equality normalization.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const auto& frontier) {
        return frontier.reason == "guarded_interprocedural_field_slot_type_constraint_unsupported" &&
            frontier.occurrence == *reader_payload->content_occurrence;
    })) << "Rejected transformed-selector routes must remain explicit as guarded-projection frontiers.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return (relation.kind == SemanticRelationKind::same_object ||
                relation.kind == SemanticRelationKind::same_type ||
                relation.kind == SemanticRelationKind::exact_bits) &&
            relation.source_occurrence == *matching_store->content_occurrence &&
            relation.destination_occurrence == *reader_payload->content_occurrence;
    })) << "Guard implication grants a MAY type-use constraint, never value or nominal identity.";

    EXPECT_GE(span_count("class_recovery.field_slot_type_scalar_guard_call_binding_hop_count").value_or(0), 2);
    EXPECT_EQ(span_count("class_recovery.field_slot_type_scalar_guard_call_binding_missing_count").value_or(-1), 0);
    EXPECT_EQ(span_count("class_recovery.field_slot_type_scalar_guard_call_binding_ambiguous_count").value_or(-1), 0);
    EXPECT_GT(span_count("class_recovery.field_slot_type_scalar_guard_call_binding_lookup_scan_row_count").value_or(0), 0);
    EXPECT_GT(span_count("class_recovery.field_slot_type_scalar_guard_call_binding_equivalent_context_count").value_or(0), 0);
    EXPECT_GT(span_count("class_recovery.field_slot_type_scalar_guard_exact_value_group_normalization_count").value_or(0), 0);
    EXPECT_GT(span_count("class_recovery.field_slot_type_scalar_guard_affine_expression_step_count").value_or(0), 0);
    EXPECT_GE(span_count("class_recovery.field_slot_type_scalar_guard_affine_expression_max_depth").value_or(0), 1);
    // The relay's selector formal is both hop one's actual and hop two's formal, so six proof slots deduplicate to
    // five durable occurrence handles.
    EXPECT_GE(span_count("class_recovery.field_slot_type_guard_projection_support_occurrence_count").value_or(0), 5);
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
            record.message == "Derived context-safe type constraints for shared memory field slots" &&
            std::ranges::any_of(record.fields, [](const auto& field) {
                return field.key == "scalar_guard_call_binding_hop_count" &&
                    std::get_if<std::int64_t>(&field.value) && *std::get_if<std::int64_t>(&field.value) >= 2;
            });
    })) << "The aggregate lifecycle log must expose successful scalar guard rebasing.";

    std::vector<SemanticReportFunction> report_functions{
        {reader, graph_for(reader.function.key),
         "unsigned int read_payload(Object *object, unsigned int selector) {\n"
         "    if (object->tag != 1) return 0;\n"
         "    if (selector != 7) return 0;\n"
         "    return object->payload;\n"
         "}"},
        {relay, graph_for(relay.function.key),
         "unsigned int payload_relay(Object *object, unsigned int selector) {\n"
         "    return read_payload(object, selector);\n"
         "}"},
        {matching_caller, graph_for(matching_caller.function.key),
         "void matching_caller(Object *object, unsigned int selector) {\n"
         "    if (object->tag == 1 && selector == 7) {\n"
         "        object->payload = selector + 1;\n"
         "        /* full-width register self-copy creates a new Low P-code value */\n"
         "        selector = selector;\n"
         "        payload_relay(object, selector);\n"
         "    }\n"
         "}"},
        {changed_caller, graph_for(changed_caller.function.key),
         "void changed_actual_caller(Object *object, unsigned int selector) {\n"
         "    if (object->tag == 1 && selector == 7) {\n"
         "        object->payload = selector + 1;\n"
         "        selector = 8;\n"
         "        payload_relay(object, selector);\n"
         "    }\n"
         "}"},
        {computed_caller, computed_graph,
         "void computed_actual_caller(Object *object, unsigned int selector) {\n"
         "    if (object->tag == 1 && selector == 7) {\n"
         "        object->payload = selector + 1;\n"
         "        unsigned int selector_copy = selector;\n"
         "        /* Low P-code extracts byte one, then zero-extends it back to the ABI width. */\n"
         "        payload_relay(object, (unsigned int)(unsigned char)(selector_copy >> 8U));\n"
         "    }\n"
         "}"},
        {affine_caller, affine_graph,
         "void affine_actual_caller(Object *object, unsigned int selector) {\n"
         "    if (object->tag == 1 && selector == 6) {\n"
         "        object->payload = selector + 1;\n"
         "        /* The call-only relay forwards this full-width INT_ADD result to the reader. */\n"
         "        payload_relay(object, selector + 1);\n"
         "    }\n"
         "}"},
        {wrapping_affine_caller, graph_for(wrapping_affine_caller.function.key),
         "void wrapping_affine_actual_caller(Object *object, uint32_t selector) {\n"
         "    if (object->tag == 1 && selector == UINT32_MAX) {\n"
         "        object->payload = selector + 1;\n"
         "        /* The 32-bit call actual wraps: UINT32_MAX + 8 == 7. */\n"
         "        payload_relay(object, selector + 8);\n"
         "    }\n"
         "}"},
        {subtractive_affine_caller, graph_for(subtractive_affine_caller.function.key),
         "void subtractive_affine_actual_caller(Object *object, uint32_t selector) {\n"
         "    if (object->tag == 1 && selector == 8) {\n"
         "        object->payload = selector + 1;\n"
         "        payload_relay(object, selector - 1);\n"
         "    }\n"
         "}"},
        {reversed_affine_caller, graph_for(reversed_affine_caller.function.key),
         "void reversed_affine_actual_caller(Object *object, uint32_t selector) {\n"
         "    if (object->tag == 1 && selector == 0xfffffffau) {\n"
         "        object->payload = selector + 1;\n"
         "        /* This also evaluates to 7 modulo 2^32, but is outside x - constant support. */\n"
         "        payload_relay(object, 1u - selector);\n"
         "    }\n"
         "}"},
    };
    ASSERT_TRUE(std::ranges::all_of(report_functions, [](const auto& function) {
        return static_cast<bool>(function.graph);
    }));
    const auto caller_selector_origin = [&](const auto& input)
        -> std::optional<GlobalDfgSliceOrigin> {
        const auto graph = graph_for(input.function.key);
        if (!graph)
            return std::nullopt;
        const auto entry = std::ranges::find_if(graph->values, [](const auto& value) {
            return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
                *value.storage == storage("register", 0x10U, 4U);
        });
        if (entry == graph->values.end())
            return std::nullopt;
        return GlobalDfgSliceOrigin{input.function.key, entry->id, false, graph->graph_version};
    };
    const auto matching_selector_origin = caller_selector_origin(matching_caller);
    const auto changed_selector_origin = caller_selector_origin(changed_caller);
    const auto computed_selector_origin = caller_selector_origin(computed_caller);
    const auto affine_selector_origin = caller_selector_origin(affine_caller);
    const auto wrapping_affine_selector_origin = caller_selector_origin(wrapping_affine_caller);
    const auto subtractive_affine_selector_origin = caller_selector_origin(subtractive_affine_caller);
    const auto reversed_affine_selector_origin = caller_selector_origin(reversed_affine_caller);
    ASSERT_TRUE(matching_selector_origin)
        << "The matching caller's RDX local entry must be available as a report traversal root.";
    ASSERT_TRUE(changed_selector_origin)
        << "The changed caller's pre-guard RDX local entry must be available as a report traversal root.";
    ASSERT_TRUE(computed_selector_origin)
        << "The computed caller's pre-guard RDX local entry must be available as a report traversal root.";
    ASSERT_TRUE(affine_selector_origin)
        << "The affine caller's selector must be available as a report traversal root.";
    ASSERT_TRUE(wrapping_affine_selector_origin)
        << "The wrapping caller's selector must be available as a report traversal root.";
    ASSERT_TRUE(subtractive_affine_selector_origin)
        << "The subtractive caller's selector must be available as a report traversal root.";
    ASSERT_TRUE(reversed_affine_selector_origin)
        << "The reversed-subtraction caller's selector must be available as a report traversal root.";
    const std::vector<GlobalDfgSliceOrigin> selector_traversal_origins{
        {reader.function.key, selector_entry->id, false, reader_graph->graph_version},
        *matching_selector_origin,
        *changed_selector_origin,
        *computed_selector_origin,
        *affine_selector_origin,
        *wrapping_affine_selector_origin,
        *subtractive_affine_selector_origin,
        *reversed_affine_selector_origin,
    };
    verify_semantic_reports(
        *global_dfg, "ScalarGuardRebasesAcrossCallOnlyRelay",
        "A guarded reader requires both an object discriminator and a scalar ABI selector. One caller passes the "
        "guarded selector unchanged through a call-only relay, another overwrites it, and a third extracts byte one "
        "and zero-extends it back to the ABI width. Exact copy, equality-safe affine +1, 32-bit wrapping +8, and "
        "same-width selector - 1 routes may create MAY field type constraints. A reversed constant - selector "
        "expression and partial extraction remain unsupported; the model retains an aggregate frontier for unresolved "
        "guarded projection. All arithmetic values "
        "remain computed and carry operation provenance.",
        report_functions, model,
        {"The matching scalar selector is rebased through the caller-to-relay and relay-to-reader argument edges.",
         "The changed actual does not inherit the pre-call selector predicate even though its caller path retains the guard.",
         "SUBPIECE of byte one followed by INT_ZEXT remains in the canonical DFG and does not join the original selector's exact-value group.",
         "Affine actuals are not exact aliases; supported INT_ADD/INT_SUB operations participate only in equality rebasing and are retained as provenance.",
         "Width-aware modular arithmetic recognizes UINT32_MAX + 8 as selector value 7 at the reader.",
         "The reversed 1 - selector route is not treated as selector - constant even though this chosen input wraps to 7.",
         "The accepted relations remain MAY type assignability and carry both scalar call-boundary proofs."},
        {"The changed-selector and partial-extraction callers do not receive a projected field-slot type relation."},
        {"The fixture does not infer a nominal class identity from the discriminator or the field-slot relation."},
        {}, selector_traversal_origins);
}

/// Rebases a narrow unsigned order predicate only when the caller's range proves the affine value cannot wrap.
/// Exact and stronger caller ranges pass selector + 1 to a leaf guarded by selector < 7. Weak and wrapping callers
/// remain unresolved; all accepted evidence stays MAY and retains arithmetic provenance.
TEST(ClassRecoveryTypeCapabilityIntegration, RebasesNoWrapUnsignedRangeGuardAcrossCallOnlyRelay) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t reader_entry = 0x848100U;
    constexpr std::uint64_t relay_entry = 0x848200U;
    constexpr std::uint64_t bounded_caller_entry = 0x848300U;
    constexpr std::uint64_t weak_bound_caller_entry = 0x848400U;
    constexpr std::uint64_t wrapping_caller_entry = 0x848500U;
    constexpr std::uint64_t stronger_bound_caller_entry = 0x848600U;
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    /// Creates the leaf that reads +0x14 only beneath both the object and unsigned-selector guards.
    const auto make_reader = [&] {
        const std::string name{"range_guard_reader"};
        const auto receiver = storage("register", 0x08U, 8U);
        const auto selector = storage("register", 0x10U, 4U);
        const auto tag_address = storage("unique", reader_entry + 0x100U, 8U);
        const auto tag = storage("unique", reader_entry + 0x108U, 4U);
        const auto tag_condition = storage("unique", reader_entry + 0x110U, 1U);
        const auto range_condition = storage("unique", reader_entry + 0x118U, 1U);
        const auto payload_address = storage("unique", reader_entry + 0x120U, 8U);
        const auto payload = storage("unique", reader_entry + 0x128U, 4U);
        auto input = function_input(name, "ram", reader_entry, {
            instruction(name, Address{AddressSpaceId{"ram"}, reader_entry}, {
                operation(PcodeOpcode::int_add, tag_address, {receiver, storage("const", 0x08U, 8U)}),
                operation(PcodeOpcode::load, tag,
                          {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
                operation(PcodeOpcode::int_equal, tag_condition, {tag, storage("const", 1U, 4U)}),
                operation(PcodeOpcode::cbranch, std::nullopt,
                          {storage("const", reader_entry + 2U, 8U), tag_condition}),
            }, conditional_flow("ram", reader_entry + 2U)),
            one_operation_instruction(name, "ram", reader_entry + 1U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
            instruction(name, Address{AddressSpaceId{"ram"}, reader_entry + 2U}, {
                operation(PcodeOpcode::int_less, range_condition, {selector, storage("const", 7U, 4U)}),
                operation(PcodeOpcode::cbranch, std::nullopt,
                          {storage("const", reader_entry + 4U, 8U), range_condition}),
            }, conditional_flow("ram", reader_entry + 4U)),
            one_operation_instruction(name, "ram", reader_entry + 3U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
            instruction(name, Address{AddressSpaceId{"ram"}, reader_entry + 4U}, {
                operation(PcodeOpcode::int_add, payload_address, {receiver, storage("const", 0x14U, 8U)}),
                operation(PcodeOpcode::load, payload,
                          {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
                operation(PcodeOpcode::return_op, std::nullopt, {payload}),
            }, return_flow()),
        });
        input.memory_big_endian = false;
        input.calling_convention_profile = profile;
        return input;
    };

    /// The relay forwards the ABI selector unchanged so rebasing crosses two exact call-argument boundaries.
    const auto make_relay = [&] {
        const std::string name{"range_guard_relay"};
        auto input = function_input(name, "ram", relay_entry, {
            one_operation_instruction(name, "ram", relay_entry,
                operation(PcodeOpcode::call, std::nullopt, {storage("const", reader_entry, 8U)})),
            one_operation_instruction(name, "ram", relay_entry + 1U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
        });
        input.calling_convention_profile = profile;
        return input;
    };

    enum class RangeCaller : std::uint8_t {
        bounded_plus_one,
        weak_plus_two,
        wrapping_plus_one,
        stronger_less_equal_plus_one,
    };
    /// Creates a caller with a tag guard, a scalar range predicate, a local STORE, and its computed call actual.
    const auto make_caller = [&](std::string name, std::uint64_t entry, RangeCaller kind) {
        const auto receiver = storage("register", 0x08U, 8U);
        const auto selector = storage("register", 0x10U, 4U);
        const auto tag_address = storage("unique", entry + 0x100U, 8U);
        const auto tag = storage("unique", entry + 0x108U, 4U);
        const auto tag_condition = storage("unique", entry + 0x110U, 1U);
        const auto range_condition = storage("unique", entry + 0x118U, 1U);
        const bool wrapping = kind == RangeCaller::wrapping_plus_one;
        const bool stronger_less_equal = kind == RangeCaller::stronger_less_equal_plus_one;
        const auto range_left = wrapping ? storage("const", 0xffff'fffdU, 4U) : selector;
        const auto range_threshold = kind == RangeCaller::bounded_plus_one ? 6U
            : kind == RangeCaller::stronger_less_equal_plus_one ? 4U
            : kind == RangeCaller::weak_plus_two ? 7U : 7U;
        const auto range_right = wrapping ? selector : storage("const", range_threshold, 4U);
        const auto increment = kind == RangeCaller::weak_plus_two ? 2U : 1U;
        const auto payload_address = storage("unique", entry + 0x120U, 8U);
        const auto call_selector = storage("register", 0x10U, 4U);
        const auto computed_selector = storage("unique", entry + 0x128U, 4U);
        auto input = function_input(name, "ram", entry, {
            instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
                operation(PcodeOpcode::int_add, tag_address, {receiver, storage("const", 0x08U, 8U)}),
                operation(PcodeOpcode::load, tag,
                          {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
                operation(PcodeOpcode::int_equal, tag_condition, {tag, storage("const", 1U, 4U)}),
                operation(PcodeOpcode::cbranch, std::nullopt,
                          {storage("const", entry + 2U, 8U), tag_condition}),
            }, conditional_flow("ram", entry + 2U)),
            one_operation_instruction(name, "ram", entry + 1U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
            instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
                operation(stronger_less_equal ? PcodeOpcode::int_less_equal : PcodeOpcode::int_less,
                          range_condition, {range_left, range_right}),
                operation(PcodeOpcode::cbranch, std::nullopt,
                          {storage("const", entry + 4U, 8U), range_condition}),
            }, conditional_flow("ram", entry + 4U)),
            one_operation_instruction(name, "ram", entry + 3U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
            instruction(name, Address{AddressSpaceId{"ram"}, entry + 4U}, {
                operation(PcodeOpcode::int_add, payload_address, {receiver, storage("const", 0x14U, 8U)}),
                operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U, 8U), payload_address, selector}, memory_space("ram")),
                // The result is written directly to RDX so the scalar guard resolver can retain this operation.
                operation(PcodeOpcode::int_add, call_selector, {selector, storage("const", increment, 4U)}),
                operation(PcodeOpcode::call, std::nullopt, {storage("const", relay_entry, 8U)}),
            }),
            one_operation_instruction(name, "ram", entry + 5U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
        });
        input.calling_convention_profile = profile;
        return input;
    };

    auto reader = make_reader();
    auto relay = make_relay();
    auto bounded_caller = make_caller("range_bounded_affine_caller", bounded_caller_entry,
                                      RangeCaller::bounded_plus_one);
    auto weak_bound_caller = make_caller("range_weak_affine_caller", weak_bound_caller_entry,
                                         RangeCaller::weak_plus_two);
    auto wrapping_caller = make_caller("range_wrapping_affine_caller", wrapping_caller_entry,
                                       RangeCaller::wrapping_plus_one);
    auto stronger_bound_caller = make_caller("range_stronger_affine_caller", stronger_bound_caller_entry,
                                              RangeCaller::stronger_less_equal_plus_one);
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const std::vector<GlobalDfgFunctionInput> inputs{
        reader, relay, bounded_caller, weak_bound_caller, wrapping_caller, stronger_bound_caller};
    const auto graphs_result = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graphs_result) << graphs_result.error().message;
    ASSERT_EQ(graphs_result->size(), inputs.size());
    const auto model_result = semantic_service->build(*global_dfg, "scalar-guard-unsigned-range-rebase-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto function_index_for = [&](const auto& key) {
        const auto found = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        return found == model.functions.end()
            ? std::numeric_limits<std::uint32_t>::max()
            : static_cast<std::uint32_t>(found - model.functions.begin());
    };
    const auto graph_for = [&](const auto& key) {
        const auto found = std::ranges::find_if(*graphs_result, [&](const auto& graph) {
            return graph->function == key;
        });
        return found == graphs_result->end() ? std::shared_ptr<const GlobalDfgLocalGraph>{} : *found;
    };
    const auto reader_function = function_index_for(reader.function.key);
    const auto relay_function = function_index_for(relay.function.key);
    const auto bounded_function = function_index_for(bounded_caller.function.key);
    const auto weak_function = function_index_for(weak_bound_caller.function.key);
    const auto wrapping_function = function_index_for(wrapping_caller.function.key);
    const auto stronger_function = function_index_for(stronger_bound_caller.function.key);
    ASSERT_NE(reader_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(relay_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(bounded_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(weak_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(wrapping_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(stronger_function, std::numeric_limits<std::uint32_t>::max());

    const auto field_for = [&](std::uint32_t function_index, bool is_write) {
        return std::ranges::find_if(model.fields, [&](const auto& field) {
            return !field.projection_source_field && field.is_write == is_write && field.byte_offset == 0x14 &&
                field.access_width_bytes == 4U && field.content_occurrence &&
                field.operation_occurrence < model.occurrences.size() &&
                model.occurrences[field.operation_occurrence].function_index == function_index;
        });
    };
    const auto reader_field = field_for(reader_function, false);
    const auto bounded_store = field_for(bounded_function, true);
    const auto weak_store = field_for(weak_function, true);
    const auto wrapping_store = field_for(wrapping_function, true);
    const auto stronger_store = field_for(stronger_function, true);
    ASSERT_NE(reader_field, model.fields.end());
    ASSERT_NE(bounded_store, model.fields.end());
    ASSERT_NE(weak_store, model.fields.end());
    ASSERT_NE(wrapping_store, model.fields.end());
    ASSERT_NE(stronger_store, model.fields.end());
    const auto type_relation = [&](std::uint32_t source, std::uint32_t destination) {
        return std::ranges::find_if(model.relations, [&](const auto& relation) {
            return relation.kind == SemanticRelationKind::type_assignability &&
                relation.source_occurrence == source && relation.destination_occurrence == destination &&
                relation.strength == SemanticEvidenceStrength::may;
        });
    };
    const auto bounded_relation = type_relation(*bounded_store->content_occurrence,
                                                *reader_field->content_occurrence);
    const auto stronger_relation = type_relation(*stronger_store->content_occurrence,
                                                 *reader_field->content_occurrence);
    const auto bounded_context_debug = [&](std::uint32_t context_id) {
        const auto context = model.contexts.view(context_id);
        std::string details{"context=" + std::to_string(context_id) + "{"};
        for (std::size_t route_index = 0U; route_index < context.guard_routes.size(); ++route_index) {
            const auto route = context.guard_alternative(route_index);
            if (route_index != 0U)
                details += ";";
            details += "route=" + std::to_string(route_index) + "[";
            for (const auto& predicate : route.predicates) {
                details += std::to_string(std::to_underlying(predicate.predicate)) + ":L" +
                    std::to_string(predicate.left_occurrence) + ":R" +
                    std::to_string(predicate.right_occurrence.value_or(
                        std::numeric_limits<std::uint32_t>::max())) + ":S" +
                    std::to_string(std::to_underlying(predicate.strength)) + ":W" +
                    std::to_string(predicate.left_width_bits) + "/" +
                    std::to_string(predicate.right_width_bits) + ",";
            }
            details += "]";
        }
        details += "}";
        return details;
    };
    const auto range_guard_debug_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.field_slot_type_constraints";
    });
    std::int64_t ordered_rebase_debug_count{-1};
    if (range_guard_debug_span != spans.spans().end()) {
        const auto attribute = std::ranges::find_if(range_guard_debug_span->attributes, [](const auto& value) {
            return value.key ==
                "class_recovery.field_slot_type_scalar_guard_ordered_affine_predicate_rebase_count";
        });
        if (attribute != range_guard_debug_span->attributes.end())
            if (const auto* number = std::get_if<std::int64_t>(&attribute->value))
                ordered_rebase_debug_count = *number;
    }
    ASSERT_NE(bounded_relation, model.relations.end())
        << "selector < 6 proves selector + 1 < 7 at the shared leaf after two call hops; rebases="
        << ordered_rebase_debug_count << "; store=" << bounded_store->guard << "/"
        << bounded_context_debug(bounded_store->context_id) << "; reader=" << reader_field->guard << "/"
        << bounded_context_debug(reader_field->context_id);
    ASSERT_NE(stronger_relation, model.relations.end())
        << "selector <= 4 is a strict subset of selector < 6 after the +1 actual reaches the shared leaf; "
        << "store=" << stronger_store->guard << "/" << bounded_context_debug(stronger_store->context_id)
        << "; reader=" << reader_field->guard << "/" << bounded_context_debug(reader_field->context_id);
    EXPECT_EQ(type_relation(*weak_store->content_occurrence, *reader_field->content_occurrence),
              model.relations.end())
        << "selector < 7 does not imply selector + 2 < 7 for every caller execution.";
    EXPECT_EQ(type_relation(*wrapping_store->content_occurrence, *reader_field->content_occurrence),
              model.relations.end())
        << "The wrapped selector + 1 case is outside the sufficient no-wrap guard subset.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const auto& frontier) {
        return frontier.reason == "guarded_interprocedural_field_slot_type_constraint_unsupported" &&
            frontier.occurrence == *reader_field->content_occurrence;
    })) << "Rejected order and wrap alternatives keep an explicit aggregate frontier.";

    const auto bounded_graph = graph_for(bounded_caller.function.key);
    ASSERT_TRUE(bounded_graph);
    const auto actual_definition = std::ranges::find_if(bounded_graph->operations, [&](const auto& operation) {
        if (operation.low_pcode.opcode != PcodeOpcode::int_add || !operation.output)
            return false;
        const auto output = std::ranges::find(bounded_graph->values, *operation.output, &GlobalDfgValue::id);
        return output != bounded_graph->values.end() && output->storage &&
            *output->storage == storage("register", 0x10U, 4U);
    });
    ASSERT_NE(actual_definition, bounded_graph->operations.end());
    const auto actual_operation_occurrence = std::ranges::find_if(model.occurrences, [&](const auto& occurrence) {
        return occurrence.function_index == bounded_function && occurrence.kind == SemanticNodeKind::operation &&
            occurrence.local_id == actual_definition->id;
    });
    ASSERT_NE(actual_operation_occurrence, model.occurrences.end());
    const auto actual_operation_index = static_cast<std::uint32_t>(
        actual_operation_occurrence - model.occurrences.begin());
    EXPECT_TRUE(std::ranges::contains(bounded_relation->support_occurrences, actual_operation_index))
        << "The ordered guard proof must retain the source INT_ADD occurrence.";

    const auto stronger_graph = graph_for(stronger_bound_caller.function.key);
    ASSERT_TRUE(stronger_graph);
    const auto stronger_definition = std::ranges::find_if(stronger_graph->operations, [&](const auto& operation) {
        if (operation.low_pcode.opcode != PcodeOpcode::int_add || !operation.output)
            return false;
        const auto output = std::ranges::find(stronger_graph->values, *operation.output, &GlobalDfgValue::id);
        return output != stronger_graph->values.end() && output->storage &&
            *output->storage == storage("register", 0x10U, 4U);
    });
    ASSERT_NE(stronger_definition, stronger_graph->operations.end());
    const auto stronger_operation_occurrence = std::ranges::find_if(
        model.occurrences, [&](const auto& occurrence) {
            return occurrence.function_index == stronger_function && occurrence.kind == SemanticNodeKind::operation &&
                occurrence.local_id == stronger_definition->id;
        });
    ASSERT_NE(stronger_operation_occurrence, model.occurrences.end());
    const auto stronger_operation_index = static_cast<std::uint32_t>(
        stronger_operation_occurrence - model.occurrences.begin());
    EXPECT_TRUE(std::ranges::contains(stronger_relation->support_occurrences, stronger_operation_index))
        << "The interval implication must retain the computed +1 operation as provenance.";

    const auto reader_field_index = static_cast<std::uint32_t>(reader_field - model.fields.begin());
    const auto relay_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{reader_field_index} &&
            field.projection_call_occurrence &&
            model.occurrences[*field.projection_call_occurrence].function_index == relay_function;
    });
    ASSERT_NE(relay_field, model.fields.end());
    const auto relay_field_index = static_cast<std::uint32_t>(relay_field - model.fields.begin());
    const auto bounded_projection = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{relay_field_index} &&
            field.projection_call_occurrence &&
            model.occurrences[*field.projection_call_occurrence].function_index == bounded_function;
    });
    ASSERT_NE(bounded_projection, model.fields.end());
    ASSERT_TRUE(bounded_projection->projection_call_occurrence);
    EXPECT_TRUE(std::ranges::contains(bounded_relation->support_occurrences,
                                      *bounded_projection->projection_call_occurrence))
        << "The MAY relation must retain the second callsite in its two-hop projection.";

    const auto stronger_projection = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{relay_field_index} &&
            field.projection_call_occurrence &&
            model.occurrences[*field.projection_call_occurrence].function_index == stronger_function;
    });
    ASSERT_NE(stronger_projection, model.fields.end());
    ASSERT_TRUE(stronger_projection->projection_call_occurrence);
    EXPECT_TRUE(std::ranges::contains(stronger_relation->support_occurrences,
                                      *stronger_projection->projection_call_occurrence))
        << "The interval-based MAY relation must retain both projected call boundaries.";

    const auto range_guard_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.field_slot_type_constraints";
    });
    ASSERT_NE(range_guard_span, spans.spans().end());
    const auto ordered_rebase_count = std::ranges::find_if(
        range_guard_span->attributes, [](const auto& attribute) {
            return attribute.key ==
                "class_recovery.field_slot_type_scalar_guard_ordered_affine_predicate_rebase_count";
        });
    ASSERT_NE(ordered_rebase_count, range_guard_span->attributes.end());
    const auto* ordered_rebase_value = std::get_if<std::int64_t>(&ordered_rebase_count->value);
    ASSERT_NE(ordered_rebase_value, nullptr);
    EXPECT_GT(*ordered_rebase_value, 0);
    const auto range_implication_count = std::ranges::find_if(
        range_guard_span->attributes, [](const auto& attribute) {
            return attribute.key == "class_recovery.field_slot_type_unsigned_guard_range_implication_count";
        });
    ASSERT_NE(range_implication_count, range_guard_span->attributes.end());
    const auto* range_implication_value = std::get_if<std::int64_t>(&range_implication_count->value);
    ASSERT_NE(range_implication_value, nullptr);
    EXPECT_GT(*range_implication_value, 0)
        << "The non-identical <= caller interval must be accounted for in solver telemetry.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
            record.message == "Derived context-safe type constraints for shared memory field slots" &&
            std::ranges::any_of(record.fields, [](const auto& field) {
                return field.key == "scalar_guard_ordered_affine_predicate_rebase_count" &&
                    std::get_if<std::int64_t>(&field.value) && *std::get_if<std::int64_t>(&field.value) > 0;
            }) &&
            std::ranges::any_of(record.fields, [](const auto& field) {
                return field.key == "unsigned_guard_range_implication_count" &&
                    std::get_if<std::int64_t>(&field.value) && *std::get_if<std::int64_t>(&field.value) > 0;
            });
    })) << "The aggregate lifecycle log must report safe ordered affine rebases.";

    const auto local_selector_origin = [&](const auto& input) -> std::optional<GlobalDfgSliceOrigin> {
        const auto graph = graph_for(input.function.key);
        if (!graph)
            return std::nullopt;
        const auto entry = std::ranges::find_if(graph->values, [](const auto& value) {
            return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
                *value.storage == storage("register", 0x10U, 4U);
        });
        if (entry == graph->values.end())
            return std::nullopt;
        return GlobalDfgSliceOrigin{input.function.key, entry->id, false, graph->graph_version};
    };
    const auto reader_origin = local_selector_origin(reader);
    const auto bounded_origin = local_selector_origin(bounded_caller);
    const auto weak_origin = local_selector_origin(weak_bound_caller);
    const auto wrapping_origin = local_selector_origin(wrapping_caller);
    const auto stronger_origin = local_selector_origin(stronger_bound_caller);
    ASSERT_TRUE(reader_origin);
    ASSERT_TRUE(bounded_origin);
    ASSERT_TRUE(weak_origin);
    ASSERT_TRUE(wrapping_origin);
    ASSERT_TRUE(stronger_origin);

    std::vector<SemanticReportFunction> report_functions{
        {reader, graph_for(reader.function.key),
         "struct RangeRecord { unsigned long long id; unsigned int tag; unsigned int reserved_0c; "
         "unsigned int reserved_10; unsigned int range_value_14; };\n"
         "unsigned int range_reader(RangeRecord *p, unsigned int selector) {\n"
         "    if (p->tag == 1 && selector < 7) return p->range_value_14;\n"
         "    return 0;\n"
         "}"},
        {relay, graph_for(relay.function.key),
         "unsigned int range_reader(RangeRecord *, unsigned int);\n"
         "unsigned int range_relay(RangeRecord *p, unsigned int selector) {\n"
         "    return range_reader(p, selector);\n"
         "}"},
        {bounded_caller, graph_for(bounded_caller.function.key),
         "void bounded_range_caller(RangeRecord *p, unsigned int selector) {\n"
         "    if (p->tag == 1 && selector < 6) {\n"
         "        p->range_value_14 = selector;\n"
         "        range_relay(p, selector + 1);\n"
         "    }\n"
         "}"},
        {weak_bound_caller, graph_for(weak_bound_caller.function.key),
         "void weak_bound_range_caller(RangeRecord *p, unsigned int selector) {\n"
         "    if (p->tag == 1 && selector < 7) {\n"
         "        p->range_value_14 = selector;\n"
         "        range_relay(p, selector + 2);\n"
         "    }\n"
         "}"},
        {wrapping_caller, graph_for(wrapping_caller.function.key),
         "void wrapping_range_caller(RangeRecord *p, unsigned int selector) {\n"
         "    if (p->tag == 1 && selector > 0xfffffffdu) {\n"
         "        p->range_value_14 = selector;\n"
         "        range_relay(p, selector + 1);\n"
         "    }\n"
         "}"},
        {stronger_bound_caller, graph_for(stronger_bound_caller.function.key),
         "void range_stronger_affine_caller(RangeRecord *p, unsigned int selector) {\n"
         "    if (p->tag == 1 && selector <= 4) {\n"
         "        p->range_value_14 = selector;\n"
         "        range_relay(p, selector + 1);\n"
         "    }\n"
         "}"},
    };
    ASSERT_TRUE(std::ranges::all_of(report_functions, [](const auto& function) {
        return static_cast<bool>(function.graph);
    }));
    verify_semantic_reports(
        *global_dfg, "ScalarGuardUnsignedRangeRebasesAcrossCallOnlyRelay",
        "The reader uses the unsigned selector range [0,7) to qualify a field load. A caller with selector < 6 "
        "passes selector + 1 through a call-only relay, so its range proves the leaf guard without modular wrap. "
        "A stronger selector <= 4 caller also proves the leaf range selector + 1 < 7 by interval inclusion. A "
        "weaker selector < 7 caller passing selector + 2 and a near-UINT32_MAX caller passing selector + 1 remain "
        "unresolved. Proven routes receive MAY field type relations, with both call hops and the INT_ADD retained "
        "as provenance.",
        report_functions, model,
        {"selector < 6 exactly matches the normalized sufficient no-wrap subset for selector + 1 < 7.",
         "selector <= 4 is translated to the closed interval [0,4], which is contained in the source interval "
         "[0,5]; cross-operator implication is therefore proven without rewriting either P-code predicate.",
         "The positive field-slot relation is MAY and carries the computed operation and both callsite projections.",
         "The range analyzer does not rewrite computed values into exact aliases or SAME_TYPE facts."},
        {"selector < 7 does not imply selector + 2 < 7, so the weak-bound caller has no field-slot relation.",
         "The near-UINT32_MAX route may wrap selector + 1; this bounded rule declines that disjunction."},
        {"The unsupported alternatives retain an aggregate guarded-projection frontier."},
        {}, {*reader_origin, *bounded_origin, *weak_origin, *wrapping_origin, *stronger_origin}, {},
        std::numeric_limits<std::size_t>::max(), {}, true);
}

/// Rebases an unsigned lower-bound predicate through a subtractive call actual and checks range implication.
/// The selector >= 6 caller matches the no-underflow subset; selector > 6 is stronger and selector >= 5 is weak.
TEST(ClassRecoveryTypeCapabilityIntegration, RebasesNoUnderflowUnsignedLowerBoundAcrossCallOnlyRelay) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t reader_entry = 0x849100U;
    constexpr std::uint64_t relay_entry = 0x849200U;
    constexpr std::uint64_t bounded_caller_entry = 0x849300U;
    constexpr std::uint64_t weak_caller_entry = 0x849400U;
    constexpr std::uint64_t stronger_caller_entry = 0x849500U;
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = **profile_result;

    /// The reader reaches its payload only when the unsigned selector is at least five.
    const auto make_reader = [&] {
        const std::string name{"subtract_range_reader"};
        const auto receiver = storage("register", 0x08U, 8U);
        const auto selector = storage("register", 0x10U, 4U);
        const auto tag_address = storage("unique", reader_entry + 0x100U, 8U);
        const auto tag = storage("unique", reader_entry + 0x108U, 4U);
        const auto tag_condition = storage("unique", reader_entry + 0x110U, 1U);
        const auto range_condition = storage("unique", reader_entry + 0x118U, 1U);
        const auto payload_address = storage("unique", reader_entry + 0x120U, 8U);
        const auto payload = storage("unique", reader_entry + 0x128U, 4U);
        auto input = function_input(name, "ram", reader_entry, {
            instruction(name, Address{AddressSpaceId{"ram"}, reader_entry}, {
                operation(PcodeOpcode::int_add, tag_address, {receiver, storage("const", 0x08U, 8U)}),
                operation(PcodeOpcode::load, tag,
                          {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
                operation(PcodeOpcode::int_equal, tag_condition, {tag, storage("const", 1U, 4U)}),
                operation(PcodeOpcode::cbranch, std::nullopt,
                          {storage("const", reader_entry + 2U, 8U), tag_condition}),
            }, conditional_flow("ram", reader_entry + 2U)),
            one_operation_instruction(name, "ram", reader_entry + 1U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
            instruction(name, Address{AddressSpaceId{"ram"}, reader_entry + 2U}, {
                operation(PcodeOpcode::int_less, range_condition, {selector, storage("const", 5U, 4U)}),
                operation(PcodeOpcode::cbranch, std::nullopt,
                          {storage("const", reader_entry + 4U, 8U), range_condition}),
            }, conditional_flow("ram", reader_entry + 4U)),
            instruction(name, Address{AddressSpaceId{"ram"}, reader_entry + 3U}, {
                operation(PcodeOpcode::int_add, payload_address, {receiver, storage("const", 0x14U, 8U)}),
                operation(PcodeOpcode::load, payload,
                          {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
                operation(PcodeOpcode::return_op, std::nullopt, {payload}),
            }, return_flow()),
            one_operation_instruction(name, "ram", reader_entry + 4U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
        });
        input.memory_big_endian = false;
        input.calling_convention_profile = profile;
        return input;
    };

    /// The call-only relay preserves both ABI argument registers for the reader.
    const auto make_relay = [&] {
        const std::string name{"subtract_range_relay"};
        auto input = function_input(name, "ram", relay_entry, {
            one_operation_instruction(name, "ram", relay_entry,
                operation(PcodeOpcode::call, std::nullopt, {storage("const", reader_entry, 8U)})),
            one_operation_instruction(name, "ram", relay_entry + 1U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
        });
        input.calling_convention_profile = profile;
        return input;
    };

    /// A false edge from selector <[=] bound reaches the STORE and forwards selector - 1 in RDX.
    const auto make_caller = [&](std::string name, std::uint64_t entry, std::uint32_t bound,
                                 bool stricter_greater = false) {
        const auto receiver = storage("register", 0x08U, 8U);
        const auto selector = storage("register", 0x10U, 4U);
        const auto tag_address = storage("unique", entry + 0x100U, 8U);
        const auto tag = storage("unique", entry + 0x108U, 4U);
        const auto tag_condition = storage("unique", entry + 0x110U, 1U);
        const auto range_condition = storage("unique", entry + 0x118U, 1U);
        const auto payload_address = storage("unique", entry + 0x120U, 8U);
        const auto call_selector = storage("register", 0x10U, 4U);
        auto input = function_input(name, "ram", entry, {
            instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
                operation(PcodeOpcode::int_add, tag_address, {receiver, storage("const", 0x08U, 8U)}),
                operation(PcodeOpcode::load, tag,
                          {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
                operation(PcodeOpcode::int_equal, tag_condition, {tag, storage("const", 1U, 4U)}),
                operation(PcodeOpcode::cbranch, std::nullopt,
                          {storage("const", entry + 2U, 8U), tag_condition}),
            }, conditional_flow("ram", entry + 2U)),
            one_operation_instruction(name, "ram", entry + 1U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
            instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
                operation(stricter_greater ? PcodeOpcode::int_less_equal : PcodeOpcode::int_less,
                          range_condition, {selector, storage("const", bound, 4U)}),
                operation(PcodeOpcode::cbranch, std::nullopt,
                          {storage("const", entry + 4U, 8U), range_condition}),
            }, conditional_flow("ram", entry + 4U)),
            instruction(name, Address{AddressSpaceId{"ram"}, entry + 3U}, {
                operation(PcodeOpcode::int_add, payload_address, {receiver, storage("const", 0x14U, 8U)}),
                operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U, 8U), payload_address, selector}, memory_space("ram")),
                operation(PcodeOpcode::int_sub, call_selector, {selector, storage("const", 1U, 4U)}),
                operation(PcodeOpcode::call, std::nullopt, {storage("const", relay_entry, 8U)}),
            }),
            one_operation_instruction(name, "ram", entry + 4U,
                operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
        });
        input.calling_convention_profile = profile;
        return input;
    };

    auto reader = make_reader();
    auto relay = make_relay();
    auto bounded_caller = make_caller("bounded_subtractive_range_caller", bounded_caller_entry, 6U);
    auto weak_caller = make_caller("weak_subtractive_range_caller", weak_caller_entry, 5U);
    auto stronger_caller = make_caller("stronger_subtractive_range_caller", stronger_caller_entry, 6U, true);
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const std::vector<GlobalDfgFunctionInput> inputs{reader, relay, bounded_caller, weak_caller, stronger_caller};
    const auto graphs_result = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graphs_result) << graphs_result.error().message;
    ASSERT_EQ(graphs_result->size(), inputs.size());
    const auto model_result = semantic_service->build(*global_dfg, "scalar-guard-subtractive-range-rebase-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto function_index_for = [&](const auto& key) {
        const auto found = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        return found == model.functions.end()
            ? std::numeric_limits<std::uint32_t>::max()
            : static_cast<std::uint32_t>(found - model.functions.begin());
    };
    const auto graph_for = [&](const auto& key) {
        const auto found = std::ranges::find_if(*graphs_result, [&](const auto& graph) {
            return graph->function == key;
        });
        return found == graphs_result->end() ? std::shared_ptr<const GlobalDfgLocalGraph>{} : *found;
    };
    const auto reader_function = function_index_for(reader.function.key);
    const auto relay_function = function_index_for(relay.function.key);
    const auto bounded_function = function_index_for(bounded_caller.function.key);
    const auto weak_function = function_index_for(weak_caller.function.key);
    const auto stronger_function = function_index_for(stronger_caller.function.key);
    ASSERT_NE(reader_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(relay_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(bounded_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(weak_function, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(stronger_function, std::numeric_limits<std::uint32_t>::max());

    const auto field_for = [&](std::uint32_t function_index, bool is_write) {
        return std::ranges::find_if(model.fields, [&](const auto& field) {
            return !field.projection_source_field && field.is_write == is_write && field.byte_offset == 0x14 &&
                field.access_width_bytes == 4U && field.content_occurrence &&
                field.operation_occurrence < model.occurrences.size() &&
                model.occurrences[field.operation_occurrence].function_index == function_index;
        });
    };
    const auto reader_field = field_for(reader_function, false);
    const auto bounded_store = field_for(bounded_function, true);
    const auto weak_store = field_for(weak_function, true);
    const auto stronger_store = field_for(stronger_function, true);
    ASSERT_NE(reader_field, model.fields.end());
    ASSERT_NE(bounded_store, model.fields.end());
    ASSERT_NE(weak_store, model.fields.end());
    ASSERT_NE(stronger_store, model.fields.end());
    const auto type_relation = [&](std::uint32_t source, std::uint32_t destination) {
        return std::ranges::find_if(model.relations, [&](const auto& relation) {
            return relation.kind == SemanticRelationKind::type_assignability &&
                relation.source_occurrence == source && relation.destination_occurrence == destination &&
                relation.strength == SemanticEvidenceStrength::may;
        });
    };
    const auto bounded_relation = type_relation(*bounded_store->content_occurrence,
                                                *reader_field->content_occurrence);
    const auto stronger_relation = type_relation(*stronger_store->content_occurrence,
                                                 *reader_field->content_occurrence);
    ASSERT_NE(bounded_relation, model.relations.end())
        << "selector >= 6 proves selector - 1 >= 5 without unsigned underflow.";
    ASSERT_NE(stronger_relation, model.relations.end())
        << "selector > 6 is contained in the normalized selector >= 6 subset for selector - 1 >= 5.";
    EXPECT_EQ(type_relation(*weak_store->content_occurrence, *reader_field->content_occurrence),
              model.relations.end())
        << "selector >= 5 includes selector == 5, whose subtractive call actual does not satisfy the reader guard.";

    const auto bounded_graph = graph_for(bounded_caller.function.key);
    ASSERT_TRUE(bounded_graph);
    const auto subtractive_definition = std::ranges::find_if(bounded_graph->operations, [&](const auto& operation) {
        if (operation.low_pcode.opcode != PcodeOpcode::int_sub || !operation.output)
            return false;
        const auto output = std::ranges::find(bounded_graph->values, *operation.output, &GlobalDfgValue::id);
        return output != bounded_graph->values.end() && output->storage &&
            *output->storage == storage("register", 0x10U, 4U);
    });
    ASSERT_NE(subtractive_definition, bounded_graph->operations.end());
    const auto subtractive_occurrence = std::ranges::find_if(model.occurrences, [&](const auto& occurrence) {
        return occurrence.function_index == bounded_function && occurrence.kind == SemanticNodeKind::operation &&
            occurrence.local_id == subtractive_definition->id;
    });
    ASSERT_NE(subtractive_occurrence, model.occurrences.end());
    EXPECT_TRUE(std::ranges::contains(bounded_relation->support_occurrences,
        static_cast<std::uint32_t>(subtractive_occurrence - model.occurrences.begin())))
        << "The MAY relation must retain the selector - 1 INT_SUB as proof provenance.";

    const auto stronger_graph = graph_for(stronger_caller.function.key);
    ASSERT_TRUE(stronger_graph);
    const auto stronger_subtractive_definition = std::ranges::find_if(
        stronger_graph->operations, [&](const auto& operation) {
            if (operation.low_pcode.opcode != PcodeOpcode::int_sub || !operation.output)
                return false;
            const auto output = std::ranges::find(stronger_graph->values, *operation.output, &GlobalDfgValue::id);
            return output != stronger_graph->values.end() && output->storage &&
                *output->storage == storage("register", 0x10U, 4U);
        });
    ASSERT_NE(stronger_subtractive_definition, stronger_graph->operations.end());
    const auto stronger_subtractive_occurrence = std::ranges::find_if(
        model.occurrences, [&](const auto& occurrence) {
            return occurrence.function_index == stronger_function &&
                occurrence.kind == SemanticNodeKind::operation &&
                occurrence.local_id == stronger_subtractive_definition->id;
        });
    ASSERT_NE(stronger_subtractive_occurrence, model.occurrences.end());
    EXPECT_TRUE(std::ranges::contains(stronger_relation->support_occurrences,
        static_cast<std::uint32_t>(stronger_subtractive_occurrence - model.occurrences.begin())))
        << "The stronger-range relation must retain the computed subtractive operation as provenance.";

    const auto reader_field_index = static_cast<std::uint32_t>(reader_field - model.fields.begin());
    const auto relay_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{reader_field_index} &&
            field.projection_call_occurrence &&
            model.occurrences[*field.projection_call_occurrence].function_index == relay_function;
    });
    ASSERT_NE(relay_field, model.fields.end());
    const auto relay_field_index = static_cast<std::uint32_t>(relay_field - model.fields.begin());
    const auto bounded_projection = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{relay_field_index} &&
            field.projection_call_occurrence &&
            model.occurrences[*field.projection_call_occurrence].function_index == bounded_function;
    });
    ASSERT_NE(bounded_projection, model.fields.end());
    ASSERT_TRUE(bounded_projection->projection_call_occurrence);
    EXPECT_TRUE(std::ranges::contains(bounded_relation->support_occurrences,
                                      *bounded_projection->projection_call_occurrence));
    const auto stronger_projection = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{relay_field_index} &&
            field.projection_call_occurrence &&
            model.occurrences[*field.projection_call_occurrence].function_index == stronger_function;
    });
    ASSERT_NE(stronger_projection, model.fields.end());
    ASSERT_TRUE(stronger_projection->projection_call_occurrence);
    EXPECT_TRUE(std::ranges::contains(stronger_relation->support_occurrences,
                                      *stronger_projection->projection_call_occurrence));

    const auto range_guard_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.field_slot_type_constraints";
    });
    ASSERT_NE(range_guard_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(range_guard_span->attributes, [](const auto& attribute) {
        return attribute.key ==
                "class_recovery.field_slot_type_scalar_guard_ordered_affine_predicate_rebase_count" &&
            std::get_if<std::int64_t>(&attribute.value) && *std::get_if<std::int64_t>(&attribute.value) > 0;
    }));
    EXPECT_TRUE(std::ranges::any_of(range_guard_span->attributes, [](const auto& attribute) {
        return attribute.key == "class_recovery.field_slot_type_unsigned_guard_range_implication_count" &&
            std::get_if<std::int64_t>(&attribute.value) && *std::get_if<std::int64_t>(&attribute.value) > 0;
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
            record.message == "Derived context-safe type constraints for shared memory field slots" &&
            std::ranges::any_of(record.fields, [](const auto& field) {
                return field.key == "scalar_guard_ordered_affine_predicate_rebase_count" &&
                    std::get_if<std::int64_t>(&field.value) && *std::get_if<std::int64_t>(&field.value) > 0;
            });
    }));

    const auto local_selector_origin = [&](const auto& input) -> std::optional<GlobalDfgSliceOrigin> {
        const auto graph = graph_for(input.function.key);
        if (!graph)
            return std::nullopt;
        const auto entry = std::ranges::find_if(graph->values, [](const auto& value) {
            return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
                *value.storage == storage("register", 0x10U, 4U);
        });
        if (entry == graph->values.end())
            return std::nullopt;
        return GlobalDfgSliceOrigin{input.function.key, entry->id, false, graph->graph_version};
    };
    const auto reader_origin = local_selector_origin(reader);
    const auto bounded_origin = local_selector_origin(bounded_caller);
    const auto weak_origin = local_selector_origin(weak_caller);
    const auto stronger_origin = local_selector_origin(stronger_caller);
    ASSERT_TRUE(reader_origin);
    ASSERT_TRUE(bounded_origin);
    ASSERT_TRUE(weak_origin);
    ASSERT_TRUE(stronger_origin);

    std::vector<SemanticReportFunction> report_functions{
        {reader, graph_for(reader.function.key),
         "struct RangeRecord { unsigned long long id; unsigned int tag; unsigned int reserved_0c; "
         "unsigned int reserved_10; unsigned int range_value_14; };\n"
         "unsigned int subtract_reader(RangeRecord *p, unsigned int selector) {\n"
         "    if (p->tag != 1 || selector < 5) return 0;\n"
         "    return p->range_value_14;\n"
         "}"},
        {relay, graph_for(relay.function.key),
         "unsigned int subtract_reader(RangeRecord *, unsigned int);\n"
         "unsigned int subtract_relay(RangeRecord *p, unsigned int selector) {\n"
         "    return subtract_reader(p, selector);\n"
         "}"},
        {bounded_caller, graph_for(bounded_caller.function.key),
         "void bounded_subtractive_caller(RangeRecord *p, unsigned int selector) {\n"
         "    if (p->tag != 1 || selector < 6) return;\n"
         "    p->range_value_14 = selector;\n"
         "    subtract_relay(p, selector - 1);\n"
         "}"},
        {weak_caller, graph_for(weak_caller.function.key),
         "void weak_subtractive_caller(RangeRecord *p, unsigned int selector) {\n"
         "    if (p->tag != 1 || selector < 5) return;\n"
         "    p->range_value_14 = selector;\n"
         "    subtract_relay(p, selector - 1);\n"
         "}"},
        {stronger_caller, graph_for(stronger_caller.function.key),
         "void stronger_subtractive_caller(RangeRecord *p, unsigned int selector) {\n"
         "    if (p->tag != 1 || selector <= 6) return;\n"
         "    p->range_value_14 = selector;\n"
         "    subtract_relay(p, selector - 1);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "SubtractiveScalarGuardNoUnderflowRebasesAcrossCallOnlyRelay",
        "The reader requires an unsigned selector >= 5. A caller guarded by selector >= 6 passes selector - 1 "
        "through a call-only relay, proving the reader guard on a no-underflow subset. A stricter selector > 6 "
        "caller also proves it through unsigned interval inclusion. The weaker selector >= 5 caller remains "
        "unresolved. Proven routes receive MAY field type relations, and each computed INT_SUB plus both call hops "
        "remain in provenance.",
        report_functions, model,
        {"selector >= 6 implies selector - 1 >= 5 without unsigned underflow.",
         "The stricter selector > 6 route maps to [7, UINT32_MAX], contained in the rebased source interval "
         "[6, UINT32_MAX].",
         "The field-slot relation is MAY and retains the subtractive operation and both call-boundary projections.",
         "The computed selector stays distinct from its source value; no ExactBits or SameType fact is created."},
        {"selector >= 5 includes the boundary value 5, which becomes 4 at the reader, so no guarded relation is inferred."},
        {"The unsupported weak lower-bound route retains an aggregate guarded-projection frontier."},
        {}, {*reader_origin, *bounded_origin, *weak_origin, *stronger_origin}, {},
        std::numeric_limits<std::size_t>::max(), {}, true);
}

} // namespace recode::services::class_recovery::type_capability_tests
