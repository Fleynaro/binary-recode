// Module purpose: This integration suite verifies that pointee read/write requirements are inferred from Low P-code
// dereferences and propagated backward across real ABI call bindings without merging different invocation contexts.
// Its report oracle explains the fixture, while only the three machine-built function graphs enter analysis.
module;

#include <gtest/gtest.h>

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
import recode.runtime.telemetry;
import recode.service.class_recovery;
import recode.service.class_recovery.tests;
import recode.service.global_dfg;
import global_dfg.test_support;

namespace recode::services::class_recovery::type_capability_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::PcodeOpcode;
using recode::core::StorageLocation;
namespace telemetry = recode::runtime::telemetry;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::microsoft_x64_test_profile;
using recode::services::global_dfg::tests::one_operation_instruction;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Propagates pointee reads and writes from separate helper functions to one shared caller value.
/// The fixture uses only ABI register state and memory operations; matching contextual evidence proves that access
/// capabilities cross address arithmetic and call boundaries without leaking from one call to the other.
TEST(ClassRecoveryTypeCapabilityIntegration, PropagatesReadAndWriteRequirementsThroughMatchedCalls) {
    recode::runtime::telemetry::SpanCaptureScope spans;
    recode::runtime::telemetry::DiagnosticCaptureScope logs;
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
    const auto model_result = service->build(*global_dfg, "pointee-read-write-capabilities-v1");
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
    EXPECT_NE(encoded->find("\"schema\":32"), std::string::npos);
    const auto restored = service->decode_snapshot(*encoded);
    ASSERT_TRUE(restored) << restored.error().message;
    EXPECT_TRUE(std::ranges::any_of((*restored)->type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.pointer_capability == SemanticPointerAccessCapability::read_pointee;
    }));
    EXPECT_TRUE(std::ranges::any_of((*restored)->type_evidence, [](const SemanticTypeEvidence& evidence) {
        return evidence.pointer_capability == SemanticPointerAccessCapability::write_pointee;
    }));
    const auto schema_v30 = recode::services::class_recovery::tests::schema_v30_snapshot_from_v31(*encoded);
    ASSERT_TRUE(schema_v30);
    const auto restored_v30 = service->decode_snapshot(*schema_v30);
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

} // namespace recode::services::class_recovery::type_capability_tests
