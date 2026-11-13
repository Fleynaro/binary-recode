// Module purpose: This suite checks bounded recursive type-shape queries, context-safe caller projections, and
// source-linked type-use annotations. Machine-backed fixtures verify finite recursion, guarded helper separation,
// transitive call views, and affine receiver projection; paired reports explain each semantic view beside raw DFG.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.regular_type_graph_tests;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.class_recovery;
import recode.core.contracts.global_dfg;
import recode.core.pcode_opcode;
import recode.observability.telemetry;
import recode.service.class_recovery;
import recode.service.class_recovery.tests;
import recode.service.global_dfg;
import global_dfg.report_generator;
import global_dfg.test_support;

namespace recode::services::class_recovery::regular_type_graph_tests {

using namespace recode::core::contracts;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::PcodeOpcode;
namespace telemetry = recode::observability::telemetry;
using recode::services::class_recovery::tests::SemanticReportFunction;
using recode::services::class_recovery::tests::verify_semantic_reports;
using recode::services::global_dfg::tests::conditional_flow;
using recode::services::global_dfg::tests::function_input;
using recode::services::global_dfg::tests::instruction;
using recode::services::global_dfg::tests::memory_space;
using recode::services::global_dfg::tests::microsoft_x64_test_profile;
using recode::services::global_dfg::tests::one_operation_instruction;
using recode::services::global_dfg::tests::operation;
using recode::services::global_dfg::tests::return_flow;
using recode::services::global_dfg::tests::storage;

/// Checks whether one durable context contains another context through its explicit AND-composition edges.
/// @param model Semantic model that owns both context rows.
/// @param composed_context Root context assigned to a projected fact.
/// @param required_context Caller or source context whose namespace must remain represented.
/// @return True when the required context is the root or a reachable conjunctive child.
[[nodiscard]] bool context_contains_conjunctive_child(const ProgramSemanticModel& model,
                                                       std::uint32_t composed_context,
                                                       std::uint32_t required_context) {
    if (composed_context == required_context)
        return true;
    if (composed_context >= model.contexts.size() || required_context >= model.contexts.size())
        return false;
    std::vector<std::uint32_t> pending{composed_context};
    std::vector<std::uint8_t> visited(model.contexts.size());
    while (!pending.empty()) {
        const auto current = pending.back();
        pending.pop_back();
        if (current >= model.contexts.size() || visited[current] != 0U)
            continue;
        visited[current] = 1U;
        const auto context = model.contexts.view(current);
        for (const auto child : context.conjunctive_contexts) {
            if (child == required_context)
                return true;
            if (child < model.contexts.size())
                pending.push_back(child);
        }
    }
    return false;
}

/// Reads one type-use row through the checked contract used by page-backed semantic models.
/// @param model Immutable semantic model whose type-evidence table owns the requested row.
/// @param row_index Stable table-local ordinal of the requested type-use fact.
/// @return A value copy of the row, or throws a diagnostic if the page store cannot provide it.
[[nodiscard]] SemanticTypeEvidence read_type_evidence_row(const ProgramSemanticModel& model,
                                                          std::uint32_t row_index) {
    const auto row = model.type_evidence.read(row_index);
    if (!row)
        throw std::runtime_error{"Cannot read type-evidence test row: " + row.error().message};
    return *row;
}

/// Builds Low P-code that stores an input Node pointer into its own next field and dereferences that link.
/// @param entry Function entry address anchoring all unique-space operation outputs.
/// @return Function graph input containing only machine operations and an established Microsoft x64 ABI profile.
/// @invariants The self-reference comes from storing the exact input pointer used for field addressing.
[[nodiscard]] GlobalDfgFunctionInput self_linked_stack_node_fixture(std::uint64_t entry) {
    const std::string name{"self_linked_stack_node"};
    const auto object = storage("register", 0x08U, 8U);
    const auto next_slot = storage("unique", entry + 0x108U, 8U);
    const auto next_value = storage("unique", entry + 0x110U, 8U);
    const auto value_address = storage("unique", entry + 0x118U, 8U);
    const auto value = storage("unique", entry + 0x120U, 8U);
    const auto incremented_value = storage("unique", entry + 0x128U, 8U);
    const auto adjusted_slot = storage("unique", entry + 0x130U, 8U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, next_slot, {object, storage("const", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), next_slot, object}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::load, next_value,
                      {storage("const", 1U, 8U), next_slot}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::int_add, value_address,
                      {next_value, storage("const", 0x10U, 8U)})),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::load, value,
                      {storage("const", 1U, 8U), value_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::int_add, incremented_value, {value, storage("const", 1U, 8U)})),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::int_add, adjusted_slot,
                      {object, storage("const", 0x20U, 8U)})),
        one_operation_instruction(name, "ram", entry + 7U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), adjusted_slot, incremented_value}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 8U,
            operation(PcodeOpcode::return_op, std::nullopt, {incremented_value}), return_flow()),
    });
}

/// Returns a readable byte offset for the graph's field-slot labels.
/// @param offset Signed owner-relative byte offset recovered from one memory operation.
/// @return Stable decimal displacement with an explicit sign.
[[nodiscard]] std::string graph_offset_label(std::int64_t offset) {
    return offset >= 0 ? "+" + std::to_string(offset) : std::to_string(offset);
}

/// Makes contextual state labels distinguish repeated views without exposing process-local pointers or addresses.
/// @param context_id Dense model context ID, or UINT32_MAX when the route has no contextual qualifier.
/// @return Mermaid-safe context label suitable for a report node or edge.
[[nodiscard]] std::string graph_context_label(std::uint32_t context_id) {
    return context_id == std::numeric_limits<std::uint32_t>::max()
        ? "context any"
        : "context C" + std::to_string(context_id);
}

/// Builds a helper whose payload read is reachable only when its own receiver tag equals one.
/// @param entry Function entry address used for Low P-code and unique-space identities.
/// @return Low-P-code function with a guarded four-byte read through its RCX receiver.
/// @invariants The helper guard's SSA values are local to this function and must not be merged with caller contexts.
[[nodiscard]] GlobalDfgFunctionInput guarded_shared_helper_fixture(std::uint64_t entry) {
    const std::string name{"guarded_shared_helper"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto tag_address = storage("unique", entry + 0x100U, 8U);
    const auto tag = storage("unique", entry + 0x108U, 4U);
    const auto condition = storage("unique", entry + 0x110U, 1U);
    const auto payload_address = storage("unique", entry + 0x118U, 8U);
    const auto payload = storage("unique", entry + 0x120U, 8U);
    const auto pointee_address = storage("unique", entry + 0x128U, 8U);
    const auto pointee_value = storage("unique", entry + 0x130U, 4U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, tag_address,
                      {receiver, storage("const", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::load, tag,
                      {storage("const", 1U, 8U), tag_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::int_equal, condition, {tag, storage("const", 1U, 4U)})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 6U, 8U), condition}),
            recode::services::global_dfg::tests::conditional_flow("ram", entry + 6U)),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::int_add, payload_address,
                      {receiver, storage("const", 0x10U, 8U)})),
        one_operation_instruction(name, "ram", entry + 7U,
            operation(PcodeOpcode::load, payload,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 8U,
            operation(PcodeOpcode::int_add, pointee_address,
                      {payload, storage("const", 0x20U, 8U)})),
        one_operation_instruction(name, "ram", entry + 9U,
            operation(PcodeOpcode::load, pointee_value,
                      {storage("const", 1U, 8U), pointee_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 10U,
            operation(PcodeOpcode::int_add, storage("register", 0U, 4U),
                      {pointee_value, storage("const", 1U, 4U)})),
        one_operation_instruction(name, "ram", entry + 11U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds one caller with a local receiver field read and an unadjusted call to the shared guarded helper.
/// @param name Stable caller function name for the fixture report.
/// @param entry Caller code address used for Low P-code identities.
/// @param helper_entry Direct target address of the guarded helper.
/// @return Low-P-code caller whose RCX receiver is independently rooted before the call.
/// @invariants Different caller functions must receive distinct projected field rows and invocation contexts.
[[nodiscard]] GlobalDfgFunctionInput shared_helper_caller_fixture(
    std::string name, std::uint64_t entry, std::uint64_t helper_entry) {
    const auto receiver = storage("register", 0x08U, 8U);
    const auto marker_address = storage("unique", entry + 0x100U, 8U);
    const auto marker = storage("unique", entry + 0x108U, 4U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, marker_address,
                      {receiver, storage("const", 0x20U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::load, marker,
                      {storage("const", 1U, 8U), marker_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", helper_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds a shared callee with one unconditional field read through its Microsoft x64 RCX object parameter.
/// @param entry Function entry address used for the operation and temporary identities.
/// @return A Low-P-code function that reads the dword at object offset +0x10 and returns it.
/// @invariants The field has no local guard, so any contexts attached by node-view queries must come from callers.
[[nodiscard]] GlobalDfgFunctionInput shared_guard_projection_callee_fixture(std::uint64_t entry) {
    const std::string name{"shared_guard_projection_callee"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto field_address = storage("unique", entry + 0x100U, 8U);
    const auto field_value = storage("unique", entry + 0x108U, 4U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, field_address,
                      {receiver, storage("const", 0x10U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {field_value}), return_flow()),
    });
}

/// Builds one caller that invokes a shared callee only under an exact receiver-tag comparison.
/// @param name Stable function name used to distinguish caller-local SSA and guard identities.
/// @param entry Caller entry address used for Low-P-code and unique-space identities.
/// @param callee_entry Direct target address of the shared field-reading callee.
/// @param tag_value Integer value required by the caller's branch before it invokes the callee.
/// @return A Low-P-code caller that tests `p->tag == tag_value`, then calls the shared callee with p in RCX.
/// @invariants The tested field and the call receiver use the same unadjusted RCX value, making object relevance exact.
[[nodiscard]] GlobalDfgFunctionInput guarded_shared_callee_caller_fixture(
    std::string name, std::uint64_t entry, std::uint64_t callee_entry, std::uint32_t tag_value) {
    const auto receiver = storage("register", 0x08U, 8U);
    const auto tag_address = storage("unique", entry + 0x100U, 8U);
    const auto tag = storage("unique", entry + 0x108U, 4U);
    const auto condition = storage("unique", entry + 0x110U, 1U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, tag_address,
                      {receiver, storage("const", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::load, tag,
                      {storage("const", 1U, 8U), tag_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::int_equal, condition,
                      {tag, storage("const", tag_value, 4U)})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 5U, 8U), condition}),
            recode::services::global_dfg::tests::conditional_flow("ram", entry + 5U)),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds an array-element caller that guards the element discriminator before passing that exact element to a helper.
/// @param name Stable caller function name that scopes Low P-code and guard identities.
/// @param entry Caller code address used for unique-space identities.
/// @param callee_entry Direct target address of the shared field reader.
/// @param tag_value Discriminator constant required before the helper call.
/// @return A Low-P-code caller that computes `items[(uint64_t)index + 1]`, reads its tag, and calls with that element.
/// @invariants The guard field and call receiver share the exact affine element pointer and index occurrence.
[[nodiscard]] GlobalDfgFunctionInput guarded_array_element_caller_fixture(
    std::string name, std::uint64_t entry, std::uint64_t callee_entry, std::uint32_t tag_value) {
    const auto items = storage("register", 0x08U, 8U);
    const auto index = storage("register", 0x10U, 4U);
    const auto widened_index = storage("unique", entry + 0x200U, 8U);
    const auto next_index = storage("unique", entry + 0x208U, 8U);
    const auto element = storage("unique", entry + 0x100U, 8U);
    const auto tag_address = storage("unique", entry + 0x108U, 8U);
    const auto tag = storage("unique", entry + 0x110U, 4U);
    const auto condition = storage("unique", entry + 0x118U, 1U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_zext, widened_index, {index})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::int_add, next_index, {widened_index, storage("const", 1U, 8U)})),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::ptradd, element, {items, next_index, storage("const", 0x20U, 8U)})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::int_add, tag_address, {element, storage("const", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::load, tag,
                      {storage("const", 1U, 8U), tag_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::int_equal, condition, {tag, storage("const", tag_value, 4U)})),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 8U, 8U), condition}),
            recode::services::global_dfg::tests::conditional_flow("ram", entry + 8U)),
        one_operation_instruction(name, "ram", entry + 7U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        one_operation_instruction(name, "ram", entry + 8U,
            operation(PcodeOpcode::copy, items, {element})),
        one_operation_instruction(name, "ram", entry + 9U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 10U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds a guarded caller that writes a value to +0x10 and then passes the same object to a shared field reader.
/// @param name Stable function name that scopes the caller's guard and SSA occurrences.
/// @param entry Caller code and unique-space identity.
/// @param callee_entry Direct target of the shared field reader.
/// @param tag_value Discriminator value required before the field write and call.
/// @param floating_value True to produce an f32 field value; false to produce an integer field value.
/// @return Low P-code with a typed caller guard, exact field STORE, and a matched call argument.
/// @invariants The call and STORE execute on the same complete branch route and use the same RCX object root.
[[nodiscard]] GlobalDfgFunctionInput guarded_field_slot_caller_fixture(
    std::string name, std::uint64_t entry, std::uint64_t callee_entry,
    std::uint32_t tag_value, bool floating_value) {
    const auto receiver = storage("register", 0x08U, 8U);
    const auto tag_address = storage("unique", entry + 0x100U, 8U);
    const auto tag = storage("unique", entry + 0x108U, 4U);
    const auto condition = storage("unique", entry + 0x110U, 1U);
    const auto source_address = storage("unique", entry + 0x118U, 8U);
    const auto source_value = storage("unique", entry + 0x120U, 4U);
    const auto computed_value = storage("unique", entry + 0x128U, 4U);
    const auto field_address = storage("unique", entry + 0x130U, 8U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, tag_address,
                      {receiver, storage("const", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::load, tag,
                      {storage("const", 1U, 8U), tag_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::int_equal, condition,
                      {tag, storage("const", tag_value, 4U)})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 5U, 8U), condition}),
            recode::services::global_dfg::tests::conditional_flow("ram", entry + 5U)),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::int_add, source_address,
                      {receiver, storage("const", 0x18U, 8U)})),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::load, source_value,
                      {storage("const", 1U, 8U), source_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 7U,
            floating_value
                ? operation(PcodeOpcode::float_mult, computed_value,
                            {source_value, storage("const", 0x40000000U, 4U)})
                : operation(PcodeOpcode::int_add, computed_value,
                            {source_value, storage("const", 1U, 4U)})),
        one_operation_instruction(name, "ram", entry + 8U,
            operation(PcodeOpcode::int_add, field_address,
                      {receiver, storage("const", 0x10U, 8U)})),
        one_operation_instruction(name, "ram", entry + 9U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), field_address, computed_value}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 10U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 11U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds an unguarded field writer and call to the supplied relay.
/// @param name Stable function name used to scope the writer's local P-code identities.
/// @param entry Function entry address for the writer and its temporary values.
/// @param callee_entry Direct target address of the relay function.
/// @return Low P-code that stores to +0x10 and calls the relay without a local guard.
/// @invariants The receiver is passed unchanged in RCX; the STORE and CALL execute on the unconditional route.
[[nodiscard]] GlobalDfgFunctionInput unguarded_field_slot_caller_fixture(
    std::string name, std::uint64_t entry, std::uint64_t callee_entry) {
    const auto receiver = storage("register", 0x08U, 8U);
    const auto source_address = storage("unique", entry + 0x100U, 8U);
    const auto source_value = storage("unique", entry + 0x108U, 4U);
    const auto field_address = storage("unique", entry + 0x110U, 8U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, source_address,
                      {receiver, storage("const", 0x18U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::load, source_value,
                      {storage("const", 1U, 8U), source_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::int_add, field_address,
                      {receiver, storage("const", 0x10U, 8U)})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), field_address, source_value}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds an unguarded relay function that forwards its implicit first pointer argument to one callee.
/// @param name Stable function name used in reports and Low-P-code identities.
/// @param entry Function entry address for the relay's code and temporary identities.
/// @param callee_entry Direct target address of the field-reading function.
/// @return Low P-code that performs one direct call and returns without modifying the receiver.
/// @invariants The relay adds no local guard or pointer transform, so both call edges bind the same object root.
[[nodiscard]] GlobalDfgFunctionInput field_projection_relay_fixture(
    std::string name, std::uint64_t entry, std::uint64_t callee_entry) {
    const auto receiver = storage("register", 0x08U, 8U);
    const auto marker_address = storage("unique", entry + 0x100U, 8U);
    const auto marker = storage("unique", entry + 0x108U, 4U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, marker_address,
                      {receiver, storage("const", 0x20U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::load, marker,
                      {storage("const", 1U, 8U), marker_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds a direct-call relay whose incoming ABI argument is used only as the implicit argument to its callee.
/// @param name Stable function name used in reports and Low-P-code identities.
/// @param entry Function entry address for the relay's code and temporary identities.
/// @param callee_entry Direct target address of the downstream function.
/// @return Low P-code containing no local register reads, only a CALL and RETURN.
/// @invariants The relay must receive its formal through demand propagation from a downstream callee use.
[[nodiscard]] GlobalDfgFunctionInput field_projection_call_only_relay_fixture(
    std::string name, std::uint64_t entry, std::uint64_t callee_entry) {
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds a callee that reads a fixed field through its first Microsoft x64 pointer argument.
/// @param entry Function entry address used for code and unique-space identities.
/// @return Low-P-code function whose four-byte payload read is at receiver offset +8.
/// @invariants The callee's memory access is constant-relative so only the caller receiver contributes affine terms.
[[nodiscard]] GlobalDfgFunctionInput affine_receiver_callee_fixture(std::uint64_t entry) {
    const std::string name{"affine_receiver_field_reader"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto field_address = storage("unique", entry + 0x100U, 8U);
    const auto field_value = storage("unique", entry + 0x108U, 4U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, field_address,
                      {receiver, storage("const", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds a caller whose receiver is selected by a symbolic PTRADD index and passed through RCX.
/// @param entry Function entry address used for Low P-code and unique-space identities.
/// @param callee_entry Direct target address of the fixed-offset field reader.
/// @return Low-P-code caller that also reads a base marker to establish its object view locally.
/// @invariants The caller index remains a distinct RDX entry value and scales the receiver by exactly 0x20 bytes.
[[nodiscard]] GlobalDfgFunctionInput affine_receiver_caller_fixture(
    std::uint64_t entry, std::uint64_t callee_entry) {
    const std::string name{"affine_receiver_indexed_caller"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto index = storage("register", 0x10U, 4U);
    const auto marker_address = storage("unique", entry + 0x100U, 8U);
    const auto marker_value = storage("unique", entry + 0x108U, 4U);
    const auto indexed_receiver = storage("unique", entry + 0x110U, 8U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, marker_address,
                      {receiver, storage("const", 0x04U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::load, marker_value,
                      {storage("const", 1U, 8U), marker_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::ptradd, indexed_receiver,
                      {receiver, index, storage("const", 0x20U, 8U)})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::copy, receiver, {indexed_receiver})),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds a helper that receives an object pointer and a separate scalar index, then reads one array field.
/// @param entry Function entry address used by Low P-code and unique-space identities.
/// @param add_one When true, computes the scalar expression `index + 1` before applying PTRADD.
/// @param widen_before_add When true, zero-extends the 32-bit index before adding in 64 bits; false leaves possible
///        32-bit unsigned wrap in the expression.
/// @return A two-argument helper whose field address is `receiver + index * 0x20 + 8`, optionally with `index + 1`.
/// @invariants The index is a function-local RDX formal and is not folded into the receiver pointer.
[[nodiscard]] GlobalDfgFunctionInput affine_scalar_index_callee_fixture(std::uint64_t entry,
                                                                         bool add_one = false,
                                                                         bool widen_before_add = true) {
    const std::string name{"affine_scalar_index_field_reader"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto index = storage("register", 0x10U, 4U);
    const auto wide_index = storage("unique", entry + 0x100U, 8U);
    const auto adjusted_index = storage("unique", entry + 0x108U, widen_before_add ? 8U : 4U);
    const auto element = storage("unique", entry + (add_one ? 0x110U : 0x100U), 8U);
    const auto field_address = storage("unique", entry + (add_one ? 0x118U : 0x108U), 8U);
    const auto field_value = storage("unique", entry + (add_one ? 0x120U : 0x110U), 4U);
    std::vector<recode::core::Instruction> instructions;
    if (add_one && widen_before_add) {
        instructions.push_back(one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_zext, wide_index, {index})));
        instructions.push_back(one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::int_add, adjusted_index, {wide_index, storage("const", 1U, 8U)})));
    } else if (add_one) {
        instructions.push_back(one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, adjusted_index, {index, storage("const", 1U, 4U)})));
    }
    const auto first_non_index_instruction = add_one ? (widen_before_add ? 2U : 1U) : 0U;
    instructions.push_back(one_operation_instruction(name, "ram", entry + first_non_index_instruction,
        operation(PcodeOpcode::ptradd, element,
                  {receiver, add_one ? adjusted_index : index, storage("const", 0x20U, 8U)})));
    instructions.push_back(one_operation_instruction(name, "ram", entry + first_non_index_instruction + 1U,
            operation(PcodeOpcode::int_add, field_address,
                      {element, storage("const", 0x08U, 8U)})));
    instructions.push_back(one_operation_instruction(name, "ram", entry + first_non_index_instruction + 2U,
            operation(PcodeOpcode::load, field_value,
                      {storage("const", 1U, 8U), field_address}, memory_space("ram"))));
    instructions.push_back(one_operation_instruction(name, "ram", entry + first_non_index_instruction + 3U,
        operation(PcodeOpcode::return_op, std::nullopt, {field_value}), return_flow()));
    return function_input(name, "ram", entry, std::move(instructions));
}

/// Builds a reader whose payload access is guarded by the discriminator at the same affine array element.
/// @param entry Function entry address used for Low P-code and unique-space identities.
/// @return Helper reading `base[index].payload` only when `base[index].tag == 1`.
/// @invariants Guard, receiver, and index remain function-local until exact call-route projection.
[[nodiscard]] GlobalDfgFunctionInput guarded_affine_array_payload_reader_fixture(std::uint64_t entry) {
    const std::string name{"guarded_affine_array_payload_reader"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto index = storage("register", 0x10U, 4U);
    const auto element = storage("unique", entry + 0x100U, 8U);
    const auto tag_address = storage("unique", entry + 0x108U, 8U);
    const auto tag = storage("unique", entry + 0x110U, 4U);
    const auto condition = storage("unique", entry + 0x118U, 1U);
    const auto payload_address = storage("unique", entry + 0x120U, 8U);
    const auto payload = storage("unique", entry + 0x128U, 4U);
    auto input = function_input(name, "ram", entry, {
        instruction(name, Address{AddressSpaceId{"ram"}, entry}, {
            operation(PcodeOpcode::ptradd, element,
                      {receiver, index, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::int_add, tag_address, {element, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, tag,
                      {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
            operation(PcodeOpcode::int_equal, condition, {tag, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 2U, 8U), condition}),
        }, conditional_flow("ram", entry + 2U)),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
            operation(PcodeOpcode::int_add, payload_address, {element, storage("const", 0x0cU, 8U)}),
            operation(PcodeOpcode::load, payload,
                      {storage("const", 1U, 8U), payload_address}, memory_space("ram")),
            operation(PcodeOpcode::return_op, std::nullopt, {payload}),
        }, return_flow()),
    });
    input.memory_big_endian = false;
    return input;
}

/// Builds an unguarded relay that forwards its receiver and affine index unchanged to the guarded payload reader.
/// @param entry Relay entry address used for stable Low P-code identities.
/// @param callee_entry Exact direct target address of the guarded array reader.
/// @return A call-only relay with Microsoft x64 receiver/index ABI formals and one helper call.
/// @invariants The relay adds no discriminator evidence and does not rewrite the caller's array index.
[[nodiscard]] GlobalDfgFunctionInput guarded_affine_array_payload_relay_fixture(
    std::uint64_t entry, std::uint64_t callee_entry) {
    const std::string name{"guarded_affine_array_payload_relay"};
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
    });
}

/// Builds a caller that guards array element i and then calls one helper with i and another with j.
/// @param entry Caller entry address for stable operation identities.
/// @param callee_entry Exact direct target of the guarded element reader.
/// @return Low P-code with one typed `base[i].tag == 1` branch and two distinct scalar-index callsites.
/// @invariants Only the i-call can inherit the guard; equal array stride does not make the j element guarded.
[[nodiscard]] GlobalDfgFunctionInput guarded_affine_array_projection_caller_fixture(
    std::uint64_t entry, std::uint64_t callee_entry) {
    const std::string name{"guarded_affine_array_projection_caller"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto index_i = storage("register", 0x10U, 4U);
    const auto index_j = storage("register", 0x40U, 4U);
    const auto saved_receiver = storage("register", 0x30U, 8U);
    const auto captured_j = storage("unique", entry + 0x100U, 4U);
    const auto element_i = storage("unique", entry + 0x108U, 8U);
    const auto tag_address = storage("unique", entry + 0x110U, 8U);
    const auto tag = storage("unique", entry + 0x118U, 4U);
    const auto condition = storage("unique", entry + 0x120U, 1U);
    const auto payload_address = storage("unique", entry + 0x128U, 8U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::copy, saved_receiver, {receiver})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::copy, captured_j, {index_j})),
        instruction(name, Address{AddressSpaceId{"ram"}, entry + 2U}, {
            operation(PcodeOpcode::ptradd, element_i,
                      {receiver, index_i, storage("const", 0x20U, 8U)}),
            operation(PcodeOpcode::int_add, tag_address, {element_i, storage("const", 0x08U, 8U)}),
            operation(PcodeOpcode::load, tag,
                      {storage("const", 1U, 8U), tag_address}, memory_space("ram")),
            operation(PcodeOpcode::int_equal, condition, {tag, storage("const", 1U, 4U)}),
            operation(PcodeOpcode::cbranch, std::nullopt,
                      {storage("const", entry + 5U, 8U), condition}),
        }, conditional_flow("ram", entry + 5U)),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::int_add, payload_address, {element_i, storage("const", 0x0cU, 8U)})),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), payload_address, storage("register", 0x48U, 4U)},
                      memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 7U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 8U,
            operation(PcodeOpcode::copy, receiver, {saved_receiver})),
        one_operation_instruction(name, "ram", entry + 9U,
            operation(PcodeOpcode::copy, index_i, {captured_j})),
        one_operation_instruction(name, "ram", entry + 10U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 11U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 4U)}), return_flow()),
    });
}

/// Builds a caller that invokes the same scalar-index helper for two distinct index values.
/// @param entry Function entry address used for Low P-code and unique-space identities.
/// @param callee_entry Direct target address of the affine field reader.
/// @return A caller that passes `(base, i)` and then `(base, j)` through the Microsoft x64 ABI.
/// @invariants A local base-field read anchors the object view; RBX preserves the base and a unique-space COPY preserves
///             the R8 index across the first call before the second call transfers that saved value into RDX.
[[nodiscard]] GlobalDfgFunctionInput affine_scalar_index_caller_fixture(
    std::uint64_t entry, std::uint64_t callee_entry) {
    const std::string name{"affine_scalar_index_two_callsite_caller"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto index_i = storage("register", 0x10U, 4U);
    const auto index_j = storage("register", 0x40U, 4U);
    const auto preserved_receiver = storage("register", 0x30U, 8U);
    const auto index_i_capture = storage("unique", entry + 0x110U, 4U);
    const auto index_j_capture = storage("unique", entry + 0x118U, 4U);
    const auto marker_address = storage("unique", entry + 0x100U, 8U);
    const auto marker_value = storage("unique", entry + 0x108U, 4U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, marker_address,
                      {receiver, storage("const", 0x04U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::load, marker_value,
                      {storage("const", 1U, 8U), marker_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::copy, preserved_receiver, {receiver})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::copy, index_j_capture, {index_j})),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::copy, index_i_capture, {index_i})),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::copy, index_i, {index_i_capture})),
        one_operation_instruction(name, "ram", entry + 6U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 7U,
            operation(PcodeOpcode::copy, receiver, {preserved_receiver})),
        one_operation_instruction(name, "ram", entry + 8U,
            operation(PcodeOpcode::copy, index_i, {index_j_capture})),
        one_operation_instruction(name, "ram", entry + 9U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 10U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds a relay whose 16-bit index formal is widened and incremented before calling a field reader.
/// @param entry Function entry address used for Low P-code and unique-space identities.
/// @param callee_entry Direct target address of the leaf field reader.
/// @return A relay that calls the leaf with `(receiver, zero_extend(index) + 1)`.
/// @invariants The 32-bit call actual is a nonwrapping affine expression of the 16-bit formal.
[[nodiscard]] GlobalDfgFunctionInput transitive_affine_index_relay_fixture(
    std::uint64_t entry, std::uint64_t callee_entry) {
    const std::string name{"transitive_affine_index_relay"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto index = storage("register", 0x10U, 2U);
    const auto widened_index = storage("unique", entry + 0x100U, 4U);
    const auto adjusted_index = storage("unique", entry + 0x108U, 4U);
    const auto call_index = storage("register", 0x10U, 4U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_zext, widened_index, {index})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::int_add, adjusted_index,
                      {widened_index, storage("const", 1U, 4U)})),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::copy, call_index, {adjusted_index})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds an outer caller that passes its exact 16-bit index formal into an affine-index relay.
/// @param entry Function entry address used for operation and unique-space identities.
/// @param relay_entry Direct target address of the affine-index relay.
/// @return A caller with one marker LOAD to anchor the object and one call to the relay.
/// @invariants The pointer and index remain independent ABI values at the A-to-B boundary.
[[nodiscard]] GlobalDfgFunctionInput transitive_affine_index_caller_fixture(
    std::uint64_t entry, std::uint64_t relay_entry) {
    const std::string name{"transitive_affine_index_caller"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto index = storage("register", 0x10U, 2U);
    const auto index_capture = storage("unique", entry + 0x110U, 2U);
    const auto marker_address = storage("unique", entry + 0x100U, 8U);
    const auto marker_value = storage("unique", entry + 0x108U, 4U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, marker_address,
                      {receiver, storage("const", 0x04U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::load, marker_value,
                      {storage("const", 1U, 8U), marker_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::copy, index_capture, {index})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::copy, index, {index_capture})),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", relay_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Builds a caller whose receiver takes one constant address step, then reaches the ABI register through an exact COPY.
/// @param entry Function entry address used for operation and unique-space identities.
/// @param callee_entry Direct target address of the fixed-offset field reader.
/// @return Low-P-code caller with a local field anchor and an adjusted receiver passed in RCX.
/// @invariants The COPY preserves pointer bits; the preceding addition changes coordinates without proving identity.
[[nodiscard]] GlobalDfgFunctionInput exact_copy_adjustor_caller_fixture(
    std::uint64_t entry, std::uint64_t callee_entry) {
    const std::string name{"exact_copy_adjustor_projection_caller"};
    const auto receiver = storage("register", 0x08U, 8U);
    const auto marker_address = storage("unique", entry + 0x100U, 8U);
    const auto marker_value = storage("unique", entry + 0x108U, 4U);
    const auto adjusted_receiver = storage("unique", entry + 0x110U, 8U);
    return function_input(name, "ram", entry, {
        one_operation_instruction(name, "ram", entry,
            operation(PcodeOpcode::int_add, marker_address,
                      {receiver, storage("const", 0x04U, 8U)})),
        one_operation_instruction(name, "ram", entry + 1U,
            operation(PcodeOpcode::load, marker_value,
                      {storage("const", 1U, 8U), marker_address}, memory_space("ram"))),
        one_operation_instruction(name, "ram", entry + 2U,
            operation(PcodeOpcode::int_add, adjusted_receiver,
                      {receiver, storage("const", 0x08U, 8U)})),
        one_operation_instruction(name, "ram", entry + 3U,
            operation(PcodeOpcode::copy, receiver, {adjusted_receiver})),
        one_operation_instruction(name, "ram", entry + 4U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U)})),
        one_operation_instruction(name, "ram", entry + 5U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });
}

/// Resolves an occurrence handle to its local node kind and ID for visual provenance labels.
/// @param model Semantic generation owning the occurrence and function manifest.
/// @param occurrence_index Dense occurrence index, expected to belong to this model generation.
/// @return Bounded label containing the function-manifest index and function-local node identity.
[[nodiscard]] std::string graph_occurrence_label(const ProgramSemanticModel& model,
                                                 std::uint32_t occurrence_index) {
    if (occurrence_index >= model.occurrences.size())
        return "occurrence O" + std::to_string(occurrence_index);
    const auto& occurrence = model.occurrences[occurrence_index];
    const auto kind = occurrence.kind == SemanticNodeKind::value ? "V" : "O";
    return "occurrence O" + std::to_string(occurrence_index) + " / function F" +
           std::to_string(occurrence.function_index) + " / local " + kind + std::to_string(occurrence.local_id);
}

/// Names the machine interpretation category carried by one type-use fact without formatting a source declaration.
/// @param kind Contract enum stored on the type-evidence row.
/// @return Stable short label safe for a Markdown Mermaid node.
[[nodiscard]] std::string_view graph_type_kind_label(SemanticTypeKind kind) {
    switch (kind) {
    case SemanticTypeKind::unknown_bits: return "unknown bits";
    case SemanticTypeKind::integer: return "integer use";
    case SemanticTypeKind::floating_point: return "floating point use";
    case SemanticTypeKind::data_pointer: return "data pointer use";
    case SemanticTypeKind::code_pointer: return "code pointer use";
    case SemanticTypeKind::vector_value: return "vector use";
    case SemanticTypeKind::aggregate: return "aggregate use";
    case SemanticTypeKind::boolean_value: return "boolean use";
    }
    return "unrecognized type use";
}

/// Names the direction of a machine type constraint while retaining legacy snapshot semantics explicitly.
/// @param bound Directional bound recorded with the evidence.
/// @return Stable short label suitable for a report annotation.
[[nodiscard]] std::string_view graph_type_bound_label(SemanticTypeBoundKind bound) {
    switch (bound) {
    case SemanticTypeBoundKind::legacy_symmetric: return "legacy symmetric";
    case SemanticTypeBoundKind::lower_alternative: return "lower alternative";
    case SemanticTypeBoundKind::upper_requirement: return "upper requirement";
    }
    return "unrecognized bound";
}

/// Names a pointee access effect demanded by a use, separate from the pointer's data-address interpretation.
/// @param capability Pointee capability recorded by the type-use row.
/// @return Stable short label; none is rendered as no pointee access effect.
[[nodiscard]] std::string_view graph_pointer_capability_label(SemanticPointerAccessCapability capability) {
    switch (capability) {
    case SemanticPointerAccessCapability::none: return "no pointee effect";
    case SemanticPointerAccessCapability::read_pointee: return "reads pointee";
    case SemanticPointerAccessCapability::write_pointee: return "writes pointee";
    }
    return "unrecognized pointee effect";
}

/// Renders the finite recursive graph as Mermaid while retaining its field and points-to provenance handles.
/// @param model Semantic generation that owns every group, occurrence, field, and points-to row.
/// @param graph Bounded graph returned by the public service query.
/// @return Markdown section with a parse-safe Mermaid diagram and an explicit interpretation caveat.
[[nodiscard]] std::string render_regular_type_graph_section(
    const ProgramSemanticModel& model, const SemanticRegularTypeGraph& graph,
    std::span<const SemanticReportFunction> report_functions = {}) {
    std::ostringstream output;
    output << "## Finite recursive type-shape graph\n\n"
              "Each box is a candidate object view, not a nominal type declaration. Field nodes retain the exact "
              "memory observation; value nodes retain the stored or loaded contents; points-to arrows refer to "
              "candidate views without merging their identity. Dashed type-use arrows are annotations on a value, "
              "not value transfers; the connected field route supplies their context and certainty. Projected "
              "routes display caller and callee source contexts separately because their predicates belong to "
              "different function scopes. An annotation may use a different context ID when it duplicates the "
              "source field's exact local CFG route; it is never joined by display text alone. A cycle is "
              "represented by a reference to an already drawn node, so recursive shapes remain finite.\n\n"
           << "Graph status: **" << (graph.complete ? "complete evidence slice" : "partial evidence slice")
           << "**; nodes: " << graph.nodes.size() << "; field routes: " << graph.edges.size()
           << "; type-use fact links: " << graph.attached_type_evidence_count
           << "; recursive components: " << graph.recursive_component_count;
    if (!graph.truncation_reason.empty())
        output << "; frontier: " << graph.truncation_reason;
    output << ".\n\n" << std::string(3U, static_cast<char>(96)) << "mermaid\ngraph TD\n";
    std::set<std::uint32_t> rendered_type_evidence_nodes;
    /// Resolves an affine index to its exact machine-storage spelling when the report owns its source graph.
    /// @param occurrence_index Semantic occurrence supplying an address index.
    /// @return ABI-readable storage plus the semantic handle, or the occurrence handle when storage is unavailable.
    const auto affine_index_label = [&](std::uint32_t occurrence_index) {
        auto label = graph_occurrence_label(model, occurrence_index);
        if (occurrence_index >= model.occurrences.size())
            return label;
        const auto& occurrence = model.occurrences[occurrence_index];
        if (occurrence.kind != SemanticNodeKind::value || occurrence.function_index >= model.functions.size())
            return label;
        const auto& function_key = model.functions[occurrence.function_index].function;
        const auto source_function = std::ranges::find_if(report_functions, [&](const auto& candidate) {
            return candidate.input.function.key == function_key;
        });
        if (source_function == report_functions.end() || !source_function->graph)
            return label;
        const auto value = std::ranges::find(source_function->graph->values, occurrence.local_id, &GlobalDfgValue::id);
        if (value == source_function->graph->values.end() || !value->storage)
            return label;
        static const auto register_names =
            recode::services::global_dfg::tests::microsoft_x64_report_register_names();
        return recode::services::global_dfg::report::read_storage_text(*value->storage, register_names) +
               " (" + label + ")";
    };

    for (std::uint32_t node_index = 0U; node_index < graph.nodes.size(); ++node_index) {
        const auto& node = graph.nodes[node_index];
        output << "  G" << node_index << "[\"candidate object view G" << node.object_group_id << "<br/>"
               << graph_context_label(node.context_id);
        if (node.recursive_component)
            output << "<br/>recursive component R" << *node.recursive_component;
        output << "\"]\n";
    }
    for (std::uint32_t edge_index = 0U; edge_index < graph.edges.size(); ++edge_index) {
        const auto& edge = graph.edges[edge_index];
        if (edge.source_node_index >= graph.nodes.size() || edge.field_index >= model.fields.size())
            continue;
        const auto& field = model.fields[edge.field_index];
        output << "  F" << edge_index << "[\"field " << graph_offset_label(field.byte_offset) << " B / "
               << field.access_width_bytes << " B access<br/>" << (field.is_write ? "WRITE" : "READ")
               << " / " << graph_occurrence_label(model, field.operation_occurrence) << "<br/>"
               << graph_context_label(edge.context_id) << " / "
               << (edge.strength == SemanticEvidenceStrength::must ? "must" :
                   edge.strength == SemanticEvidenceStrength::may ? "may" :
                   edge.strength == SemanticEvidenceStrength::hypothesis ? "hypothesis" : "unknown");
        if (field.logical_bits)
            output << "<br/>logical bits " << field.logical_bits->begin_bit << ".." << field.logical_bits->end_bit;
        if (!field.address_terms.empty()) {
            output << "<br/>affine indexes ";
            for (std::size_t term_index = 0U; term_index < field.address_terms.size(); ++term_index) {
                if (term_index != 0U)
                    output << " + ";
                const auto& term = field.address_terms[term_index];
                output << affine_index_label(term.index_occurrence) << " * "
                       << graph_offset_label(term.stride_bytes) << " B";
            }
        }
        if (edge.projection_source_context_id)
            output << "<br/>callee source " << graph_context_label(*edge.projection_source_context_id);
        output << "\"]\n"
               << "  G" << edge.source_node_index << " -->|owns| F" << edge_index << "\n";
        if (edge.content_occurrence) {
            output << "  V" << *edge.content_occurrence << "[\"contents "
                   << graph_occurrence_label(model, *edge.content_occurrence) << "\"]\n"
                   << "  F" << edge_index << " -->|contents| V" << *edge.content_occurrence << "\n";
            for (std::uint32_t evidence_ordinal = 0U;
                 evidence_ordinal < edge.type_evidence_indexes.size(); ++evidence_ordinal) {
                const auto evidence_index = edge.type_evidence_indexes[evidence_ordinal];
                if (evidence_index >= model.type_evidence.size())
                    continue;
                const auto evidence = read_type_evidence_row(model, evidence_index);
                // One model fact can annotate several repeated memory routes; share its node while keeping each
                // route-specific link so the picture stays readable without losing provenance multiplicity.
                const auto annotation_id = "TE" + std::to_string(evidence_index);
                const auto strength = evidence.strength == SemanticEvidenceStrength::must ? "must"
                    : evidence.strength == SemanticEvidenceStrength::may ? "may"
                    : evidence.strength == SemanticEvidenceStrength::hypothesis ? "hypothesis" : "unknown";
                if (rendered_type_evidence_nodes.insert(evidence_index).second) {
                    output << "  " << annotation_id << "[\"machine type-use evidence, not a source declaration<br/>"
                           << graph_type_kind_label(evidence.kind) << " / ";
                    if (evidence.bit_width == 0U)
                        output << "width unknown";
                    else
                        output << evidence.bit_width << " bits";
                    output << "<br/>" << graph_type_bound_label(evidence.bound_kind) << " / "
                           << graph_pointer_capability_label(evidence.pointer_capability) << " / " << strength
                           << "<br/>provenance " << graph_occurrence_label(model, evidence.provenance_occurrence)
                           << " / " << graph_context_label(evidence.context_id) << "\"]\n";
                }
                output << "  V" << *edge.content_occurrence << " -.->|type-use evidence| " << annotation_id << "\n";
            }
        }
        if (edge.kind == SemanticRegularTypeGraphEdgeKind::same_root_value &&
            edge.target_node_index && *edge.target_node_index < graph.nodes.size() &&
            edge.content_occurrence) {
            const auto arrow = edge.strength == SemanticEvidenceStrength::must ? " -->|" : " -.->|";
            output << "  V" << *edge.content_occurrence << arrow << "same owner-root pointer value| G"
                   << *edge.target_node_index << "\n";
        } else if (edge.points_to_fact_index && edge.target_node_index &&
            *edge.target_node_index < graph.nodes.size() && edge.content_occurrence) {
            const auto relation = edge.strength == SemanticEvidenceStrength::must ? "points to must"
                : edge.strength == SemanticEvidenceStrength::may ? "points to may"
                : edge.strength == SemanticEvidenceStrength::hypothesis ? "points to hypothesis"
                : "points to unknown";
            const auto arrow = edge.strength == SemanticEvidenceStrength::must ? " -->|" : " -.->|";
            output << "  V" << *edge.content_occurrence << arrow << relation
                   << " region " << (edge.target_region_id ? std::to_string(*edge.target_region_id) : "unknown")
                   << "| G" << *edge.target_node_index << "\n";
        } else if (edge.target_object_group && !edge.target_node_index) {
            output << "  T" << edge_index << "[\"candidate group " << *edge.target_object_group
                   << " omitted by node budget";
            if (edge.target_region_id)
                output << "<br/>region " << *edge.target_region_id;
            output << "\"]\n";
            if (edge.content_occurrence)
                output << "  V" << *edge.content_occurrence << " -.->|truncated target| T" << edge_index << "\n";
        } else if (edge.points_to_fact_index && edge.target_region_id && edge.content_occurrence) {
            output << "  R" << *edge.target_region_id << "[target region " << *edge.target_region_id
                   << " not expanded as an object view]\n"
                   << "  V" << *edge.content_occurrence << " -.->|open or unresolved target| R"
                   << *edge.target_region_id << "\n";
        }
    }
    output << std::string(3U, static_cast<char>(96)) << "\n\n"
              "Repeated field routes retain separate operation and context provenance; they are not silently "
              "collapsed into one declaration. The graph is a finite representation of observed shape and inclusion "
              "evidence. Recursive edges do not "
              "by themselves prove that every object in the candidate views has one source-language class type.\n";
    return output.str();
}

/// Verifies self-referential object views are represented by finite graph back-references with machine provenance.
/// The same ABI input pointer is stored into the node's pointer field and later used through that field, so a
/// recovered self-edge is supported by a real STORE and points-to fact rather than by shape-only unification.
TEST(ClassRecoveryRegularTypeGraph, PreservesSelfPointerAsFiniteRecursiveReference) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t entry = 0x9c0000U;
    auto input = self_linked_stack_node_fixture(entry);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    input.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto graph_result = global_dfg->build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto model_result = semantic_service->build(*global_dfg, "regular-recursive-self-linked-node-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto stored_self_link = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.is_write && field.byte_offset == 8 && field.content_occurrence &&
               field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == 0U;
    });
    ASSERT_NE(stored_self_link, model.fields.end())
        << "The exact self-pointer STORE must remain an owned +8-byte field observation.";

    const auto queried = semantic_service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{stored_self_link->owner_group});
    ASSERT_TRUE(queried) << queried.error().message;
    const auto& type_graph = *queried;
    ASSERT_LT(type_graph.root_node_index, type_graph.nodes.size());
    EXPECT_TRUE(std::ranges::any_of(type_graph.edges, [&](const SemanticRegularTypeGraphEdge& edge) {
        return edge.field_index == static_cast<std::uint32_t>(stored_self_link - model.fields.begin()) &&
               edge.kind == SemanticRegularTypeGraphEdgeKind::same_root_value &&
               edge.target_object_group == stored_self_link->owner_group && edge.target_node_index &&
               *edge.target_node_index == edge.source_node_index &&
               type_graph.nodes[edge.source_node_index].object_group_id == stored_self_link->owner_group;
    })) << "The field content's possible target must point back to its containing candidate view.";
    EXPECT_TRUE(std::ranges::any_of(type_graph.edges, [&](const SemanticRegularTypeGraphEdge& edge) {
        return edge.field_index == static_cast<std::uint32_t>(stored_self_link - model.fields.begin()) &&
               edge.kind == SemanticRegularTypeGraphEdgeKind::points_to_target && edge.target_set_open &&
               edge.target_region_id.has_value() && !edge.target_object_group;
    })) << "An open abstract target remains a separate uncertainty edge beside the exact root-value cycle.";
    EXPECT_GE(type_graph.recursive_component_count, 1U);
    EXPECT_TRUE(std::ranges::any_of(type_graph.nodes, [&](const SemanticRegularTypeGraphNode& node) {
        return node.object_group_id == stored_self_link->owner_group && node.recursive_component.has_value();
    })) << "The contextual state that closes the cycle is marked recursive even when the query root is unqualified.";
    EXPECT_GT(type_graph.attached_type_evidence_count, 0U)
        << "Field routes retain compatible machine type-use annotations as references to model facts.";
    /// Finds a compatible type-use fact attached to an exact field-content route in the returned graph.
    /// @param offset Owner-relative byte offset of the observed field.
    /// @param kind Machine interpretation expected on the field contents.
    /// @param capability Pointee access effect expected for the same content occurrence.
    /// @return True only when the graph edge references a model fact whose subject is that edge's contents.
    const auto has_attached_evidence = [&](std::int64_t offset, SemanticTypeKind kind,
                                           SemanticPointerAccessCapability capability) {
        return std::ranges::any_of(type_graph.edges, [&](const SemanticRegularTypeGraphEdge& edge) {
            if (edge.field_index >= model.fields.size() || model.fields[edge.field_index].byte_offset != offset)
                return false;
            return std::ranges::any_of(edge.type_evidence_indexes, [&](std::uint32_t evidence_index) {
                if (evidence_index >= model.type_evidence.size())
                    return false;
                const auto evidence = read_type_evidence_row(model, evidence_index);
                return evidence.kind == kind && evidence.pointer_capability == capability &&
                       edge.content_occurrence == evidence.subject_occurrence;
            });
        });
    };
    /// Formats bounded field and type-evidence handles so a mismatch can be diagnosed from one failing test log.
    /// @return Stable, binary-free evidence summary for the small synthetic machine fixture.
    const auto describe_attached_evidence = [&]() {
        std::ostringstream description;
        for (const auto& edge : type_graph.edges) {
            if (edge.field_index >= model.fields.size())
                continue;
            description << "offset=" << model.fields[edge.field_index].byte_offset
                        << " content=" << edge.content_occurrence.value_or(
                               std::numeric_limits<std::uint32_t>::max()) << " attached=";
            for (const auto evidence_index : edge.type_evidence_indexes) {
                if (evidence_index >= model.type_evidence.size())
                    continue;
                const auto evidence = read_type_evidence_row(model, evidence_index);
                description << evidence_index << ":"
                            << static_cast<unsigned>(std::to_underlying(evidence.kind)) << "/"
                            << static_cast<unsigned>(std::to_underlying(evidence.pointer_capability)) << "/subject="
                            << evidence.subject_occurrence << ",";
            }
            description << "; ";
        }
        description << " model facts=";
        for (std::uint32_t index = 0U; index < model.type_evidence.size(); ++index) {
            const auto evidence = read_type_evidence_row(model, index);
            description << index << ":"
                        << static_cast<unsigned>(std::to_underlying(evidence.kind)) << "/"
                        << static_cast<unsigned>(std::to_underlying(evidence.pointer_capability)) << "/subject="
                        << evidence.subject_occurrence << ",";
        }
        return description.str();
    };
    EXPECT_TRUE(has_attached_evidence(8, SemanticTypeKind::data_pointer,
                                     SemanticPointerAccessCapability::read_pointee))
        << "A loaded next pointer's dereference should annotate the +8-byte contents route.";
    EXPECT_TRUE(has_attached_evidence(32, SemanticTypeKind::integer,
                                     SemanticPointerAccessCapability::none))
        << "The integer result written to the +32-byte field should annotate that field-content route: "
        << describe_attached_evidence();
    EXPECT_FALSE(type_graph.complete);
    EXPECT_EQ(type_graph.truncation_reason, "source_model_partial");

    const std::vector<SemanticReportFunction> report_functions{
        {input, *graph_result,
         "struct Node { Node *next; unsigned long long value; unsigned long long adjusted; };\n"
         "unsigned long long read_next_value(Node *p) { p->next = p; p->adjusted = p->next->value + 1; "
         "return p->adjusted; }"}};
    const auto graph_section = render_regular_type_graph_section(model, type_graph);
    verify_semantic_reports(
        *global_dfg, "RegularRecursiveTypeGraphSelfPointer",
    "An input object pointer is stored into its own pointer field, then the resulting link is dereferenced. "
        "The regular type-shape query must terminate with a finite reference cycle and preserve exact field and "
        "field and unresolved points-to provenance.",
        report_functions, model,
        {"The +8-byte pointer field records a STORE whose value is the same input pointer used by the field.",
         "The query materializes that exact root-value reference as a finite back-edge and keeps the open target set "
         "as a separate unresolved points-to route."},
        {"The cycle is a recursive candidate shape; it is not an unconditional nominal-class or layout-equality claim."},
        {"The graph expansion does not clone nodes indefinitely while following the self-pointer."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true, graph_section);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.query_regular_type_graph" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.regular_type_graph_recursive_component_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) > 0;
               });
    })) << "A recursive query must report its bounded SCC result in aggregate trace attributes.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& record) {
        return record.component == "class_recovery" &&
               record.message == "Built a finite contextual type-shape graph";
    })) << "Recursive graph materialization emits one aggregate lifecycle log without binary payloads.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [&](const auto& span) {
        return span.name == "class_recovery.query_regular_type_graph" &&
               std::ranges::any_of(span.attributes, [&](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.regular_type_graph_attached_type_evidence_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == type_graph.attached_type_evidence_count;
               });
    })) << "The graph query span records the attached type-use annotation count as one bounded aggregate.";
}

/// Checks that node, edge, and type-use limits preserve visible frontiers instead of returning an incomplete-looking graph.
/// A synthetic pointer field targets a second candidate group, while a sibling field ensures the edge budget can be
/// reached after at least one route has been retained. Two interpretations of the contents exercise annotation
/// truncation independently, and zero remains invalid for every configured hard limit.
TEST(ClassRecoveryRegularTypeGraph, ReportsNodeAndEdgeBudgetFrontiersAndRejectsZeroBudget) {
    telemetry::SpanCaptureScope spans;
    auto service = recode::services::class_recovery::make_class_recovery_service();
    ProgramSemanticModel model;
    model.model_id = "synthetic-regular-type-budget-model";
    model.complete = true;
    SemanticObjectGroup group;
    group.id = 0U;
    model.object_groups.push_back(group);
    SemanticObjectGroup target_group;
    target_group.id = 1U;
    model.object_groups.push_back(target_group);
    model.contexts.push_back(SemanticContextFact{.id = 0U});
    model.contexts.push_back(SemanticContextFact{.id = 1U});
    model.occurrences.push_back(SemanticOccurrence{});
    for (const auto kind : {SemanticTypeKind::integer, SemanticTypeKind::floating_point,
                            SemanticTypeKind::boolean_value}) {
        SemanticTypeEvidence evidence;
        evidence.subject_occurrence = 0U;
        evidence.kind = kind;
        evidence.bit_width = 64U;
        evidence.provenance_occurrence = 0U;
        evidence.context_id = kind == SemanticTypeKind::boolean_value ? 1U : 0U;
        evidence.bound_kind = SemanticTypeBoundKind::upper_requirement;
        model.type_evidence.push_back(evidence);
    }
    SemanticPointsToFact points_to;
    points_to.pointer_occurrence = 0U;
    points_to.region_id = 7U;
    points_to.target_object_group = 1U;
    points_to.strength = SemanticEvidenceStrength::must;
    points_to.target_set_open = false;
    append_semantic_points_to_fact(model, std::move(points_to));
    for (std::uint32_t index = 0U; index < 2U; ++index) {
        SemanticFieldObservation field;
        field.owner_group = 0U;
        field.byte_offset = static_cast<std::int64_t>(index * 8U);
        field.access_width_bytes = 8U;
        if (index == 0U) {
            field.content_occurrence = 0U;
            field.context_id = 0U;
        }
        model.fields.push_back(field);
    }
    rebuild_semantic_query_index(model);

    const auto bounded = service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{0U, std::numeric_limits<std::uint32_t>::max(), 4U, 1U});
    ASSERT_TRUE(bounded) << bounded.error().message;
    EXPECT_FALSE(bounded->complete);
    EXPECT_EQ(bounded->truncation_reason, "edge_budget");
    EXPECT_EQ(bounded->edges.size(), 1U);
    EXPECT_EQ(bounded->traversed_group_states, 1U);
    EXPECT_EQ(bounded->nodes.size(), 2U);
    ASSERT_EQ(bounded->edges.front().type_evidence_indexes.size(), 2U);
    EXPECT_FALSE(std::ranges::any_of(bounded->edges.front().type_evidence_indexes, [&](std::uint32_t evidence_index) {
        return read_type_evidence_row(model, evidence_index).kind == SemanticTypeKind::boolean_value;
    })) << "A sibling context's use fact must not contaminate the field route selected by context zero.";

    const auto node_limited = service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{0U, std::numeric_limits<std::uint32_t>::max(), 1U, 8U});
    ASSERT_TRUE(node_limited) << node_limited.error().message;
    EXPECT_FALSE(node_limited->complete);
    EXPECT_EQ(node_limited->truncation_reason, "node_budget");
    EXPECT_EQ(node_limited->nodes.size(), 1U);
    EXPECT_TRUE(std::ranges::any_of(node_limited->edges, [](const SemanticRegularTypeGraphEdge& edge) {
        return edge.kind == SemanticRegularTypeGraphEdgeKind::points_to_target &&
               edge.target_object_group == 1U && !edge.target_node_index && edge.target_region_id == 7U;
    })) << "The edge must expose the known but unexpanded candidate group and its source region.";

    const auto type_evidence_limited = service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{0U, std::numeric_limits<std::uint32_t>::max(), 4U, 8U, 1U});
    ASSERT_TRUE(type_evidence_limited) << type_evidence_limited.error().message;
    EXPECT_FALSE(type_evidence_limited->complete);
    EXPECT_EQ(type_evidence_limited->truncation_reason, "type_evidence_budget");
    EXPECT_EQ(type_evidence_limited->attached_type_evidence_count, 1U);
    const auto annotated_edge = std::ranges::find_if(type_evidence_limited->edges,
        [](const SemanticRegularTypeGraphEdge& edge) { return !edge.type_evidence_indexes.empty(); });
    ASSERT_NE(annotated_edge, type_evidence_limited->edges.end());
    ASSERT_EQ(annotated_edge->type_evidence_indexes.size(), 1U);
    EXPECT_EQ(read_type_evidence_row(model, annotated_edge->type_evidence_indexes.front()).kind,
              SemanticTypeKind::integer);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.query_regular_type_graph" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   const auto* reason = std::get_if<std::string>(&attribute.value);
                   return attribute.key == "class_recovery.regular_type_graph_truncation_reason" &&
                          reason && *reason == "type_evidence_budget";
               });
    })) << "A type-evidence frontier is machine-readable telemetry, not only a report label.";

    const auto invalid = service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{0U, std::numeric_limits<std::uint32_t>::max(), 1U, 0U});
    EXPECT_FALSE(invalid);
    EXPECT_EQ(invalid.error().code, recode::core::DiagnosticCode::invalid_argument);
    const auto invalid_type_evidence_budget = service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{0U, std::numeric_limits<std::uint32_t>::max(), 1U, 8U, 0U});
    EXPECT_FALSE(invalid_type_evidence_budget);
    EXPECT_EQ(invalid_type_evidence_budget.error().code, recode::core::DiagnosticCode::invalid_argument);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.query_regular_type_graph" && span.outcome == "error";
    })) << "Rejected budgets remain visible in the query span instead of silently changing bounds.";
}

/// Builds two pointer values that share one abstract field slot and point to separate candidate layouts.
/// @param capability Pointee read/write requirement attached to the loaded slot value.
/// @param stored_context Context of the stored pointer target, or UINT32_MAX when unconstrained.
/// @param loaded_context Context of the loaded pointer target and its use requirement.
/// @return Synthetic semantic model with one directed field-slot assignability relation.
/// @invariants Pointer-slot assignability is not represented as exact runtime value identity.
[[nodiscard]] ProgramSemanticModel pointer_slot_variance_model(
    SemanticPointerAccessCapability capability,
    std::uint32_t stored_context = std::numeric_limits<std::uint32_t>::max(),
    std::uint32_t loaded_context = std::numeric_limits<std::uint32_t>::max(),
    bool target_set_open = false,
    SemanticEvidenceStrength relation_strength = SemanticEvidenceStrength::may) {
    ProgramSemanticModel model;
    model.model_id = "synthetic-pointer-slot-variance-model";
    model.complete = true;
    for (std::uint32_t group_id = 0U; group_id < 3U; ++group_id) {
        SemanticObjectGroup group;
        group.id = group_id;
        model.object_groups.push_back(std::move(group));
    }
    model.occurrences.resize(2U);
    constexpr auto no_context = std::numeric_limits<std::uint32_t>::max();
    if (stored_context != no_context || loaded_context != no_context) {
        const auto maximum_context = std::max(stored_context == no_context ? 0U : stored_context,
                                              loaded_context == no_context ? 0U : loaded_context);
        for (std::uint32_t context_id = 0U; context_id <= maximum_context; ++context_id) {
            SemanticContextFact context;
            context.id = context_id;
            context.predicate = "pointer-slot alternative";
            context.strength = SemanticEvidenceStrength::may;
            context.function_index = 0U;
            model.contexts.push_back(std::move(context));
        }
    }

    for (std::uint32_t occurrence = 0U; occurrence < 2U; ++occurrence) {
        SemanticFieldObservation field;
        field.owner_group = 0U;
        field.byte_offset = 0x10;
        field.access_width_bytes = 8U;
        field.operation_occurrence = occurrence;
        field.content_occurrence = occurrence;
        field.strength = SemanticEvidenceStrength::must;
        field.context_id = std::numeric_limits<std::uint32_t>::max();
        field.is_write = occurrence == 0U;
        model.fields.push_back(std::move(field));
    }

    for (std::uint32_t occurrence = 0U; occurrence < 2U; ++occurrence) {
        SemanticPointsToFact points_to;
        points_to.pointer_occurrence = occurrence;
        points_to.region_id = 100U + occurrence;
        points_to.target_object_group = 1U + occurrence;
        points_to.context_id = occurrence == 0U ? stored_context : loaded_context;
        points_to.strength = SemanticEvidenceStrength::must;
        points_to.target_set_open = target_set_open;
        append_semantic_points_to_fact(model, std::move(points_to));
    }

    SemanticTypeEvidence evidence;
    evidence.subject_occurrence = 1U;
    evidence.kind = SemanticTypeKind::data_pointer;
    evidence.bit_width = 64U;
    evidence.provenance_occurrence = 1U;
    evidence.strength = SemanticEvidenceStrength::must;
    evidence.context_id = loaded_context;
    evidence.bound_kind = SemanticTypeBoundKind::upper_requirement;
    evidence.pointer_capability = capability;
    model.type_evidence.push_back(evidence);

    SemanticRelationFact assignability;
    assignability.kind = SemanticRelationKind::type_assignability;
    assignability.source_occurrence = 0U;
    assignability.destination_occurrence = 1U;
    assignability.strength = relation_strength;
    assignability.context_id = std::numeric_limits<std::uint32_t>::max();
    assignability.support_occurrences = {0U, 1U};
    assignability.support_bundles.push_back(SemanticRelationSupportBundle{
        {0U, 1U}, SemanticRelationRuleId::field_slot_type_assignability, 1U,
        SemanticPremiseComposition::all_of, {0U, 1U}});
    model.relations.push_back(std::move(assignability));

    rebuild_semantic_query_index(model);
    return model;
}

/// Adds nested pointer fields to a root slot-variance model, including a recursive target-shape pair.
/// @param packed_mismatch When true, the first corresponding nested fields map the same value bits to different
/// physical memory bits and therefore must not decompose the parent shape constraint.
/// @param alternatives Number of closed points-to alternatives on each first-level pointer field.
/// @return Synthetic whole-shape model with stable field and points-to provenance indexes.
[[nodiscard]] ProgramSemanticModel recursive_pointer_shape_model(bool packed_mismatch = false,
                                                                  std::uint32_t alternatives = 1U) {
    auto model = pointer_slot_variance_model(SemanticPointerAccessCapability::read_pointee);
    constexpr auto no_context = std::numeric_limits<std::uint32_t>::max();
    for (std::uint32_t group_id = 3U; group_id < 5U; ++group_id) {
        SemanticObjectGroup group;
        group.id = group_id;
        model.object_groups.push_back(std::move(group));
    }
    model.occurrences.resize(6U);

    const auto append_pointer_field = [&](std::uint32_t owner, std::int64_t offset,
                                          std::uint32_t occurrence) {
        SemanticFieldObservation field;
        field.owner_group = owner;
        field.byte_offset = offset;
        field.access_width_bytes = 8U;
        field.operation_occurrence = occurrence;
        field.content_occurrence = occurrence;
        field.strength = SemanticEvidenceStrength::must;
        field.context_id = no_context;
        model.fields.push_back(std::move(field));
    };
    append_pointer_field(1U, 0x20, 2U);
    append_pointer_field(2U, 0x20, 3U);
    append_pointer_field(3U, 0x28, 4U);
    append_pointer_field(4U, 0x28, 5U);
    if (packed_mismatch) {
        auto root_stored_field = model.fields.view(0U).to_value();
        auto root_loaded_field = model.fields.view(1U).to_value();
        auto source_field = model.fields.view(2U).to_value();
        source_field.access_width_bytes = 16U;
        source_field.logical_bits = SemanticBitRange{0U, 64U};
        source_field.bit_mappings.push_back(
            SemanticBitRangeMapping{SemanticBitRange{0U, 64U}, SemanticBitRange{0U, 64U}});
        auto destination_field = model.fields.view(3U).to_value();
        destination_field.access_width_bytes = 16U;
        destination_field.logical_bits = SemanticBitRange{64U, 128U};
        destination_field.bit_mappings.push_back(
            SemanticBitRangeMapping{SemanticBitRange{0U, 64U}, SemanticBitRange{64U, 128U}});
        auto recursive_source_field = model.fields.view(4U).to_value();
        auto recursive_destination_field = model.fields.view(5U).to_value();
        model.fields.clear();
        model.fields.push_back(std::move(root_stored_field));
        model.fields.push_back(std::move(root_loaded_field));
        model.fields.push_back(std::move(source_field));
        model.fields.push_back(std::move(destination_field));
        model.fields.push_back(std::move(recursive_source_field));
        model.fields.push_back(std::move(recursive_destination_field));
    }

    const auto append_target = [&](std::uint32_t occurrence, std::uint32_t target_group,
                                   std::uint32_t region_id) {
        SemanticPointsToFact fact;
        fact.pointer_occurrence = occurrence;
        fact.region_id = region_id;
        fact.target_object_group = target_group;
        fact.context_id = no_context;
        fact.support_occurrences = {occurrence};
        fact.strength = SemanticEvidenceStrength::must;
        fact.target_set_open = false;
        append_semantic_points_to_fact(model, std::move(fact));
    };
    for (std::uint32_t alternative = 0U; alternative < alternatives; ++alternative) {
        append_target(2U, 3U, 300U + alternative);
        append_target(3U, 4U, 400U + alternative);
    }
    append_target(4U, 3U, 500U);
    append_target(5U, 4U, 600U);
    for (const auto occurrence : {3U, 5U}) {
        model.type_evidence.push_back(SemanticTypeEvidence{
            .subject_occurrence = occurrence,
            .kind = SemanticTypeKind::data_pointer,
            .bit_width = 64U,
            .provenance_occurrence = occurrence,
            .strength = SemanticEvidenceStrength::must,
            .context_id = no_context,
            .bound_kind = SemanticTypeBoundKind::upper_requirement,
            .pointer_capability = SemanticPointerAccessCapability::read_pointee});
    }
    rebuild_semantic_query_index(model);
    return model;
}

/// Replaces the terminal self-cycle in the recursive pointer fixture with a two-view mutual cycle.
/// @return A model whose nested pointee constraints follow A -> B -> A and retain distinct field evidence.
[[nodiscard]] ProgramSemanticModel mutually_recursive_pointer_shape_model() {
    constexpr auto no_context = std::numeric_limits<std::uint32_t>::max();
    auto model = recursive_pointer_shape_model();
    for (const auto group_id : {5U, 6U}) {
        SemanticObjectGroup group;
        group.id = group_id;
        model.object_groups.push_back(std::move(group));
    }
    model.occurrences.resize(8U);

    // Preserve the canonical support rows while redirecting the previous terminal targets to a second pair.
    std::vector<SemanticPointsToFact> points_to_facts;
    points_to_facts.reserve(model.points_to_facts.size());
    for (std::size_t row_index = 0U; row_index < model.points_to_facts.size(); ++row_index) {
        const auto row = model.points_to_facts.read(row_index);
        if (!row)
            throw std::runtime_error{"Cannot read points-to row while building mutual-cycle fixture"};
        auto fact = semantic_points_to_fact(model, *row);
        if (fact.pointer_occurrence == 4U)
            fact.target_object_group = 5U;
        else if (fact.pointer_occurrence == 5U)
            fact.target_object_group = 6U;
        points_to_facts.push_back(std::move(fact));
    }
    model.points_to_facts.clear();
    model.points_to_support_occurrences.clear();
    for (auto& fact : points_to_facts)
        append_semantic_points_to_fact(model, std::move(fact));

    /// Adds a direct pointer field whose contents have one closed object-view target.
    /// @param owner Candidate object view containing the pointer field.
    /// @param occurrence Value stored in the field.
    /// @param target Candidate object view targeted by the value.
    /// @param region Stable model-local abstract region identifier.
    const auto append_pointer_field_and_target = [&](std::uint32_t owner, std::uint32_t occurrence,
                                                      std::uint32_t target, std::uint32_t region) {
        SemanticFieldObservation field;
        field.owner_group = owner;
        field.byte_offset = 0x30;
        field.access_width_bytes = 8U;
        field.operation_occurrence = occurrence;
        field.content_occurrence = occurrence;
        field.strength = SemanticEvidenceStrength::must;
        field.context_id = no_context;
        model.fields.push_back(std::move(field));

        SemanticPointsToFact fact;
        fact.pointer_occurrence = occurrence;
        fact.region_id = region;
        fact.target_object_group = target;
        fact.context_id = no_context;
        fact.support_occurrences = {occurrence};
        fact.strength = SemanticEvidenceStrength::must;
        fact.target_set_open = false;
        append_semantic_points_to_fact(model, std::move(fact));
    };
    append_pointer_field_and_target(5U, 6U, 3U, 700U);
    append_pointer_field_and_target(6U, 7U, 4U, 800U);
    model.type_evidence.push_back(SemanticTypeEvidence{
        .subject_occurrence = 7U,
        .kind = SemanticTypeKind::data_pointer,
        .bit_width = 64U,
        .provenance_occurrence = 7U,
        .strength = SemanticEvidenceStrength::must,
        .context_id = no_context,
        .bound_kind = SemanticTypeBoundKind::upper_requirement,
        .pointer_capability = SemanticPointerAccessCapability::read_pointee});
    rebuild_semantic_query_index(model);
    return model;
}

/// Projects read and write requirements with the correct pointer-target variance and provenance.
/// The generated constraints retain their weakest support certainty and remain separate from ordinary points-to edges.
TEST(ClassRecoveryRegularTypeGraph, ProjectsPointerSlotCovarianceAndContravarianceSeparately) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr auto no_context = std::numeric_limits<std::uint32_t>::max();

    const auto read_model = pointer_slot_variance_model(SemanticPointerAccessCapability::read_pointee);
    const auto read_graph = service->query_regular_type_graph(read_model, SemanticRegularTypeGraphQuery{0U});
    ASSERT_TRUE(read_graph) << read_graph.error().message;
    ASSERT_EQ(read_graph->type_constraints.size(), 1U);
    const auto& read_constraint = read_graph->type_constraints.front();
    EXPECT_EQ(read_graph->recursive_type_constraint_component_count, 0U)
        << "One-way covariance is a constraint route, not a recursive type knot.";
    EXPECT_FALSE(read_graph->nodes[read_constraint.source_node_index].recursive_type_constraint_component);
    EXPECT_FALSE(read_graph->nodes[read_constraint.destination_node_index].recursive_type_constraint_component);
    EXPECT_EQ(read_constraint.variance, SemanticRegularTypeGraphVarianceKind::read_covariant);
    EXPECT_EQ(read_graph->nodes[read_constraint.source_node_index].object_group_id, 1U);
    EXPECT_EQ(read_graph->nodes[read_constraint.destination_node_index].object_group_id, 2U);
    EXPECT_EQ(read_constraint.relation_index, 0U);
    EXPECT_EQ(read_constraint.stored_points_to_fact_index, 0U);
    EXPECT_EQ(read_constraint.loaded_points_to_fact_index, 1U);
    EXPECT_EQ(read_constraint.capability_evidence_index, 0U);
    EXPECT_EQ(read_constraint.context_id, no_context);
    EXPECT_EQ(read_constraint.strength, SemanticEvidenceStrength::may);
    EXPECT_FALSE(read_constraint.stored_target_set_open);
    EXPECT_FALSE(read_constraint.loaded_target_set_open);
    EXPECT_FALSE(std::ranges::any_of(read_graph->edges, [](const SemanticRegularTypeGraphEdge& edge) {
        return edge.kind == SemanticRegularTypeGraphEdgeKind::same_root_value;
    })) << "A pointee shape constraint must not be rewritten as a runtime alias or identity edge.";

    const auto open_target_model = pointer_slot_variance_model(
        SemanticPointerAccessCapability::read_pointee, no_context, no_context, true,
        SemanticEvidenceStrength::must);
    const auto open_target_graph = service->query_regular_type_graph(
        open_target_model, SemanticRegularTypeGraphQuery{0U});
    ASSERT_TRUE(open_target_graph) << open_target_graph.error().message;
    ASSERT_EQ(open_target_graph->type_constraints.size(), 1U);
    EXPECT_TRUE(open_target_graph->type_constraints.front().stored_target_set_open);
    EXPECT_TRUE(open_target_graph->type_constraints.front().loaded_target_set_open);
    EXPECT_EQ(open_target_graph->type_constraints.front().strength, SemanticEvidenceStrength::may)
        << "An open target set weakens even otherwise must-strength shape compatibility.";

    const auto write_model = pointer_slot_variance_model(SemanticPointerAccessCapability::write_pointee);
    const auto write_graph = service->query_regular_type_graph(write_model, SemanticRegularTypeGraphQuery{0U});
    ASSERT_TRUE(write_graph) << write_graph.error().message;
    ASSERT_EQ(write_graph->type_constraints.size(), 1U);
    const auto& write_constraint = write_graph->type_constraints.front();
    EXPECT_EQ(write_constraint.variance, SemanticRegularTypeGraphVarianceKind::write_contravariant);
    EXPECT_EQ(write_graph->nodes[write_constraint.source_node_index].object_group_id, 2U);
    EXPECT_EQ(write_graph->nodes[write_constraint.destination_node_index].object_group_id, 1U);
    EXPECT_EQ(write_constraint.relation_index, 0U);
    EXPECT_EQ(write_constraint.strength, SemanticEvidenceStrength::may);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.query_regular_type_graph" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.regular_type_graph_type_constraint_count" &&
                          std::get_if<std::int64_t>(&attribute.value) &&
                          *std::get_if<std::int64_t>(&attribute.value) == 1;
               });
    })) << "Pointer variance is reported as a bounded aggregate on the regular type-graph query span.";
    EXPECT_FALSE(logs.logs().empty())
        << "Emitting a pointee-shape constraint records the query summary for operational diagnosis.";
}

/// Rejects sibling-context pointer candidates and reports truncation for mixed-capability variance alternatives.
TEST(ClassRecoveryRegularTypeGraph, KeepsPointerVarianceContextualAndBudgeted) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr auto no_context = std::numeric_limits<std::uint32_t>::max();
    const auto sibling_model = pointer_slot_variance_model(
        SemanticPointerAccessCapability::read_pointee, 1U, 2U);
    const auto sibling_graph = service->query_regular_type_graph(
        sibling_model, SemanticRegularTypeGraphQuery{0U, no_context});
    ASSERT_TRUE(sibling_graph) << sibling_graph.error().message;
    EXPECT_TRUE(sibling_graph->type_constraints.empty())
        << "The stored and loaded pointer targets belong to disjoint contexts and cannot be paired.";

    const auto no_capability_model = pointer_slot_variance_model(SemanticPointerAccessCapability::none);
    const auto no_capability_graph = service->query_regular_type_graph(
        no_capability_model, SemanticRegularTypeGraphQuery{0U, no_context});
    ASSERT_TRUE(no_capability_graph) << no_capability_graph.error().message;
    EXPECT_TRUE(no_capability_graph->type_constraints.empty())
        << "A data-pointer interpretation without a pointee access requirement does not imply variance.";

    auto lower_bound_model = pointer_slot_variance_model(SemanticPointerAccessCapability::read_pointee);
    auto lower_bound_evidence = lower_bound_model.type_evidence.read(0U);
    ASSERT_TRUE(lower_bound_evidence);
    lower_bound_evidence->bound_kind = SemanticTypeBoundKind::lower_alternative;
    lower_bound_model.type_evidence.clear();
    lower_bound_model.type_evidence.push_back(*lower_bound_evidence);
    rebuild_semantic_query_index(lower_bound_model);
    const auto lower_bound_graph = service->query_regular_type_graph(
        lower_bound_model, SemanticRegularTypeGraphQuery{0U, no_context});
    ASSERT_TRUE(lower_bound_graph) << lower_bound_graph.error().message;
    EXPECT_TRUE(lower_bound_graph->type_constraints.empty())
        << "Produced alternatives are not mistaken for upper requirements imposed by a loaded pointer use.";

    auto mixed_model = pointer_slot_variance_model(SemanticPointerAccessCapability::read_pointee);
    auto mixed_evidence = mixed_model.type_evidence.read(0U);
    ASSERT_TRUE(mixed_evidence);
    mixed_evidence->pointer_capability = SemanticPointerAccessCapability::write_pointee;
    mixed_model.type_evidence.clear();
    mixed_model.type_evidence.push_back(*mixed_evidence);
    mixed_model.type_evidence.push_back(SemanticTypeEvidence{
        .subject_occurrence = 1U,
        .kind = SemanticTypeKind::data_pointer,
        .bit_width = 64U,
        .provenance_occurrence = 1U,
        .strength = SemanticEvidenceStrength::must,
        .context_id = no_context,
        .bound_kind = SemanticTypeBoundKind::upper_requirement,
        .pointer_capability = SemanticPointerAccessCapability::read_pointee});
    rebuild_semantic_query_index(mixed_model);

    const auto mixed_graph = service->query_regular_type_graph(
        mixed_model, SemanticRegularTypeGraphQuery{0U, no_context});
    ASSERT_TRUE(mixed_graph) << mixed_graph.error().message;
    ASSERT_EQ(mixed_graph->type_constraints.size(), 2U);
    EXPECT_TRUE(std::ranges::any_of(mixed_graph->type_constraints, [](const auto& constraint) {
        return constraint.variance == SemanticRegularTypeGraphVarianceKind::read_covariant;
    }));
    EXPECT_TRUE(std::ranges::any_of(mixed_graph->type_constraints, [](const auto& constraint) {
        return constraint.variance == SemanticRegularTypeGraphVarianceKind::write_contravariant;
    })) << "Mutable pointee use retains both variance directions rather than treating read covariance as equality.";
    ASSERT_EQ(mixed_graph->recursive_type_constraint_component_count, 1U)
        << "Opposing read/write constraints form one recursive knot in the assignability graph.";
    EXPECT_EQ(mixed_graph->recursive_component_count, 0U)
        << "Constraint recursion must not be mislabeled as recursive object layout.";
    const auto read_constraint = std::ranges::find(
        mixed_graph->type_constraints, SemanticRegularTypeGraphVarianceKind::read_covariant,
        &SemanticRegularTypeGraphTypeConstraint::variance);
    const auto write_constraint = std::ranges::find(
        mixed_graph->type_constraints, SemanticRegularTypeGraphVarianceKind::write_contravariant,
        &SemanticRegularTypeGraphTypeConstraint::variance);
    ASSERT_NE(read_constraint, mixed_graph->type_constraints.end());
    ASSERT_NE(write_constraint, mixed_graph->type_constraints.end());
    const auto read_component = mixed_graph->nodes[read_constraint->source_node_index]
                                    .recursive_type_constraint_component;
    ASSERT_TRUE(read_component);
    EXPECT_EQ(mixed_graph->nodes[read_constraint->destination_node_index].recursive_type_constraint_component,
              read_component);
    EXPECT_EQ(mixed_graph->nodes[write_constraint->source_node_index].recursive_type_constraint_component,
              read_component);
    EXPECT_EQ(mixed_graph->nodes[write_constraint->destination_node_index].recursive_type_constraint_component,
              read_component);
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.query_regular_type_graph" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key ==
                              "class_recovery.regular_type_graph_recursive_type_constraint_component_count" &&
                          std::get_if<std::int64_t>(&attribute.value) &&
                          *std::get_if<std::int64_t>(&attribute.value) == 1;
               });
    })) << "The new SCC classification is exposed as a bounded query-span aggregate.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        const auto field = std::ranges::find(log.fields, "recursive_type_constraint_component_count",
                                             &telemetry::Field::key);
        return log.message == "Built a finite contextual type-shape graph" && field != log.fields.end() &&
               std::get_if<std::int64_t>(&field->value) && *std::get_if<std::int64_t>(&field->value) == 1;
    })) << "Structured query logs distinguish recursive constraints from recursive layouts.";

    const auto bounded = service->query_regular_type_graph(
        mixed_model, SemanticRegularTypeGraphQuery{0U, no_context, 16U, 32U, 32U, 1U});
    ASSERT_TRUE(bounded) << bounded.error().message;
    EXPECT_FALSE(bounded->complete);
    EXPECT_EQ(bounded->truncation_reason, "type_constraint_budget");
    ASSERT_EQ(bounded->type_constraints.size(), 1U);
    EXPECT_EQ(bounded->type_constraint_count, 1U);

    const auto invalid_budget = service->query_regular_type_graph(
        mixed_model, SemanticRegularTypeGraphQuery{0U, no_context, 16U, 32U, 32U, 0U});
    EXPECT_FALSE(invalid_budget);
    EXPECT_EQ(invalid_budget.error().code, recode::core::DiagnosticCode::invalid_argument);
}

/// Decomposes a pointer-shape requirement through exact corresponding fields and closes a recursive equation finitely.
TEST(ClassRecoveryRegularTypeGraph, RecursivelyDecomposesPointerFieldsWithCompleteProvenance) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto model = recursive_pointer_shape_model();
    const auto graph = service->query_regular_type_graph(model, SemanticRegularTypeGraphQuery{0U});
    ASSERT_TRUE(graph) << graph.error().message;
    ASSERT_EQ(graph->type_constraints.size(), 3U);
    ASSERT_EQ(graph->constraint_dependencies.size(), 3U);
    EXPECT_EQ(graph->type_constraints[0].parent_constraint_index, std::nullopt);
    EXPECT_EQ(graph->type_constraints[1].parent_constraint_index, 0U);
    EXPECT_EQ(graph->type_constraints[1].source_content_occurrence, 2U);
    EXPECT_EQ(graph->type_constraints[1].destination_content_occurrence, 3U);
    EXPECT_EQ(graph->type_constraints[1].source_field_index, 2U);
    EXPECT_EQ(graph->type_constraints[1].destination_field_index, 3U);
    EXPECT_EQ(graph->type_constraints[2].parent_constraint_index, 1U);
    EXPECT_EQ(graph->type_constraints[2].source_content_occurrence, 4U);
    EXPECT_EQ(graph->type_constraints[2].destination_content_occurrence, 5U);

    const auto self_equation = std::ranges::find_if(graph->constraint_dependencies,
        [](const SemanticRegularTypeGraphConstraintDependency& dependency) {
            return dependency.source_constraint_index == dependency.destination_constraint_index;
        });
    ASSERT_NE(self_equation, graph->constraint_dependencies.end())
        << "The recursive nested pointer field must close onto its existing regular constraint node.";
    EXPECT_EQ(self_equation->source_constraint_index, 2U);
    EXPECT_EQ(self_equation->source_field_index, 4U);
    EXPECT_EQ(self_equation->destination_field_index, 5U);
    EXPECT_EQ(self_equation->source_content_occurrence, 4U);
    EXPECT_EQ(self_equation->destination_content_occurrence, 5U);
    EXPECT_LT(self_equation->source_points_to_fact_index, model.points_to_facts.size());
    EXPECT_LT(self_equation->destination_points_to_fact_index, model.points_to_facts.size());
    EXPECT_LT(self_equation->capability_evidence_index, model.type_evidence.size());
    ASSERT_EQ(graph->recursive_constraint_equation_component_count, 1U);
    EXPECT_TRUE(graph->type_constraints[2].recursive_equation_component.has_value());
    EXPECT_FALSE(graph->type_constraints[0].recursive_equation_component);
    EXPECT_EQ(graph->recursive_type_constraint_work_count, 6U)
        << "One matching self-reference pair is visited at each of the three regular constraints.";
    EXPECT_TRUE(graph->complete);
    EXPECT_TRUE(std::ranges::none_of(model.relations, [](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_type || relation.kind == SemanticRelationKind::exact_bits;
    })) << "Regular shape decomposition adds query-local constraints and does not fabricate identity facts.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.query_regular_type_graph" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key ==
                              "class_recovery.regular_type_graph_recursive_constraint_equation_component_count" &&
                          std::get_if<std::int64_t>(&attribute.value) &&
                          *std::get_if<std::int64_t>(&attribute.value) == 1;
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        const auto field = std::ranges::find(log.fields, "constraint_dependency_count", &telemetry::Field::key);
        return log.message == "Built a finite contextual type-shape graph" && field != log.fields.end() &&
               std::get_if<std::int64_t>(&field->value) && *std::get_if<std::int64_t>(&field->value) == 3;
    }));
}

/// Proves mutually recursive pointee constraints close to a two-member equation SCC instead of an infinite tree.
TEST(ClassRecoveryRegularTypeGraph, ClosesMutuallyRecursivePointerConstraintComponent) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto model = mutually_recursive_pointer_shape_model();
    const auto graph = service->query_regular_type_graph(model, SemanticRegularTypeGraphQuery{0U});
    ASSERT_TRUE(graph) << graph.error().message;
    EXPECT_TRUE(graph->complete);
    ASSERT_EQ(graph->type_constraints.size(), 4U);
    EXPECT_EQ(graph->recursive_constraint_equation_component_count, 1U);

    /// Returns the candidate group represented by one query-local type constraint endpoint.
    /// @param constraint Type constraint being inspected.
    /// @param source True for the source endpoint, false for destination.
    /// @return Group identifier, or the invalid sentinel if the graph row is malformed.
    const auto endpoint_group = [&](const SemanticRegularTypeGraphTypeConstraint& constraint, bool source) {
        const auto node_index = source ? constraint.source_node_index : constraint.destination_node_index;
        return node_index < graph->nodes.size() ? graph->nodes[node_index].object_group_id
                                                : std::numeric_limits<std::uint32_t>::max();
    };
    std::optional<std::uint32_t> a_to_b;
    for (std::uint32_t index = 0U; index < graph->type_constraints.size(); ++index) {
        const auto& constraint = graph->type_constraints[index];
        if (endpoint_group(constraint, true) == 5U && endpoint_group(constraint, false) == 6U)
            a_to_b = index;
    }
    ASSERT_TRUE(a_to_b) << "The first recursive layer must retain the distinct B-view pair.";

    std::optional<std::uint32_t> b_to_a;
    for (std::uint32_t index = 0U; index < graph->type_constraints.size(); ++index) {
        const auto& constraint = graph->type_constraints[index];
        if (endpoint_group(constraint, true) == 3U && endpoint_group(constraint, false) == 4U &&
            constraint.parent_constraint_index == a_to_b)
            b_to_a = index;
    }
    ASSERT_TRUE(b_to_a) << "The reverse layer must retain the A-view pair under B's parent constraint.";
    EXPECT_EQ(graph->type_constraints[*a_to_b].source_field_index, 4U);
    EXPECT_EQ(graph->type_constraints[*a_to_b].destination_field_index, 5U);
    EXPECT_EQ(graph->type_constraints[*a_to_b].source_content_occurrence, 4U);
    EXPECT_EQ(graph->type_constraints[*a_to_b].destination_content_occurrence, 5U);
    EXPECT_EQ(graph->type_constraints[*b_to_a].source_field_index, 6U);
    EXPECT_EQ(graph->type_constraints[*b_to_a].destination_field_index, 7U);
    EXPECT_EQ(graph->type_constraints[*b_to_a].source_content_occurrence, 6U);
    EXPECT_EQ(graph->type_constraints[*b_to_a].destination_content_occurrence, 7U);
    const auto component = graph->type_constraints[*a_to_b].recursive_equation_component;
    ASSERT_TRUE(component);
    EXPECT_EQ(graph->type_constraints[*b_to_a].recursive_equation_component, component);

    const auto has_equation = [&](std::uint32_t source, std::uint32_t destination) {
        return std::ranges::any_of(graph->constraint_dependencies,
                                   [&](const SemanticRegularTypeGraphConstraintDependency& dependency) {
                                       return dependency.source_constraint_index == source &&
                                              dependency.destination_constraint_index == destination;
                                   });
    };
    EXPECT_TRUE(has_equation(*a_to_b, *b_to_a));
    EXPECT_TRUE(has_equation(*b_to_a, *a_to_b));
    EXPECT_FALSE(graph->type_constraints[0U].recursive_equation_component);
    EXPECT_FALSE(graph->type_constraints[1U].recursive_equation_component);
    EXPECT_TRUE(std::ranges::none_of(model.relations, [](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_type || relation.kind == SemanticRelationKind::exact_bits;
    })) << "A finite recursive shape equation is not nominal type identity or exact value flow.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.query_regular_type_graph" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key ==
                              "class_recovery.regular_type_graph_recursive_constraint_equation_component_count" &&
                          std::get_if<std::int64_t>(&attribute.value) &&
                          *std::get_if<std::int64_t>(&attribute.value) == 1;
               });
    })) << "The recursive equation SCC is visible as a bounded aggregate span attribute.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        const auto field = std::ranges::find(log.fields, "recursive_constraint_equation_component_count",
                                             &telemetry::Field::key);
        return log.message == "Built a finite contextual type-shape graph" && field != log.fields.end() &&
               std::get_if<std::int64_t>(&field->value) && *std::get_if<std::int64_t>(&field->value) == 1;
    })) << "The structured query log distinguishes a two-member equation cycle from a self-cycle.";
}

/// Keeps a nested pointer write requirement contravariant while preserving the matched field-slot provenance.
TEST(ClassRecoveryRegularTypeGraph, PreservesContravarianceInNestedPointerFieldConstraint) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto service = recode::services::class_recovery::make_class_recovery_service();
    auto model = recursive_pointer_shape_model();
    model.type_evidence.clear();
    model.type_evidence.push_back(SemanticTypeEvidence{
        .subject_occurrence = 1U,
        .kind = SemanticTypeKind::data_pointer,
        .bit_width = 64U,
        .provenance_occurrence = 1U,
        .strength = SemanticEvidenceStrength::must,
        .context_id = std::numeric_limits<std::uint32_t>::max(),
        .bound_kind = SemanticTypeBoundKind::upper_requirement,
        .pointer_capability = SemanticPointerAccessCapability::read_pointee});
    model.type_evidence.push_back(SemanticTypeEvidence{
        .subject_occurrence = 3U,
        .kind = SemanticTypeKind::data_pointer,
        .bit_width = 64U,
        .provenance_occurrence = 3U,
        .strength = SemanticEvidenceStrength::must,
        .context_id = std::numeric_limits<std::uint32_t>::max(),
        .bound_kind = SemanticTypeBoundKind::upper_requirement,
        .pointer_capability = SemanticPointerAccessCapability::write_pointee});
    rebuild_semantic_query_index(model);

    const auto graph = service->query_regular_type_graph(model, SemanticRegularTypeGraphQuery{0U});
    ASSERT_TRUE(graph) << graph.error().message;
    ASSERT_EQ(graph->type_constraints.size(), 2U);
    ASSERT_EQ(graph->constraint_dependencies.size(), 1U);

    const auto& root = graph->type_constraints[0];
    EXPECT_EQ(root.variance, SemanticRegularTypeGraphVarianceKind::read_covariant);
    EXPECT_EQ(root.parent_constraint_index, std::nullopt);

    const auto& nested = graph->type_constraints[1];
    EXPECT_EQ(nested.variance, SemanticRegularTypeGraphVarianceKind::write_contravariant);
    EXPECT_EQ(nested.parent_constraint_index, 0U);
    EXPECT_EQ(graph->nodes[nested.source_node_index].object_group_id, 4U)
        << "A nested write requirement reverses the pointee-target constraint direction.";
    EXPECT_EQ(graph->nodes[nested.destination_node_index].object_group_id, 3U);
    EXPECT_EQ(nested.source_field_index, 3U)
        << "The contravariant source is supported by the destination-side field observation.";
    EXPECT_EQ(nested.destination_field_index, 2U)
        << "The contravariant destination is supported by the source-side field observation.";
    EXPECT_EQ(nested.destination_content_occurrence, 2U);
    EXPECT_EQ(nested.capability_evidence_index, 1U);
    ASSERT_EQ(graph->constraint_dependencies.front().source_constraint_index, 0U);
    EXPECT_EQ(graph->constraint_dependencies.front().destination_constraint_index, 1U);
    EXPECT_EQ(graph->constraint_dependencies.front().source_field_index, 3U);
    EXPECT_EQ(graph->constraint_dependencies.front().destination_field_index, 2U);
    EXPECT_EQ(graph->constraint_dependencies.front().source_content_occurrence, 3U);
    EXPECT_EQ(graph->constraint_dependencies.front().destination_content_occurrence, 2U);
    EXPECT_EQ(graph->recursive_type_constraint_component_count, 0U)
        << "One nested contravariant requirement is directional and does not itself create a recursive knot.";
    EXPECT_TRUE(graph->complete);
    EXPECT_TRUE(std::ranges::none_of(model.relations, [](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::same_type || relation.kind == SemanticRelationKind::exact_bits;
    })) << "Nested variance remains a shape constraint and never fabricates value or nominal identity.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.query_regular_type_graph" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.regular_type_graph_type_constraint_count" &&
                       std::get_if<std::int64_t>(&attribute.value) &&
                       *std::get_if<std::int64_t>(&attribute.value) == 2;
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        const auto field = std::ranges::find(log.fields, "constraint_dependency_count", &telemetry::Field::key);
        return log.message == "Built a finite contextual type-shape graph" && field != log.fields.end() &&
               std::get_if<std::int64_t>(&field->value) && *std::get_if<std::int64_t>(&field->value) == 1;
    }));
}

/// Composes nested read/write variance with an already contravariant parent constraint.
/// A nested read preserves the parent's reversed direction, while a nested write reverses it again. This protects
/// recursive shape closure from treating each member's local capability as if it replaced all enclosing variance.
TEST(ClassRecoveryRegularTypeGraph, ComposesNestedPointerVarianceThroughContravariantParent) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    auto service = recode::services::class_recovery::make_class_recovery_service();
    constexpr auto no_context = std::numeric_limits<std::uint32_t>::max();

    /// Builds a nested pointer-shape query with a write-only outer use and the requested inner capability.
    /// @param nested_capability Read or write requirement carried by the receiver-side nested pointer field.
    /// @return Finite type-shape graph whose nested constraint direction can be checked independently.
    const auto query_nested_capability = [&](SemanticPointerAccessCapability nested_capability) {
        auto model = recursive_pointer_shape_model();
        model.type_evidence.clear();
        model.type_evidence.push_back(SemanticTypeEvidence{
            .subject_occurrence = 1U,
            .kind = SemanticTypeKind::data_pointer,
            .bit_width = 64U,
            .provenance_occurrence = 1U,
            .strength = SemanticEvidenceStrength::must,
            .context_id = no_context,
            .bound_kind = SemanticTypeBoundKind::upper_requirement,
            .pointer_capability = SemanticPointerAccessCapability::write_pointee});
        // The outer write constraint reverses its endpoints, so the nested receiver-side view is occurrence 2.
        model.type_evidence.push_back(SemanticTypeEvidence{
            .subject_occurrence = 2U,
            .kind = SemanticTypeKind::data_pointer,
            .bit_width = 64U,
            .provenance_occurrence = 2U,
            .strength = SemanticEvidenceStrength::must,
            .context_id = no_context,
            .bound_kind = SemanticTypeBoundKind::upper_requirement,
            .pointer_capability = nested_capability});
        rebuild_semantic_query_index(model);
        const auto graph = service->query_regular_type_graph(model, SemanticRegularTypeGraphQuery{0U});
        EXPECT_TRUE(graph) << (graph ? "" : graph.error().message);
        if (!graph)
            return SemanticRegularTypeGraph{};
        return *graph;
    };

    const auto nested_read_graph = query_nested_capability(SemanticPointerAccessCapability::read_pointee);
    ASSERT_EQ(nested_read_graph.type_constraints.size(), 2U);
    const auto& outer_write = nested_read_graph.type_constraints[0];
    const auto& inner_read = nested_read_graph.type_constraints[1];
    EXPECT_EQ(outer_write.variance, SemanticRegularTypeGraphVarianceKind::write_contravariant);
    EXPECT_EQ(nested_read_graph.nodes[outer_write.source_node_index].object_group_id, 2U);
    EXPECT_EQ(nested_read_graph.nodes[outer_write.destination_node_index].object_group_id, 1U);
    EXPECT_EQ(inner_read.variance, SemanticRegularTypeGraphVarianceKind::read_covariant);
    EXPECT_EQ(inner_read.parent_constraint_index, 0U);
    EXPECT_EQ(nested_read_graph.nodes[inner_read.source_node_index].object_group_id, 4U)
        << "A nested read preserves the parent constraint's already-reversed endpoint order.";
    EXPECT_EQ(nested_read_graph.nodes[inner_read.destination_node_index].object_group_id, 3U);
    EXPECT_EQ(inner_read.source_field_index, 3U);
    EXPECT_EQ(inner_read.destination_field_index, 2U);

    const auto nested_write_graph = query_nested_capability(SemanticPointerAccessCapability::write_pointee);
    ASSERT_EQ(nested_write_graph.type_constraints.size(), 2U);
    const auto& inner_write = nested_write_graph.type_constraints[1];
    EXPECT_EQ(nested_write_graph.type_constraints[0].variance,
              SemanticRegularTypeGraphVarianceKind::write_contravariant);
    EXPECT_EQ(inner_write.variance, SemanticRegularTypeGraphVarianceKind::write_contravariant);
    EXPECT_EQ(inner_write.parent_constraint_index, 0U);
    EXPECT_EQ(nested_write_graph.nodes[inner_write.source_node_index].object_group_id, 3U)
        << "The nested write reverses the contravariant parent's endpoints a second time.";
    EXPECT_EQ(nested_write_graph.nodes[inner_write.destination_node_index].object_group_id, 4U);
    EXPECT_EQ(inner_write.source_field_index, 2U);
    EXPECT_EQ(inner_write.destination_field_index, 3U);
    EXPECT_TRUE(nested_read_graph.complete);
    EXPECT_TRUE(nested_write_graph.complete);

    const auto has_variance_counts = [&](std::int64_t reads, std::int64_t writes) {
        return std::ranges::any_of(spans.spans(), [&](const auto& span) {
            if (span.name != "class_recovery.query_regular_type_graph")
                return false;
            const auto read = std::ranges::find(
                span.attributes, "class_recovery.regular_type_graph_read_covariant_constraint_count",
                &telemetry::Field::key);
            const auto write = std::ranges::find(
                span.attributes, "class_recovery.regular_type_graph_write_contravariant_constraint_count",
                &telemetry::Field::key);
            return read != span.attributes.end() && write != span.attributes.end() &&
                   std::get_if<std::int64_t>(&read->value) &&
                   *std::get_if<std::int64_t>(&read->value) == reads &&
                   std::get_if<std::int64_t>(&write->value) &&
                   *std::get_if<std::int64_t>(&write->value) == writes;
        });
    };
    EXPECT_TRUE(has_variance_counts(1, 1));
    EXPECT_TRUE(has_variance_counts(0, 2));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        const auto read = std::ranges::find(log.fields, "read_covariant_constraint_count",
                                            &telemetry::Field::key);
        const auto write = std::ranges::find(log.fields, "write_contravariant_constraint_count",
                                             &telemetry::Field::key);
        return log.message == "Built a finite contextual type-shape graph" &&
               read != log.fields.end() && write != log.fields.end() &&
               std::get_if<std::int64_t>(&read->value) &&
               std::get_if<std::int64_t>(&write->value);
    })) << "The structured query log carries both variance totals for operational diagnosis.";
}

/// Refuses recursive decomposition when packed lanes occupy different physical coordinates despite equal bit width.
TEST(ClassRecoveryRegularTypeGraph, PackedNestedPointerFieldsRequireIdenticalBitCoordinates) {
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto model = recursive_pointer_shape_model(true);
    const auto graph = service->query_regular_type_graph(model, SemanticRegularTypeGraphQuery{0U});
    ASSERT_TRUE(graph) << graph.error().message;
    ASSERT_EQ(graph->type_constraints.size(), 1U);
    EXPECT_TRUE(graph->constraint_dependencies.empty());
    EXPECT_EQ(graph->recursive_constraint_equation_component_count, 0U);
    EXPECT_TRUE(graph->complete);
}

/// Stops recursive field-pair closure at its explicit work budget while retaining the finite prefix and frontier.
TEST(ClassRecoveryRegularTypeGraph, RecursiveFieldConstraintClosureHonorsWorkBudget) {
    auto service = recode::services::class_recovery::make_class_recovery_service();
    const auto model = recursive_pointer_shape_model(false, 6U);
    const auto graph = service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{0U, std::numeric_limits<std::uint32_t>::max(), 256U, 1024U,
                                             4096U, 8U});
    ASSERT_TRUE(graph) << graph.error().message;
    EXPECT_FALSE(graph->complete);
    EXPECT_NE(graph->truncation_reason.find("recursive_type_constraint_work_budget"), std::string::npos);
    EXPECT_EQ(graph->recursive_type_constraint_work_count, 32U);
    EXPECT_EQ(graph->type_constraints.size(), 2U)
        << "Repeated alternatives normalize to one nested regular variable instead of expanding duplicate types.";
    EXPECT_EQ(graph->constraint_dependencies.size(), 16U)
        << "Every dependency in the retained prefix keeps its own pair of target-membership proofs.";
}

/// Attaches only type-use facts whose same-function guard formula matches a projected source field.
/// The synthetic model gives one source context and a sibling context the same display text but distinct CFG-edge
/// identities. The query must use the source formula to admit the former while rejecting the sibling route.
TEST(ClassRecoveryRegularTypeGraph, MatchesProjectedSourceGuardFormulaAndRejectsSiblingEdge) {
    auto service = recode::services::class_recovery::make_class_recovery_service();
    ProgramSemanticModel model;
    model.model_id = "synthetic-projected-source-context-model";
    model.complete = true;
    SemanticObjectGroup group;
    group.id = 0U;
    model.object_groups.push_back(group);
    model.occurrences.resize(2U);

    /// Creates a context whose local guard edge can be varied without changing its display expression.
    /// @param id Dense model context index.
    /// @param edge Function-local CFG edge identity used to distinguish sibling branch paths.
    /// @return Context fact containing one exact typed branch route.
    const auto make_guard_context = [](std::uint32_t id, std::uint64_t edge) {
        SemanticGuardPredicate atom;
        atom.left_occurrence = 0U;
        atom.right_occurrence = 1U;
        atom.branch_condition_occurrence = 1U;
        atom.comparison_operation_occurrence = 1U;
        atom.alternative_group = 7U;
        atom.controlling_edge = edge;
        atom.predicate = recode::core::contracts::GlobalDfgPredicateOperator::equal;
        atom.strength = SemanticEvidenceStrength::may;
        atom.left_width_bits = 32U;
        atom.right_width_bits = 32U;
        SemanticContextFact context;
        context.id = id;
        context.predicate = "tag == 1";
        context.strength = SemanticEvidenceStrength::may;
        context.function_index = 1U;
        context.typed_predicates.push_back(atom);
        context.guard_alternatives.push_back(SemanticGuardAlternative{{atom}, true});
        return context;
    };
    SemanticContextFact caller_context;
    caller_context.id = 0U;
    caller_context.predicate = "true";
    caller_context.strength = SemanticEvidenceStrength::must;
    caller_context.function_index = 0U;
    model.contexts.push_back(caller_context);
    model.contexts.push_back(make_guard_context(1U, 0x10U));
    model.contexts.push_back(make_guard_context(2U, 0x11U));

    SemanticFieldObservation source_field;
    source_field.owner_group = 0U;
    source_field.byte_offset = 0x10;
    source_field.access_width_bytes = 8U;
    source_field.content_occurrence = 0U;
    source_field.context_id = 1U;
    source_field.guard = "tag == 1";
    model.fields.push_back(source_field);
    auto projected_field = source_field;
    projected_field.context_id = 0U;
    projected_field.projection_source_field = 0U;
    projected_field.projection_call_occurrence = 1U;
    projected_field.projection_actual_occurrence = 0U;
    projected_field.projection_byte_displacement = 0;
    projected_field.guard = "true";
    model.fields.push_back(projected_field);

    SemanticTypeEvidence compatible_fact;
    compatible_fact.subject_occurrence = 0U;
    compatible_fact.kind = SemanticTypeKind::data_pointer;
    compatible_fact.bound_kind = SemanticTypeBoundKind::upper_requirement;
    compatible_fact.pointer_capability = SemanticPointerAccessCapability::read_pointee;
    compatible_fact.provenance_occurrence = 1U;
    compatible_fact.context_id = 1U;
    model.type_evidence.push_back(compatible_fact);
    auto sibling_fact = compatible_fact;
    sibling_fact.context_id = 2U;
    model.type_evidence.push_back(sibling_fact);
    rebuild_semantic_query_index(model);

    const auto queried = service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{0U, 0U});
    ASSERT_TRUE(queried) << queried.error().message;
    const auto projected_route = std::ranges::find_if(queried->edges, [](const auto& edge) {
        return edge.field_index == 1U;
    });
    ASSERT_NE(projected_route, queried->edges.end());
    EXPECT_EQ(projected_route->context_id, 0U);
    EXPECT_EQ(projected_route->projection_source_context_id, std::optional<std::uint32_t>{1U});
    ASSERT_EQ(projected_route->type_evidence_indexes.size(), 1U);
    EXPECT_EQ(projected_route->type_evidence_indexes.front(), 0U)
        << "An equivalent local guard formula is visible through the caller view even when context IDs differ.";
    EXPECT_FALSE(std::ranges::contains(projected_route->type_evidence_indexes, 1U))
        << "A sibling edge with identical display text is rejected by its distinct CFG-edge identity.";
}

/// Projects a guarded helper field into two callers while keeping the two function scopes independent.
/// Both callers pass RCX without a pointer adjustment. The helper compares its own +8 tag and conditionally reads
/// +16; the test requires each caller route to retain its unique call context and the exact helper-local context.
TEST(ClassRecoveryRegularTypeGraph, ProjectsGuardedSharedHelperFieldsWithSeparateContexts) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t helper_entry = 0x9d1000U;
    constexpr std::uint64_t first_caller_entry = 0x9d2000U;
    constexpr std::uint64_t second_caller_entry = 0x9d3000U;
    auto helper = guarded_shared_helper_fixture(helper_entry);
    auto first_caller = shared_helper_caller_fixture("first_guarded_helper_caller", first_caller_entry,
                                                     helper_entry);
    auto second_caller = shared_helper_caller_fixture("second_guarded_helper_caller", second_caller_entry,
                                                      helper_entry);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    helper.calling_convention_profile = **profile_result;
    first_caller.calling_convention_profile = **profile_result;
    second_caller.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    // A tiny shared page cache forces graph expansion to copy membership rows rather than depend on stable references.
    auto spill_options = recode::services::class_recovery::SemanticQueryIndexSpillOptions{};
    spill_options.maximum_resident_bytes = 0U;
    spill_options.page_back_points_to_facts = true;
    spill_options.page_size_bytes = 16U;
    spill_options.maximum_page_cache_bytes = 16U;
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service(spill_options);
    const auto helper_graph = global_dfg->build_function(helper);
    ASSERT_TRUE(helper_graph) << helper_graph.error().message;
    const auto first_graph = global_dfg->build_function(first_caller);
    ASSERT_TRUE(first_graph) << first_graph.error().message;
    const auto second_graph = global_dfg->build_function(second_caller);
    ASSERT_TRUE(second_graph) << second_graph.error().message;
    const auto model_result = semantic_service->build(*global_dfg, "guarded-shared-helper-type-views-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_FALSE(model.points_to_facts.empty())
        << "The nested-pointer helper must produce canonical pointer-to-region memberships for page-backed queries.";
    ASSERT_TRUE(model.points_to_facts.is_paged_backed());
    ASSERT_FALSE(model.fields.empty());
    ASSERT_TRUE(model.fields.row_segment().is_paged_backed());

    /// Resolves a semantic occurrence to the function identity recorded in the published manifest.
    /// @param occurrence Index of a model-local value or operation record.
    /// @param function_key Stable function key expected to own that occurrence.
    /// @return True only when the occurrence resolves to the requested source function.
    const auto occurrence_belongs_to = [&](std::uint32_t occurrence, const auto& function_key) {
        return occurrence < model.occurrences.size() &&
               model.occurrences[occurrence].function_index < model.functions.size() &&
               model.functions[model.occurrences[occurrence].function_index].function == function_key;
    };
    const auto source_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.is_write && field.byte_offset == 0x10 && field.content_occurrence &&
               occurrence_belongs_to(field.operation_occurrence, helper.function.key) &&
               field.context_id < model.contexts.size() && field.guard != "true";
    });
    ASSERT_NE(source_field, model.fields.end())
        << "The helper's guarded +0x10 LOAD must remain a local field observation with its own guard context.";
    const auto source_field_index = static_cast<std::uint32_t>(
        std::ranges::distance(model.fields.begin(), source_field));

    /// Finds caller-side projected rows for one invocation's receiver group without relying on row ordering.
    /// @param caller_key Stable caller key expected to own the projected receiver group.
    /// @return Iterator to the unique projected row, or model.fields.end() if none or more than one exists.
    const auto projected_for = [&](const auto& caller_key) {
        auto found = model.fields.end();
        for (auto field = model.fields.begin(); field != model.fields.end(); ++field) {
            if (field->projection_source_field != std::optional<std::uint32_t>{source_field_index} ||
                field->byte_offset != 0x10 || field->owner_group >= model.object_groups.size())
                continue;
            const bool has_caller_root = std::ranges::any_of(
                model.object_groups[field->owner_group].root_occurrences,
                [&](std::uint32_t root) { return occurrence_belongs_to(root, caller_key); });
            if (!has_caller_root)
                continue;
            if (found != model.fields.end())
                return model.fields.end();
            found = field;
        }
        return found;
    };
    const auto first_projected = projected_for(first_caller.function.key);
    const auto second_projected = projected_for(second_caller.function.key);
    ASSERT_NE(first_projected, model.fields.end())
        << "An exact zero-adjustment call must still project the helper's guarded field into caller one.";
    ASSERT_NE(second_projected, model.fields.end())
        << "The same helper field must be independently projected into caller two.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "guarded_interprocedural_field_slot_type_constraint_unsupported";
    })) << "Projecting the guarded helper route must not erase its function-local guard from slot typing.";
    ASSERT_LT(first_projected->context_id, model.contexts.size());
    ASSERT_LT(second_projected->context_id, model.contexts.size());
    EXPECT_NE(first_projected->context_id, second_projected->context_id)
        << "Callsite invocation contexts remain alternatives even though both use the same static helper body.";
    ASSERT_TRUE(first_projected->projection_call_occurrence);
    ASSERT_TRUE(second_projected->projection_call_occurrence);
    const auto first_call_binding = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.boundary_occurrence == first_projected->projection_call_occurrence;
    });
    const auto second_call_binding = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.boundary_occurrence == second_projected->projection_call_occurrence;
    });
    ASSERT_NE(first_call_binding, model.relations.end());
    ASSERT_NE(second_call_binding, model.relations.end());
    EXPECT_TRUE(context_contains_conjunctive_child(model, first_projected->context_id,
                                                   first_call_binding->context_id));
    EXPECT_TRUE(context_contains_conjunctive_child(model, second_projected->context_id,
                                                   second_call_binding->context_id));
    EXPECT_TRUE(context_contains_conjunctive_child(model, first_projected->context_id, source_field->context_id));
    EXPECT_TRUE(context_contains_conjunctive_child(model, second_projected->context_id, source_field->context_id));
    EXPECT_NE(first_projected->guard.find("const:1:4"), std::string::npos)
        << "The first caller's discriminator remains visible in its caller-relative view.";
    EXPECT_NE(second_projected->guard.find("const:1:4"), std::string::npos)
        << "The second caller view retains the shared helper's own discriminator as well.";
    EXPECT_NE(source_field->context_id, first_projected->context_id)
        << "A caller invocation context is never substituted for the callee's guarded source context.";
    EXPECT_EQ(first_projected->projection_source_field, std::optional<std::uint32_t>{source_field_index});
    EXPECT_EQ(second_projected->projection_source_field, std::optional<std::uint32_t>{source_field_index});

    /// Checks that one caller query preserves both scopes and attaches only the exact source-context use fact.
    /// @param projected Caller-specific field projection selected above.
    /// @return `ok` on success, or a bounded diagnostic describing the missing edge or matching evidence.
    const auto graph_preserves_scopes = [&](std::uint32_t projected_index) {
        const auto projected = model.fields[projected_index];
        const auto graph_result = semantic_service->query_regular_type_graph(
            model, SemanticRegularTypeGraphQuery{projected.owner_group, projected.context_id});
        if (!graph_result)
            return "graph query failed: " + graph_result.error().message;
        const auto edge = std::ranges::find_if(graph_result->edges, [&](const SemanticRegularTypeGraphEdge& route) {
            return route.field_index == projected_index;
        });
        if (edge == graph_result->edges.end() || edge->context_id != projected.context_id ||
            edge->projection_source_context_id != std::optional<std::uint32_t>{source_field->context_id})
            return std::string{"projected edge did not preserve both scopes"};
        const bool matching_evidence = std::ranges::any_of(
            edge->type_evidence_indexes, [&](std::uint32_t evidence_index) {
                if (evidence_index >= model.type_evidence.size())
                    return false;
                const auto evidence = read_type_evidence_row(model, evidence_index);
                return evidence.subject_occurrence == source_field->content_occurrence &&
                       evidence.context_id < model.contexts.size() &&
                       model.contexts[evidence.context_id].function_index ==
                           model.contexts[source_field->context_id].function_index &&
                       evidence.kind == SemanticTypeKind::data_pointer &&
                       evidence.pointer_capability == SemanticPointerAccessCapability::read_pointee;
            });
        if (matching_evidence)
            return std::string{"ok"};
        std::ostringstream diagnostic;
        diagnostic << "No compatible pointee-read fact on projected field " << projected_index
                   << "; source context C" << source_field->context_id << " source content V"
                   << source_field->content_occurrence.value_or(std::numeric_limits<std::uint32_t>::max())
                   << "; attached facts:";
        for (const auto evidence_index : edge->type_evidence_indexes) {
            if (evidence_index >= model.type_evidence.size())
                continue;
            const auto evidence = read_type_evidence_row(model, evidence_index);
            diagnostic << " [" << evidence_index << ",kind="
                       << static_cast<unsigned>(std::to_underlying(evidence.kind)) << ",cap="
                       << static_cast<unsigned>(std::to_underlying(evidence.pointer_capability))
                       << ",context=" << evidence.context_id << "]";
        }
        diagnostic << "; matching source facts:";
        for (std::uint32_t index = 0U; index < model.type_evidence.size(); ++index) {
            const auto evidence = read_type_evidence_row(model, index);
            if (evidence.subject_occurrence != source_field->content_occurrence ||
                evidence.pointer_capability != SemanticPointerAccessCapability::read_pointee)
                continue;
            diagnostic << " [" << index << ",context=" << evidence.context_id;
            if (evidence.context_id < model.contexts.size()) {
                const auto& context = model.contexts[evidence.context_id];
                diagnostic << ",function=" << context.function_index << ",strength="
                           << static_cast<unsigned>(std::to_underlying(context.strength)) << ",alternatives="
                           << context.alternative_contexts.size() << ",guard-routes="
                           << context.guard_alternatives.size() << ",predicate=" << context.predicate;
                for (const auto& route : context.guard_alternatives) {
                    diagnostic << ",route(" << route.complete << "):";
                    for (const auto& atom : route.predicates)
                        diagnostic << atom.alternative_group << "/" << atom.controlling_edge << "/"
                                   << atom.left_occurrence << "/" << atom.branch_condition_occurrence << "/"
                                   << static_cast<unsigned>(std::to_underlying(atom.predicate)) << ";";
                }
            }
            diagnostic << "]";
        }
        return diagnostic.str();
    };
    const auto first_scope_diagnostic = graph_preserves_scopes(
        static_cast<std::uint32_t>(std::ranges::distance(model.fields.begin(), first_projected)));
    const auto second_scope_diagnostic = graph_preserves_scopes(
        static_cast<std::uint32_t>(std::ranges::distance(model.fields.begin(), second_projected)));
    EXPECT_EQ(first_scope_diagnostic, "ok")
        << "Caller one's regular-type route must show its invocation context and the helper's guarded type use: "
        << first_scope_diagnostic;
    EXPECT_EQ(second_scope_diagnostic, "ok")
        << "Caller two receives the same helper-local fact through a distinct invocation route: "
        << second_scope_diagnostic;

    // A zero pointer adjustment is still projection provenance, so it must survive the durable model boundary.
    const auto encoded_model = semantic_service->encode_snapshot(model);
    ASSERT_TRUE(encoded_model) << encoded_model.error().message;
    const auto restored_model = semantic_service->decode_snapshot(*encoded_model);
    ASSERT_TRUE(restored_model) << restored_model.error().message;
    const auto restored_zero_adjustment_count = std::ranges::count_if(
        (**restored_model).fields, [source_field_index](const SemanticFieldObservation& field) {
            return field.projection_source_field == std::optional<std::uint32_t>{source_field_index} &&
                   field.projection_byte_displacement == 0;
        });
    EXPECT_EQ(restored_zero_adjustment_count, 2)
        << "Both unadjusted callsite projections retain explicit zero displacement after snapshot reload.";

    std::string graph_section{"### Caller one view\n\n"};
    const auto first_type_graph = semantic_service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{first_projected->owner_group, first_projected->context_id});
    ASSERT_TRUE(first_type_graph);
    graph_section += render_regular_type_graph_section(model, *first_type_graph);
    graph_section += "\n### Caller two view\n\n";
    const auto second_type_graph = semantic_service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{second_projected->owner_group, second_projected->context_id});
    ASSERT_TRUE(second_type_graph);
    graph_section += render_regular_type_graph_section(model, *second_type_graph);
    const std::vector<SemanticReportFunction> report_functions{
        {helper, *helper_graph,
         "unsigned int guarded_shared_helper(Record *p) {\n"
         "    if (p->tag == 1) return p->payload->value + 1U;\n"
         "    return 0;\n"
         "}"},
        {first_caller, *first_graph,
         "void first_caller(Record *p) {\n"
         "    (void)p->marker;\n"
         "    (void)guarded_shared_helper(p);\n"
         "}"},
        {second_caller, *second_graph,
         "void second_caller(Record *p) {\n"
         "    (void)p->marker;\n"
         "    (void)guarded_shared_helper(p);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "RegularTypeGraphGuardedSharedHelperProjection",
        "Two independent caller functions pass unadjusted object pointers to one helper. The helper reads +0x10 only "
        "under its own +0x08 tag-equals-one guard. The semantic index must project that machine field into each caller "
        "without mixing either caller's invocation context with the helper-local predicate scope.",
        report_functions, model,
        {"The guarded helper field is projected at offset +16 into both caller-owned object views, including zero "
         "pointer adjustment.",
         "Each projected row retains a distinct callsite context and points to the original guarded helper field.",
         "The regular type graph displays caller and helper contexts separately and attaches the exact helper-local "
         "integer use evidence.",
         "Encoding and reloading the model preserves both zero-displacement projection provenance rows."},
        {"Both routes reuse the same static helper field and type-use fact, while their caller object groups remain "
         "independent views."},
        {"Do not conjoin function-local predicate identities or merge the two caller groups into one nominal type."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true, graph_section);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "class_recovery.field_projection" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.projected_guarded_field_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) >= 2;
               });
    })) << "Aggregate projection telemetry reports guarded helper rows without logging per-field details.";
}

/// Verifies two caller-specific discriminator guards remain alternative routes into one shared callee field view.
/// Each caller tests its own +0x08 field before passing the same RCX object to X, whose +0x10 read is locally
/// unconditional. The assertions require the query to join guard provenance to the exact call argument without
/// rewriting either caller predicate as a callee-local guard or merging the independent caller object groups.
TEST(ClassRecoveryRegularTypeGraph, ImportsDistinctCallerGuardsIntoOneSharedCalleeView) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t callee_entry = 0x9d7000U;
    constexpr std::uint64_t vehicle_caller_entry = 0x9d8000U;
    constexpr std::uint64_t pedestrian_caller_entry = 0x9d9000U;
    auto callee = shared_guard_projection_callee_fixture(callee_entry);
    auto vehicle_caller = guarded_shared_callee_caller_fixture(
        "guarded_vehicle_caller", vehicle_caller_entry, callee_entry, 1U);
    auto pedestrian_caller = guarded_shared_callee_caller_fixture(
        "guarded_pedestrian_caller", pedestrian_caller_entry, callee_entry, 2U);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    callee.calling_convention_profile = **profile_result;
    vehicle_caller.calling_convention_profile = **profile_result;
    pedestrian_caller.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    // The caller-context lookup must read its possible-target facts through the same checked page-backed contract.
    auto spill_options = recode::services::class_recovery::SemanticQueryIndexSpillOptions{};
    spill_options.maximum_resident_bytes = 0U;
    spill_options.page_back_points_to_facts = true;
    spill_options.page_size_bytes = 16U;
    spill_options.maximum_page_cache_bytes = 16U;
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service(spill_options);
    const auto callee_graph_result = global_dfg->build_function(callee);
    ASSERT_TRUE(callee_graph_result) << callee_graph_result.error().message;
    const auto vehicle_graph_result = global_dfg->build_function(vehicle_caller);
    ASSERT_TRUE(vehicle_graph_result) << vehicle_graph_result.error().message;
    const auto pedestrian_graph_result = global_dfg->build_function(pedestrian_caller);
    ASSERT_TRUE(pedestrian_graph_result) << pedestrian_graph_result.error().message;
    ASSERT_EQ((*vehicle_graph_result)->call_boundaries.size(), 1U);
    ASSERT_EQ((*pedestrian_graph_result)->call_boundaries.size(), 1U);
    ASSERT_TRUE(global_dfg->update_call_targets(
        (*vehicle_graph_result)->call_boundaries.front().id, {callee.function.key}, false));
    ASSERT_TRUE(global_dfg->update_call_targets(
        (*pedestrian_graph_result)->call_boundaries.front().id, {callee.function.key}, false));

    const auto callee_field_access = std::ranges::find_if(
        (*callee_graph_result)->memory_accesses, [](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == 0x10 && access.size_bytes == 4U;
        });
    ASSERT_NE(callee_field_access, (*callee_graph_result)->memory_accesses.end());
    const auto model_result = semantic_service->build(*global_dfg, "distinct-caller-guards-shared-callee-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_FALSE(model.points_to_facts.empty());
    ASSERT_TRUE(model.points_to_facts.is_paged_backed());
    ASSERT_FALSE(model.fields.empty());
    ASSERT_TRUE(model.fields.row_segment().is_paged_backed());
    const auto callee_function = std::ranges::find_if(model.functions, [&](const auto& function) {
        return function.function == callee.function.key;
    });
    ASSERT_NE(callee_function, model.functions.end());
    const auto callee_function_index = static_cast<std::uint32_t>(callee_function - model.functions.begin());
    const auto callee_access_occurrence_row = std::ranges::find_if(
        model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.function_index == callee_function_index &&
                   occurrence.kind == SemanticNodeKind::operation &&
                   occurrence.local_id == callee_field_access->operation;
        });
    ASSERT_NE(callee_access_occurrence_row, model.occurrences.end());
    const auto callee_access_occurrence = static_cast<std::uint32_t>(
        callee_access_occurrence_row - model.occurrences.begin());
    const auto stable_callee_access = stable_node_reference(model, callee_access_occurrence);
    ASSERT_TRUE(stable_callee_access) << stable_callee_access.error().message;
    const auto views_result = semantic_service->find_node_views(model, *stable_callee_access);
    ASSERT_TRUE(views_result) << views_result.error().message;

    const auto shared_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == callee_access_occurrence && !field.is_write &&
               field.byte_offset == 0x10 && field.access_width_bytes == 4U;
    });
    ASSERT_NE(shared_field, model.fields.end());
    const auto shared_field_index = static_cast<std::uint32_t>(shared_field - model.fields.begin());
    EXPECT_EQ(shared_field->guard, "true")
        << "Caller-specific tag evidence must not overwrite X's unconditional local field observation.";
    ASSERT_LT(shared_field->context_id, model.contexts.size());
    const auto& shared_field_context = model.contexts[shared_field->context_id];
    ASSERT_EQ(shared_field_context.function_index, callee_function_index);
    EXPECT_EQ(shared_field_context.predicate, "true");
    EXPECT_TRUE(std::ranges::all_of(shared_field_context.guard_alternatives,
        [](const SemanticGuardAlternative& alternative) { return alternative.predicates.empty(); }))
        << "X's local context is a true path; invocation guards belong to separate caller contexts.";

    const auto vehicle_function = std::ranges::find_if(model.functions, [&](const auto& function) {
        return function.function == vehicle_caller.function.key;
    });
    const auto pedestrian_function = std::ranges::find_if(model.functions, [&](const auto& function) {
        return function.function == pedestrian_caller.function.key;
    });
    ASSERT_NE(vehicle_function, model.functions.end());
    ASSERT_NE(pedestrian_function, model.functions.end());
    const auto vehicle_function_index = static_cast<std::uint32_t>(vehicle_function - model.functions.begin());
    const auto pedestrian_function_index = static_cast<std::uint32_t>(pedestrian_function - model.functions.begin());
    const auto expected_guard_value = [&](std::uint32_t function_index) -> std::optional<std::uint32_t> {
        if (function_index == vehicle_function_index)
            return 1U;
        if (function_index == pedestrian_function_index)
            return 2U;
        return std::nullopt;
    };
    const auto caller_graph_for = [&](std::uint32_t function_index) -> const GlobalDfgLocalGraph* {
        if (function_index == vehicle_function_index)
            return &**vehicle_graph_result;
        if (function_index == pedestrian_function_index)
            return &**pedestrian_graph_result;
        return nullptr;
    };

    std::set<std::uint32_t> route_contexts;
    std::set<std::uint32_t> route_call_sites;
    std::set<std::uint32_t> caller_object_roots;
    std::set<std::uint32_t> caller_object_groups;
    std::map<std::uint32_t, std::uint32_t> route_context_by_guard_value;
    std::string route_rows;
    std::size_t exact_route_view_count{};
    for (const auto& view : *views_result) {
        if (!view.invocation_route)
            continue;
        const auto& route = *view.invocation_route;
        if (!route.exact_complete || route.call_binding_relation_indexes.size() != 1U ||
            route.context_ids.size() != 1U)
            continue;
        ++exact_route_view_count;
        const auto relation_index = route.call_binding_relation_indexes.front();
        ASSERT_LT(relation_index, model.relations.size());
        const auto& binding = model.relations[relation_index];
        ASSERT_EQ(binding.kind, SemanticRelationKind::call_argument);
        ASSERT_TRUE(binding.boundary_occurrence);
        ASSERT_LT(*binding.boundary_occurrence, model.occurrences.size());
        ASSERT_LT(binding.source_occurrence, model.occurrences.size());
        ASSERT_LT(binding.destination_occurrence, model.occurrences.size());
        EXPECT_EQ(model.occurrences[binding.destination_occurrence].function_index, callee_function_index);
        EXPECT_TRUE(binding.source_bits);
        EXPECT_TRUE(binding.destination_bits);
        if (binding.source_bits && binding.destination_bits)
            EXPECT_EQ(*binding.source_bits, *binding.destination_bits)
                << "The imported caller context must follow the complete receiver value into X's formal.";

        const auto context_id = route.context_ids.front();
        ASSERT_LT(context_id, model.contexts.size());
        route_contexts.insert(context_id);
        route_call_sites.insert(*binding.boundary_occurrence);
        EXPECT_TRUE(std::ranges::contains(view.field_indexes, shared_field_index))
            << "Both invocation alternatives must expose the same static +0x10 field observation in X.";
        EXPECT_TRUE(std::ranges::contains(view.contexts, context_id));

        const auto& caller_context = model.contexts[context_id];
        const auto caller_function_index = model.occurrences[*binding.boundary_occurrence].function_index;
        ASSERT_EQ(caller_context.function_index, caller_function_index);
        ASSERT_NE(caller_function_index, callee_function_index)
            << "The typed caller predicate must retain its caller function scope.";
        const auto expected_value = expected_guard_value(caller_function_index);
        ASSERT_TRUE(expected_value) << "Every view must resolve to one of the two fixture callers.";
        std::ostringstream caller_guard_diagnostic;
        for (std::size_t alternative_index = 0U;
             alternative_index < caller_context.guard_alternatives.size(); ++alternative_index) {
            const auto& alternative = caller_context.guard_alternatives[alternative_index];
            caller_guard_diagnostic << " alternative[" << alternative_index << "] complete="
                                    << alternative.complete << " predicates=" << alternative.predicates.size();
            for (const auto& predicate : alternative.predicates)
                caller_guard_diagnostic << " {left=" << predicate.left_occurrence << ",right="
                                        << predicate.right_occurrence.value_or(
                                               std::numeric_limits<std::uint32_t>::max())
                                        << ",operator=" << std::to_underlying(predicate.predicate) << '}';
        }
        ASSERT_EQ(caller_context.guard_alternatives.size(), 1U) << caller_guard_diagnostic.str();
        const auto& guard_alternative = caller_context.guard_alternatives.front();
        EXPECT_TRUE(guard_alternative.complete);
        ASSERT_EQ(guard_alternative.predicates.size(), 1U);
        const auto& guard_predicate = guard_alternative.predicates.front();
        EXPECT_EQ(guard_predicate.predicate, GlobalDfgPredicateOperator::equal);
        ASSERT_TRUE(guard_predicate.right_occurrence);
        ASSERT_LT(*guard_predicate.right_occurrence, model.occurrences.size());

        const auto caller_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
            return !field.is_write && field.byte_offset == 0x08 && field.access_width_bytes == 4U &&
                   field.content_occurrence == guard_predicate.left_occurrence &&
                   field.operation_occurrence < model.occurrences.size() &&
                   model.occurrences[field.operation_occurrence].function_index == caller_function_index;
        });
        ASSERT_NE(caller_field, model.fields.end())
            << "The caller predicate's left operand must resolve to that caller's +0x08 LOAD.";
        ASSERT_LT(caller_field->owner_group, model.object_groups.size());
        EXPECT_TRUE(std::ranges::contains(model.object_groups[caller_field->owner_group].root_occurrences,
                                          binding.source_occurrence))
            << "The exact value passed to X must be a root of the object whose +0x08 field was guarded.";
        const auto caller_field_view = std::ranges::find_if(
            model.fields, [&](const SemanticFieldObservation& field) {
                return field.owner_group == caller_field->owner_group && field.byte_offset == 0x10 &&
                       field.projection_source_field == shared_field_index &&
                       field.projection_call_occurrence == *binding.boundary_occurrence;
            });
        ASSERT_NE(caller_field_view, model.fields.end())
            << "Each caller needs its own projected +0x10 field view from X's shared observation.";
        EXPECT_NE(caller_field_view->guard.find(std::format("const:{}:4", *expected_value)), std::string::npos)
            << "The caller-relative field view must retain this callsite's own discriminator value.";
        ASSERT_LT(caller_field_view->context_id, model.contexts.size());
        EXPECT_EQ(model.contexts[caller_field_view->context_id].function_index,
                  std::numeric_limits<std::uint32_t>::max())
            << "A caller-relative view owns a function-neutral composition, not one function's SSA namespace.";
        EXPECT_TRUE(context_contains_conjunctive_child(model, caller_field_view->context_id, binding.context_id))
            << "The composition must retain this exact caller invocation context.";
        EXPECT_TRUE(context_contains_conjunctive_child(
            model, caller_field_view->context_id, model.fields[shared_field_index].context_id))
            << "The composition must also retain the shared callee field's local context.";
        caller_object_roots.insert(binding.source_occurrence);
        caller_object_groups.insert(caller_field->owner_group);

        const auto* caller_graph = caller_graph_for(caller_function_index);
        ASSERT_NE(caller_graph, nullptr);
        const auto& constant_occurrence = model.occurrences[*guard_predicate.right_occurrence];
        const auto constant = std::ranges::find(caller_graph->values, constant_occurrence.local_id,
                                                &GlobalDfgValue::id);
        ASSERT_NE(constant, caller_graph->values.end());
        ASSERT_TRUE(constant->constant_value);
        ASSERT_EQ(*constant->constant_value, *expected_value);
        route_context_by_guard_value.emplace(*expected_value, context_id);
        route_rows += std::format(
            "| `{}` | `p->type == {}` in caller context `C{}` | argument relation `R{}` maps the exact object root "
            "into X | one shared X `+0x10` field observation |\n",
            model.functions[caller_function_index].function.entity.value(), *expected_value, context_id,
            relation_index);
    }
    EXPECT_EQ(exact_route_view_count, 2U)
        << "The shared callee should yield one exact node view per independently guarded caller callsite.";
    EXPECT_EQ(route_contexts.size(), 2U)
        << "Caller guards remain alternative invocation contexts instead of becoming one conjunction.";
    EXPECT_EQ(route_call_sites.size(), 2U);
    EXPECT_EQ(caller_object_roots.size(), 2U);
    EXPECT_EQ(caller_object_groups.size(), 2U)
        << "Independent caller objects must remain different groups even though both enter X's shared formal.";
    ASSERT_TRUE(route_context_by_guard_value.contains(1U));
    ASSERT_TRUE(route_context_by_guard_value.contains(2U));

    // The diagram visualizes the exact call-binding alternatives and leaves X's local field unguarded.
    std::string invocation_report{
        "## Caller guard alternatives at the shared callee\n\n"
        "`find_node_views` returns separate exact routes from the two caller objects into X's RCX formal. Each edge "
        "carries a typed caller-local predicate and the exact call-argument binding. X has one static, locally "
        "unconditional `+0x10` field observation; its source row and function scope are not rewritten by either "
        "caller guard.\n\n"
        "```mermaid\n"
        "flowchart LR\n"
        "  vehicle[\"Y: p.type equals 1\"] -->|call context C"};
    invocation_report += std::to_string(route_context_by_guard_value.at(1U));
    invocation_report += "| formal[\"X: RCX object parameter\"]\n  pedestrian[\"Z: p.type equals 2\"] -->|call context C";
    invocation_report += std::to_string(route_context_by_guard_value.at(2U));
    invocation_report += "| formal\n  formal --> field[\"X: one LOAD at +0x10\"]\n```\n\n";
    invocation_report += "| Caller | Typed guard kept in caller scope | Exact binding into X | Shared field view |\n"
                         "|---|---|---|---|\n" + route_rows;

    const std::vector<SemanticReportFunction> report_functions{
        {callee, *callee_graph_result,
         "unsigned int shared_guard_projection_callee(Record *p) { return p->payload; }"},
        {vehicle_caller, *vehicle_graph_result,
        "void guarded_vehicle_caller(Record *p) {\n"
         "    if (p->type == 1) (void)shared_guard_projection_callee(p);\n"
         "}"},
        {pedestrian_caller, *pedestrian_graph_result,
         "void guarded_pedestrian_caller(Record *p) {\n"
         "    if (p->type == 2) (void)shared_guard_projection_callee(p);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "InterproceduralCallerGuardsRemainAlternativeAtSharedCallee",
        "Two functions call one shared callee with the same object argument under distinct type-field guards. "
        "The caller guards must remain separate route contexts attached to the callee's shared +0x10 field view.",
        report_functions, model,
        {"The vehicle and pedestrian callers reach the same static callee field through separate exact call routes.",
         "Each route's typed guard predicate points to the caller's +0x08 field and the exact object argument root.",
         "The shared callee field remains locally unconditional; caller predicates retain their original scopes."},
        {"The two caller objects remain separate object groups despite entering one shared callee body."},
        {"Do not conjoin `p->type == 1` with `p->type == 2` or assign either caller predicate to X's local CFG."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true, invocation_report);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.find_node_views" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.invocation_route_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 2;
               });
    })) << "The query span must report both bounded caller invocation routes.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.field_projection" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.projected_caller_guarded_field_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) >= 2;
               });
    })) << "The projection span must count caller guards retained outside shared local field rows.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Projected caller guard contexts onto invocation-specific field views" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "caller_guarded_field_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) >= 2;
               });
    })) << "The lifecycle log reports route preservation as one bounded aggregate.";
}

/// Imports caller discriminator guards through affine element receivers into one shared callee field view.
/// The two callers use different indices and tag constants; each projected field must preserve its own exact index,
/// call context, and caller-scoped guard instead of treating equal element stride as shared object identity.
TEST(ClassRecoveryRegularTypeGraph, ProjectsIndexedCallerGuardOntoExactSharedElement) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t callee_entry = 0x9da000U;
    constexpr std::uint64_t vehicle_caller_entry = 0x9db000U;
    constexpr std::uint64_t pedestrian_caller_entry = 0x9dc000U;
    auto callee = shared_guard_projection_callee_fixture(callee_entry);
    auto vehicle_caller = guarded_array_element_caller_fixture(
        "guarded_vehicle_array_element", vehicle_caller_entry, callee_entry, 1U);
    auto pedestrian_caller = guarded_array_element_caller_fixture(
        "guarded_pedestrian_array_element", pedestrian_caller_entry, callee_entry, 2U);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    callee.calling_convention_profile = **profile_result;
    vehicle_caller.calling_convention_profile = **profile_result;
    pedestrian_caller.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto callee_graph_result = global_dfg->build_function(callee);
    ASSERT_TRUE(callee_graph_result) << callee_graph_result.error().message;
    const auto vehicle_graph_result = global_dfg->build_function(vehicle_caller);
    ASSERT_TRUE(vehicle_graph_result) << vehicle_graph_result.error().message;
    const auto pedestrian_graph_result = global_dfg->build_function(pedestrian_caller);
    ASSERT_TRUE(pedestrian_graph_result) << pedestrian_graph_result.error().message;
    ASSERT_EQ((*vehicle_graph_result)->call_boundaries.size(), 1U);
    ASSERT_EQ((*pedestrian_graph_result)->call_boundaries.size(), 1U);
    ASSERT_TRUE(global_dfg->update_call_targets(
        (*vehicle_graph_result)->call_boundaries.front().id, {callee.function.key}, false));
    ASSERT_TRUE(global_dfg->update_call_targets(
        (*pedestrian_graph_result)->call_boundaries.front().id, {callee.function.key}, false));

    const auto callee_field_access = std::ranges::find_if(
        (*callee_graph_result)->memory_accesses, [](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == 0x10 && access.size_bytes == 4U;
        });
    ASSERT_NE(callee_field_access, (*callee_graph_result)->memory_accesses.end());
    const auto model_result = semantic_service->build(*global_dfg, "indexed-caller-guards-shared-callee-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto callee_function = std::ranges::find_if(model.functions, [&](const auto& function) {
        return function.function == callee.function.key;
    });
    const auto vehicle_function = std::ranges::find_if(model.functions, [&](const auto& function) {
        return function.function == vehicle_caller.function.key;
    });
    const auto pedestrian_function = std::ranges::find_if(model.functions, [&](const auto& function) {
        return function.function == pedestrian_caller.function.key;
    });
    ASSERT_NE(callee_function, model.functions.end());
    ASSERT_NE(vehicle_function, model.functions.end());
    ASSERT_NE(pedestrian_function, model.functions.end());
    const auto callee_function_index = static_cast<std::uint32_t>(callee_function - model.functions.begin());
    const auto vehicle_function_index = static_cast<std::uint32_t>(vehicle_function - model.functions.begin());
    const auto pedestrian_function_index = static_cast<std::uint32_t>(pedestrian_function - model.functions.begin());
    const auto callee_access_occurrence_row = std::ranges::find_if(
        model.occurrences, [&](const SemanticOccurrence& occurrence) {
            return occurrence.function_index == callee_function_index &&
                   occurrence.kind == SemanticNodeKind::operation &&
                   occurrence.local_id == callee_field_access->operation;
        });
    ASSERT_NE(callee_access_occurrence_row, model.occurrences.end());
    const auto callee_access_occurrence = static_cast<std::uint32_t>(
        callee_access_occurrence_row - model.occurrences.begin());
    const auto stable_callee_access = stable_node_reference(model, callee_access_occurrence);
    ASSERT_TRUE(stable_callee_access) << stable_callee_access.error().message;
    const auto views_result = semantic_service->find_node_views(model, *stable_callee_access);
    ASSERT_TRUE(views_result) << views_result.error().message;

    const auto source_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == callee_access_occurrence && !field.is_write &&
               field.byte_offset == 0x10 && field.access_width_bytes == 4U && !field.projection_source_field;
    });
    ASSERT_NE(source_field, model.fields.end());
    const auto source_field_index = static_cast<std::uint32_t>(source_field - model.fields.begin());
    EXPECT_EQ(source_field->guard, "true")
        << "Invocation guards remain separate from the callee's unconditional local field evidence.";

    std::set<std::uint32_t> route_functions;
    std::set<std::uint32_t> route_contexts;
    std::set<std::uint64_t> projected_indexes;
    std::size_t invocation_route_count{};
    for (const auto& view : *views_result) {
        if (!view.invocation_route)
            continue;
        ++invocation_route_count;
        const auto& route = *view.invocation_route;
        ASSERT_EQ(route.call_binding_relation_indexes.size(), 1U);
        ASSERT_EQ(route.context_ids.size(), 1U);
        const auto binding_index = route.call_binding_relation_indexes.front();
        ASSERT_LT(binding_index, model.relations.size());
        const auto& binding = model.relations[binding_index];
        ASSERT_EQ(binding.kind, SemanticRelationKind::call_argument);
        ASSERT_TRUE(binding.boundary_occurrence);
        ASSERT_LT(binding.source_occurrence, model.occurrences.size());
        EXPECT_EQ(model.occurrences[binding.destination_occurrence].function_index, callee_function_index);
        std::ostringstream route_diagnostic;
        route_diagnostic << "reason=" << route.incomplete_reason << " local_edges="
                         << route.local_value_relation_indexes.size();
        auto untraversed_local_source = binding.source_occurrence;
        for (auto relation_index = route.local_value_relation_indexes.rbegin();
             relation_index != route.local_value_relation_indexes.rend(); ++relation_index) {
            ASSERT_LT(*relation_index, model.relations.size());
            const auto relation = model.relations.view(*relation_index);
            route_diagnostic << " path(" << *relation_index << ",kind="
                             << static_cast<unsigned>(std::to_underlying(relation.kind)) << ",transform="
                             << static_cast<unsigned>(std::to_underlying(relation.transformation)) << ')';
            if (relation.destination_occurrence == untraversed_local_source)
                untraversed_local_source = relation.source_occurrence;
        }
        route_diagnostic << " stopped_at=" << untraversed_local_source << " incoming=";
        if (untraversed_local_source < model.occurrences.size()) {
            const auto& stopped = model.occurrences[untraversed_local_source];
            route_diagnostic << "stop_fn=" << stopped.function_index << ":stop_local=" << stopped.local_id << ';';
            for (std::uint32_t group_index = 0U; group_index < model.object_groups.size(); ++group_index) {
                const auto group = model.object_groups.view(group_index);
                if (std::ranges::find(group.root_occurrences, untraversed_local_source) !=
                    group.root_occurrences.end())
                    route_diagnostic << "root_group=" << group_index << ';';
            }
        }
        for (const auto& candidate : model.relations.views())
            if (candidate.destination_occurrence == untraversed_local_source)
                route_diagnostic << static_cast<unsigned>(std::to_underlying(candidate.kind)) << '/'
                                 << static_cast<unsigned>(std::to_underlying(candidate.transformation)) << "<-"
                                 << candidate.source_occurrence << ',';
        ASSERT_TRUE(route.exact_complete) << route_diagnostic.str();
        ASSERT_EQ(route.local_value_relation_indexes.size(), 1U)
            << "The route traverses the exact COPY from the indexed element object into the ABI argument register.";
        const auto local_copy = model.relations.view(route.local_value_relation_indexes.front());
        EXPECT_EQ(local_copy.kind, SemanticRelationKind::exact_bits);
        EXPECT_EQ(local_copy.transformation, SemanticTransformationKind::exact_identity);
        ASSERT_TRUE(local_copy.source_bits);
        ASSERT_TRUE(local_copy.destination_bits);
        EXPECT_EQ(*local_copy.source_bits, *local_copy.destination_bits);
        EXPECT_EQ(local_copy.destination_occurrence, binding.source_occurrence);
        EXPECT_EQ(route.strength, SemanticEvidenceStrength::may)
            << "A complete argument map preserves the call's may certainty instead of upgrading it to must.";

        const auto context_id = route.context_ids.front();
        ASSERT_LT(context_id, model.contexts.size());
        route_contexts.insert(context_id);
        const auto caller_index = model.occurrences[*binding.boundary_occurrence].function_index;
        route_functions.insert(caller_index);
        ASSERT_TRUE(caller_index == vehicle_function_index || caller_index == pedestrian_function_index);
        const auto expected_tag = caller_index == vehicle_function_index ? 1U : 2U;
        const auto& caller_context = model.contexts[context_id];
        EXPECT_EQ(caller_context.function_index, caller_index);
        ASSERT_EQ(caller_context.guard_alternatives.size(), 1U);
        const auto& alternative = caller_context.guard_alternatives.front();
        ASSERT_TRUE(alternative.complete);
        ASSERT_EQ(alternative.predicates.size(), 1U);
        ASSERT_TRUE(alternative.predicates.front().left_occurrence < model.occurrences.size());
        ASSERT_TRUE(alternative.predicates.front().right_occurrence);
        const auto guarded_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
            return !field.is_write && field.content_occurrence ==
                       alternative.predicates.front().left_occurrence &&
                   field.operation_occurrence < model.occurrences.size() &&
                   model.occurrences[field.operation_occurrence].function_index == caller_index;
        });
        ASSERT_NE(guarded_field, model.fields.end())
            << "The caller context must guard a real field load from the exact computed element object.";
        ASSERT_LT(guarded_field->owner_group, model.object_groups.size());
        ASSERT_EQ(guarded_field->address_terms.size(), 1U);
        EXPECT_EQ(guarded_field->address_terms.front().stride_bytes, 0x20);
        const auto constant_occurrence = *alternative.predicates.front().right_occurrence;
        ASSERT_LT(constant_occurrence, model.occurrences.size());
        const auto& constant_identity = model.occurrences[constant_occurrence];
        const auto caller_graph = caller_index == vehicle_function_index
            ? *vehicle_graph_result
            : *pedestrian_graph_result;
        const auto constant_value = std::ranges::find(caller_graph->values, constant_identity.local_id,
                                                       &GlobalDfgValue::id);
        ASSERT_NE(constant_value, caller_graph->values.end());
        ASSERT_TRUE(constant_value->constant_value);
        EXPECT_EQ(*constant_value->constant_value, expected_tag)
            << "The route keeps its caller's exact discriminator constant.";

        const auto index_entry = std::ranges::find_if(caller_graph->values, [](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
                   *value.storage == storage("register", 0x10U, 4U);
        });
        ASSERT_NE(index_entry, caller_graph->values.end());
        const auto element_pointer_occurrence = model.occurrences[local_copy.source_occurrence];
        ASSERT_EQ(element_pointer_occurrence.function_index, caller_index);
        const auto element_pointer = std::ranges::find(caller_graph->values, element_pointer_occurrence.local_id,
                                                       &GlobalDfgValue::id);
        ASSERT_NE(element_pointer, caller_graph->values.end());
        const auto element_pointer_definition = std::ranges::find_if(
            caller_graph->operations, [&](const GlobalDfgOperation& operation) {
                return operation.output == element_pointer->id;
            });
        ASSERT_NE(element_pointer_definition, caller_graph->operations.end());
        EXPECT_EQ(element_pointer_definition->low_pcode.opcode, PcodeOpcode::ptradd);
        ASSERT_EQ(element_pointer_definition->inputs.size(), 3U);
        const auto base_root = std::ranges::find_if(
            model.object_groups[guarded_field->owner_group].root_occurrences,
            [&](std::uint32_t root_occurrence) {
                return root_occurrence < model.occurrences.size() &&
                       model.occurrences[root_occurrence].function_index == caller_index;
            });
        ASSERT_NE(base_root, model.object_groups[guarded_field->owner_group].root_occurrences.end());
        const auto base_root_value = std::ranges::find(
            caller_graph->values, model.occurrences[*base_root].local_id, &GlobalDfgValue::id);
        ASSERT_NE(base_root_value, caller_graph->values.end());
        ASSERT_TRUE(base_root_value->storage);
        EXPECT_EQ(*base_root_value->storage, storage("register", 0x08U, 8U));
        EXPECT_EQ(element_pointer_definition->inputs[0], base_root_value->id)
            << "The guarded field's object root is the same array base used by the computed call receiver.";
        const auto computed_index = std::ranges::find(caller_graph->values, element_pointer_definition->inputs[1],
                                                      &GlobalDfgValue::id);
        ASSERT_NE(computed_index, caller_graph->values.end());
        ASSERT_TRUE(computed_index->defining_operation);
        const auto computed_index_operation = std::ranges::find(
            caller_graph->operations, *computed_index->defining_operation, &GlobalDfgOperation::id);
        ASSERT_NE(computed_index_operation, caller_graph->operations.end());
        ASSERT_EQ(computed_index_operation->low_pcode.opcode, PcodeOpcode::int_add);
        ASSERT_EQ(computed_index_operation->inputs.size(), 2U);
        const auto widened_index = std::ranges::find(caller_graph->values, computed_index_operation->inputs[0],
                                                     &GlobalDfgValue::id);
        ASSERT_NE(widened_index, caller_graph->values.end());
        ASSERT_TRUE(widened_index->defining_operation);
        const auto widen_operation = std::ranges::find(
            caller_graph->operations, *widened_index->defining_operation, &GlobalDfgOperation::id);
        ASSERT_NE(widen_operation, caller_graph->operations.end());
        ASSERT_EQ(widen_operation->low_pcode.opcode, PcodeOpcode::int_zext);
        ASSERT_EQ(widen_operation->inputs.size(), 1U);
        EXPECT_EQ(widen_operation->inputs.front(), index_entry->id)
            << "The index addition widens before adding one, so the affine coordinate cannot wrap at 32 bits.";
        const auto index_increment = std::ranges::find(caller_graph->values, computed_index_operation->inputs[1],
                                                       &GlobalDfgValue::id);
        ASSERT_NE(index_increment, caller_graph->values.end());
        ASSERT_TRUE(index_increment->constant_value);
        EXPECT_EQ(*index_increment->constant_value, 1U);
        const auto stride_value = std::ranges::find(caller_graph->values, element_pointer_definition->inputs[2],
                                                    &GlobalDfgValue::id);
        ASSERT_NE(stride_value, caller_graph->values.end());
        ASSERT_TRUE(stride_value->constant_value);
        EXPECT_EQ(*stride_value->constant_value, 0x20U);
        const auto index_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& item) {
            return item.function_index == caller_index && item.kind == SemanticNodeKind::value &&
                   item.local_id == index_entry->id;
        });
        ASSERT_NE(index_occurrence, model.occurrences.end());
        const auto index_occurrence_id = static_cast<std::uint32_t>(index_occurrence - model.occurrences.begin());
        projected_indexes.insert(index_occurrence_id);
        const auto projected_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
            return field.projection_source_field == std::optional<std::uint32_t>{source_field_index} &&
                   field.projection_call_occurrence == binding.boundary_occurrence &&
                   field.owner_group < model.object_groups.size() &&
                   field.operation_occurrence < model.occurrences.size() &&
                   model.occurrences[field.operation_occurrence].function_index == callee_function_index;
        });
        ASSERT_NE(projected_field, model.fields.end())
            << "The callee field must project through the exact element receiver callsite.";
        EXPECT_EQ(projected_field->owner_group, guarded_field->owner_group)
            << "The projected helper field and guarded tag access belong to the same indexed caller object view.";
        EXPECT_EQ(projected_field->byte_offset, 0x30)
            << "The exact widened `index + 1` contributes one 0x20-byte element before the callee's +0x10 field.";
        ASSERT_EQ(projected_field->address_terms.size(), 1U);
        EXPECT_EQ(projected_field->address_terms.front().index_occurrence, index_occurrence_id);
        EXPECT_EQ(projected_field->address_terms.front().stride_bytes, 0x20);
        EXPECT_EQ(guarded_field->byte_offset, 0x28)
            << "The caller's +0x08 discriminator load includes the same nonwrapping index increment.";
        EXPECT_EQ(guarded_field->address_terms.front().index_occurrence, index_occurrence_id)
            << "The discriminator guard and helper field share the caller's exact dynamic element index.";
    }
    EXPECT_EQ(route_functions.size(), 2U);
    EXPECT_EQ(invocation_route_count, 2U)
        << "The static callee LOAD must have exactly two caller-specific affine receiver routes.";
    EXPECT_EQ(route_contexts.size(), 2U)
        << "Caller predicates remain separate even though both calls enter the same static callee field.";
    EXPECT_EQ(projected_indexes.size(), 2U)
        << "Equal stride never merges distinct caller-local dynamic element indexes.";
    EXPECT_TRUE(std::ranges::all_of(*views_result, [&](const SemanticNodeViews& view) {
        if (!view.invocation_route)
            return true;
        const auto& route = *view.invocation_route;
        if (route.call_binding_relation_indexes.size() != 1U || route.local_value_relation_indexes.size() != 1U)
            return false;
        const auto binding = model.relations.view(route.call_binding_relation_indexes.front());
        const auto local_copy = model.relations.view(route.local_value_relation_indexes.front());
        return binding.kind == SemanticRelationKind::call_argument &&
               local_copy.kind == SemanticRelationKind::exact_bits &&
               model.occurrences[local_copy.source_occurrence].function_index ==
                   model.occurrences[local_copy.destination_occurrence].function_index &&
               model.occurrences[binding.destination_occurrence].function_index == callee_function_index;
    })) << "The call boundary stays explicit; only the caller-local COPY has exact bit identity, with no cross-function ExactBits or SameObject claim.";

    const auto vehicle_index_value = std::ranges::find_if((*vehicle_graph_result)->values,
        [](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
                   *value.storage == storage("register", 0x10U, 4U);
        });
    const auto pedestrian_index_value = std::ranges::find_if((*pedestrian_graph_result)->values,
        [](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
                   *value.storage == storage("register", 0x10U, 4U);
        });
    ASSERT_NE(vehicle_index_value, (*vehicle_graph_result)->values.end());
    ASSERT_NE(pedestrian_index_value, (*pedestrian_graph_result)->values.end());
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        GlobalDfgSliceOrigin{vehicle_caller.function.key, vehicle_index_value->id, false,
                             (*vehicle_graph_result)->graph_version},
        GlobalDfgSliceOrigin{pedestrian_caller.function.key, pedestrian_index_value->id, false,
                             (*pedestrian_graph_result)->graph_version},
    };
    const std::vector<SemanticReportFunction> report_functions{
        {callee, *callee_graph_result,
         "unsigned int shared_guard_projection_callee(Element *p) { return p->payload; }"},
        {vehicle_caller, *vehicle_graph_result,
         "void guarded_vehicle_array_element(Element *items, unsigned int i) {\n"
         "    if (items[(uint64_t)i + 1].type == 1) "
         "(void)shared_guard_projection_callee(&items[(uint64_t)i + 1]);\n"
         "}"},
        {pedestrian_caller, *pedestrian_graph_result,
         "void guarded_pedestrian_array_element(Element *items, unsigned int j) {\n"
         "    if (items[(uint64_t)j + 1].type == 2) "
         "(void)shared_guard_projection_callee(&items[(uint64_t)j + 1]);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "IndexedCallerGuardsProjectToExactSharedElement",
        "Two independent callers widen an index, add one without bit-vector wrap, guard that affine array element's "
        "discriminator, then pass that exact computed element "
        "pointer to one shared callee. The caller guards and dynamic indexes must remain scoped to their own exact "
        "invocation and project onto the callee field without being rewritten as local predicates.",
        report_functions, model,
        {"Each invocation route carries its caller's typed discriminator constant and a full-width element pointer.",
         "The callee's +0x10 field projects to the caller's `(index + 1) * 0x20 + 0x10` coordinate after proving the "
         "32-to-64-bit widening is nonwrapping.",
         "The two caller guards, index occurrences, and object groups remain separate."},
        {"The fixture does not establish array bounds or a nominal C++ inheritance relationship."},
        {"Equal element strides do not merge the two caller object groups. The local PTRADD stays a computed "
         "address dependency; any exact pointer transport is represented by its own call argument and local COPY "
         "relations, not inferred from matching array layout."},
        {}, traversal_origins,
        {"Forward traversals start at each caller's index and show the affine receiver, discriminator guard, matched "
         "call boundary, and projected callee field."});

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.find_node_views" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.invocation_route_count" &&
                          std::get_if<std::int64_t>(&attribute.value) &&
                          *std::get_if<std::int64_t>(&attribute.value) == 2;
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.find_node_views" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.invocation_route_computed_object_root_stop_count" &&
                          std::get_if<std::int64_t>(&attribute.value) &&
                          *std::get_if<std::int64_t>(&attribute.value) >= 2;
               });
    })) << "The query span records when a route ends at a field-grounded computed object root.";
}

/// Projects one field through A -> B -> C -> A and verifies both the two-hop caller view and recursive termination.
/// Each function reads its own marker and forwards the same RCX receiver. The closed call cycle places all functions
/// in one recursive component; an original row may cross an internal edge, while a projected row must not circulate
/// for another turn. The paired report shows the original access and each callsite-qualified view.
TEST(ClassRecoveryRegularTypeGraph, PropagatesGuardedFieldConstraintsThroughASharedCalleeByCallsite) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t callee_entry = 0x9e7000U;
    constexpr std::uint64_t floating_caller_entry = 0x9e8000U;
    constexpr std::uint64_t integer_caller_entry = 0x9e9000U;
    constexpr std::uint32_t floating_tag = 1U;
    constexpr std::uint32_t integer_tag = 2U;
    auto callee = shared_guard_projection_callee_fixture(callee_entry);
    auto floating_caller = guarded_field_slot_caller_fixture(
        "guarded_float_field_writer", floating_caller_entry, callee_entry, floating_tag, true);
    auto integer_caller = guarded_field_slot_caller_fixture(
        "guarded_integer_field_writer", integer_caller_entry, callee_entry, integer_tag, false);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    callee.calling_convention_profile = **profile_result;
    floating_caller.calling_convention_profile = **profile_result;
    integer_caller.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto callee_graph = global_dfg->build_function(callee);
    ASSERT_TRUE(callee_graph) << callee_graph.error().message;
    const auto floating_graph = global_dfg->build_function(floating_caller);
    ASSERT_TRUE(floating_graph) << floating_graph.error().message;
    const auto integer_graph = global_dfg->build_function(integer_caller);
    ASSERT_TRUE(integer_graph) << integer_graph.error().message;
    ASSERT_EQ((*floating_graph)->call_boundaries.size(), 1U);
    ASSERT_EQ((*integer_graph)->call_boundaries.size(), 1U);
    ASSERT_TRUE(global_dfg->update_call_targets(
        (*floating_graph)->call_boundaries.front().id, {callee.function.key}, false));
    ASSERT_TRUE(global_dfg->update_call_targets(
        (*integer_graph)->call_boundaries.front().id, {callee.function.key}, false));
    const auto model_result = semantic_service->build(*global_dfg, "guarded-shared-callee-field-slots-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto function_index = [&](const GlobalDfgFunctionInput& input) -> std::optional<std::uint32_t> {
        const auto function = std::ranges::find_if(model.functions, [&](const auto& candidate) {
            return candidate.function == input.function.key;
        });
        if (function == model.functions.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(function - model.functions.begin());
    };
    const auto operation_occurrence = [&](std::uint32_t owner, const GlobalDfgLocalGraph& graph,
                                          PcodeOpcode opcode) -> std::optional<std::uint32_t> {
        const auto operation_record = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
            return candidate.low_pcode.opcode == opcode;
        });
        if (operation_record == graph.operations.end())
            return std::nullopt;
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const auto& candidate) {
            return candidate.function_index == owner && candidate.kind == SemanticNodeKind::operation &&
                   candidate.local_id == operation_record->id;
        });
        return occurrence == model.occurrences.end()
            ? std::nullopt
            : std::optional<std::uint32_t>{static_cast<std::uint32_t>(occurrence - model.occurrences.begin())};
    };
    const auto callee_index = function_index(callee);
    const auto floating_index = function_index(floating_caller);
    const auto integer_index = function_index(integer_caller);
    ASSERT_TRUE(callee_index);
    ASSERT_TRUE(floating_index);
    ASSERT_TRUE(integer_index);
    const auto callee_load_operation = operation_occurrence(*callee_index, **callee_graph, PcodeOpcode::load);
    const auto floating_store_operation = operation_occurrence(*floating_index, **floating_graph, PcodeOpcode::store);
    const auto integer_store_operation = operation_occurrence(*integer_index, **integer_graph, PcodeOpcode::store);
    const auto floating_call_operation = operation_occurrence(*floating_index, **floating_graph, PcodeOpcode::call);
    const auto integer_call_operation = operation_occurrence(*integer_index, **integer_graph, PcodeOpcode::call);
    ASSERT_TRUE(callee_load_operation);
    ASSERT_TRUE(floating_store_operation);
    ASSERT_TRUE(integer_store_operation);
    ASSERT_TRUE(floating_call_operation);
    ASSERT_TRUE(integer_call_operation);
    const auto callee_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.operation_occurrence == *callee_load_operation && !field.is_write &&
               field.byte_offset == 0x10 && field.access_width_bytes == 4U &&
               !field.projection_source_field;
    });
    ASSERT_NE(callee_field, model.fields.end());
    const auto callee_field_index = static_cast<std::uint32_t>(callee_field - model.fields.begin());
    const auto local_field_for = [&](std::uint32_t operation) {
        return std::ranges::find_if(model.fields, [&](const auto& field) {
            return field.operation_occurrence == operation && field.is_write &&
                   field.byte_offset == 0x10 && field.access_width_bytes == 4U &&
                   !field.projection_source_field;
        });
    };
    const auto floating_local_field = local_field_for(*floating_store_operation);
    const auto integer_local_field = local_field_for(*integer_store_operation);
    ASSERT_NE(floating_local_field, model.fields.end());
    ASSERT_NE(integer_local_field, model.fields.end());
    ASSERT_TRUE(floating_local_field->content_occurrence);
    ASSERT_TRUE(integer_local_field->content_occurrence);
    ASSERT_TRUE(callee_field->content_occurrence);

    const auto projected_field_for = [&](std::uint32_t call_operation, std::uint32_t owner_group) {
        return std::ranges::find_if(model.fields, [&](const auto& field) {
            return field.projection_source_field == callee_field_index &&
                   field.projection_call_occurrence == call_operation && field.owner_group == owner_group &&
                   field.byte_offset == 0x10 && !field.is_write;
        });
    };
    const auto floating_projection = projected_field_for(*floating_call_operation,
                                                         floating_local_field->owner_group);
    const auto integer_projection = projected_field_for(*integer_call_operation,
                                                        integer_local_field->owner_group);
    ASSERT_NE(floating_projection, model.fields.end());
    ASSERT_NE(integer_projection, model.fields.end());
    ASSERT_LT(floating_local_field->context_id, model.contexts.size());
    ASSERT_LT(integer_local_field->context_id, model.contexts.size());
    ASSERT_NE(floating_local_field->context_id, integer_local_field->context_id)
        << "Distinct caller functions and discriminator values must retain independent context identities.";

    const auto find_slot_constraint = [&](std::uint32_t stored_value, std::uint32_t loaded_value,
                                          std::uint32_t context_id) {
        return std::ranges::find_if(model.relations, [&](const auto& relation) {
            return relation.kind == SemanticRelationKind::type_assignability &&
                   relation.source_occurrence == stored_value && relation.destination_occurrence == loaded_value &&
                   relation.context_id == context_id && !relation.source_bits && !relation.destination_bits &&
                   relation.strength == SemanticEvidenceStrength::may &&
                   std::ranges::any_of(relation.support_bundles, [](const auto& bundle) {
                       return bundle.rule_id == SemanticRelationRuleId::field_slot_type_assignability &&
                              bundle.premise_composition == SemanticPremiseComposition::all_of;
                   });
        });
    };
    const auto floating_constraint = find_slot_constraint(
        *floating_local_field->content_occurrence, *callee_field->content_occurrence,
        floating_local_field->context_id);
    const auto integer_constraint = find_slot_constraint(
        *integer_local_field->content_occurrence, *callee_field->content_occurrence,
        integer_local_field->context_id);
    ASSERT_NE(floating_constraint, model.relations.end())
        << "The f32 STORE and shared helper LOAD need an assignability edge in the type==1 call route.";
    ASSERT_NE(integer_constraint, model.relations.end())
        << "The integer STORE and shared helper LOAD need an assignability edge in the type==2 call route.";
    EXPECT_TRUE(std::ranges::contains(floating_constraint->support_occurrences, *floating_call_operation));
    EXPECT_TRUE(std::ranges::contains(integer_constraint->support_occurrences, *integer_call_operation));
    EXPECT_TRUE(std::ranges::contains(floating_constraint->support_occurrences, *callee_load_operation));
    EXPECT_TRUE(std::ranges::contains(integer_constraint->support_occurrences, *callee_load_operation));
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return (relation.kind == SemanticRelationKind::same_type ||
                relation.kind == SemanticRelationKind::exact_bits) &&
               ((relation.source_occurrence == *floating_local_field->content_occurrence &&
                 relation.destination_occurrence == *callee_field->content_occurrence) ||
                (relation.source_occurrence == *callee_field->content_occurrence &&
                 relation.destination_occurrence == *floating_local_field->content_occurrence) ||
                (relation.source_occurrence == *integer_local_field->content_occurrence &&
                 relation.destination_occurrence == *callee_field->content_occurrence) ||
                (relation.source_occurrence == *callee_field->content_occurrence &&
                 relation.destination_occurrence == *integer_local_field->content_occurrence));
    })) << "A field slot relates compatible type uses, never bit identity or nominal SameType.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::type_assignability &&
               relation.source_occurrence == *floating_local_field->content_occurrence &&
               relation.destination_occurrence == *callee_field->content_occurrence &&
               relation.context_id == integer_local_field->context_id;
    })) << "The type==1 store must not be instantiated under the type==2 caller context.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::type_assignability &&
               relation.source_occurrence == *integer_local_field->content_occurrence &&
               relation.destination_occurrence == *callee_field->content_occurrence &&
               relation.context_id == floating_local_field->context_id;
    })) << "The type==2 store must not be instantiated under the type==1 caller context.";

    const auto context_tag_value = [&](std::uint32_t context_id, std::uint32_t expected_function_index,
                                       const GlobalDfgLocalGraph& graph, std::uint32_t expected) {
        const auto context = model.contexts.view(context_id);
        if (context.function_index != expected_function_index)
            return false;
        if (context.guard_routes.size() != 1U || context.guard_routes.front().predicate_count != 1U)
            return false;
        const auto route = context.guard_routes.front();
        const auto predicate = context.guard_predicate_arena[route.predicate_offset];
        if (!predicate.right_occurrence)
            return false;
        const auto& constant = model.occurrences[*predicate.right_occurrence];
        const auto value = std::ranges::find(graph.values, constant.local_id, &GlobalDfgValue::id);
        return value != graph.values.end() && value->constant_value == std::optional<std::uint64_t>{expected};
    };
    EXPECT_TRUE(context_tag_value(floating_constraint->context_id, *floating_index, **floating_graph, floating_tag));
    EXPECT_TRUE(context_tag_value(integer_constraint->context_id, *integer_index, **integer_graph, integer_tag));

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.field_slot_type_constraints" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.field_slot_type_projected_guarded_candidate_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) >= 2;
               });
    })) << "The pass span reports both safely instantiated caller-guarded field views.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Derived context-safe type constraints for shared memory field slots" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "projected_guarded_candidate_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) >= 2;
               });
    }));

    std::string route_report{
        "## Guarded field-slot constraints across the shared helper\n\n"
        "Each caller writes the same `+0x10` slot only after its own discriminator check, then passes the receiver "
        "to one shared reader. The type-constraint edges are conditional MAY assignability relations. The helper "
        "LOAD stays one static value, while each caller route retains its own typed guard and call-binding "
        "provenance.\n\n"
        "```mermaid\n"
        "flowchart LR\n"
        "  fguard[\"float caller: p.type == 1\"] --> fstore[\"STORE f32 to p+0x10\"]\n"
        "  fstore --> fcall[\"CALL shared reader with p\"]\n"
        "  fcall -->|exact receiver binding| helper[\"shared helper: LOAD p+0x10\"]\n"
        "  fstore -.->|MAY assignability, caller guard C"};
    route_report += std::to_string(floating_constraint->context_id);
    route_report += "| helper\n"
                    "  iguard[\"integer caller: p.type == 2\"] --> istore[\"STORE integer to p+0x10\"]\n"
                    "  istore --> icall[\"CALL shared reader with p\"]\n"
                    "  icall -->|exact receiver binding| helper\n"
                    "  istore -.->|MAY assignability, caller guard C";
    route_report += std::to_string(integer_constraint->context_id);
    route_report += "| helper\n```\n\n"
                    "The two MAY edges keep their respective caller guard context. They do not assert `ExactBits` "
                    "or `SameType`, and neither caller's field value is propagated through the sibling route.";
    const std::vector<SemanticReportFunction> report_functions{
        {callee, *callee_graph,
        "unsigned int shared_guard_projection_callee(Record *p) {\n"
         "    return p->field_0x10;\n"
         "}"},
        {floating_caller, *floating_graph,
         "void guarded_float_field_writer(Record *p) {\n"
         "    if (p->type == 1) { p->field_0x10 = p->source_0x18 * 2.0f; "
         "shared_guard_projection_callee(p); }\n"
         "}"},
        {integer_caller, *integer_graph,
         "void guarded_integer_field_writer(Record *p) {\n"
         "    if (p->type == 2) { p->field_0x10 = p->source_0x18 + 1; "
         "shared_guard_projection_callee(p); }\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "GuardedCallsiteFieldSlotConstraintsRemainPolymorphic",
        "Two guarded callers write differently interpreted values to the same owner-relative slot and invoke one "
        "shared field reader. Exact caller guards, field views, and call-argument substitutions must create two "
        "separate MAY assignability constraints without merging caller objects or inventing value identity.",
        report_functions, model,
        {"The type==1 caller STORE relates to the shared helper LOAD under the type==1 caller guard.",
         "The type==2 caller STORE relates to the same static helper LOAD under the type==2 caller guard.",
         "Each relation includes the exact callsite and receiver-binding provenance."},
        {"The two context-qualified constraints are MAY type assignability, not SameType or ExactBits."},
        {"A caller's field value, discriminator, or typed use leaks into the sibling call route.",
         "Caller-specific guards are rewritten as local CFG guards in the shared helper."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true, std::move(route_report));
}

/// Carries a caller's typed field-slot constraint through an unguarded relay and preserves both callsite proofs.
/// The leaf access is local to the reader; the relay and caller each forward the same object root through RCX.
/// @invariants Only the outer writer has a typed guard, so the constraint must retain that caller context while
///             validating every unguarded projection hop and must not claim value identity.
TEST(ClassRecoveryRegularTypeGraph, PropagatesGuardedFieldConstraintsThroughTwoCallProjectionHops) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr auto no_context = std::numeric_limits<std::uint32_t>::max();
    constexpr std::uint64_t reader_entry = 0x9ea000U;
    constexpr std::uint64_t relay_entry = 0x9eb000U;
    constexpr std::uint64_t writer_entry = 0x9ec000U;
    constexpr std::uint32_t discriminator = 1U;
    auto reader = shared_guard_projection_callee_fixture(reader_entry);
    auto relay = field_projection_relay_fixture("field_slot_relay", relay_entry, reader_entry);
    auto writer = guarded_field_slot_caller_fixture(
        "guarded_transitive_field_writer", writer_entry, relay_entry, discriminator, true);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    reader.calling_convention_profile = **profile_result;
    relay.calling_convention_profile = **profile_result;
    writer.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto reader_graph = global_dfg->build_function(reader);
    ASSERT_TRUE(reader_graph) << reader_graph.error().message;
    const auto relay_graph = global_dfg->build_function(relay);
    ASSERT_TRUE(relay_graph) << relay_graph.error().message;
    const auto writer_graph = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph) << writer_graph.error().message;
    ASSERT_EQ((*relay_graph)->call_boundaries.size(), 1U);
    ASSERT_EQ((*writer_graph)->call_boundaries.size(), 1U);
    ASSERT_TRUE(global_dfg->update_call_targets(
        (*relay_graph)->call_boundaries.front().id, {reader.function.key}, false));
    ASSERT_TRUE(global_dfg->update_call_targets(
        (*writer_graph)->call_boundaries.front().id, {relay.function.key}, false));
    const auto model_result = semantic_service->build(*global_dfg, "guarded-two-hop-field-slot-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto function_index = [&](const GlobalDfgFunctionInput& input) -> std::optional<std::uint32_t> {
        const auto function = std::ranges::find_if(model.functions, [&](const auto& candidate) {
            return candidate.function == input.function.key;
        });
        if (function == model.functions.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(function - model.functions.begin());
    };
    const auto operation_occurrence = [&](std::uint32_t owner, const GlobalDfgLocalGraph& graph,
                                          PcodeOpcode opcode) -> std::optional<std::uint32_t> {
        const auto operation_record = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
            return candidate.low_pcode.opcode == opcode;
        });
        if (operation_record == graph.operations.end())
            return std::nullopt;
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const auto& candidate) {
            return candidate.function_index == owner && candidate.kind == SemanticNodeKind::operation &&
                   candidate.local_id == operation_record->id;
        });
        return occurrence == model.occurrences.end()
            ? std::nullopt
            : std::optional<std::uint32_t>{static_cast<std::uint32_t>(occurrence - model.occurrences.begin())};
    };
    const auto reader_index = function_index(reader);
    const auto relay_index = function_index(relay);
    const auto writer_index = function_index(writer);
    ASSERT_TRUE(reader_index);
    ASSERT_TRUE(relay_index);
    ASSERT_TRUE(writer_index);
    const auto reader_load = operation_occurrence(*reader_index, **reader_graph, PcodeOpcode::load);
    const auto relay_call = operation_occurrence(*relay_index, **relay_graph, PcodeOpcode::call);
    const auto writer_store = operation_occurrence(*writer_index, **writer_graph, PcodeOpcode::store);
    const auto writer_call = operation_occurrence(*writer_index, **writer_graph, PcodeOpcode::call);
    ASSERT_TRUE(reader_load);
    ASSERT_TRUE(relay_call);
    ASSERT_TRUE(writer_store);
    ASSERT_TRUE(writer_call);

    const auto reader_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.operation_occurrence == *reader_load && !field.is_write && field.byte_offset == 0x10 &&
               field.access_width_bytes == 4U && !field.projection_source_field;
    });
    ASSERT_NE(reader_field, model.fields.end());
    ASSERT_TRUE(reader_field->content_occurrence);
    const auto reader_field_index = static_cast<std::uint32_t>(reader_field - model.fields.begin());
    const auto relay_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.projection_source_field == reader_field_index &&
               field.projection_call_occurrence == relay_call && !field.is_write && field.byte_offset == 0x10;
    });
    ASSERT_NE(relay_field, model.fields.end()) << "The reader access must first project into the relay's receiver.";
    const auto relay_field_index = static_cast<std::uint32_t>(relay_field - model.fields.begin());
    const auto local_store = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.operation_occurrence == *writer_store && field.is_write && field.byte_offset == 0x10 &&
               field.access_width_bytes == 4U && !field.projection_source_field;
    });
    ASSERT_NE(local_store, model.fields.end());
    ASSERT_TRUE(local_store->content_occurrence);
    const auto writer_projection = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.projection_source_field == relay_field_index &&
               field.projection_call_occurrence == writer_call && field.owner_group == local_store->owner_group &&
               !field.is_write && field.byte_offset == 0x10;
    });
    std::string projection_trace;
    for (std::uint32_t index = 0U; index < model.fields.size(); ++index) {
        const auto field = model.fields.view(index);
        if (field.byte_offset != 0x10)
            continue;
        projection_trace += "row=" + std::to_string(index) + " owner=" + std::to_string(field.owner_group) +
            " op=" + std::to_string(field.operation_occurrence) + " source=" +
            (field.projection_source_field ? std::to_string(*field.projection_source_field) : "none") +
            " call=" + (field.projection_call_occurrence ?
                std::to_string(*field.projection_call_occurrence) : "none") + " actual=" +
            (field.projection_actual_occurrence ?
                std::to_string(*field.projection_actual_occurrence) : "none") + " guard=" +
            std::string{field.guard} + "\n";
    }
    for (std::uint32_t index = 0U; index < model.relations.size(); ++index) {
        const auto relation = model.relations.view(index);
        if (relation.kind != SemanticRelationKind::call_argument)
            continue;
        const auto source_function = model.occurrences[relation.source_occurrence].function_index;
        const auto destination_function = model.occurrences[relation.destination_occurrence].function_index;
        projection_trace += "binding call=" +
            (relation.boundary_occurrence ? std::to_string(*relation.boundary_occurrence) : "none") +
            " source=" + std::to_string(relation.source_occurrence) + "/f" +
            std::to_string(source_function) + " destination=" + std::to_string(relation.destination_occurrence) +
            "/f" + std::to_string(destination_function) + " width=" +
            (relation.source_bits ? std::to_string(relation.source_bits->end_bit) : "none") + "\n";
    }
    for (const auto root : model.object_groups[local_store->owner_group].root_occurrences)
        projection_trace += "writer group root=" + std::to_string(root) + "/f" +
            std::to_string(model.occurrences[root].function_index) + "\n";
    for (const auto root : model.object_groups[relay_field->owner_group].root_occurrences)
        projection_trace += "relay group root=" + std::to_string(root) + "/f" +
            std::to_string(model.occurrences[root].function_index) + "\n";
    ASSERT_NE(writer_projection, model.fields.end())
        << "The relay's reader view must project again through the guarded writer callsite. Rows:\n"
        << projection_trace << "writer call=" << *writer_call << ", relay call=" << *relay_call
        << ", writer group=" << local_store->owner_group << ", relay field=" << relay_field_index;
    ASSERT_TRUE(writer_projection->projection_actual_occurrence);
    const auto constraint = std::ranges::find_if(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::type_assignability &&
               relation.source_occurrence == *local_store->content_occurrence &&
               relation.destination_occurrence == *reader_field->content_occurrence &&
               relation.context_id == local_store->context_id && !relation.source_bits &&
               !relation.destination_bits && relation.strength == SemanticEvidenceStrength::may &&
               std::ranges::any_of(relation.support_bundles, [](const auto& bundle) {
                   return bundle.rule_id == SemanticRelationRuleId::field_slot_type_assignability &&
                          bundle.premise_composition == SemanticPremiseComposition::all_of;
               });
    });
    ASSERT_NE(constraint, model.relations.end())
        << "The caller's guarded STORE must constrain the reader LOAD through both projection hops.";
    EXPECT_TRUE(std::ranges::contains(constraint->support_occurrences, *writer_call));
    EXPECT_TRUE(std::ranges::contains(constraint->support_occurrences, *relay_call));
    EXPECT_TRUE(std::ranges::contains(constraint->support_occurrences, *reader_load));
    EXPECT_TRUE(std::ranges::contains(constraint->support_occurrences,
                                      *writer_projection->projection_actual_occurrence));
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return (relation.kind == SemanticRelationKind::same_type ||
                relation.kind == SemanticRelationKind::exact_bits) &&
               ((relation.source_occurrence == *local_store->content_occurrence &&
                 relation.destination_occurrence == *reader_field->content_occurrence) ||
                (relation.source_occurrence == *reader_field->content_occurrence &&
                 relation.destination_occurrence == *local_store->content_occurrence));
    })) << "A two-hop field slot establishes conditional type assignability, not identity.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.field_slot_type_constraints" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.field_slot_type_projected_guarded_candidate_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) >= 1;
               });
    })) << "The aggregate span must report the admitted transitive guarded field view.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Derived context-safe type constraints for shared memory field slots" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "projected_guarded_candidate_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) >= 1;
               });
    }));

    std::string route_report{
        "## Guarded field-slot constraint across two call boundaries\n\n"
        "The writer's `type == 1` route stores an f32 value at `p+0x10`, then calls an unguarded relay. The relay "
        "forwards the same receiver to the reader, whose static LOAD supplies the destination type use. The MAY "
        "constraint retains the writer's guard and both exact callsite bindings.\n\n"
        "```mermaid\n"
        "flowchart LR\n"
        "  guard[\"writer guard: type == 1\"] --> store[\"STORE f32 at p+0x10\"]\n"
        "  store --> call_a[\"writer CALL relay(p)\"]\n"
        "  call_a --> call_b[\"relay CALL reader(p)\"]\n"
        "  call_b --> load[\"reader LOAD p+0x10\"]\n"
        "  store -.->|MAY assignability, caller context C"};
    route_report += std::to_string(constraint->context_id);
    route_report += "| load\n```\n\n"
                    "Both call edges remain provenance. The relation does not assert `ExactBits` or `SameType`.";
    const std::vector<SemanticReportFunction> report_functions{
        {reader, *reader_graph,
         "unsigned int shared_guard_projection_callee(Record *p) {\n"
         "    return p->field_0x10;\n"
         "}"},
        {relay, *relay_graph,
         "unsigned int field_slot_relay(Record *p) {\n"
         "    return shared_guard_projection_callee(p);\n"
         "}"},
        {writer, *writer_graph,
         "void guarded_transitive_field_writer(Record *p) {\n"
         "    if (p->type == 1) {\n"
         "        p->field_0x10 = p->source_0x18 * 2.0f;\n"
         "        field_slot_relay(p);\n"
         "    }\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "TransitiveGuardedFieldSlotConstraintsRemainContextual",
        "One guarded writer reaches a field reader through an unguarded relay. The field-slot type constraint must "
        "cross both exact receiver bindings, retain the writer's discriminator context, and preserve complete "
        "provenance without merging the two machine values.",
        report_functions, model,
        {"The writer's type==1 STORE constrains the reader's LOAD after two exact receiver-binding hops.",
         "The relation support includes both call operations and the leaf memory access."},
        {"The emitted relation is MAY type assignability under the writer context, not SameType or ExactBits."},
        {"The field-slot constraint loses the guard or omits either callsite from its proof provenance."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true, std::move(route_report));
}

/// Composes matching discriminator guards across an exact intermediate call projection.
/// @invariants Matching guards produce only MAY assignability with both call hops; mismatched guards retain a frontier.
TEST(ClassRecoveryRegularTypeGraph, ComposesGuardedFieldSlotContextAcrossIntermediateRelay) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t reader_entry = 0x9f0000U;
    constexpr std::uint64_t relay_entry = 0x9f1000U;
    constexpr std::uint64_t writer_entry = 0x9f2000U;
    constexpr std::uint32_t discriminator = 1U;
    auto reader = shared_guard_projection_callee_fixture(reader_entry);
    auto relay = guarded_shared_callee_caller_fixture(
        "guarded_field_slot_relay", relay_entry, reader_entry, discriminator);
    auto writer = guarded_field_slot_caller_fixture(
        "guarded_field_slot_writer", writer_entry, relay_entry, discriminator, true);
    auto mismatched_writer = guarded_field_slot_caller_fixture(
        "mismatched_guard_field_slot_writer", 0x9f3000U, relay_entry, discriminator + 1U, true);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    reader.calling_convention_profile = **profile_result;
    relay.calling_convention_profile = **profile_result;
    writer.calling_convention_profile = **profile_result;
    mismatched_writer.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto reader_graph = global_dfg->build_function(reader);
    ASSERT_TRUE(reader_graph) << reader_graph.error().message;
    const auto relay_graph = global_dfg->build_function(relay);
    ASSERT_TRUE(relay_graph) << relay_graph.error().message;
    const auto writer_graph = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph) << writer_graph.error().message;
    const auto mismatched_writer_graph = global_dfg->build_function(mismatched_writer);
    ASSERT_TRUE(mismatched_writer_graph) << mismatched_writer_graph.error().message;
    ASSERT_EQ((*relay_graph)->call_boundaries.size(), 1U);
    ASSERT_EQ((*writer_graph)->call_boundaries.size(), 1U);
    ASSERT_EQ((*mismatched_writer_graph)->call_boundaries.size(), 1U);
    ASSERT_TRUE(global_dfg->update_call_targets(
        (*relay_graph)->call_boundaries.front().id, {reader.function.key}, false));
    ASSERT_TRUE(global_dfg->update_call_targets(
        (*writer_graph)->call_boundaries.front().id, {relay.function.key}, false));
    ASSERT_TRUE(global_dfg->update_call_targets(
        (*mismatched_writer_graph)->call_boundaries.front().id, {relay.function.key}, false));
    const auto model_result = semantic_service->build(*global_dfg, "guarded-intermediate-field-slot-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    const auto function_index = [&](const GlobalDfgFunctionInput& input) -> std::optional<std::uint32_t> {
        const auto found = std::ranges::find_if(model.functions, [&](const auto& candidate) {
            return candidate.function == input.function.key;
        });
        return found == model.functions.end()
            ? std::nullopt
            : std::optional<std::uint32_t>{static_cast<std::uint32_t>(found - model.functions.begin())};
    };
    const auto operation_occurrence = [&](std::uint32_t owner, const GlobalDfgLocalGraph& graph,
                                          PcodeOpcode opcode) -> std::optional<std::uint32_t> {
        const auto operation = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
            return candidate.low_pcode.opcode == opcode;
        });
        if (operation == graph.operations.end())
            return std::nullopt;
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const auto& candidate) {
            return candidate.function_index == owner && candidate.kind == SemanticNodeKind::operation &&
                   candidate.local_id == operation->id;
        });
        return occurrence == model.occurrences.end()
            ? std::nullopt
            : std::optional<std::uint32_t>{static_cast<std::uint32_t>(occurrence - model.occurrences.begin())};
    };
    const auto reader_index = function_index(reader);
    const auto relay_index = function_index(relay);
    const auto writer_index = function_index(writer);
    const auto mismatched_writer_index = function_index(mismatched_writer);
    ASSERT_TRUE(reader_index);
    ASSERT_TRUE(relay_index);
    ASSERT_TRUE(writer_index);
    ASSERT_TRUE(mismatched_writer_index);
    const auto reader_load = operation_occurrence(*reader_index, **reader_graph, PcodeOpcode::load);
    const auto relay_call = operation_occurrence(*relay_index, **relay_graph, PcodeOpcode::call);
    const auto writer_call = operation_occurrence(*writer_index, **writer_graph, PcodeOpcode::call);
    const auto writer_store = operation_occurrence(*writer_index, **writer_graph, PcodeOpcode::store);
    const auto mismatched_writer_call = operation_occurrence(
        *mismatched_writer_index, **mismatched_writer_graph, PcodeOpcode::call);
    const auto mismatched_writer_store = operation_occurrence(
        *mismatched_writer_index, **mismatched_writer_graph, PcodeOpcode::store);
    ASSERT_TRUE(reader_load);
    ASSERT_TRUE(relay_call);
    ASSERT_TRUE(writer_call);
    ASSERT_TRUE(writer_store);
    ASSERT_TRUE(mismatched_writer_call);
    ASSERT_TRUE(mismatched_writer_store);

    const auto reader_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.operation_occurrence == *reader_load && !field.is_write && field.byte_offset == 0x10 &&
               !field.projection_source_field;
    });
    ASSERT_NE(reader_field, model.fields.end());
    const auto reader_field_index = static_cast<std::uint32_t>(reader_field - model.fields.begin());
    const auto relay_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.projection_source_field == reader_field_index &&
               field.projection_call_occurrence == relay_call && !field.is_write && field.byte_offset == 0x10;
    });
    ASSERT_NE(relay_field, model.fields.end());
    const auto relay_field_index = static_cast<std::uint32_t>(relay_field - model.fields.begin());
    const auto writer_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.operation_occurrence == *writer_store && field.is_write && field.byte_offset == 0x10 &&
               !field.projection_source_field;
    });
    ASSERT_NE(writer_field, model.fields.end());
    ASSERT_TRUE(writer_field->content_occurrence);
    const auto mismatched_writer_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.operation_occurrence == *mismatched_writer_store && field.is_write &&
               field.byte_offset == 0x10 && !field.projection_source_field;
    });
    ASSERT_NE(mismatched_writer_field, model.fields.end());
    ASSERT_TRUE(mismatched_writer_field->content_occurrence);
    const auto writer_projection = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.projection_source_field == relay_field_index &&
               field.projection_call_occurrence == writer_call && field.owner_group == writer_field->owner_group &&
               !field.is_write && field.byte_offset == 0x10;
    });
    ASSERT_NE(writer_projection, model.fields.end());
    ASSERT_TRUE(writer_projection->content_occurrence);
    const auto mismatched_writer_projection = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.projection_source_field == relay_field_index &&
               field.projection_call_occurrence == mismatched_writer_call &&
               field.owner_group == mismatched_writer_field->owner_group && !field.is_write &&
               field.byte_offset == 0x10;
    });
    ASSERT_NE(mismatched_writer_projection, model.fields.end());
    ASSERT_TRUE(mismatched_writer_projection->content_occurrence);

    const auto guarded_frontier = std::ranges::find_if(model.frontiers, [&](const auto& frontier) {
        return frontier.reason == "guarded_interprocedural_field_slot_type_constraint_unsupported" &&
               frontier.occurrence == writer_projection->content_occurrence &&
               frontier.object_group == writer_projection->owner_group;
    });
    EXPECT_EQ(guarded_frontier, model.frontiers.end())
        << (guarded_frontier == model.frontiers.end() ? "" : guarded_frontier->explanation);
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const auto& frontier) {
        return frontier.reason == "guarded_interprocedural_field_slot_type_constraint_unsupported" &&
               frontier.occurrence == mismatched_writer_projection->content_occurrence &&
               frontier.object_group == mismatched_writer_projection->owner_group;
    })) << "The relay's type==1 guard must not compose with the writer's type==2 guard.";
    const auto composed_relation = std::ranges::find_if(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::type_assignability &&
               relation.source_occurrence == *writer_field->content_occurrence &&
               relation.destination_occurrence == *reader_field->content_occurrence;
    });
    ASSERT_NE(composed_relation, model.relations.end())
        << "Matching type==1 guards on the writer and relay should compose through the exact call chain.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::type_assignability &&
               relation.source_occurrence == *mismatched_writer_field->content_occurrence &&
               relation.destination_occurrence == *reader_field->content_occurrence;
    })) << "Different discriminator values must not create cross-function field-slot compatibility.";
    EXPECT_EQ(composed_relation->strength, SemanticEvidenceStrength::may);
    EXPECT_EQ(composed_relation->context_id, writer_field->context_id);
    EXPECT_TRUE(std::ranges::contains(composed_relation->support_occurrences, *writer_call));
    EXPECT_TRUE(std::ranges::contains(composed_relation->support_occurrences, *relay_call));
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return (relation.kind == SemanticRelationKind::same_type ||
                relation.kind == SemanticRelationKind::exact_bits) &&
               relation.source_occurrence == *writer_field->content_occurrence &&
               relation.destination_occurrence == *reader_field->content_occurrence;
    })) << "Guard composition establishes a contextual type constraint, never value or nominal identity.";

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.field_slot_type_constraints" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key ==
                              "class_recovery.field_slot_type_guarded_projection_chain_frontier_emitted" &&
                          std::holds_alternative<bool>(attribute.value) && std::get<bool>(attribute.value);
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Derived context-safe type constraints for shared memory field slots" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "guarded_projection_chain_frontier_emitted" &&
                          std::holds_alternative<bool>(field.value) && std::get<bool>(field.value);
               });
    }));

    std::string route_report{
        "## Matching discriminator guards compose across the relay\n\n"
        "The writer and relay both require `type == 1` on the same receiver field. Exact call bindings rebase the "
        "relay guard's field path into the writer's object view, allowing the writer STORE to constrain the reader "
        "LOAD under the writer's complete local guard.\n\n"
        "```mermaid\n"
        "flowchart LR\n"
        "  writer_guard[\"writer guard: type equals 1\"] --> writer_store[\"STORE f32 at plus 0x10\"]\n"
        "  writer_guard --> writer_call[\"CALL guarded relay\"]\n"
        "  writer_call --> relay_guard[\"relay guard: type equals 1\"]\n"
        "  relay_guard --> relay_call[\"CALL field reader\"]\n"
        "  relay_call --> reader_load[\"reader LOAD at plus 0x10\"]\n"
        "  writer_store -->|MAY type_assignability under type equals 1| reader_load\n"
        "  mismatch_guard[\"mismatched writer guard: type equals 2\"] --> mismatch_store[\"STORE f32 at plus 0x10\"]\n"
        "  mismatch_guard --> mismatch_call[\"CALL guarded relay\"]\n"
        "  mismatch_call --> relay_guard\n"
        "  mismatch_store -.->|guard mismatch frontier| mismatch_frontier[\"No field-slot relation\"]\n"
        "```\n\n"
        "The relation is contextual and directed from stored value to loaded value. It does not merge the two "
        "values with SameType or ExactBits."};
    const std::vector<SemanticReportFunction> report_functions{
        {reader, *reader_graph,
         "unsigned int field_reader(Record *p) {\n"
         "    return p->field_0x10;\n"
         "}"},
        {relay, *relay_graph,
         "unsigned int guarded_relay(Record *p) {\n"
         "    if (p->type == 1) return field_reader(p);\n"
         "    return 0;\n"
         "}"},
        {writer, *writer_graph,
         "void guarded_writer(Record *p) {\n"
         "    if (p->type == 1) {\n"
         "        p->field_0x10 = p->source_0x18 * 2.0f;\n"
         "        guarded_relay(p);\n"
         "    }\n"
         "}"},
        {mismatched_writer, *mismatched_writer_graph,
         "void mismatched_guard_field_slot_writer(Record *p) {\n"
         "    if (p->type == 2) {\n"
         "        p->field_0x10 = p->source_0x18 * 2.0f;\n"
         "        guarded_relay(p);\n"
         "    }\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "GuardedIntermediateFieldSlotProjectionComposition",
        "A type==1 writer calls a type==1 guarded relay and may constrain the leaf reader's field slot. A second "
        "writer guarded by type==2 reaches the same relay but must remain separated by an explicit frontier.",
        report_functions, model,
        {"The writer STORE and reader LOAD remain distinct machine values."},
        {"Both call boundaries and the matching type==1 guard are retained as relation provenance."},
        {"The mismatched type==2 route retains a frontier and emits no field-slot relation.",
         "The contextual relation remains MAY assignability and cannot become SameType/ExactBits."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true, std::move(route_report));
}

/// A guard on an intermediate relay must not disappear when the outer caller is unconditional.
/// @invariants The relay's exact type guard remains part of the projected read route and cannot become unconditional.
TEST(ClassRecoveryRegularTypeGraph, RejectsUnconditionalTypeConstraintThroughGuardedIntermediateRelay) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t reader_entry = 0x9f3000U;
    constexpr std::uint64_t relay_entry = 0x9f4000U;
    constexpr std::uint64_t writer_entry = 0x9f5000U;
    auto reader = shared_guard_projection_callee_fixture(reader_entry);
    auto relay = guarded_shared_callee_caller_fixture(
        "guarded_field_slot_relay_to_reader", relay_entry, reader_entry, 1U);
    auto writer = unguarded_field_slot_caller_fixture(
        "unguarded_writer_through_guarded_relay", writer_entry, relay_entry);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    reader.calling_convention_profile = **profile_result;
    relay.calling_convention_profile = **profile_result;
    writer.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto reader_graph = global_dfg->build_function(reader);
    ASSERT_TRUE(reader_graph) << reader_graph.error().message;
    const auto relay_graph = global_dfg->build_function(relay);
    ASSERT_TRUE(relay_graph) << relay_graph.error().message;
    const auto writer_graph = global_dfg->build_function(writer);
    ASSERT_TRUE(writer_graph) << writer_graph.error().message;
    ASSERT_EQ((*relay_graph)->call_boundaries.size(), 1U);
    ASSERT_EQ((*writer_graph)->call_boundaries.size(), 1U);
    ASSERT_TRUE(global_dfg->update_call_targets(
        (*relay_graph)->call_boundaries.front().id, {reader.function.key}, false));
    ASSERT_TRUE(global_dfg->update_call_targets(
        (*writer_graph)->call_boundaries.front().id, {relay.function.key}, false));
    const auto model_result = semantic_service->build(*global_dfg, "unguarded-writer-guarded-relay-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto function_index = [&](const GlobalDfgFunctionInput& input) -> std::optional<std::uint32_t> {
        const auto found = std::ranges::find_if(model.functions, [&](const auto& candidate) {
            return candidate.function == input.function.key;
        });
        return found == model.functions.end()
            ? std::nullopt
            : std::optional<std::uint32_t>{static_cast<std::uint32_t>(found - model.functions.begin())};
    };
    const auto operation_occurrence = [&](std::uint32_t owner, const GlobalDfgLocalGraph& graph,
                                          PcodeOpcode opcode) -> std::optional<std::uint32_t> {
        const auto operation = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
            return candidate.low_pcode.opcode == opcode;
        });
        if (operation == graph.operations.end())
            return std::nullopt;
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const auto& candidate) {
            return candidate.function_index == owner && candidate.kind == SemanticNodeKind::operation &&
                   candidate.local_id == operation->id;
        });
        return occurrence == model.occurrences.end()
            ? std::nullopt
            : std::optional<std::uint32_t>{static_cast<std::uint32_t>(occurrence - model.occurrences.begin())};
    };
    const auto reader_index = function_index(reader);
    const auto relay_index = function_index(relay);
    const auto writer_index = function_index(writer);
    ASSERT_TRUE(reader_index);
    ASSERT_TRUE(relay_index);
    ASSERT_TRUE(writer_index);
    const auto reader_load = operation_occurrence(*reader_index, **reader_graph, PcodeOpcode::load);
    const auto relay_call = operation_occurrence(*relay_index, **relay_graph, PcodeOpcode::call);
    const auto writer_call = operation_occurrence(*writer_index, **writer_graph, PcodeOpcode::call);
    const auto writer_store = operation_occurrence(*writer_index, **writer_graph, PcodeOpcode::store);
    ASSERT_TRUE(reader_load);
    ASSERT_TRUE(relay_call);
    ASSERT_TRUE(writer_call);
    ASSERT_TRUE(writer_store);

    const auto reader_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.operation_occurrence == *reader_load && !field.is_write && field.byte_offset == 0x10 &&
               !field.projection_source_field;
    });
    ASSERT_NE(reader_field, model.fields.end());
    const auto reader_field_index = static_cast<std::uint32_t>(reader_field - model.fields.begin());
    const auto relay_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.projection_source_field == reader_field_index &&
               field.projection_call_occurrence == relay_call && !field.is_write && field.byte_offset == 0x10;
    });
    ASSERT_NE(relay_field, model.fields.end());
    const auto relay_field_index = static_cast<std::uint32_t>(relay_field - model.fields.begin());
    const auto writer_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.operation_occurrence == *writer_store && field.is_write && field.byte_offset == 0x10 &&
               !field.projection_source_field;
    });
    ASSERT_NE(writer_field, model.fields.end());
    ASSERT_TRUE(writer_field->content_occurrence);
    const auto writer_projection = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.projection_source_field == relay_field_index &&
               field.projection_call_occurrence == writer_call && field.owner_group == writer_field->owner_group &&
               !field.is_write && field.byte_offset == 0x10;
    });
    ASSERT_NE(writer_projection, model.fields.end());
    ASSERT_TRUE(writer_projection->content_occurrence);

    const auto guarded_frontier = std::ranges::find_if(model.frontiers, [&](const auto& frontier) {
        return frontier.reason == "guarded_interprocedural_field_slot_type_constraint_unsupported" &&
               frontier.occurrence == writer_projection->content_occurrence &&
               frontier.object_group == writer_projection->owner_group;
    });
    EXPECT_NE(guarded_frontier, model.frontiers.end())
        << "The relay's local discriminator context must remain visible at the unconditional outer call.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return (relation.kind == SemanticRelationKind::type_assignability ||
                relation.kind == SemanticRelationKind::compatible_type ||
                relation.kind == SemanticRelationKind::same_type ||
                relation.kind == SemanticRelationKind::exact_bits) &&
               ((relation.source_occurrence == *writer_field->content_occurrence &&
                 relation.destination_occurrence == *writer_projection->content_occurrence) ||
                (relation.source_occurrence == *writer_projection->content_occurrence &&
                 relation.destination_occurrence == *writer_field->content_occurrence));
    })) << "An intermediate function-local guard cannot be dropped to create an unconditional slot relation.";
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.field_slot_type_constraints" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key ==
                              "class_recovery.field_slot_type_guarded_projection_chain_frontier_emitted" &&
                          std::holds_alternative<bool>(attribute.value) && std::get<bool>(attribute.value);
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "guarded_projection_chain_frontier_emitted" &&
                          std::holds_alternative<bool>(field.value) && std::get<bool>(field.value);
               });
    }));

    std::string route_report{
        "## Guarded relay uncertainty must survive an unconditional outer call\n\n"
        "The outer writer calls the relay without a local condition. The relay calls the field reader only when "
        "the object's tag equals one. The reader's field access therefore cannot be treated as an unconditional "
        "type-slot observation in the writer.\n\n"
        "```mermaid\n"
        "flowchart LR\n"
        "  writer_store[\"unconditional STORE at +0x10\"] --> writer_call[\"unconditional CALL relay\"]\n"
        "  writer_call --> relay_guard[\"relay guard: tag equals 1\"]\n"
        "  relay_guard --> relay_call[\"guarded CALL reader\"]\n"
        "  relay_call --> reader_load[\"reader LOAD at +0x10\"]\n"
        "  relay_guard -.->|retained uncertainty| frontier[\"No unconditional type relation\"]\n"
        "```\n\n"
        "The projected read and exact call provenance remain in the model, while the type-slot relation is withheld."};
    const std::vector<SemanticReportFunction> report_functions{
        {reader, *reader_graph,
         "unsigned int field_reader(Record *p) {\n"
         "    return p->field_0x10;\n"
         "}"},
        {relay, *relay_graph,
         "unsigned int guarded_relay(Record *p) {\n"
         "    if (p->type == 1) return field_reader(p);\n"
         "    return 0;\n"
         "}"},
        {writer, *writer_graph,
         "void unguarded_writer(Record *p) {\n"
         "    p->field_0x10 = p->source_0x18;\n"
         "    guarded_relay(p);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "UnguardedWriterThroughGuardedRelayKeepsFrontier",
        "A guarded field reader is reached through an intermediate relay, but the outer caller is unconditional. "
        "The intermediate discriminator guard must not be discarded to create an unconditional field-slot type "
        "constraint.",
        report_functions, model,
        {"Both exact call boundaries and the projected field row remain represented."},
        {"The intermediate guard is visible as an explicit unsupported-composition frontier."},
        {"No unconditional assignability or compatibility relation is emitted for the writer and projected read."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true, std::move(route_report));
}

/// Ensures ABI demand discovery binds a receiver that a relay forwards only through an implicit CALL argument.
/// @invariants The relay contains no local P-code read, so only the leaf's field access can demand its RCX input.
TEST(ClassRecoveryRegularTypeGraph, DiscoversImplicitAbiFormalForCallOnlyRelay) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t reader_entry = 0x9ed000U;
    constexpr std::uint64_t relay_entry = 0x9ee000U;
    constexpr std::uint64_t caller_entry = 0x9ef000U;
    auto reader = shared_guard_projection_callee_fixture(reader_entry);
    auto relay = field_projection_call_only_relay_fixture("call_only_relay", relay_entry, reader_entry);
    auto caller = shared_helper_caller_fixture("call_only_relay_caller", caller_entry, relay_entry);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    reader.calling_convention_profile = **profile_result;
    relay.calling_convention_profile = **profile_result;
    caller.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto reader_graph = global_dfg->build_function(reader);
    ASSERT_TRUE(reader_graph) << reader_graph.error().message;
    const auto relay_graph = global_dfg->build_function(relay);
    ASSERT_TRUE(relay_graph) << relay_graph.error().message;
    const auto caller_graph = global_dfg->build_function(caller);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;
    EXPECT_TRUE((*relay_graph)->local_input_reads.empty());
    ASSERT_EQ((*relay_graph)->call_boundaries.size(), 1U);
    ASSERT_EQ((*caller_graph)->call_boundaries.size(), 1U);
    ASSERT_TRUE(global_dfg->update_call_targets(
        (*relay_graph)->call_boundaries.front().id, {reader.function.key}, false));
    ASSERT_TRUE(global_dfg->update_call_targets(
        (*caller_graph)->call_boundaries.front().id, {relay.function.key}, false));
    const auto model_result = semantic_service->build(*global_dfg, "call-only-relay-abi-formal-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto function_index = [&](const GlobalDfgFunctionInput& input) -> std::optional<std::uint32_t> {
        const auto function = std::ranges::find_if(model.functions, [&](const auto& candidate) {
            return candidate.function == input.function.key;
        });
        if (function == model.functions.end())
            return std::nullopt;
        return static_cast<std::uint32_t>(function - model.functions.begin());
    };
    const auto call_occurrence = [&](std::uint32_t owner, const GlobalDfgLocalGraph& graph)
        -> std::optional<std::uint32_t> {
        const auto operation = std::ranges::find_if(graph.operations, [](const GlobalDfgOperation& candidate) {
            return candidate.low_pcode.opcode == PcodeOpcode::call;
        });
        if (operation == graph.operations.end())
            return std::nullopt;
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const auto& candidate) {
            return candidate.function_index == owner && candidate.kind == SemanticNodeKind::operation &&
                   candidate.local_id == operation->id;
        });
        return occurrence == model.occurrences.end()
            ? std::nullopt
            : std::optional<std::uint32_t>{static_cast<std::uint32_t>(occurrence - model.occurrences.begin())};
    };
    const auto reader_index = function_index(reader);
    const auto relay_index = function_index(relay);
    const auto caller_index = function_index(caller);
    ASSERT_TRUE(reader_index);
    ASSERT_TRUE(relay_index);
    ASSERT_TRUE(caller_index);
    const auto relay_call = call_occurrence(*relay_index, **relay_graph);
    const auto caller_call = call_occurrence(*caller_index, **caller_graph);
    ASSERT_TRUE(relay_call);
    ASSERT_TRUE(caller_call);

    std::optional<std::uint32_t> relay_input_port;
    for (std::size_t index = 0U; index < model.implicit_entry_ports.size(); ++index) {
        const auto port = model.implicit_entry_ports.read(index);
        ASSERT_TRUE(port) << port.error().message;
        if (port->occurrence_index < model.occurrences.size() &&
            model.occurrences[port->occurrence_index].function_index == *relay_index &&
            semantic_implicit_entry_port_storage(model, port->occurrence_index) ==
                std::optional<recode::core::StorageLocation>{storage("register", 0x08U, 8U)})
            relay_input_port = port->occurrence_index;
    }
    ASSERT_TRUE(relay_input_port)
        << "The downstream pointer read must create a symbolic RCX formal for this call-only relay.";

    const auto has_call_binding = [&](std::uint32_t boundary, std::uint32_t source_function,
                                      std::uint32_t destination_function,
                                      std::optional<std::uint32_t> required_source,
                                      std::optional<std::uint32_t> required_destination) {
        return std::ranges::any_of(model.relations.views(), [&](const SemanticRelationFactView& relation) {
            if (relation.kind != SemanticRelationKind::call_argument ||
                relation.boundary_occurrence != std::optional<std::uint32_t>{boundary} ||
                relation.source_occurrence >= model.occurrences.size() ||
                relation.destination_occurrence >= model.occurrences.size() ||
                model.occurrences[relation.source_occurrence].function_index != source_function ||
                model.occurrences[relation.destination_occurrence].function_index != destination_function)
                return false;
            return (!required_source || relation.source_occurrence == *required_source) &&
                   (!required_destination || relation.destination_occurrence == *required_destination);
        });
    };
    EXPECT_TRUE(has_call_binding(*relay_call, *relay_index, *reader_index, *relay_input_port, std::nullopt))
        << "The relay's implicit RCX input must reach the reader's local formal.";
    EXPECT_TRUE(has_call_binding(*caller_call, *caller_index, *relay_index, std::nullopt, *relay_input_port))
        << "The caller's actual RCX value must bind to the relay's symbolic formal.";

    const auto reader_load = std::ranges::find_if((*reader_graph)->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(reader_load, (*reader_graph)->operations.end());
    const auto reader_load_occurrence = std::ranges::find_if(model.occurrences, [&](const auto& occurrence) {
        return occurrence.function_index == *reader_index && occurrence.kind == SemanticNodeKind::operation &&
               occurrence.local_id == reader_load->id;
    });
    ASSERT_NE(reader_load_occurrence, model.occurrences.end());
    const auto reader_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.operation_occurrence == static_cast<std::uint32_t>(
                   reader_load_occurrence - model.occurrences.begin()) && !field.is_write &&
               field.byte_offset == 0x10 && !field.projection_source_field;
    });
    ASSERT_NE(reader_field, model.fields.end());
    const auto relay_projection = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.projection_call_occurrence == relay_call && field.projection_source_field &&
               !field.is_write && field.byte_offset == 0x10;
    });
    ASSERT_NE(relay_projection, model.fields.end());
    const auto caller_projection = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.projection_call_occurrence == caller_call && field.projection_source_field &&
               !field.is_write && field.byte_offset == 0x10;
    });
    ASSERT_NE(caller_projection, model.fields.end());
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "class_recovery.discover_forwarded_abi_formals" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "class_recovery.formal_demand.forwarded_pointer_formal_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) >= 1;
               });
    }));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Discovered forwarded ABI formals" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "forwarded_formal_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) >= 1;
               });
    }));

    const std::vector<SemanticReportFunction> report_functions{
        {reader, *reader_graph,
         "unsigned int call_only_leaf_reader(Record *p) {\n"
         "    return p->field_0x10;\n"
         "}"},
        {relay, *relay_graph,
         "void call_only_relay(Record *p) {\n"
         "    (void)call_only_leaf_reader(p);\n"
         "}"},
        {caller, *caller_graph,
         "void call_only_relay_caller(Record *p) {\n"
         "    (void)p->marker;\n"
         "    call_only_relay(p);\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "CallOnlyRelayDiscoversImplicitAbiFormals",
        "A leaf field read demands an ABI receiver through a relay whose body has no local register read. The "
        "semantic model must create the relay input port, bind both callsites, and project the leaf field into the "
        "outer caller.",
        report_functions, model,
        {"The call-only relay has no local input reads yet receives an exact symbolic RCX formal."},
        {"Both call_argument rows and both field projection hops preserve their matching callsite provenance."},
        {"The relay's RCX formal is inferred from an unrelated local instruction or loses the leaf field route."});
}

TEST(ClassRecoveryRegularTypeGraph, ProjectsFieldsTransitivelyAndStopsInsideRecursiveCallComponent) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t function_a_entry = 0x9d4000U;
    constexpr std::uint64_t function_b_entry = 0x9d5000U;
    constexpr std::uint64_t function_c_entry = 0x9d6000U;
    auto function_a = shared_helper_caller_fixture("projection_cycle_A", function_a_entry, function_b_entry);
    auto function_b = shared_helper_caller_fixture("projection_cycle_B", function_b_entry, function_c_entry);
    auto function_c = shared_helper_caller_fixture("projection_cycle_C", function_c_entry, function_a_entry);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    function_a.calling_convention_profile = **profile_result;
    function_b.calling_convention_profile = **profile_result;
    function_c.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    std::vector<GlobalDfgFunctionInput> cycle_inputs{function_a, function_b, function_c};
    const auto cycle_graphs = global_dfg->build_functions(cycle_inputs);
    ASSERT_TRUE(cycle_graphs) << cycle_graphs.error().message;
    ASSERT_EQ(cycle_graphs->size(), 3U);
    const auto model_result = semantic_service->build(*global_dfg, "field-projection-recursive-cycle-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    /// Checks whether a field's object view has a root owned by a selected function manifest.
    /// @param field Projected or local field whose owner view is inspected.
    /// @param function_key Stable function identity expected among the view roots.
    /// @return True only when at least one valid root belongs to the requested function.
    const auto field_view_belongs_to = [&](const SemanticFieldObservation& field, const auto& function_key) {
        return field.owner_group < model.object_groups.size() &&
               std::ranges::any_of(model.object_groups[field.owner_group].root_occurrences,
                   [&](std::uint32_t root) {
                       return root < model.occurrences.size() &&
                              model.occurrences[root].function_index < model.functions.size() &&
                              model.functions[model.occurrences[root].function_index].function == function_key;
                   });
    };
    /// Finds the unique field view projected from one row into a selected caller function.
    /// @param source_field_index Immediate parent row in the projection chain.
    /// @param caller_key Stable caller function identity represented by the projected owner group.
    /// @return Iterator to the unique matching view, or model.fields.end() if it is absent or ambiguous.
    const auto projected_view = [&](std::uint32_t source_field_index, const auto& caller_key) {
        auto found = model.fields.end();
        for (auto candidate = model.fields.begin(); candidate != model.fields.end(); ++candidate) {
            if (candidate->projection_source_field != std::optional<std::uint32_t>{source_field_index} ||
                !field_view_belongs_to(*candidate, caller_key))
                continue;
            if (found != model.fields.end())
                return model.fields.end();
            found = candidate;
        }
        return found;
    };
    /// Resolves the exact call-argument relation that supports one projected view.
    /// @param projected Field row retaining the call boundary and relation context.
    /// @return Matching relation iterator, or model.relations.end() for incomplete provenance.
    const auto supporting_binding = [&](const SemanticFieldObservation& projected) {
        return std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
                   relation.boundary_occurrence == projected.projection_call_occurrence &&
                   relation.source_occurrence == projected.projection_actual_occurrence &&
                   projected.projection_source_field &&
                   *projected.projection_source_field < model.fields.size() &&
                   std::ranges::find(
                       model.object_groups[model.fields[*projected.projection_source_field].owner_group].root_occurrences,
                       relation.destination_occurrence) !=
                   model.object_groups[model.fields[*projected.projection_source_field].owner_group].root_occurrences.end();
        });
    };
    /// Counts provenance links while rejecting a non-decreasing or cyclic field-row chain.
    /// @param field_index Candidate field row in the immutable model.
    /// @return Number of valid parent links; an invalid link returns the maximum uint32 sentinel.
    const auto projection_chain_depth = [&](std::uint32_t field_index) {
        std::uint32_t depth{};
        auto current = field_index;
        while (current < model.fields.size() && model.fields[current].projection_source_field) {
            const auto parent = *model.fields[current].projection_source_field;
            if (parent >= current)
                return std::numeric_limits<std::uint32_t>::max();
            current = parent;
            ++depth;
        }
        return current < model.fields.size() ? depth : std::numeric_limits<std::uint32_t>::max();
    };

    const auto leaf_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.projection_source_field && !field.is_write && field.byte_offset == 0x20 &&
               field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index < model.functions.size() &&
               model.functions[model.occurrences[field.operation_occurrence].function_index].function ==
                   function_c.function.key;
    });
    ASSERT_NE(leaf_field, model.fields.end())
        << "Function C's machine LOAD is the root source observation for the whole relay chain.";
    const auto leaf_index = static_cast<std::uint32_t>(leaf_field - model.fields.begin());
    const auto middle_view = projected_view(leaf_index, function_b.function.key);
    ASSERT_NE(middle_view, model.fields.end())
        << "The direct B -> C call must expose C's field in B's receiver view.";
    const auto middle_index = static_cast<std::uint32_t>(middle_view - model.fields.begin());
    const auto outer_view = projected_view(middle_index, function_a.function.key);
    ASSERT_NE(outer_view, model.fields.end())
        << "The A -> B boundary must propagate the existing B view rather than requiring a second machine LOAD.";
    const auto outer_index = static_cast<std::uint32_t>(outer_view - model.fields.begin());
    EXPECT_EQ(outer_view->projection_source_field, std::optional<std::uint32_t>{middle_index});
    EXPECT_EQ(outer_view->operation_occurrence, leaf_field->operation_occurrence)
        << "Every contextual row must still identify the original C machine operation.";
    EXPECT_EQ(leaf_field->byte_offset, 0x20);
    EXPECT_EQ(middle_view->byte_offset, 0x20);
    EXPECT_EQ(outer_view->byte_offset, 0x20);
    EXPECT_EQ(projection_chain_depth(leaf_index), 0U);
    EXPECT_EQ(projection_chain_depth(middle_index), 1U);
    EXPECT_EQ(projection_chain_depth(outer_index), 2U);

    const auto middle_binding = supporting_binding(*middle_view);
    const auto outer_binding = supporting_binding(*outer_view);
    ASSERT_NE(middle_binding, model.relations.end());
    ASSERT_NE(outer_binding, model.relations.end());
    EXPECT_TRUE(context_contains_conjunctive_child(model, middle_view->context_id, middle_binding->context_id));
    EXPECT_TRUE(context_contains_conjunctive_child(model, outer_view->context_id, outer_binding->context_id));
    EXPECT_EQ(model.occurrences[*middle_binding->boundary_occurrence].function_index,
              model.occurrences[middle_binding->source_occurrence].function_index)
        << "B -> C's call boundary and actual pointer must remain in B's scope.";
    EXPECT_EQ(model.occurrences[*outer_binding->boundary_occurrence].function_index,
              model.occurrences[outer_binding->source_occurrence].function_index)
        << "A -> B's call boundary and actual pointer must remain in A's scope.";

    EXPECT_TRUE(model.complete)
        << "An explicit recursive call component is a finite projection boundary, not a reason to truncate the model.";
    std::uint32_t maximum_observed_projection_depth{};
    for (std::uint32_t field_index = 0U; field_index < model.fields.size(); ++field_index)
        maximum_observed_projection_depth =
            std::max(maximum_observed_projection_depth, projection_chain_depth(field_index));
    EXPECT_LE(maximum_observed_projection_depth, 2U)
        << "No field may gain a third projection hop by circulating around A -> B -> C -> A.";
    EXPECT_GT(std::ranges::count_if(model.fields, [](const SemanticFieldObservation& field) {
                  return field.projection_source_field.has_value();
              }), 0U);

    const auto encoded = semantic_service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto restored = semantic_service->decode_snapshot(*encoded);
    ASSERT_TRUE(restored) << restored.error().message;
    const auto restored_middle = std::ranges::find_if((**restored).fields, [&](const SemanticFieldObservation& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{leaf_index} &&
               field_view_belongs_to(field, function_b.function.key) && field.byte_offset == 0x20;
    });
    ASSERT_NE(restored_middle, (**restored).fields.end())
        << "Snapshot reload must preserve C -> B as the immediate source link.";
    const auto restored_middle_index = static_cast<std::uint32_t>(restored_middle - (**restored).fields.begin());
    const auto restored_outer = std::ranges::find_if((**restored).fields, [&](const SemanticFieldObservation& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{restored_middle_index} &&
               field_view_belongs_to(field, function_a.function.key) && field.byte_offset == 0x20;
    });
    ASSERT_NE(restored_outer, (**restored).fields.end())
        << "Snapshot reload must preserve both call-boundary links of the transitive field view.";
    EXPECT_EQ(restored_outer->projection_source_field,
              std::optional<std::uint32_t>{restored_middle_index});

    const auto outer_graph = semantic_service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{outer_view->owner_group, outer_view->context_id});
    ASSERT_TRUE(outer_graph) << outer_graph.error().message;
    const auto outer_route = std::ranges::find_if(outer_graph->edges, [&](const auto& edge) {
        return edge.field_index == outer_index;
    });
    ASSERT_NE(outer_route, outer_graph->edges.end());
    if (leaf_field->context_id == std::numeric_limits<std::uint32_t>::max()) {
        EXPECT_FALSE(outer_route->projection_source_context_id)
            << "A source row without a local guard context must not acquire one through transitive projection.";
    } else {
        EXPECT_EQ(outer_route->projection_source_context_id,
                  std::optional<std::uint32_t>{leaf_field->context_id})
            << "The graph must follow the chain to C's original context instead of stopping at B's intermediate view.";
    }
    EXPECT_EQ(model.fields[outer_route->field_index].operation_occurrence, leaf_field->operation_occurrence)
        << "The outer graph route resolves to the original C operation through its projection chain.";

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        if (span.name != "class_recovery.field_projection")
            return false;
        const auto max_hops = std::ranges::find(span.attributes, "class_recovery.maximum_projection_hops",
                                                &telemetry::Field::key);
        const auto recursive_cuts = std::ranges::find(span.attributes, "class_recovery.recursive_projection_route_count",
                                                       &telemetry::Field::key);
        const auto recursive_functions = std::ranges::find(
            span.attributes, "class_recovery.recursive_call_component_function_count", &telemetry::Field::key);
        return max_hops != span.attributes.end() && recursive_cuts != span.attributes.end() &&
               recursive_functions != span.attributes.end() &&
               std::holds_alternative<std::int64_t>(max_hops->value) &&
               std::get<std::int64_t>(max_hops->value) == 2 &&
               std::holds_alternative<std::int64_t>(recursive_cuts->value) &&
               std::get<std::int64_t>(recursive_cuts->value) > 0 &&
               std::holds_alternative<std::int64_t>(recursive_functions->value) &&
               std::get<std::int64_t>(recursive_functions->value) == 3;
    })) << "Aggregate telemetry must expose the maximum transitive depth and the recursive routes cut for safety.";
    const auto call_scc_release_span = std::ranges::find(
        spans.spans(), "class_recovery.release_consumed_field_projection_call_scc_scratch",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(call_scc_release_span, spans.spans().end());
    /// Reads one integer call-SCC scratch metric and rejects absent or mistyped lifecycle telemetry.
    /// @param key Exact release attribute used to verify graph and traversal staging.
    /// @return The captured signed count, or no value when telemetry omitted or mistyped the attribute.
    const auto call_scc_release_count = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find_if(call_scc_release_span->attributes,
            [&](const telemetry::Field& candidate) { return candidate.key == key; });
        if (attribute == call_scc_release_span->attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&attribute->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    const auto call_scc_edges = call_scc_release_count(
        "class_recovery.field_projection_call_scc_scratch_release.edge_count");
    const auto call_scc_visited = call_scc_release_count(
        "class_recovery.field_projection_call_scc_scratch_release.visited_function_count");
    const auto call_scc_finish_order = call_scc_release_count(
        "class_recovery.field_projection_call_scc_scratch_release.finish_order_row_count");
    const auto call_scc_capacity = call_scc_release_count(
        "class_recovery.field_projection_call_scc_scratch_release.estimated_capacity_bytes");
    const auto call_scc_remaining_slots = call_scc_release_count(
        "class_recovery.field_projection_call_scc_scratch_release.remaining_slot_count");
    const auto call_scc_remaining_edges = call_scc_release_count(
        "class_recovery.field_projection_call_scc_scratch_release.remaining_edge_count");
    const auto retained_scc_functions = call_scc_release_count(
        "class_recovery.field_projection_call_scc_scratch_release.retained_component_function_count");
    const auto retained_scc_count = call_scc_release_count(
        "class_recovery.field_projection_call_scc_scratch_release.retained_component_count");
    ASSERT_TRUE(call_scc_edges);
    ASSERT_TRUE(call_scc_visited);
    ASSERT_TRUE(call_scc_finish_order);
    ASSERT_TRUE(call_scc_capacity);
    ASSERT_TRUE(call_scc_remaining_slots);
    ASSERT_TRUE(call_scc_remaining_edges);
    ASSERT_TRUE(retained_scc_functions);
    ASSERT_TRUE(retained_scc_count);
    EXPECT_EQ(*call_scc_edges, 3);
    EXPECT_EQ(*call_scc_visited, 3);
    EXPECT_EQ(*call_scc_finish_order, 3);
    EXPECT_GT(*call_scc_capacity, 0);
    EXPECT_EQ(*call_scc_remaining_slots, 0);
    EXPECT_EQ(*call_scc_remaining_edges, 0);
    EXPECT_EQ(*retained_scc_functions, 3)
        << "The call-to-component labels remain available for cycle-bounded field propagation.";
    EXPECT_EQ(*retained_scc_count, 1);
    const auto call_scc_release_strategy = std::ranges::find(
        call_scc_release_span->attributes, "class_recovery.field_projection_call_scc_scratch_release.strategy",
        &telemetry::Field::key);
    ASSERT_NE(call_scc_release_strategy, call_scc_release_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(call_scc_release_strategy->value));
    EXPECT_EQ(std::get<std::string>(call_scc_release_strategy->value),
              "swap_after_component_membership_and_recursion_flags_materialize");
    const auto component_index_release_span = std::ranges::find(
        spans.spans(), "class_recovery.release_consumed_field_projection_bookkeeping",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(component_index_release_span, spans.spans().end());
    /// Reads a signed count from the post-worklist release span and rejects missing or mistyped lifecycle metrics.
    /// @param key Exact component-index release attribute to inspect.
    /// @return The recorded count, or no value when telemetry omitted or mistyped the attribute.
    const auto component_index_release_count = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find_if(component_index_release_span->attributes,
            [&](const telemetry::Field& candidate) { return candidate.key == key; });
        if (attribute == component_index_release_span->attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&attribute->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    const auto released_component_functions = component_index_release_count(
        "class_recovery.field_projection_bookkeeping_release.call_component_function_count");
    const auto released_component_count = component_index_release_count(
        "class_recovery.field_projection_bookkeeping_release.call_component_count");
    const auto component_index_bytes = component_index_release_count(
        "class_recovery.field_projection_bookkeeping_release.estimated_capacity_bytes");
    ASSERT_TRUE(released_component_functions);
    ASSERT_TRUE(released_component_count);
    ASSERT_TRUE(component_index_bytes);
    EXPECT_EQ(*released_component_functions, 3)
        << "All recursive call-component labels stay available until the bounded projection walk is complete.";
    EXPECT_EQ(*released_component_count, 1)
        << "The single recursive component size is consumed by the cycle cutoff before release.";
    EXPECT_GT(*component_index_bytes, 0);
    for (const auto key : {
             "class_recovery.field_projection_bookkeeping_release.remaining_call_component_function_count",
             "class_recovery.field_projection_bookkeeping_release.remaining_call_component_count"}) {
        const auto remaining_rows = component_index_release_count(key);
        ASSERT_TRUE(remaining_rows) << key;
        EXPECT_EQ(*remaining_rows, 0) << key;
    }
    const auto membership_matches_manifest = std::ranges::find(
        component_index_release_span->attributes,
        "class_recovery.field_projection_bookkeeping_release.component_membership_matches_function_manifest",
        &telemetry::Field::key);
    ASSERT_NE(membership_matches_manifest, component_index_release_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(membership_matches_manifest->value));
    EXPECT_TRUE(std::get<bool>(membership_matches_manifest->value));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [&](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            log.message != "Released consumed field-projection bookkeeping")
            return false;
        const auto functions = std::ranges::find(log.fields, "call_component_function_count", &telemetry::Field::key);
        const auto components = std::ranges::find(log.fields, "call_component_count", &telemetry::Field::key);
        const auto remaining_functions = std::ranges::find(
            log.fields, "remaining_call_component_function_count", &telemetry::Field::key);
        const auto remaining_components = std::ranges::find(
            log.fields, "remaining_call_component_count", &telemetry::Field::key);
        return functions != log.fields.end() && std::get_if<std::int64_t>(&functions->value) != nullptr &&
               *std::get_if<std::int64_t>(&functions->value) == *released_component_functions &&
               components != log.fields.end() && std::get_if<std::int64_t>(&components->value) != nullptr &&
               *std::get_if<std::int64_t>(&components->value) == *released_component_count &&
               remaining_functions != log.fields.end() &&
               std::get_if<std::int64_t>(&remaining_functions->value) != nullptr &&
               *std::get_if<std::int64_t>(&remaining_functions->value) == 0 &&
               remaining_components != log.fields.end() &&
               std::get_if<std::int64_t>(&remaining_components->value) != nullptr &&
               *std::get_if<std::int64_t>(&remaining_components->value) == 0;
    })) << "The release log must confirm the component summaries survive through the walk and are then reclaimed.";
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [&](const telemetry::CapturedDiagnosticLog& log) {
        if (log.component != "class_recovery" ||
            log.message != "Released field-projection call-SCC traversal scratch")
            return false;
        const auto edges = std::ranges::find(log.fields, "edge_count", &telemetry::Field::key);
        const auto remaining = std::ranges::find(log.fields, "remaining_slot_count", &telemetry::Field::key);
        const auto components = std::ranges::find(log.fields, "retained_component_count", &telemetry::Field::key);
        return edges != log.fields.end() && std::get_if<std::int64_t>(&edges->value) != nullptr &&
               *std::get_if<std::int64_t>(&edges->value) == *call_scc_edges &&
               remaining != log.fields.end() && std::get_if<std::int64_t>(&remaining->value) != nullptr &&
               *std::get_if<std::int64_t>(&remaining->value) == *call_scc_remaining_slots &&
               components != log.fields.end() && std::get_if<std::int64_t>(&components->value) != nullptr &&
               *std::get_if<std::int64_t>(&components->value) == *retained_scc_count;
    })) << "The release log must preserve the populated recursive SCC and zeroed traversal scratch counts.";

    std::vector<SemanticReportFunction> report_functions{
        {function_a, (*cycle_graphs)[0], "void projection_cycle_A(Node *p) { read p->marker; projection_cycle_B(p); }"},
        {function_b, (*cycle_graphs)[1], "void projection_cycle_B(Node *p) { read p->marker; projection_cycle_C(p); }"},
        {function_c, (*cycle_graphs)[2], "void projection_cycle_C(Node *p) { read p->marker; projection_cycle_A(p); }"},
    };
    verify_semantic_reports(
        *global_dfg, "RegularTypeGraphTransitiveCycleSafeFieldProjection",
        "Three functions form the recursive call cycle A -> B -> C -> A. Each reads a local marker and forwards "
        "the same receiver. A field observed in C must be visible in B and then A through two distinct callsite "
        "views, while the recursive SCC boundary prevents a third lap. The report keeps each view connected to "
        "the original machine LOAD and labels its immediate call provenance.",
        report_functions, model,
        {"Function C's original marker LOAD is projected through B into A with one provenance link per callsite.",
         "All caller views retain the original C operation, object-relative offset, and weakest route certainty.",
         "Snapshot serialization preserves the complete ordered chain and reload validates every call boundary.",
         "The regular type graph resolves the outer view to the root machine operation and preserves its original context when present."},
        {"Projected field rows are contextual views; they do not fabricate additional machine LOAD operations."},
        {"Do not conjoin independent function-local guard predicates or circulate contextual rows around a call SCC."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true);
}

/// Projects a field through an exact COPY followed by a constant receiver adjustment and checks both range indexes.
/// The route must compose the COPY's identity-preserving bit transfer with address arithmetic while keeping the
/// adjusted pointer distinct from the original object root; telemetry proves both incoming indexes were queried.
TEST(ClassRecoveryRegularTypeGraph, CompactIncomingIndexesPreserveCopyAndAdjustorTraversal) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t caller_entry = 0x9d8000U;
    constexpr std::uint64_t callee_entry = 0x9d9000U;
    auto caller = exact_copy_adjustor_caller_fixture(caller_entry, callee_entry);
    auto callee = affine_receiver_callee_fixture(callee_entry);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    caller.calling_convention_profile = **profile_result;
    callee.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    recode::services::class_recovery::SemanticQueryIndexSpillOptions spill_options;
    spill_options.maximum_resident_bytes = 0U;
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service(spill_options);
    const std::vector<GlobalDfgFunctionInput> inputs{caller, callee};
    const auto graph_result = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    ASSERT_EQ(graph_result->size(), 2U);
    const auto model_result = semantic_service->build(*global_dfg, "compact-projection-incoming-index-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto type_evidence_spill_span = std::ranges::find(
        spans.spans(), "class_recovery.type_evidence_pre_index_spill",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(type_evidence_spill_span, spans.spans().end());
    /// Reads one integer residency metric from the pre-index type-evidence release span.
    /// @param key Exact span attribute that describes the early spill boundary.
    /// @return The signed metric when present with the expected type.
    const auto early_spill_integer = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto found = std::ranges::find(type_evidence_spill_span->attributes, key, &telemetry::Field::key);
        if (found == type_evidence_spill_span->attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&found->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    const auto early_spill_rows = early_spill_integer("class_recovery.type_evidence_pre_index_spill.row_count");
    const auto early_spill_before = early_spill_integer("class_recovery.type_evidence_pre_index_spill.resident_bytes_before");
    const auto early_spill_after = early_spill_integer("class_recovery.type_evidence_pre_index_spill.resident_bytes_after");
    const auto early_spill_backed = early_spill_integer("class_recovery.type_evidence_pre_index_spill.backed_bytes_after");
    const auto early_spill_bytes = early_spill_integer("class_recovery.type_evidence_pre_index_spill.new_spill_bytes");
    ASSERT_TRUE(early_spill_rows.has_value());
    ASSERT_TRUE(early_spill_before.has_value());
    ASSERT_TRUE(early_spill_after.has_value());
    ASSERT_TRUE(early_spill_backed.has_value());
    ASSERT_TRUE(early_spill_bytes.has_value());
    EXPECT_GT(*early_spill_rows, 0);
    EXPECT_GT(*early_spill_before, 0);
    EXPECT_EQ(*early_spill_after, 0);
    EXPECT_GT(*early_spill_backed, 0);
    EXPECT_GT(*early_spill_bytes, 0);
    EXPECT_TRUE(std::ranges::any_of(type_evidence_spill_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.type_evidence_pre_index_spill.page_backed_after" &&
               std::holds_alternative<bool>(field.value) && std::get<bool>(field.value);
    }));
    EXPECT_TRUE(std::ranges::any_of(type_evidence_spill_span->attributes, [](const telemetry::Field& field) {
        return field.key == "class_recovery.type_evidence_pre_index_spill.last_consumer" &&
               std::holds_alternative<std::string>(field.value) &&
               std::get<std::string>(field.value) ==
                   "final_type_constraints_and_pointer_width_index";
    }));
    EXPECT_TRUE(model.type_evidence.is_paged_backed())
        << "The finalized facts must remain available from bounded pages after build-time projection.";
    const auto first_type_evidence = model.type_evidence.read(0U);
    ASSERT_TRUE(first_type_evidence) << first_type_evidence.error().message;

    const auto type_evidence_spill_log = std::ranges::find_if(logs.logs(), [](const auto& log) {
        return log.component == "class_recovery" &&
               log.message == "Released finalized type-evidence rows before query-index construction";
    });
    ASSERT_NE(type_evidence_spill_log, logs.logs().end())
        << "The residency transition should also be visible in structured lifecycle logs.";

    /// Resolves a function key to the dense function row used by semantic occurrences.
    /// @param key Stable function identity published by the semantic model.
    /// @return Dense function index, or UINT32_MAX when the fixture was not admitted.
    const auto function_index_for = [&](const auto& key) {
        const auto found = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        return found == model.functions.end()
            ? std::numeric_limits<std::uint32_t>::max()
            : static_cast<std::uint32_t>(found - model.functions.begin());
    };
    const auto caller_function_index = function_index_for(caller.function.key);
    const auto callee_function_index = function_index_for(callee.function.key);
    ASSERT_NE(caller_function_index, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(callee_function_index, std::numeric_limits<std::uint32_t>::max());

    const auto callee_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.projection_source_field && !field.is_write && field.byte_offset == 0x08 &&
               field.access_width_bytes == 4U && field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == callee_function_index;
    });
    ASSERT_NE(callee_field, model.fields.end()) << "The callee LOAD remains the root field observation.";
    const auto callee_field_index = static_cast<std::uint32_t>(callee_field - model.fields.begin());
    const auto projected_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{callee_field_index} &&
               field.operation_occurrence == callee_field->operation_occurrence &&
               field.owner_group < model.object_groups.size() && field.byte_offset == 0x10 &&
               model.occurrences[field.operation_occurrence].function_index == callee_function_index;
    });
    ASSERT_NE(projected_field, model.fields.end())
        << "The caller's +0x08 receiver adjustment composes with the callee's +0x08 field offset.";
    ASSERT_TRUE(projected_field->projection_byte_displacement.has_value());
    EXPECT_EQ(*projected_field->projection_byte_displacement, 0x08);
    EXPECT_TRUE(projected_field->address_terms.empty());

    const auto receiver_binding = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.boundary_occurrence == projected_field->projection_call_occurrence &&
               relation.source_occurrence == projected_field->projection_actual_occurrence;
    });
    ASSERT_NE(receiver_binding, model.relations.end());
    EXPECT_TRUE(context_contains_conjunctive_child(model, projected_field->context_id,
                                                   receiver_binding->context_id));
    ASSERT_TRUE(receiver_binding->destination_bits.has_value());
    EXPECT_TRUE(std::ranges::any_of(model.type_evidence, [&](const SemanticTypeEvidence& evidence) {
        return evidence.subject_occurrence == receiver_binding->destination_occurrence &&
               evidence.kind == SemanticTypeKind::data_pointer &&
               evidence.bit_width == receiver_binding->destination_bits->end_bit;
    })) << "The selected formal width must agree with the exact receiver call-binding range.";
    const auto exact_copy = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits && relation.destination_occurrence ==
                   receiver_binding->source_occurrence && relation.source_bits && relation.destination_bits &&
               relation.source_bits->begin_bit == relation.destination_bits->begin_bit &&
               relation.source_bits->end_bit == relation.destination_bits->end_bit &&
               model.occurrences[relation.source_occurrence].function_index == caller_function_index;
    });
    ASSERT_NE(exact_copy, model.relations.end())
        << "The call receiver's RCX definition must expose an exact COPY predecessor.";
    const auto address_step = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::address_expression && relation.boundary_occurrence ==
                   receiver_binding->boundary_occurrence && relation.context_id == receiver_binding->context_id &&
               relation.destination_occurrence == exact_copy->source_occurrence &&
               relation.byte_displacement == std::optional<std::int64_t>{0x08};
    });
    ASSERT_NE(address_step, model.relations.end())
        << "The adjusted pointer remains a contextual address step, not an exact object alias.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        const bool joins_original_root_and_adjusted_receiver =
            (relation.source_occurrence == address_step->source_occurrence &&
             relation.destination_occurrence == receiver_binding->source_occurrence) ||
            (relation.destination_occurrence == address_step->source_occurrence &&
             relation.source_occurrence == receiver_binding->source_occurrence);
        return joins_original_root_and_adjusted_receiver &&
               (relation.kind == SemanticRelationKind::exact_bits ||
                relation.kind == SemanticRelationKind::same_object);
    })) << "Composing an exact COPY must not turn the preceding addition into object identity.";

    /// Reads one integer value from a structured telemetry field range without accepting a type mismatch.
    /// @param fields Span attributes or diagnostic fields whose structured values are inspected.
    /// @param key Exact telemetry attribute name expected by the assertion.
    /// @return Integer value when the field exists and has the expected numeric type.
    const auto integer_field_value = [](const auto& fields, std::string_view key)
        -> std::optional<std::int64_t> {
        const auto found = std::ranges::find(fields, key, &telemetry::Field::key);
        if (found == fields.end() || !std::holds_alternative<std::int64_t>(found->value))
            return std::nullopt;
        return std::get<std::int64_t>(found->value);
    };
    /// Checks whether a captured span contains one Boolean residency/order contract with its expected value.
    /// @param record Captured span whose attributes are inspected.
    /// @param key Exact attribute key emitted by the field-projection stage.
    /// @param expected Boolean value required by the test contract.
    /// @return True when the key exists as a Boolean and equals expected.
    const auto has_boolean_attribute = [](const auto& record, std::string_view key, bool expected) {
        const auto found = std::ranges::find(record.attributes, key, &telemetry::Field::key);
        return found != record.attributes.end() && std::holds_alternative<bool>(found->value) &&
               std::get<bool>(found->value) == expected;
    };
    const auto projection_span = std::ranges::find(spans.spans(), "class_recovery.field_projection",
                                                    &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(projection_span, spans.spans().end());
    const auto exact_candidates = integer_field_value(projection_span->attributes,
        "class_recovery.exact_incoming_relation_candidate_count");
    const auto address_candidates = integer_field_value(projection_span->attributes,
        "class_recovery.address_incoming_relation_candidate_count");
    const auto exact_hits = integer_field_value(projection_span->attributes,
        "class_recovery.exact_incoming_lookup_hit_count");
    const auto address_hits = integer_field_value(projection_span->attributes,
        "class_recovery.address_incoming_lookup_hit_count");
    const auto exact_lookups = integer_field_value(projection_span->attributes,
        "class_recovery.exact_incoming_lookup_count");
    const auto exact_misses = integer_field_value(projection_span->attributes,
        "class_recovery.exact_incoming_lookup_miss_count");
    const auto address_lookups = integer_field_value(projection_span->attributes,
        "class_recovery.address_incoming_lookup_count");
    const auto address_misses = integer_field_value(projection_span->attributes,
        "class_recovery.address_incoming_lookup_miss_count");
    const auto temporary_bytes = integer_field_value(projection_span->attributes,
        "class_recovery.incoming_relation_index_capacity_bytes_before_release");
    const auto pointer_width_candidates = integer_field_value(projection_span->attributes,
        "class_recovery.pointer_width_candidate_count");
    const auto pointer_width_rows = integer_field_value(projection_span->attributes,
        "class_recovery.pointer_width_index_row_count");
    const auto pointer_width_duplicates = integer_field_value(projection_span->attributes,
        "class_recovery.pointer_width_duplicate_candidate_count");
    const auto pointer_width_map_nodes_avoided = integer_field_value(projection_span->attributes,
        "class_recovery.pointer_width_index_map_nodes_avoided");
    const auto pointer_width_lookups = integer_field_value(projection_span->attributes,
        "class_recovery.pointer_width_lookup_count");
    const auto pointer_width_hits = integer_field_value(projection_span->attributes,
        "class_recovery.pointer_width_lookup_hit_count");
    const auto pointer_width_misses = integer_field_value(projection_span->attributes,
        "class_recovery.pointer_width_lookup_miss_count");
    const auto pointer_width_bytes = integer_field_value(projection_span->attributes,
        "class_recovery.pointer_width_index_capacity_bytes_before_release");
    const auto eligible_field_rows = integer_field_value(projection_span->attributes,
        "class_recovery.eligible_field_index_row_count");
    const auto eligible_field_candidates = integer_field_value(projection_span->attributes,
        "class_recovery.eligible_callee_field_count");
    const auto eligible_field_formals = integer_field_value(projection_span->attributes,
        "class_recovery.eligible_field_index_formal_count");
    const auto eligible_field_visits = integer_field_value(projection_span->attributes,
        "class_recovery.eligible_field_index_visit_count");
    const auto eligible_field_capacity = integer_field_value(projection_span->attributes,
        "class_recovery.eligible_field_index_capacity_bytes_before_release");
    const auto projection_binding_candidates = integer_field_value(projection_span->attributes,
        "class_recovery.projection_binding_index_candidate_count");
    const auto projection_binding_rows = integer_field_value(projection_span->attributes,
        "class_recovery.projection_binding_index_row_count");
    const auto projection_binding_formals = integer_field_value(projection_span->attributes,
        "class_recovery.projection_binding_index_formal_count");
    const auto projection_binding_lookups = integer_field_value(projection_span->attributes,
        "class_recovery.projection_binding_index_lookup_count");
    const auto projection_binding_lookup_hits = integer_field_value(projection_span->attributes,
        "class_recovery.projection_binding_index_lookup_hit_count");
    const auto projection_binding_lookup_misses = integer_field_value(projection_span->attributes,
        "class_recovery.projection_binding_index_lookup_miss_count");
    const auto projection_binding_visits = integer_field_value(projection_span->attributes,
        "class_recovery.projection_binding_index_visit_count");
    const auto projection_binding_capacity = integer_field_value(projection_span->attributes,
        "class_recovery.projection_binding_index_capacity_bytes_before_release");
    ASSERT_TRUE(exact_candidates.has_value());
    ASSERT_TRUE(address_candidates.has_value());
    ASSERT_TRUE(exact_hits.has_value());
    ASSERT_TRUE(address_hits.has_value());
    ASSERT_TRUE(exact_lookups.has_value());
    ASSERT_TRUE(exact_misses.has_value());
    ASSERT_TRUE(address_lookups.has_value());
    ASSERT_TRUE(address_misses.has_value());
    ASSERT_TRUE(temporary_bytes.has_value());
    ASSERT_TRUE(pointer_width_candidates.has_value());
    ASSERT_TRUE(pointer_width_rows.has_value());
    ASSERT_TRUE(pointer_width_duplicates.has_value());
    ASSERT_TRUE(pointer_width_map_nodes_avoided.has_value());
    ASSERT_TRUE(pointer_width_lookups.has_value());
    ASSERT_TRUE(pointer_width_hits.has_value());
    ASSERT_TRUE(pointer_width_misses.has_value());
    ASSERT_TRUE(pointer_width_bytes.has_value());
    ASSERT_TRUE(eligible_field_rows.has_value());
    ASSERT_TRUE(eligible_field_candidates.has_value());
    ASSERT_TRUE(eligible_field_formals.has_value());
    ASSERT_TRUE(eligible_field_visits.has_value());
    ASSERT_TRUE(eligible_field_capacity.has_value());
    ASSERT_TRUE(projection_binding_candidates.has_value());
    ASSERT_TRUE(projection_binding_rows.has_value());
    ASSERT_TRUE(projection_binding_formals.has_value());
    ASSERT_TRUE(projection_binding_lookups.has_value());
    ASSERT_TRUE(projection_binding_lookup_hits.has_value());
    ASSERT_TRUE(projection_binding_lookup_misses.has_value());
    ASSERT_TRUE(projection_binding_visits.has_value());
    ASSERT_TRUE(projection_binding_capacity.has_value());
    EXPECT_GT(*exact_candidates, 0);
    EXPECT_GT(*address_candidates, 0);
    EXPECT_GT(*exact_hits, 0) << "Backward receiver tracing must resolve the COPY predecessor range.";
    EXPECT_GT(*address_hits, 0) << "Backward receiver tracing must resolve the constant-adjustment range.";
    EXPECT_EQ(*exact_lookups, *exact_hits + *exact_misses);
    EXPECT_EQ(*address_lookups, *address_hits + *address_misses);
    EXPECT_GT(*temporary_bytes, 0);
    EXPECT_GE(*pointer_width_candidates, *pointer_width_rows);
    EXPECT_EQ(*pointer_width_rows + *pointer_width_duplicates, *pointer_width_candidates);
    EXPECT_EQ(*pointer_width_map_nodes_avoided, *pointer_width_rows);
    EXPECT_GT(*pointer_width_lookups, 0);
    EXPECT_GT(*pointer_width_hits, 0) << "The call receiver must be qualified by its pointer-width evidence.";
    EXPECT_EQ(*pointer_width_lookups, *pointer_width_hits + *pointer_width_misses);
    EXPECT_GT(*pointer_width_bytes, 0);
    EXPECT_EQ(*eligible_field_rows, *eligible_field_candidates);
    EXPECT_GT(*eligible_field_formals, 0);
    EXPECT_GT(*eligible_field_visits, 0);
    EXPECT_GT(*eligible_field_capacity, 0);
    EXPECT_GT(*projection_binding_candidates, 0);
    EXPECT_EQ(*projection_binding_candidates, *projection_binding_rows)
        << "Every qualifying call-binding row is retained, including any repeated route rows.";
    EXPECT_GT(*projection_binding_formals, 0);
    EXPECT_GT(*projection_binding_lookups, 0);
    EXPECT_GT(*projection_binding_lookup_hits, 0);
    EXPECT_EQ(*projection_binding_lookups,
              *projection_binding_lookup_hits + *projection_binding_lookup_misses);
    EXPECT_GT(*projection_binding_visits, 0);
    EXPECT_GT(*projection_binding_capacity, 0);
    EXPECT_TRUE(has_boolean_attribute(*projection_span,
        "class_recovery.incoming_relation_order_preserved", true));
    EXPECT_TRUE(has_boolean_attribute(*projection_span,
        "class_recovery.incoming_relation_index_released", true));
    EXPECT_TRUE(has_boolean_attribute(*projection_span,
        "class_recovery.pointer_width_index_released", true));
    EXPECT_TRUE(has_boolean_attribute(*projection_span,
        "class_recovery.eligible_field_index_released", true));
    EXPECT_TRUE(has_boolean_attribute(*projection_span,
        "class_recovery.projection_binding_index_released", true));

    const auto index_log = std::ranges::find_if(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Built and released field-projection incoming-relation indexes";
    });
    ASSERT_NE(index_log, logs.logs().end()) << "Index residency must be visible as one bounded lifecycle event.";
    const auto logged_exact_hits = integer_field_value(index_log->fields, "exact_lookup_hits");
    const auto logged_address_hits = integer_field_value(index_log->fields, "address_lookup_hits");
    ASSERT_TRUE(logged_exact_hits.has_value());
    ASSERT_TRUE(logged_address_hits.has_value());
    EXPECT_EQ(*logged_exact_hits, *exact_hits);
    EXPECT_EQ(*logged_address_hits, *address_hits);

    const auto pointer_width_log = std::ranges::find_if(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Built and released field-projection pointer-width index";
    });
    ASSERT_NE(pointer_width_log, logs.logs().end())
        << "The first-evidence selection and temporary-index release must be visible in one lifecycle event.";
    const auto logged_pointer_width_lookups = integer_field_value(pointer_width_log->fields, "lookup_count");
    const auto logged_pointer_width_hits = integer_field_value(pointer_width_log->fields, "lookup_hits");
    ASSERT_TRUE(logged_pointer_width_lookups.has_value());
    ASSERT_TRUE(logged_pointer_width_hits.has_value());
    EXPECT_EQ(*logged_pointer_width_lookups, *pointer_width_lookups);
    EXPECT_EQ(*logged_pointer_width_hits, *pointer_width_hits);

    const auto formal_index_log = std::ranges::find_if(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Built and released field-projection formal range indexes";
    });
    ASSERT_NE(formal_index_log, logs.logs().end())
        << "Per-formal range compaction and both release boundaries are summarized in one stage log.";
    const auto logged_binding_lookups = integer_field_value(formal_index_log->fields, "binding_lookup_count");
    const auto logged_binding_hits = integer_field_value(formal_index_log->fields, "binding_lookup_hits");
    ASSERT_TRUE(logged_binding_lookups.has_value());
    ASSERT_TRUE(logged_binding_hits.has_value());
    EXPECT_EQ(*logged_binding_lookups, *projection_binding_lookups);
    EXPECT_EQ(*logged_binding_hits, *projection_binding_lookup_hits);
}

/// Projects a callee field through a caller's indexed receiver without converting arithmetic into object equality.
/// The caller selects `base + index * 0x20`, copies that pointer into RCX, and calls a helper that reads `RCX + 8`.
/// The semantic field view must retain both the constant field offset and the caller's exact affine index term.
TEST(ClassRecoveryRegularTypeGraph, ProjectsFieldThroughAffineCallReceiverWithIndexProvenance) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t caller_entry = 0x9e0000U;
    constexpr std::uint64_t callee_entry = 0x9e1000U;
    auto caller = affine_receiver_caller_fixture(caller_entry, callee_entry);
    auto callee = affine_receiver_callee_fixture(callee_entry);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    caller.calling_convention_profile = **profile_result;
    callee.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const std::vector<GlobalDfgFunctionInput> inputs{caller, callee};
    const auto graph_result = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    ASSERT_EQ(graph_result->size(), 2U);
    const auto model_result = semantic_service->build(*global_dfg, "affine-call-receiver-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    /// Resolves a function identity to its deterministic manifest index.
    /// @param key Stable function key retained by the graph and semantic manifest.
    /// @return Function index, or UINT32_MAX when the fixture was not indexed.
    const auto function_index_for = [&](const auto& key) {
        const auto function = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        return function == model.functions.end()
            ? std::numeric_limits<std::uint32_t>::max()
            : static_cast<std::uint32_t>(function - model.functions.begin());
    };
    const auto caller_function_index = function_index_for(caller.function.key);
    const auto callee_function_index = function_index_for(callee.function.key);
    ASSERT_NE(caller_function_index, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(callee_function_index, std::numeric_limits<std::uint32_t>::max());

    const auto callee_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.projection_source_field && !field.is_write && field.byte_offset == 0x08 &&
               field.access_width_bytes == 4U &&
               field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == callee_function_index;
    });
    ASSERT_NE(callee_field, model.fields.end()) << "The helper's original machine LOAD must remain the projection source.";
    const auto callee_field_index = static_cast<std::uint32_t>(callee_field - model.fields.begin());
    const auto caller_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{callee_field_index} &&
               field.operation_occurrence == callee_field->operation_occurrence &&
               field.owner_group < model.object_groups.size() &&
               model.occurrences[field.operation_occurrence].function_index == callee_function_index &&
               field.byte_offset == 0x08 && field.access_width_bytes == 4U;
    });
    ASSERT_NE(caller_field, model.fields.end())
        << "The helper's +8 field must project into the caller's indexed receiver view.";
    const auto caller_field_index = static_cast<std::uint32_t>(caller_field - model.fields.begin());

    const auto local_marker = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.projection_source_field && field.owner_group < model.object_groups.size() &&
               field.byte_offset == 0x04 && field.access_width_bytes == 4U &&
               model.occurrences[field.operation_occurrence].function_index == caller_function_index;
    });
    ASSERT_NE(local_marker, model.fields.end())
        << "The local marker read anchors the caller's complete-object group independently of the call projection.";
    EXPECT_EQ(caller_field->owner_group, local_marker->owner_group);
    ASSERT_EQ(caller_field->address_terms.size(), 1U);
    EXPECT_EQ(caller_field->array_stride_bytes, std::optional<std::int64_t>{0x20});
    EXPECT_EQ(caller_field->address_terms.front().stride_bytes, 0x20);

    const auto caller_graph_entry = std::ranges::find_if(*graph_result, [&](const auto& graph) {
        return graph->function == caller.function.key;
    });
    ASSERT_NE(caller_graph_entry, graph_result->end());
    const auto caller_graph_ptr = *caller_graph_entry;
    const auto& caller_graph = *caller_graph_ptr;
    const auto index_value = std::ranges::find_if(caller_graph.values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry &&
               value.storage && *value.storage == storage("register", 0x10U, 4U);
    });
    ASSERT_NE(index_value, caller_graph.values.end()) << "PTRADD must retain the caller's RDX entry index.";
    const auto index_occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& value) {
        return value.function_index == caller_function_index && value.kind == SemanticNodeKind::value &&
               value.local_id == index_value->id;
    });
    ASSERT_NE(index_occurrence, model.occurrences.end());
    EXPECT_EQ(caller_field->address_terms.front().index_occurrence,
              static_cast<std::uint32_t>(index_occurrence - model.occurrences.begin()));

    const auto receiver_binding = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.boundary_occurrence == caller_field->projection_call_occurrence &&
               relation.source_occurrence == caller_field->projection_actual_occurrence;
    });
    ASSERT_NE(receiver_binding, model.relations.end());
    EXPECT_TRUE(context_contains_conjunctive_child(model, caller_field->context_id,
                                                   receiver_binding->context_id));
    EXPECT_EQ(caller_field->strength, receiver_binding->strength)
        << "A projected field inherits the resolver's call certainty instead of strengthening it.";
    const auto caller_root = std::ranges::find_if(
        model.object_groups[caller_field->owner_group].root_occurrences, [&](std::uint32_t root) {
            return root < model.occurrences.size() &&
                   model.occurrences[root].function_index == caller_function_index &&
                   model.occurrences[root].local_id != caller_field->projection_actual_occurrence.value_or(0U);
        });
    ASSERT_NE(caller_root, model.object_groups[caller_field->owner_group].root_occurrences.end());
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        const auto connects_root_and_computed_receiver =
            (relation.source_occurrence == *caller_root &&
             relation.destination_occurrence == *caller_field->projection_actual_occurrence) ||
            (relation.destination_occurrence == *caller_root &&
             relation.source_occurrence == *caller_field->projection_actual_occurrence);
        return connects_root_and_computed_receiver &&
               (relation.kind == SemanticRelationKind::exact_bits ||
                relation.kind == SemanticRelationKind::same_object);
    })) << "Index arithmetic creates a derived address view, never an exact-copy or same-object proof.";

    const auto type_graph = semantic_service->query_regular_type_graph(
        model, SemanticRegularTypeGraphQuery{caller_field->owner_group, caller_field->context_id});
    ASSERT_TRUE(type_graph) << type_graph.error().message;
    EXPECT_TRUE(std::ranges::any_of(type_graph->edges, [&](const SemanticRegularTypeGraphEdge& edge) {
        return edge.field_index == caller_field_index;
    })) << "The public recursive type-shape graph must expose the affine projected field route.";

    const auto encoded = semantic_service->encode_snapshot(model);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto restored = semantic_service->decode_snapshot(*encoded);
    ASSERT_TRUE(restored) << restored.error().message;
    const auto restored_field = std::ranges::find_if((**restored).fields, [&](const SemanticFieldObservation& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{callee_field_index} &&
               field.operation_occurrence == callee_field->operation_occurrence &&
               field.owner_group == caller_field->owner_group;
    });
    ASSERT_NE(restored_field, (**restored).fields.end());
    ASSERT_EQ(restored_field->address_terms.size(), 1U);
    EXPECT_EQ(restored_field->address_terms.front().index_occurrence,
              caller_field->address_terms.front().index_occurrence);
    EXPECT_EQ(restored_field->address_terms.front().stride_bytes, 0x20);

    const auto callee_graph_entry = std::ranges::find_if(*graph_result, [&](const auto& graph) {
        return graph->function == callee.function.key;
    });
    ASSERT_NE(callee_graph_entry, graph_result->end());
    const auto callee_graph_ptr = *callee_graph_entry;
    const auto& callee_graph = *callee_graph_ptr;
    const std::vector<SemanticReportFunction> report_functions{
        {caller, caller_graph_ptr,
         "struct Record { unsigned int reserved; unsigned int marker; unsigned int payload; "
         "unsigned char tail[0x14]; };\n"
         "void affine_receiver_indexed_caller(Record *base, unsigned int index) {\n"
         "    (void)base->marker;\n"
         "    affine_receiver_field_reader((Record *)((char *)base + index * 0x20));\n"
         "}"},
        {callee, callee_graph_ptr,
         "unsigned int affine_receiver_field_reader(Record *receiver) {\n"
         "    return receiver->payload;\n"
         "}"},
    };
    const auto graph_section = render_regular_type_graph_section(model, *type_graph, report_functions);
    verify_semantic_reports(
        *global_dfg, "RegularTypeGraphAffineCallReceiverProjection",
        "The caller selects an element using `base + index * 0x20`, copies that computed pointer into RCX, and invokes "
        "a helper that reads four bytes at receiver offset +0x08. The semantic index must expose the caller-relative "
        "field equation while keeping the arithmetic dependency distinct from value identity.",
        report_functions, model,
        {"The helper's original +0x08 LOAD remains the provenance source for the caller field view.",
         "The caller projection preserves its RDX index occurrence and exact 0x20-byte element stride.",
         "The regular type-shape query and snapshot round-trip retain the affine field coordinates.",
         "No ExactBits or SameObject relation equates the base pointer with the computed indexed receiver."},
        {"The projected byte offset is +0x08 and its address equation includes the caller's symbolic index."},
        {"An affine receiver formula is coordinate evidence only; it is not a nominal type or object-identity proof."},
        {}, {}, {}, std::numeric_limits<std::size_t>::max(), {}, true, graph_section);

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        if (span.name != "class_recovery.field_projection")
            return false;
        const auto routes = std::ranges::find(span.attributes, "class_recovery.affine_receiver_expression_count",
                                              &telemetry::Field::key);
        const auto fields = std::ranges::find(span.attributes, "class_recovery.projected_affine_field_count",
                                              &telemetry::Field::key);
        return routes != span.attributes.end() && fields != span.attributes.end() &&
               std::holds_alternative<std::int64_t>(routes->value) &&
               std::get<std::int64_t>(routes->value) == 1 &&
               std::holds_alternative<std::int64_t>(fields->value) &&
               std::get<std::int64_t>(fields->value) == 1;
    })) << "Affine receiver and field projection counts are emitted as bounded stage-level telemetry.";
    const auto affine_build_log = std::ranges::find_if(logs.logs(), [](const auto& log) {
        return log.component == "class_recovery" &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   return field.key == "projected_affine_field_count";
               });
    });
    ASSERT_NE(affine_build_log, logs.logs().end())
        << "The build lifecycle log must include the bounded affine projection aggregate.";
    const auto projected_affine_log_count = std::ranges::find(
        affine_build_log->fields, "projected_affine_field_count", &telemetry::Field::key);
    ASSERT_NE(projected_affine_log_count, affine_build_log->fields.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(projected_affine_log_count->value));
    EXPECT_GE(std::get<std::int64_t>(projected_affine_log_count->value), 1)
        << "The build lifecycle log summarizes computed-receiver projections without per-operation details.";

    // The indexed call receiver is staging-only: its root and index terms must survive in the projected field and
    // snapshot, while the call-binding lookup map itself must be empty before field projection completes.
    /// Reads an integer-valued telemetry field while rejecting absent or differently typed attributes.
    /// @param fields Captured span attributes or structured-log fields to inspect.
    /// @param key Exact field name required by the lifecycle assertion.
    /// @return The integer value when the field exists with the expected type.
    const auto integer_attribute = [](const auto& fields, std::string_view key)
        -> std::optional<std::int64_t> {
        const auto found = std::ranges::find(fields, key, &telemetry::Field::key);
        if (found == fields.end() || !std::holds_alternative<std::int64_t>(found->value))
            return std::nullopt;
        return std::get<std::int64_t>(found->value);
    };
    const auto receiver_address_release = std::ranges::find(
        spans.spans(), "class_recovery.release_consumed_projection_receiver_addresses",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(receiver_address_release, spans.spans().end());
    const auto released_receiver_entries = integer_attribute(
        receiver_address_release->attributes, "class_recovery.projection_receiver_address_release.entry_count");
    const auto released_receiver_terms = integer_attribute(
        receiver_address_release->attributes, "class_recovery.projection_receiver_address_release.address_term_count");
    const auto released_receiver_bytes = integer_attribute(
        receiver_address_release->attributes,
        "class_recovery.projection_receiver_address_release.estimated_capacity_bytes");
    ASSERT_TRUE(released_receiver_entries);
    ASSERT_TRUE(released_receiver_terms);
    ASSERT_TRUE(released_receiver_bytes);
    EXPECT_EQ(*released_receiver_entries, 1)
        << "This fixture has one indexed actual receiver for the affine call binding.";
    EXPECT_EQ(*released_receiver_terms, 1)
        << "The staged receiver formula carries the caller's one symbolic array index.";
    EXPECT_GT(*released_receiver_bytes, 0);
    const auto remaining_receiver_entries = integer_attribute(
        receiver_address_release->attributes,
        "class_recovery.projection_receiver_address_release.remaining_entry_count");
    const auto remaining_receiver_terms = integer_attribute(
        receiver_address_release->attributes,
        "class_recovery.projection_receiver_address_release.remaining_address_term_count");
    ASSERT_TRUE(remaining_receiver_entries);
    ASSERT_TRUE(remaining_receiver_terms);
    EXPECT_EQ(*remaining_receiver_entries, 0);
    EXPECT_EQ(*remaining_receiver_terms, 0);
    const auto receiver_last_consumer = std::ranges::find(
        receiver_address_release->attributes,
        "class_recovery.projection_receiver_address_release.last_consumer", &telemetry::Field::key);
    ASSERT_NE(receiver_last_consumer, receiver_address_release->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(receiver_last_consumer->value));
    EXPECT_EQ(std::get<std::string>(receiver_last_consumer->value),
              "interprocedural_field_projection_worklist");

    // The affine receiver fixture queues a real callee-field projection. Its queue and dedup set must both contain
    // work before release, agree on the scheduled pair count, and leave the already-asserted field/snapshot intact.
    const auto worklist_release = std::ranges::find(
        spans.spans(), "class_recovery.release_consumed_field_projection_worklist_staging",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(worklist_release, spans.spans().end());
    const auto released_work_items = integer_attribute(
        worklist_release->attributes, "class_recovery.field_projection_worklist_release.work_item_count");
    const auto released_work_keys = integer_attribute(
        worklist_release->attributes, "class_recovery.field_projection_worklist_release.dedup_key_count");
    const auto released_worklist_bytes = integer_attribute(
        worklist_release->attributes, "class_recovery.field_projection_worklist_release.estimated_capacity_bytes");
    ASSERT_TRUE(released_work_items);
    ASSERT_TRUE(released_work_keys);
    ASSERT_TRUE(released_worklist_bytes);
    EXPECT_GT(*released_work_items, 0);
    EXPECT_EQ(*released_work_items, *released_work_keys);
    EXPECT_GT(*released_worklist_bytes, 0);
    const auto remaining_work_items = integer_attribute(
        worklist_release->attributes,
        "class_recovery.field_projection_worklist_release.remaining_work_item_count");
    const auto remaining_work_keys = integer_attribute(
        worklist_release->attributes,
        "class_recovery.field_projection_worklist_release.remaining_dedup_key_count");
    ASSERT_TRUE(remaining_work_items);
    ASSERT_TRUE(remaining_work_keys);
    EXPECT_EQ(*remaining_work_items, 0);
    EXPECT_EQ(*remaining_work_keys, 0);
    const auto queue_dedup_parity = std::ranges::find(
        worklist_release->attributes,
        "class_recovery.field_projection_worklist_release.queue_matches_dedup_index", &telemetry::Field::key);
    ASSERT_NE(queue_dedup_parity, worklist_release->attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(queue_dedup_parity->value));
    EXPECT_TRUE(std::get<bool>(queue_dedup_parity->value));
    const auto budget_status = std::ranges::find(
        worklist_release->attributes,
        "class_recovery.field_projection_worklist_release.work_budget_exhausted", &telemetry::Field::key);
    ASSERT_NE(budget_status, worklist_release->attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(budget_status->value));
    EXPECT_FALSE(std::get<bool>(budget_status->value));
    const auto worklist_last_consumer = std::ranges::find(
        worklist_release->attributes,
        "class_recovery.field_projection_worklist_release.last_consumer", &telemetry::Field::key);
    ASSERT_NE(worklist_last_consumer, worklist_release->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(worklist_last_consumer->value));
    EXPECT_EQ(std::get<std::string>(worklist_last_consumer->value), "interprocedural_field_projection_loop");

    const auto receiver_release_log = std::ranges::find_if(
        logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
            return log.component == "class_recovery" &&
                   log.message == "Released consumed projection receiver addresses";
        });
    ASSERT_NE(receiver_release_log, logs.logs().end());
    EXPECT_EQ(integer_attribute(receiver_release_log->fields, "entry_count"), released_receiver_entries);
    EXPECT_EQ(integer_attribute(receiver_release_log->fields, "address_term_count"), released_receiver_terms);
    EXPECT_EQ(integer_attribute(receiver_release_log->fields, "estimated_capacity_bytes"), released_receiver_bytes);
    const auto log_remaining_receiver_entries =
        integer_attribute(receiver_release_log->fields, "remaining_entry_count");
    const auto log_remaining_receiver_terms =
        integer_attribute(receiver_release_log->fields, "remaining_address_term_count");
    ASSERT_TRUE(log_remaining_receiver_entries);
    ASSERT_TRUE(log_remaining_receiver_terms);
    EXPECT_EQ(*log_remaining_receiver_entries, 0);
    EXPECT_EQ(*log_remaining_receiver_terms, 0);

    const auto worklist_release_log = std::ranges::find_if(
        logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
            return log.component == "class_recovery" &&
                   log.message == "Released consumed field-projection worklist staging";
        });
    ASSERT_NE(worklist_release_log, logs.logs().end());
    EXPECT_EQ(integer_attribute(worklist_release_log->fields, "work_item_count"), released_work_items);
    EXPECT_EQ(integer_attribute(worklist_release_log->fields, "dedup_key_count"), released_work_keys);
    EXPECT_EQ(integer_attribute(worklist_release_log->fields, "estimated_capacity_bytes"), released_worklist_bytes);
    const auto logged_remaining_work_items =
        integer_attribute(worklist_release_log->fields, "remaining_work_item_count");
    const auto logged_remaining_work_keys =
        integer_attribute(worklist_release_log->fields, "remaining_dedup_key_count");
    ASSERT_TRUE(logged_remaining_work_items);
    ASSERT_TRUE(logged_remaining_work_keys);
    EXPECT_EQ(*logged_remaining_work_items, 0);
    EXPECT_EQ(*logged_remaining_work_keys, 0);
    const auto logged_queue_dedup_parity = std::ranges::find(
        worklist_release_log->fields, "queue_matches_dedup_index", &telemetry::Field::key);
    ASSERT_NE(logged_queue_dedup_parity, worklist_release_log->fields.end());
    ASSERT_TRUE(std::holds_alternative<bool>(logged_queue_dedup_parity->value));
    EXPECT_TRUE(std::get<bool>(logged_queue_dedup_parity->value));
    const auto logged_budget_status = std::ranges::find(
        worklist_release_log->fields, "work_budget_exhausted", &telemetry::Field::key);
    ASSERT_NE(logged_budget_status, worklist_release_log->fields.end());
    ASSERT_TRUE(std::holds_alternative<bool>(logged_budget_status->value));
    EXPECT_FALSE(std::get<bool>(logged_budget_status->value));

    // Per-field hop and origin arrays mirror rows only while recursive/transitive projections are being built; the
    // published model's own field rows must remain complete after these three bookkeeping vectors are reclaimed.
    const auto field_bookkeeping_release = std::ranges::find(
        spans.spans(), "class_recovery.release_consumed_field_projection_bookkeeping",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(field_bookkeeping_release, spans.spans().end());
    const auto projection_hop_rows = integer_attribute(
        field_bookkeeping_release->attributes,
        "class_recovery.field_projection_bookkeeping_release.projection_hop_row_count");
    const auto recursive_hop_rows = integer_attribute(
        field_bookkeeping_release->attributes,
        "class_recovery.field_projection_bookkeeping_release.recursive_hop_row_count");
    const auto original_field_rows = integer_attribute(
        field_bookkeeping_release->attributes,
        "class_recovery.field_projection_bookkeeping_release.original_field_row_count");
    const auto durable_field_rows = integer_attribute(
        field_bookkeeping_release->attributes,
        "class_recovery.field_projection_bookkeeping_release.durable_field_row_count");
    const auto bookkeeping_bytes = integer_attribute(
        field_bookkeeping_release->attributes,
        "class_recovery.field_projection_bookkeeping_release.estimated_capacity_bytes");
    ASSERT_TRUE(projection_hop_rows);
    ASSERT_TRUE(recursive_hop_rows);
    ASSERT_TRUE(original_field_rows);
    ASSERT_TRUE(durable_field_rows);
    ASSERT_TRUE(bookkeeping_bytes);
    EXPECT_GT(*projection_hop_rows, 0);
    EXPECT_EQ(*projection_hop_rows, *recursive_hop_rows);
    EXPECT_EQ(*projection_hop_rows, *original_field_rows);
    EXPECT_EQ(*projection_hop_rows, *durable_field_rows);
    EXPECT_EQ(*durable_field_rows, static_cast<std::int64_t>(model.fields.size()));
    EXPECT_GT(*bookkeeping_bytes, 0);
    for (const auto key : {
             "class_recovery.field_projection_bookkeeping_release.remaining_projection_hop_row_count",
             "class_recovery.field_projection_bookkeeping_release.remaining_recursive_hop_row_count",
             "class_recovery.field_projection_bookkeeping_release.remaining_original_field_row_count"}) {
        const auto remaining_rows = integer_attribute(field_bookkeeping_release->attributes, key);
        ASSERT_TRUE(remaining_rows) << key;
        EXPECT_EQ(*remaining_rows, 0) << key;
    }
    const auto bookkeeping_parity = std::ranges::find(
        field_bookkeeping_release->attributes,
        "class_recovery.field_projection_bookkeeping_release.rows_match_durable_fields",
        &telemetry::Field::key);
    ASSERT_NE(bookkeeping_parity, field_bookkeeping_release->attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(bookkeeping_parity->value));
    EXPECT_TRUE(std::get<bool>(bookkeeping_parity->value));

    const auto field_bookkeeping_log = std::ranges::find_if(
        logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
            return log.component == "class_recovery" &&
                   log.message == "Released consumed field-projection bookkeeping";
        });
    ASSERT_NE(field_bookkeeping_log, logs.logs().end());
    EXPECT_EQ(integer_attribute(field_bookkeeping_log->fields, "projection_hop_row_count"), projection_hop_rows);
    EXPECT_EQ(integer_attribute(field_bookkeeping_log->fields, "recursive_hop_row_count"), recursive_hop_rows);
    EXPECT_EQ(integer_attribute(field_bookkeeping_log->fields, "original_field_row_count"), original_field_rows);
    EXPECT_EQ(integer_attribute(field_bookkeeping_log->fields, "durable_field_row_count"), durable_field_rows);
    EXPECT_EQ(integer_attribute(field_bookkeeping_log->fields, "estimated_capacity_bytes"), bookkeeping_bytes);
}

/// Rebases a callee-local affine index formal to the exact caller actual at each independent callsite.
/// Both calls use the same base pointer and helper body, but one passes `i` and the other passes `j`; each projected
/// field equation must retain its own caller-local occurrence rather than leaking the callee's RDX formal.
TEST(ClassRecoveryRegularTypeGraph, RebasesScalarIndexArgumentForAffineFieldProjectionPerCallsite) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t caller_entry = 0x9e2000U;
    constexpr std::uint64_t callee_entry = 0x9e3000U;
    auto caller = affine_scalar_index_caller_fixture(caller_entry, callee_entry);
    auto callee = affine_scalar_index_callee_fixture(callee_entry);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    caller.calling_convention_profile = **profile_result;
    callee.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const std::vector<GlobalDfgFunctionInput> inputs{caller, callee};
    const auto graph_result = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    ASSERT_EQ(graph_result->size(), 2U);
    const auto model_result = semantic_service->build(*global_dfg, "affine-scalar-index-callsite-rebase-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_TRUE(model.complete) << "All two direct-formal affine index bindings must resolve exactly.";
    EXPECT_TRUE(model.frontiers.empty());

    const auto function_index_for = [&](const auto& key) {
        const auto function = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        return function == model.functions.end()
            ? std::numeric_limits<std::uint32_t>::max()
            : static_cast<std::uint32_t>(function - model.functions.begin());
    };
    const auto caller_function_index = function_index_for(caller.function.key);
    const auto callee_function_index = function_index_for(callee.function.key);
    ASSERT_NE(caller_function_index, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(callee_function_index, std::numeric_limits<std::uint32_t>::max());

    const auto graph_for = [&](const auto& key) {
        const auto graph = std::ranges::find_if(*graph_result, [&](const auto& candidate) {
            return candidate->function == key;
        });
        return graph == graph_result->end() ? std::shared_ptr<const GlobalDfgLocalGraph>{} : *graph;
    };
    const auto caller_graph = graph_for(caller.function.key);
    const auto callee_graph = graph_for(callee.function.key);
    ASSERT_TRUE(caller_graph);
    ASSERT_TRUE(callee_graph);

    const auto index_formal_value = std::ranges::find_if(callee_graph->values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
               *value.storage == storage("register", 0x10U, 4U);
    });
    ASSERT_NE(index_formal_value, callee_graph->values.end())
        << "The helper's independent scalar index must remain a formal RDX entry value.";
    const auto index_formal = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.function_index == callee_function_index &&
               occurrence.kind == SemanticNodeKind::value && occurrence.local_id == index_formal_value->id;
    });
    ASSERT_NE(index_formal, model.occurrences.end());
    const auto index_formal_occurrence = static_cast<std::uint32_t>(index_formal - model.occurrences.begin());

    const auto source_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.projection_source_field && !field.is_write && field.byte_offset == 0x08 &&
               field.access_width_bytes == 4U && field.address_terms.size() == 1U &&
               field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == callee_function_index;
    });
    ASSERT_NE(source_field, model.fields.end())
        << "The helper must retain its original indexed LOAD as the source of both callsite views.";
    ASSERT_EQ(source_field->address_terms.front().index_occurrence, index_formal_occurrence);
    EXPECT_EQ(source_field->address_terms.front().stride_bytes, 0x20);
    const auto source_field_index = static_cast<std::uint32_t>(source_field - model.fields.begin());

    std::vector<SemanticRelationFact> scalar_index_bindings;
    for (const auto& relation : model.relations)
        if (relation.kind == SemanticRelationKind::call_argument && relation.boundary_occurrence &&
            relation.destination_occurrence == index_formal_occurrence &&
            relation.source_occurrence < model.occurrences.size() &&
            model.occurrences[relation.source_occurrence].function_index == caller_function_index)
            scalar_index_bindings.push_back(relation);
    std::ranges::sort(scalar_index_bindings, {}, &SemanticRelationFact::boundary_occurrence);
    ASSERT_EQ(scalar_index_bindings.size(), 2U)
        << "The scalar formal must have one exact actual-to-formal call relation per helper callsite.";
    ASSERT_NE(scalar_index_bindings[0].source_occurrence, scalar_index_bindings[1].source_occurrence)
        << "The first RDX actual (`i`) and second RDX actual (copied from R8, `j`) are distinct SSA values.";

    std::vector<std::uint32_t> projected_index_occurrences;
    for (const auto& binding : scalar_index_bindings) {
        ASSERT_TRUE(binding.boundary_occurrence);
        const auto projected = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
            return field.projection_source_field == std::optional<std::uint32_t>{source_field_index} &&
                   field.projection_call_occurrence == binding.boundary_occurrence &&
                   field.byte_offset == 0x08 && field.access_width_bytes == 4U;
        });
        ASSERT_NE(projected, model.fields.end())
            << "Each exact pointer call binding must project the helper LOAD into the caller's object view.";
        ASSERT_EQ(projected->address_terms.size(), 1U);
        EXPECT_EQ(projected->address_terms.front().index_occurrence, binding.source_occurrence)
            << "The projected affine coordinate must substitute the callee formal with this call's actual.";
        EXPECT_EQ(projected->address_terms.front().stride_bytes, 0x20);
        EXPECT_NE(projected->address_terms.front().index_occurrence, index_formal_occurrence)
            << "A function-local formal occurrence must not escape into a caller-owned field equation.";
        projected_index_occurrences.push_back(projected->address_terms.front().index_occurrence);
    }
    ASSERT_NE(projected_index_occurrences[0], projected_index_occurrences[1])
        << "Per-callsite rebasing must not collapse two runtime array indices into one coordinate.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::exact_bits &&
               ((relation.source_occurrence == scalar_index_bindings[0].source_occurrence &&
                 relation.destination_occurrence == scalar_index_bindings[1].source_occurrence) ||
                (relation.source_occurrence == scalar_index_bindings[1].source_occurrence &&
                 relation.destination_occurrence == scalar_index_bindings[0].source_occurrence));
    })) << "Sharing a helper and an element stride does not prove the two actual values have identical bits.";

    const std::vector<SemanticReportFunction> report_functions{
        {caller, caller_graph,
         "struct Element { unsigned int reserved; unsigned int marker; unsigned int value; "
         "unsigned char tail[0x14]; };\n"
         "unsigned int use_elements(Element *base, unsigned int i, unsigned int j) {\n"
         "    (void)base->marker;\n"
         "    unsigned int first = read_element_value(base, i);\n"
         "    unsigned int second = read_element_value(base, j);\n"
         "    return first + second;\n"
         "}"},
        {callee, callee_graph,
         "unsigned int read_element_value(Element *base, unsigned int index) {\n"
         "    return base[index].value;\n"
         "}"},
    };
    const auto caller_index_i = std::ranges::find_if(caller_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage &&
               value.storage->space.name() == "unique" && value.storage->offset == caller_entry + 0x110U;
    });
    const auto caller_index_j = std::ranges::find_if(caller_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage &&
               value.storage->space.name() == "unique" && value.storage->offset == caller_entry + 0x118U;
    });
    ASSERT_NE(caller_index_i, caller_graph->values.end());
    ASSERT_NE(caller_index_j, caller_graph->values.end());
    const std::vector<GlobalDfgSliceOrigin> index_traversal_origins{
        GlobalDfgSliceOrigin{caller.function.key, caller_index_i->id, false, caller_graph->graph_version},
        GlobalDfgSliceOrigin{caller.function.key, caller_index_j->id, false, caller_graph->graph_version},
    };
    verify_semantic_reports(
        *global_dfg, "RegularTypeGraphScalarIndexCallArgumentProjection",
        "The caller invokes one helper twice with the same base pointer but distinct scalar indices. The helper computes "
        "base + index * 0x20 + 8 locally. Its projected field equations must substitute the callee's RDX formal with "
        "the exact caller actual at each callsite, preserving the distinct `i` and `j` coordinates.",
        report_functions, model,
        {"The helper's original indexed LOAD remains the provenance source for both caller views.",
         "The first projected field uses the actual index passed at the first callsite; the second uses the value copied "
         "from R8 into RDX at the second callsite.",
         "Each projected field retains the helper's 0x20-byte stride and +0x08 field offset."},
        {"The two callsite-specific field views have the same element shape but retain distinct runtime index values."},
        {"The projection does not claim that the two actual index values differ at runtime or that their loaded values "
         "are equal."},
        {}, index_traversal_origins,
        {"The two forward traversals start at raw caller COPY outputs capturing i and j. Each follows its matching COPY "
         "into RDX before entering that helper call and affine field read."});

    const auto argument_index_span = std::ranges::find(
        spans.spans(), "class_recovery.field_projection_scalar_argument_index",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(argument_index_span, spans.spans().end());
    const auto integer_attribute = [](const auto& attributes, std::string_view key)
        -> std::optional<std::int64_t> {
        const auto found = std::ranges::find(attributes, key, &telemetry::Field::key);
        if (found == attributes.end())
            return std::nullopt;
        const auto value = std::get_if<std::int64_t>(&found->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    EXPECT_EQ(integer_attribute(argument_index_span->attributes,
                                "class_recovery.scalar_argument_projection_index.substitution_count"),
              std::optional<std::int64_t>{2});
    EXPECT_EQ(integer_attribute(argument_index_span->attributes,
                                "class_recovery.scalar_argument_projection_index.candidate_relation_count"),
              std::optional<std::int64_t>{4});
    EXPECT_EQ(integer_attribute(argument_index_span->attributes,
                                "class_recovery.scalar_argument_projection_index.retained_relation_count"),
              std::optional<std::int64_t>{4});
    EXPECT_EQ(integer_attribute(argument_index_span->attributes,
                                "class_recovery.scalar_argument_projection_index.unresolved_count"),
              std::optional<std::int64_t>{0});
    EXPECT_EQ(integer_attribute(argument_index_span->attributes,
                                "class_recovery.scalar_argument_projection_index.ambiguous_count"),
              std::optional<std::int64_t>{0});
    EXPECT_EQ(integer_attribute(argument_index_span->attributes,
                                "class_recovery.scalar_argument_projection_index.maximum_relation_count"),
              std::optional<std::int64_t>{4'000'000});
    EXPECT_EQ(integer_attribute(argument_index_span->attributes,
                                "class_recovery.scalar_argument_projection_index.remaining_row_count"),
              std::optional<std::int64_t>{0});
    const auto argument_index_budget = std::ranges::find(
        argument_index_span->attributes, "class_recovery.scalar_argument_projection_index.budget_exhausted",
        &telemetry::Field::key);
    ASSERT_NE(argument_index_budget, argument_index_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(argument_index_budget->value));
    EXPECT_FALSE(std::get<bool>(argument_index_budget->value));
    const auto argument_index_log = std::ranges::find_if(logs.logs(), [](const auto& log) {
        return log.component == "class_recovery" &&
               log.message == "Built and released exact call-argument index for affine field projection";
    });
    ASSERT_NE(argument_index_log, logs.logs().end());
    EXPECT_EQ(integer_attribute(argument_index_log->fields, "substitution_count"),
              std::optional<std::int64_t>{2});
    const auto argument_index_released = std::ranges::find(
        argument_index_log->fields, "storage_released", &telemetry::Field::key);
    ASSERT_NE(argument_index_released, argument_index_log->fields.end());
    ASSERT_TRUE(std::holds_alternative<bool>(argument_index_released->value));
    EXPECT_TRUE(std::get<bool>(argument_index_released->value));
}

/// Rebases an affine index expression through its scalar formal while preserving the expression's constant element
/// displacement. The helper computes `index + 1`, so its field view is one 0x20-byte element past the formal index.
TEST(ClassRecoveryRegularTypeGraph, RebasesComputedScalarIndexArgumentForAffineFieldProjectionPerCallsite) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t caller_entry = 0x9e4000U;
    constexpr std::uint64_t callee_entry = 0x9e5000U;
    auto caller = affine_scalar_index_caller_fixture(caller_entry, callee_entry);
    auto callee = affine_scalar_index_callee_fixture(callee_entry, true);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    caller.calling_convention_profile = **profile_result;
    callee.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const std::vector<GlobalDfgFunctionInput> inputs{caller, callee};
    const auto graph_result = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    ASSERT_EQ(graph_result->size(), 2U);
    const auto model_result = semantic_service->build(*global_dfg, "computed-affine-index-callsite-rebase-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_TRUE(model.complete) << "The checked `index + 1` expression must resolve at both exact callsites.";
    EXPECT_TRUE(model.frontiers.empty());

    const auto function_index_for = [&](const auto& key) {
        const auto function = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        return function == model.functions.end()
            ? std::numeric_limits<std::uint32_t>::max()
            : static_cast<std::uint32_t>(function - model.functions.begin());
    };
    const auto caller_function_index = function_index_for(caller.function.key);
    const auto callee_function_index = function_index_for(callee.function.key);
    ASSERT_NE(caller_function_index, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(callee_function_index, std::numeric_limits<std::uint32_t>::max());
    const auto graph_for = [&](const auto& key) {
        const auto graph = std::ranges::find_if(*graph_result, [&](const auto& candidate) {
            return candidate->function == key;
        });
        return graph == graph_result->end() ? std::shared_ptr<const GlobalDfgLocalGraph>{} : *graph;
    };
    const auto caller_graph = graph_for(caller.function.key);
    const auto callee_graph = graph_for(callee.function.key);
    ASSERT_TRUE(caller_graph);
    ASSERT_TRUE(callee_graph);

    const auto index_formal_value = std::ranges::find_if(callee_graph->values, [](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
               *value.storage == storage("register", 0x10U, 4U);
    });
    ASSERT_NE(index_formal_value, callee_graph->values.end());
    const auto index_formal = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.function_index == callee_function_index &&
               occurrence.kind == SemanticNodeKind::value && occurrence.local_id == index_formal_value->id;
    });
    ASSERT_NE(index_formal, model.occurrences.end());
    const auto index_formal_occurrence = static_cast<std::uint32_t>(index_formal - model.occurrences.begin());

    const auto source_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.projection_source_field && !field.is_write && field.byte_offset == 0x28 &&
               field.access_width_bytes == 4U && field.address_terms.size() == 1U &&
               field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == callee_function_index;
    });
    ASSERT_NE(source_field, model.fields.end())
        << "The local address normalizer must express (index + 1) * 0x20 as index * 0x20 + 0x20.";
    EXPECT_EQ(source_field->address_terms.front().index_occurrence, index_formal_occurrence);
    EXPECT_EQ(source_field->address_terms.front().stride_bytes, 0x20);
    const auto source_field_index = static_cast<std::uint32_t>(source_field - model.fields.begin());

    std::vector<SemanticRelationFact> scalar_index_bindings;
    for (const auto& relation : model.relations)
        if (relation.kind == SemanticRelationKind::call_argument && relation.boundary_occurrence &&
            relation.destination_occurrence == index_formal_occurrence &&
            relation.source_occurrence < model.occurrences.size() &&
            model.occurrences[relation.source_occurrence].function_index == caller_function_index)
            scalar_index_bindings.push_back(relation);
    std::ranges::sort(scalar_index_bindings, {}, &SemanticRelationFact::boundary_occurrence);
    ASSERT_EQ(scalar_index_bindings.size(), 2U);
    ASSERT_NE(scalar_index_bindings[0].source_occurrence, scalar_index_bindings[1].source_occurrence);

    for (const auto& binding : scalar_index_bindings) {
        const auto projected = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
            return field.projection_source_field == std::optional<std::uint32_t>{source_field_index} &&
                   field.projection_call_occurrence == binding.boundary_occurrence &&
                   field.byte_offset == 0x28 && field.access_width_bytes == 4U;
        });
        ASSERT_NE(projected, model.fields.end())
            << "The constant array-element adjustment must survive formal-to-actual substitution.";
        ASSERT_EQ(projected->address_terms.size(), 1U);
        EXPECT_EQ(projected->address_terms.front().index_occurrence, binding.source_occurrence);
        EXPECT_EQ(projected->address_terms.front().stride_bytes, 0x20);
        EXPECT_NE(projected->address_terms.front().index_occurrence, index_formal_occurrence);
    }

    const auto caller_index_i = std::ranges::find_if(caller_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage &&
               value.storage->space.name() == "unique" && value.storage->offset == caller_entry + 0x110U;
    });
    const auto caller_index_j = std::ranges::find_if(caller_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage &&
               value.storage->space.name() == "unique" && value.storage->offset == caller_entry + 0x118U;
    });
    ASSERT_NE(caller_index_i, caller_graph->values.end());
    ASSERT_NE(caller_index_j, caller_graph->values.end());
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        GlobalDfgSliceOrigin{caller.function.key, caller_index_i->id, false, caller_graph->graph_version},
        GlobalDfgSliceOrigin{caller.function.key, caller_index_j->id, false, caller_graph->graph_version},
    };
    const std::vector<SemanticReportFunction> report_functions{
        {caller, caller_graph,
         "struct Element { unsigned int reserved; unsigned int marker; unsigned int value; "
         "unsigned char tail[0x14]; };\n"
         "unsigned int use_elements(Element *base, unsigned int i, unsigned int j) {\n"
         "    (void)base->marker;\n"
         "    unsigned int first = read_next_element_value(base, i);\n"
         "    unsigned int second = read_next_element_value(base, j);\n"
         "    return first + second;\n"
         "}"},
        {callee, callee_graph,
         "unsigned int read_next_element_value(Element *base, unsigned int index) {\n"
         "    return base[(unsigned long long)index + 1].value;\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "RegularTypeGraphComputedScalarIndexCallArgumentProjection",
        "One helper computes `index + 1` before applying a 0x20-byte PTRADD. The callsite projection must normalize "
        "that expression to the exact caller actual plus a 0x20-byte element displacement, retaining the field's "
        "+0x08 offset and keeping the two independent callsite indexes separate.",
        report_functions, model,
        {"The helper's original LOAD remains the provenance source for both caller-specific field views.",
         "Each projected equation uses its own caller actual as the dynamic index and retains stride 0x20.",
         "The helper's `index + 1` contributes a constant 0x20-byte adjustment, so the observed field offset is 0x28."},
        {"Equal helper code and element stride do not prove the two runtime index values equal."},
        {"The index actuals are not unified with each other and are not treated as exact copies."},
        {}, traversal_origins,
        {"Forward traversals start from the caller's two captured index values and show their distinct call paths "
         "through the helper's computed index and field LOAD."});

    const auto index_span = std::ranges::find(
        spans.spans(), "class_recovery.field_projection_scalar_argument_index",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(index_span, spans.spans().end());
    const auto integer_attribute = [](const auto& attributes, std::string_view key)
        -> std::optional<std::int64_t> {
        const auto found = std::ranges::find(attributes, key, &telemetry::Field::key);
        if (found == attributes.end())
            return std::nullopt;
        const auto value = std::get_if<std::int64_t>(&found->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    EXPECT_EQ(integer_attribute(index_span->attributes,
                                "class_recovery.scalar_argument_projection_index.substitution_count"),
              std::optional<std::int64_t>{2});
    EXPECT_EQ(integer_attribute(index_span->attributes,
                                "class_recovery.scalar_argument_projection_index.unresolved_count"),
              std::optional<std::int64_t>{0});
    EXPECT_EQ(integer_attribute(index_span->attributes,
                                "class_recovery.scalar_argument_projection_index.ambiguous_count"),
              std::optional<std::int64_t>{0});
}

/// Verifies that an affine array-element guard is composed only onto the exact matching call-projected element.
/// The caller guards and stores `base[i]`, then calls a guarded reader with both `i` and `j`; the second route must
/// retain its own `base[j].tag` requirement and must not inherit the caller's unrelated `base[i].tag` fact.
TEST(ClassRecoveryRegularTypeGraph, ProjectsAffineArrayGuardOnlyToMatchingCallsiteIndex) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t caller_entry = 0x9e6000U;
    constexpr std::uint64_t callee_entry = 0x9e7000U;
    auto caller = guarded_affine_array_projection_caller_fixture(caller_entry, callee_entry);
    auto callee = guarded_affine_array_payload_reader_fixture(callee_entry);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    caller.calling_convention_profile = **profile_result;
    callee.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const std::vector<GlobalDfgFunctionInput> inputs{caller, callee};
    const auto graph_result = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    ASSERT_EQ(graph_result->size(), 2U);
    const auto model_result = semantic_service->build(*global_dfg, "guarded-affine-array-call-projection-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto function_index_for = [&](const auto& key) {
        const auto function = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        return function == model.functions.end()
            ? std::numeric_limits<std::uint32_t>::max()
            : static_cast<std::uint32_t>(function - model.functions.begin());
    };
    const auto caller_function_index = function_index_for(caller.function.key);
    const auto callee_function_index = function_index_for(callee.function.key);
    ASSERT_NE(caller_function_index, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(callee_function_index, std::numeric_limits<std::uint32_t>::max());
    const auto graph_for = [&](const auto& key) {
        const auto graph = std::ranges::find_if(*graph_result, [&](const auto& candidate) {
            return candidate->function == key;
        });
        return graph == graph_result->end() ? std::shared_ptr<const GlobalDfgLocalGraph>{} : *graph;
    };
    const auto caller_graph = graph_for(caller.function.key);
    const auto callee_graph = graph_for(callee.function.key);
    ASSERT_TRUE(caller_graph);
    ASSERT_TRUE(callee_graph);

    const auto callee_index_formal_value = std::ranges::find_if(callee_graph->values, [](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
               *value.storage == storage("register", 0x10U, 4U);
    });
    ASSERT_NE(callee_index_formal_value, callee_graph->values.end());
    const auto callee_index_formal = std::ranges::find_if(model.occurrences, [&](const auto& occurrence) {
        return occurrence.function_index == callee_function_index &&
               occurrence.kind == SemanticNodeKind::value &&
               occurrence.local_id == callee_index_formal_value->id;
    });
    ASSERT_NE(callee_index_formal, model.occurrences.end());
    const auto callee_index_formal_occurrence =
        static_cast<std::uint32_t>(callee_index_formal - model.occurrences.begin());

    std::vector<SemanticRelationFact> index_bindings;
    for (const auto& relation : model.relations)
        if (relation.kind == SemanticRelationKind::call_argument && relation.boundary_occurrence &&
            relation.destination_occurrence == callee_index_formal_occurrence &&
            relation.source_occurrence < model.occurrences.size() &&
            model.occurrences[relation.source_occurrence].function_index == caller_function_index)
            index_bindings.push_back(relation);
    std::ranges::sort(index_bindings, {}, &SemanticRelationFact::boundary_occurrence);
    ASSERT_EQ(index_bindings.size(), 2U)
        << "Both callsites must expose their exact caller-local array index actual.";
    ASSERT_NE(index_bindings[0].boundary_occurrence, index_bindings[1].boundary_occurrence);
    ASSERT_NE(index_bindings[0].source_occurrence, index_bindings[1].source_occurrence);

    const auto source_payload_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        return !field.projection_source_field && !field.is_write && field.byte_offset == 0x0c &&
               field.access_width_bytes == 4U && field.content_occurrence &&
               field.context_id != std::numeric_limits<std::uint32_t>::max() &&
               field.address_terms.size() == 1U &&
               field.address_terms.front().index_occurrence == callee_index_formal_occurrence &&
               field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == callee_function_index;
    });
    ASSERT_NE(source_payload_field, model.fields.end())
        << "The helper's payload LOAD must keep its own typed array-element tag guard.";
    const auto source_payload_field_index = static_cast<std::uint32_t>(source_payload_field - model.fields.begin());
    const auto payload_value_occurrence = *source_payload_field->content_occurrence;
    const auto projected_for_call = [&](std::uint32_t call_occurrence) {
        return std::ranges::find_if(model.fields, [&](const auto& field) {
            return field.projection_source_field ==
                       std::optional<std::uint32_t>{source_payload_field_index} &&
                   field.projection_call_occurrence == std::optional<std::uint32_t>{call_occurrence};
        });
    };
    const auto projected_i = projected_for_call(*index_bindings[0].boundary_occurrence);
    const auto projected_j = projected_for_call(*index_bindings[1].boundary_occurrence);
    ASSERT_NE(projected_i, model.fields.end());
    ASSERT_NE(projected_j, model.fields.end());
    ASSERT_EQ(projected_i->address_terms.size(), 1U);
    ASSERT_EQ(projected_j->address_terms.size(), 1U);
    EXPECT_EQ(projected_i->address_terms.front().index_occurrence, index_bindings[0].source_occurrence);
    EXPECT_EQ(projected_j->address_terms.front().index_occurrence, index_bindings[1].source_occurrence);
    EXPECT_EQ(projected_i->address_terms.front().stride_bytes, 0x20);
    EXPECT_EQ(projected_j->address_terms.front().stride_bytes, 0x20);

    const auto caller_store = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.is_write && field.byte_offset == 0x0c && field.access_width_bytes == 4U &&
               field.content_occurrence && field.address_terms.size() == 1U &&
               field.address_terms.front().index_occurrence == index_bindings[0].source_occurrence &&
               field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == caller_function_index;
    });
    ASSERT_NE(caller_store, model.fields.end())
        << "The caller's branch-local STORE must be indexed to the same element i.";
    ASSERT_EQ(caller_store->owner_group, projected_i->owner_group);
    const auto stored_value_occurrence = *caller_store->content_occurrence;
    const auto has_slot_relation_for_call = [&](std::uint32_t call_occurrence) {
        return std::ranges::any_of(model.relations, [&](const auto& relation) {
            return (relation.kind == SemanticRelationKind::type_assignability ||
                    relation.kind == SemanticRelationKind::compatible_type) &&
                   relation.source_occurrence == stored_value_occurrence &&
                   relation.destination_occurrence == payload_value_occurrence &&
                   std::ranges::contains(relation.support_occurrences, call_occurrence);
        });
    };
    EXPECT_TRUE(has_slot_relation_for_call(*index_bindings[0].boundary_occurrence))
        << "The caller's i-guard implies the helper's i-element guard, so the matching STORE/LOAD slot has a MAY type relation.";
    EXPECT_FALSE(has_slot_relation_for_call(*index_bindings[1].boundary_occurrence))
        << "The caller's i-guard must not qualify a projected j-element payload access.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return relation.source_occurrence == stored_value_occurrence &&
               relation.destination_occurrence == payload_value_occurrence &&
               (relation.kind == SemanticRelationKind::same_object ||
                relation.kind == SemanticRelationKind::same_type ||
                relation.kind == SemanticRelationKind::exact_bits);
    })) << "Shared field shape and guard projection must not fabricate value identity or object identity.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [](const auto& frontier) {
        return frontier.reason == "guarded_interprocedural_field_slot_type_constraint_unsupported";
    })) << "The unmatched j guard route must remain visible as a guarded-projection frontier.";

    const auto caller_index_i = std::ranges::find_if(caller_graph->values, [](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
               *value.storage == storage("register", 0x10U, 4U);
    });
    const auto caller_index_j = std::ranges::find_if(caller_graph->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage &&
               *value.storage == storage("unique", caller_entry + 0x100U, 4U);
    });
    ASSERT_NE(caller_index_i, caller_graph->values.end());
    ASSERT_NE(caller_index_j, caller_graph->values.end());
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        GlobalDfgSliceOrigin{caller.function.key, caller_index_i->id, false, caller_graph->graph_version},
        GlobalDfgSliceOrigin{caller.function.key, caller_index_j->id, false, caller_graph->graph_version},
    };
    const std::vector<SemanticReportFunction> report_functions{
        {caller, caller_graph,
         "struct Element { unsigned int reserved[2]; unsigned int tag; unsigned int payload; };\n"
         "unsigned int caller(Element *base, unsigned int i, unsigned int j, unsigned int value) {\n"
         "    if (base[i].tag == 1) {\n"
         "        base[i].payload = value;\n"
         "        unsigned int a = read_guarded_payload(base, i);\n"
         "        unsigned int b = read_guarded_payload(base, j);\n"
         "        return a + b;\n"
         "    }\n"
         "    return 0;\n"
         "}"},
        {callee, callee_graph,
         "unsigned int read_guarded_payload(Element *base, unsigned int index) {\n"
         "    if (base[index].tag != 1) return 0;\n"
         "    return base[index].payload;\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "RegularTypeGraphGuardedAffineArrayCallProjection",
        "The caller guards and writes element i, then invokes one helper with i and another time with j. The semantic "
        "report must show the exact affine-index substitutions, retain the matching guarded field-slot relation, and "
        "leave the unrelated j route explicitly unresolved rather than importing i's guard.",
        report_functions, model,
        {"The callee's tag and payload reads use the same formal index and 0x20-byte element stride.",
         "The first call projects the helper payload onto caller element i and keeps the MAY STORE-to-LOAD type relation.",
         "The second call projects to element j but receives no field-slot relation from the caller's i-guard."},
        {"Equal array stride does not make i and j the same runtime element or discriminator value."},
        {"No SameObject, SameType, or ExactBits fact is inferred from compatible guarded field shapes."},
        {}, traversal_origins,
        {"The forward traversals start at i and the saved j value. They expose the guard/load route and then the "
         "separate callsite-specific affine projection into the helper."});

    const auto type_constraint_span = std::ranges::find(
        spans.spans(), "class_recovery.field_slot_type_constraints", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(type_constraint_span, spans.spans().end());
    const auto integer_attribute = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto field = std::ranges::find(type_constraint_span->attributes, key, &telemetry::Field::key);
        if (field == type_constraint_span->attributes.end())
            return std::nullopt;
        const auto* value = std::get_if<std::int64_t>(&field->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    EXPECT_GT(integer_attribute("class_recovery.field_slot_type_projected_guarded_candidate_count").value_or(0), 0);
    const auto frontier_attribute = std::ranges::find(
        type_constraint_span->attributes,
        "class_recovery.field_slot_type_guarded_projection_chain_frontier_emitted", &telemetry::Field::key);
    ASSERT_NE(frontier_attribute, type_constraint_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(frontier_attribute->value));
    EXPECT_TRUE(std::get<bool>(frontier_attribute->value));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& log) {
        return log.component == "class_recovery" &&
               log.message == "Derived context-safe type constraints for shared memory field slots" &&
               std::ranges::any_of(log.fields, [](const auto& field) {
                   return field.key == "guarded_projection_chain_frontier_emitted" &&
                          std::get_if<bool>(&field.value) && *std::get_if<bool>(&field.value);
               });
    })) << "The aggregate lifecycle log must report the rejected cross-index guard route.";
}

/// Verifies that an exact affine array-element guard survives caller -> relay -> reader projection without index bleed.
/// The caller guards/stores element i and invokes an unguarded relay with both i and j; only the i route may compose
/// with the reader's own `base[index].tag == 1` requirement after the relay forwards its formal unchanged.
TEST(ClassRecoveryRegularTypeGraph, ComposesAffineArrayGuardAcrossTwoCallsiteHopsWithoutCrossIndexLeakage) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t caller_entry = 0x9eb000U;
    constexpr std::uint64_t relay_entry = 0x9ec000U;
    constexpr std::uint64_t reader_entry = 0x9ed000U;
    auto caller = guarded_affine_array_projection_caller_fixture(caller_entry, relay_entry);
    auto relay = guarded_affine_array_payload_relay_fixture(relay_entry, reader_entry);
    auto reader = guarded_affine_array_payload_reader_fixture(reader_entry);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    caller.calling_convention_profile = **profile_result;
    relay.calling_convention_profile = **profile_result;
    reader.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const std::vector<GlobalDfgFunctionInput> inputs{caller, relay, reader};
    const auto graphs_result = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graphs_result) << graphs_result.error().message;
    ASSERT_EQ(graphs_result->size(), 3U);
    const auto model_result = semantic_service->build(*global_dfg, "guarded-affine-array-two-hop-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;

    const auto function_index_for = [&](const auto& key) {
        const auto found = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        return found == model.functions.end()
            ? std::numeric_limits<std::uint32_t>::max()
            : static_cast<std::uint32_t>(found - model.functions.begin());
    };
    const auto caller_function_index = function_index_for(caller.function.key);
    const auto relay_function_index = function_index_for(relay.function.key);
    const auto reader_function_index = function_index_for(reader.function.key);
    ASSERT_NE(caller_function_index, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(relay_function_index, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(reader_function_index, std::numeric_limits<std::uint32_t>::max());
    const auto graph_for = [&](const auto& key) {
        const auto found = std::ranges::find_if(*graphs_result, [&](const auto& candidate) {
            return candidate->function == key;
        });
        return found == graphs_result->end() ? std::shared_ptr<const GlobalDfgLocalGraph>{} : *found;
    };
    const auto caller_graph = graph_for(caller.function.key);
    const auto relay_graph = graph_for(relay.function.key);
    const auto reader_graph = graph_for(reader.function.key);
    ASSERT_TRUE(caller_graph);
    ASSERT_TRUE(relay_graph);
    ASSERT_TRUE(reader_graph);

    const auto local_entry_occurrence = [&](std::uint32_t function_index, const GlobalDfgLocalGraph& graph,
                                            const auto& expected_storage) -> std::optional<std::uint32_t> {
        const auto value = std::ranges::find_if(graph.values, [&](const auto& candidate) {
            return candidate.kind == GlobalDfgValueKind::local_entry && candidate.storage &&
                   *candidate.storage == expected_storage;
        });
        if (value == graph.values.end())
            return std::nullopt;
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const auto& candidate) {
            return candidate.kind == SemanticNodeKind::value && candidate.function_index == function_index &&
                   candidate.local_id == value->id;
        });
        return occurrence == model.occurrences.end()
            ? std::nullopt
            : std::optional<std::uint32_t>{static_cast<std::uint32_t>(occurrence - model.occurrences.begin())};
    };
    const auto reader_index_formal = local_entry_occurrence(
        reader_function_index, *reader_graph, storage("register", 0x10U, 4U));
    ASSERT_TRUE(reader_index_formal);
    std::optional<std::uint32_t> relay_index_formal;
    std::string relay_formal_inventory;
    for (std::size_t port_index = 0U; port_index < model.implicit_entry_ports.size(); ++port_index) {
        const auto port = model.implicit_entry_ports.read(port_index);
        ASSERT_TRUE(port) << port.error().message;
        if (port->occurrence_index >= model.occurrences.size() ||
            model.occurrences[port->occurrence_index].function_index != relay_function_index)
            continue;
        const auto port_storage = semantic_implicit_entry_port_storage(model, port->occurrence_index);
        if (port_storage) {
            if (!relay_formal_inventory.empty())
                relay_formal_inventory += ", ";
            relay_formal_inventory += std::string{port_storage->space.name()} + ":" +
                std::to_string(port_storage->offset) + ":" + std::to_string(port_storage->size);
        }
        if (port_storage ==
            std::optional<recode::core::StorageLocation>{storage("register", 0x10U, 4U)}) {
            relay_index_formal = port->occurrence_index;
            break;
        }
    }
    ASSERT_TRUE(relay_index_formal)
        << "The call-only relay must acquire the exact four-byte RDX index slice from its downstream demand; found: "
        << relay_formal_inventory;
    EXPECT_EQ(model.occurrences[*relay_index_formal].kind, SemanticNodeKind::implicit_entry_port)
        << "The relay's ABI formal is a symbolic semantic value, not a fabricated local graph value.";

    std::vector<SemanticRelationFact> outer_index_bindings;
    std::optional<SemanticRelationFact> inner_index_binding;
    for (const auto& relation : model.relations) {
        if (relation.kind != SemanticRelationKind::call_argument || !relation.boundary_occurrence ||
            relation.source_occurrence >= model.occurrences.size())
            continue;
        const auto source_function = model.occurrences[relation.source_occurrence].function_index;
        if (relation.destination_occurrence == *relay_index_formal && source_function == caller_function_index)
            outer_index_bindings.push_back(relation);
        if (relation.destination_occurrence == *reader_index_formal && source_function == relay_function_index) {
            ASSERT_FALSE(inner_index_binding) << "The relay has exactly one callsite to the reader.";
            inner_index_binding = relation;
        }
    }
    std::ranges::sort(outer_index_bindings, {}, &SemanticRelationFact::boundary_occurrence);
    ASSERT_EQ(outer_index_bindings.size(), 2U);
    ASSERT_TRUE(inner_index_binding);
    const auto reader_call_occurrence = *inner_index_binding->boundary_occurrence;

    const auto reader_payload_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        return !field.projection_source_field && !field.is_write && field.byte_offset == 0x0c &&
               field.access_width_bytes == 4U && field.content_occurrence &&
               field.context_id != std::numeric_limits<std::uint32_t>::max() && field.address_terms.size() == 1U &&
               field.address_terms.front().index_occurrence == *reader_index_formal &&
               field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == reader_function_index;
    });
    ASSERT_NE(reader_payload_field, model.fields.end());
    const auto reader_payload_index = static_cast<std::uint32_t>(reader_payload_field - model.fields.begin());
    const auto payload_value_occurrence = *reader_payload_field->content_occurrence;
    const auto relay_payload_field = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{reader_payload_index} &&
               field.projection_call_occurrence == std::optional<std::uint32_t>{reader_call_occurrence};
    });
    ASSERT_NE(relay_payload_field, model.fields.end())
        << "The reader payload observation must first project into the call-only relay.";
    ASSERT_EQ(relay_payload_field->address_terms.size(), 1U);
    EXPECT_EQ(model.occurrences[relay_payload_field->address_terms.front().index_occurrence].kind,
              SemanticNodeKind::implicit_entry_port)
        << "The projected affine index must keep the relay's symbolic RDX entry port.";
    const auto relay_payload_index = static_cast<std::uint32_t>(relay_payload_field - model.fields.begin());
    const auto projected_for_outer_call = [&](std::uint32_t call_occurrence) {
        return std::ranges::find_if(model.fields, [&](const auto& field) {
            return field.projection_source_field == std::optional<std::uint32_t>{relay_payload_index} &&
                   field.projection_call_occurrence == std::optional<std::uint32_t>{call_occurrence};
        });
    };
    const auto projected_i = projected_for_outer_call(*outer_index_bindings[0].boundary_occurrence);
    const auto projected_j = projected_for_outer_call(*outer_index_bindings[1].boundary_occurrence);
    ASSERT_NE(projected_i, model.fields.end());
    ASSERT_NE(projected_j, model.fields.end());
    ASSERT_EQ(projected_i->address_terms.size(), 1U);
    ASSERT_EQ(projected_j->address_terms.size(), 1U);
    EXPECT_EQ(projected_i->address_terms.front().index_occurrence, outer_index_bindings[0].source_occurrence);
    EXPECT_EQ(projected_j->address_terms.front().index_occurrence, outer_index_bindings[1].source_occurrence);
    EXPECT_EQ(relay_payload_field->address_terms.front().index_occurrence, inner_index_binding->source_occurrence);
    EXPECT_EQ(projected_i->address_terms.front().stride_bytes, 0x20);
    EXPECT_EQ(projected_j->address_terms.front().stride_bytes, 0x20);

    const auto caller_store = std::ranges::find_if(model.fields, [&](const auto& field) {
        return field.is_write && field.byte_offset == 0x0c && field.access_width_bytes == 4U &&
               field.content_occurrence && field.address_terms.size() == 1U &&
               field.address_terms.front().index_occurrence == outer_index_bindings[0].source_occurrence &&
               field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == caller_function_index;
    });
    ASSERT_NE(caller_store, model.fields.end());
    ASSERT_EQ(caller_store->owner_group, projected_i->owner_group);
    const auto stored_value_occurrence = *caller_store->content_occurrence;
    const auto matching_relation = std::ranges::find_if(model.relations, [&](const auto& relation) {
        return relation.kind == SemanticRelationKind::type_assignability &&
               relation.source_occurrence == stored_value_occurrence &&
               relation.destination_occurrence == payload_value_occurrence &&
               relation.strength == SemanticEvidenceStrength::may &&
               std::ranges::contains(relation.support_occurrences, *outer_index_bindings[0].boundary_occurrence) &&
               std::ranges::contains(relation.support_occurrences, reader_call_occurrence);
    });
    ASSERT_NE(matching_relation, model.relations.end())
        << "The exact i guard must compose through both call hops as a MAY field-slot relation.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return (relation.kind == SemanticRelationKind::type_assignability ||
                relation.kind == SemanticRelationKind::compatible_type) &&
               relation.source_occurrence == stored_value_occurrence &&
               relation.destination_occurrence == payload_value_occurrence &&
               std::ranges::contains(relation.support_occurrences, *outer_index_bindings[1].boundary_occurrence);
    })) << "The j call must not inherit i's guard through the intermediate relay.";
    EXPECT_TRUE(std::ranges::any_of(model.frontiers, [&](const auto& frontier) {
        return frontier.reason == "guarded_interprocedural_field_slot_type_constraint_unsupported" &&
               frontier.occurrence == payload_value_occurrence &&
               frontier.object_group == relay_payload_field->owner_group;
    })) << "The context-free relay projection must remain an explicit frontier; the separate j call must not "
           "inherit i's guard.";
    EXPECT_FALSE(std::ranges::any_of(model.relations, [&](const auto& relation) {
        return relation.source_occurrence == stored_value_occurrence &&
               relation.destination_occurrence == payload_value_occurrence &&
               (relation.kind == SemanticRelationKind::same_object ||
                relation.kind == SemanticRelationKind::same_type ||
                relation.kind == SemanticRelationKind::exact_bits);
    })) << "Two-hop guard composition must never invent object or value identity.";

    const auto caller_i = std::ranges::find_if(caller_graph->values, [](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage &&
               *value.storage == storage("register", 0x10U, 4U);
    });
    const auto caller_j = std::ranges::find_if(caller_graph->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage &&
               *value.storage == storage("unique", caller_entry + 0x100U, 4U);
    });
    ASSERT_NE(caller_i, caller_graph->values.end());
    ASSERT_NE(caller_j, caller_graph->values.end());
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        GlobalDfgSliceOrigin{caller.function.key, caller_i->id, false, caller_graph->graph_version},
        GlobalDfgSliceOrigin{caller.function.key, caller_j->id, false, caller_graph->graph_version},
    };
    const std::vector<SemanticReportFunction> report_functions{
        {caller, caller_graph,
         "struct Element { unsigned int reserved[2]; unsigned int tag; unsigned int payload; };\n"
         "void caller(Element *base, unsigned int i, unsigned int j, unsigned int value) {\n"
         "    if (base[i].tag == 1) {\n"
         "        base[i].payload = value;\n"
         "        payload_relay(base, i);\n"
         "        payload_relay(base, j);\n"
         "    }\n"
         "}"},
        {relay, relay_graph,
         "void payload_relay(Element *base, unsigned int index) {\n"
         "    (void)read_guarded_payload(base, index);\n"
         "}"},
        {reader, reader_graph,
         "unsigned int read_guarded_payload(Element *base, unsigned int index) {\n"
         "    if (base[index].tag != 1) return 0;\n"
         "    return base[index].payload;\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "RegularTypeGraphGuardedAffineArrayTwoHopCallProjection",
        "A caller guards and stores element i, then invokes an unguarded relay with i and j. The relay forwards its "
        "index unchanged to a guarded reader. Only the i route may compose the caller discriminator across both call "
        "hops; the j route keeps its independent reader guard and a visible type-constraint frontier.",
        report_functions, model,
        {"The reader's tag and payload accesses use one formal index and 0x20-byte element stride.",
         "The relay and caller projections retain each exact callsite index occurrence and both call hops.",
         "Only the i route has MAY type-assignability support from the caller STORE to the reader LOAD."},
        {"The j invocation occurs under the caller's i branch, but equal stride does not prove that j selects i."},
        {"The composed route creates no SameObject, SameType, or ExactBits fact."},
        {}, traversal_origins,
        {"The paired forward slices start at i and the saved j value, then visualize their distinct paths through "
         "the relay callsite into the same reader formal and guarded field operations."});

    const auto type_constraint_span = std::ranges::find(
        spans.spans(), "class_recovery.field_slot_type_constraints", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(type_constraint_span, spans.spans().end());
    const auto guarded_candidate_count = std::ranges::find(
        type_constraint_span->attributes,
        "class_recovery.field_slot_type_projected_guarded_candidate_count", &telemetry::Field::key);
    ASSERT_NE(guarded_candidate_count, type_constraint_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(guarded_candidate_count->value));
    EXPECT_GT(std::get<std::int64_t>(guarded_candidate_count->value), 0);
    for (const auto* counter_name : {
             "class_recovery.field_slot_type_invalid_affine_shape_rejection_count",
             "class_recovery.field_slot_type_invalid_projection_chain_rejection_count"}) {
        const auto counter = std::ranges::find(type_constraint_span->attributes, counter_name,
                                               &telemetry::Field::key);
        ASSERT_NE(counter, type_constraint_span->attributes.end());
        ASSERT_TRUE(std::holds_alternative<std::int64_t>(counter->value));
        EXPECT_EQ(std::get<std::int64_t>(counter->value), 0) << counter_name;
    }
    const auto frontier_attribute = std::ranges::find(
        type_constraint_span->attributes,
        "class_recovery.field_slot_type_guarded_projection_chain_frontier_emitted", &telemetry::Field::key);
    ASSERT_NE(frontier_attribute, type_constraint_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(frontier_attribute->value));
    EXPECT_TRUE(std::get<bool>(frontier_attribute->value));
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const auto& log) {
        return log.component == "class_recovery" &&
               log.message == "Derived context-safe type constraints for shared memory field slots" &&
               std::ranges::any_of(log.fields, [](const auto& field) {
                   return field.key == "guarded_projection_chain_frontier_emitted" &&
                          std::get_if<bool>(&field.value) && *std::get_if<bool>(&field.value);
               });
    })) << "The build-level log must expose the rejected cross-index route.";
}

/// Rewrites a computed scalar index to each intermediate function's formal while projecting one field through two calls.
/// C indexes a field, B passes `index + 1`, and A supplies the original 16-bit index; the final equation must be
/// `A.base + 0x28 + A.index * 0x20`, with both call-boundary edges retained as provenance.
TEST(ClassRecoveryRegularTypeGraph, RebasesComputedIndexAcrossTransitiveCallProjectionHops) {
    telemetry::SpanCaptureScope spans;
    telemetry::DiagnosticCaptureScope logs;
    constexpr std::uint64_t caller_entry = 0x9e8000U;
    constexpr std::uint64_t relay_entry = 0x9e9000U;
    constexpr std::uint64_t leaf_entry = 0x9ea000U;
    auto caller = transitive_affine_index_caller_fixture(caller_entry, relay_entry);
    auto relay = transitive_affine_index_relay_fixture(relay_entry, leaf_entry);
    auto leaf = affine_scalar_index_callee_fixture(leaf_entry);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    caller.calling_convention_profile = **profile_result;
    relay.calling_convention_profile = **profile_result;
    leaf.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const std::vector<GlobalDfgFunctionInput> inputs{caller, relay, leaf};
    const auto graph_result = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    ASSERT_EQ(graph_result->size(), 3U);
    const auto model_result = semantic_service->build(*global_dfg, "transitive-computed-index-call-projection-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    ASSERT_TRUE(model.complete) << "The checked affine index must remain projectable through both call boundaries.";
    EXPECT_TRUE(model.frontiers.empty());

    const auto function_index_for = [&](const auto& key) {
        const auto function = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        return function == model.functions.end()
            ? std::numeric_limits<std::uint32_t>::max()
            : static_cast<std::uint32_t>(function - model.functions.begin());
    };
    const auto caller_function_index = function_index_for(caller.function.key);
    const auto relay_function_index = function_index_for(relay.function.key);
    const auto leaf_function_index = function_index_for(leaf.function.key);
    ASSERT_NE(caller_function_index, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(relay_function_index, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(leaf_function_index, std::numeric_limits<std::uint32_t>::max());
    const auto graph_for = [&](const auto& key) {
        const auto graph = std::ranges::find_if(*graph_result, [&](const auto& candidate) {
            return candidate->function == key;
        });
        return graph == graph_result->end() ? std::shared_ptr<const GlobalDfgLocalGraph>{} : *graph;
    };
    const auto caller_graph = graph_for(caller.function.key);
    const auto relay_graph = graph_for(relay.function.key);
    const auto leaf_graph = graph_for(leaf.function.key);
    ASSERT_TRUE(caller_graph);
    ASSERT_TRUE(relay_graph);
    ASSERT_TRUE(leaf_graph);
    const auto occurrence_for_entry = [&](const auto& graph, std::uint32_t function_index,
                                          const auto& location) {
        const auto value = std::ranges::find_if(graph->values, [&](const GlobalDfgValue& candidate) {
            return candidate.kind == GlobalDfgValueKind::local_entry && candidate.storage &&
                   *candidate.storage == location;
        });
        if (value == graph->values.end())
            return std::numeric_limits<std::uint32_t>::max();
        const auto occurrence = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& candidate) {
            return candidate.function_index == function_index && candidate.kind == SemanticNodeKind::value &&
                   candidate.local_id == value->id;
        });
        return occurrence == model.occurrences.end()
            ? std::numeric_limits<std::uint32_t>::max()
            : static_cast<std::uint32_t>(occurrence - model.occurrences.begin());
    };
    const auto caller_index = occurrence_for_entry(caller_graph, caller_function_index,
                                                   storage("register", 0x10U, 2U));
    const auto relay_index = occurrence_for_entry(relay_graph, relay_function_index,
                                                  storage("register", 0x10U, 2U));
    const auto leaf_index = occurrence_for_entry(leaf_graph, leaf_function_index,
                                                 storage("register", 0x10U, 4U));
    ASSERT_NE(caller_index, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(relay_index, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(leaf_index, std::numeric_limits<std::uint32_t>::max());

    const auto field_view_belongs_to = [&](const SemanticFieldObservation& field, std::uint32_t function_index) {
        return field.owner_group < model.object_groups.size() &&
               std::ranges::any_of(model.object_groups[field.owner_group].root_occurrences,
                   [&](std::uint32_t root) {
                       return root < model.occurrences.size() &&
                              model.occurrences[root].function_index == function_index;
                   });
    };
    const auto source_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.projection_source_field && !field.is_write && field.byte_offset == 0x08 &&
               field.access_width_bytes == 4U && field.address_terms.size() == 1U &&
               field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == leaf_function_index;
    });
    ASSERT_NE(source_field, model.fields.end());
    EXPECT_EQ(source_field->address_terms.front().index_occurrence, leaf_index);
    EXPECT_EQ(source_field->address_terms.front().stride_bytes, 0x20);
    const auto source_field_index = static_cast<std::uint32_t>(source_field - model.fields.begin());

    const auto leaf_index_binding = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.destination_occurrence == leaf_index && relation.boundary_occurrence &&
               *relation.boundary_occurrence < model.occurrences.size() &&
               model.occurrences[*relation.boundary_occurrence].function_index == relay_function_index;
    });
    ASSERT_NE(leaf_index_binding, model.relations.end());
    const auto relay_index_binding = std::ranges::find_if(model.relations, [&](const SemanticRelationFact& relation) {
        return relation.kind == SemanticRelationKind::call_argument &&
               relation.destination_occurrence == relay_index && relation.boundary_occurrence &&
               *relation.boundary_occurrence < model.occurrences.size() &&
               model.occurrences[*relation.boundary_occurrence].function_index == caller_function_index;
    });
    ASSERT_NE(relay_index_binding, model.relations.end());
    ASSERT_LT(relay_index_binding->source_occurrence, model.occurrences.size());
    EXPECT_EQ(model.occurrences[relay_index_binding->source_occurrence].function_index, caller_function_index);
    EXPECT_NE(relay_index_binding->source_occurrence, caller_index)
        << "The callsite actual is the caller's explicit COPY result, not the original entry node.";

    const auto relay_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{source_field_index} &&
               field.projection_call_occurrence == leaf_index_binding->boundary_occurrence &&
               field_view_belongs_to(field, relay_function_index);
    });
    ASSERT_NE(relay_field, model.fields.end()) << "The leaf's field must first project into the relay's object view.";
    ASSERT_EQ(relay_field->address_terms.size(), 1U);
    EXPECT_EQ(relay_field->byte_offset, 0x08);
    EXPECT_EQ(model.occurrences[relay_field->address_terms.front().index_occurrence].function_index,
              relay_function_index);
    EXPECT_EQ(relay_field->address_terms.front().stride_bytes, 0x20);
    const auto relay_field_index = static_cast<std::uint32_t>(relay_field - model.fields.begin());

    const auto caller_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{relay_field_index} &&
               field.projection_call_occurrence == relay_index_binding->boundary_occurrence &&
               field_view_belongs_to(field, caller_function_index);
    });
    ASSERT_NE(caller_field, model.fields.end())
        << "The relay's computed index must be decomposed and substituted through the outer call boundary.";
    ASSERT_EQ(caller_field->address_terms.size(), 1U);
    EXPECT_EQ(caller_field->byte_offset, 0x28)
        << "The relay's +1 contributes one 0x20-byte element stride to the leaf's +0x08 field offset.";
    EXPECT_EQ(caller_field->address_terms.front().index_occurrence, relay_index_binding->source_occurrence);
    EXPECT_EQ(caller_field->address_terms.front().stride_bytes, 0x20);
    EXPECT_EQ(caller_field->projection_source_field, std::optional<std::uint32_t>{relay_field_index});

    const auto caller_index_value = std::ranges::find(
        caller_graph->values, model.occurrences[caller_index].local_id, &GlobalDfgValue::id);
    ASSERT_NE(caller_index_value, caller_graph->values.end());
    const auto relay_adjusted_index = std::ranges::find_if(relay_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage &&
               value.storage->space.name() == "unique" && value.storage->offset == relay_entry + 0x108U;
    });
    ASSERT_NE(relay_adjusted_index, relay_graph->values.end());
    const std::vector<GlobalDfgSliceOrigin> report_traversal_origins{
        GlobalDfgSliceOrigin{caller.function.key, caller_index_value->id, false, caller_graph->graph_version},
        GlobalDfgSliceOrigin{relay.function.key, relay_adjusted_index->id, false, relay_graph->graph_version},
    };
    const std::vector<SemanticReportFunction> report_functions{
        {caller, caller_graph,
         "struct Element { unsigned int reserved; unsigned int marker; unsigned int value; "
         "unsigned char tail[0x14]; };\n"
         "unsigned int read_transitively(Element *base, uint16_t index);\n"
         "unsigned int caller(Element *base, uint16_t index) {\n"
         "    (void)base->marker;\n"
         "    return read_transitively(base, index);\n"
         "}"},
        {relay, relay_graph,
         "unsigned int relay(Element *base, uint16_t index) {\n"
         "    return read_leaf_value(base, (uint32_t)index + 1);\n"
         "}"},
        {leaf, leaf_graph,
         "unsigned int read_leaf_value(Element *base, uint32_t index) {\n"
         "    return base[index].value;\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "RegularTypeGraphTransitiveComputedIndexCallProjection",
        "A relay widens its 16-bit index and computes `index + 1` before calling a leaf that reads an element at "
        "stride 0x20 and field offset +0x08. The leaf-to-relay projection must retain the computed value; the next "
        "projection must recover the relay formal and compose the affine constant into the caller field offset.",
        report_functions, model,
        {"The leaf field remains the machine-evidence source and the relay projection keeps the computed index value.",
         "The outer view is represented as `base + 0x28 + index * 0x20` with the original 16-bit caller index, preserved through its exact local COPY aliases.",
         "Both call boundaries remain explicit in the field-projection parent chain."},
        {"Different caller or relay index values are not unified by sharing the same element stride."},
        {"No ExactBits, SameType, or SameObject relation is inferred from the affine address equation."},
        {}, report_traversal_origins,
        {"Forward traversals start at the caller index and the relay's computed index to show the two-hop route "
         "through the zero-extension, addition, call boundaries, PTRADD, and field LOAD."});

    const auto projection_span = std::ranges::find(
        spans.spans(), "class_recovery.field_projection_scalar_argument_index",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(projection_span, spans.spans().end());
    const auto integer_attribute = [](const auto& attributes, std::string_view key)
        -> std::optional<std::int64_t> {
        const auto found = std::ranges::find(attributes, key, &telemetry::Field::key);
        if (found == attributes.end())
            return std::nullopt;
        const auto value = std::get_if<std::int64_t>(&found->value);
        return value ? std::optional<std::int64_t>{*value} : std::nullopt;
    };
    EXPECT_EQ(integer_attribute(projection_span->attributes,
                                "class_recovery.scalar_argument_projection_index.affine_expansion_count"),
              std::optional<std::int64_t>{1});
    EXPECT_EQ(integer_attribute(projection_span->attributes,
                                "class_recovery.scalar_argument_projection_index.affine_overflow_count"),
              std::optional<std::int64_t>{0});
    EXPECT_EQ(integer_attribute(projection_span->attributes,
                                "class_recovery.scalar_argument_projection_index.unresolved_count"),
              std::optional<std::int64_t>{0});
    EXPECT_TRUE(std::ranges::any_of(logs.logs(), [](const telemetry::CapturedDiagnosticLog& log) {
        return log.component == "class_recovery" &&
               log.message == "Built and released exact call-argument index for affine field projection";
    }));
}

/// Refuses to rebase a same-width wrapping index expression as if it were an unbounded affine equation.
TEST(ClassRecoveryRegularTypeGraph, KeepsWrappingComputedScalarIndexLocalAndReportsProjectionFrontier) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t caller_entry = 0x9e6000U;
    constexpr std::uint64_t callee_entry = 0x9e7000U;
    auto caller = affine_scalar_index_caller_fixture(caller_entry, callee_entry);
    auto callee = affine_scalar_index_callee_fixture(callee_entry, true, false);
    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    caller.calling_convention_profile = **profile_result;
    callee.calling_convention_profile = **profile_result;

    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const std::vector<GlobalDfgFunctionInput> inputs{caller, callee};
    const auto graph_result = global_dfg->build_functions(inputs);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    ASSERT_EQ(graph_result->size(), 2U);
    const auto model_result = semantic_service->build(*global_dfg, "wrapping-affine-index-callsite-frontier-v1");
    ASSERT_TRUE(model_result) << model_result.error().message;
    const auto& model = **model_result;
    EXPECT_FALSE(model.complete);

    const auto function_index_for = [&](const auto& key) {
        const auto function = std::ranges::find(model.functions, key, &SemanticFunctionManifest::function);
        return function == model.functions.end()
            ? std::numeric_limits<std::uint32_t>::max()
            : static_cast<std::uint32_t>(function - model.functions.begin());
    };
    const auto caller_function_index = function_index_for(caller.function.key);
    const auto callee_function_index = function_index_for(callee.function.key);
    ASSERT_NE(caller_function_index, std::numeric_limits<std::uint32_t>::max());
    ASSERT_NE(callee_function_index, std::numeric_limits<std::uint32_t>::max());
    const auto graph_for = [&](const auto& key) {
        const auto graph = std::ranges::find_if(*graph_result, [&](const auto& candidate) {
            return candidate->function == key;
        });
        return graph == graph_result->end() ? std::shared_ptr<const GlobalDfgLocalGraph>{} : *graph;
    };
    const auto caller_graph = graph_for(caller.function.key);
    const auto callee_graph = graph_for(callee.function.key);
    ASSERT_TRUE(caller_graph);
    ASSERT_TRUE(callee_graph);

    const auto wrapped_index_value = std::ranges::find_if(callee_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage &&
               value.storage->space.name() == "unique" && value.storage->offset == callee_entry + 0x108U &&
               value.storage->size == 4U;
    });
    ASSERT_NE(wrapped_index_value, callee_graph->values.end());
    const auto wrapped_index = std::ranges::find_if(model.occurrences, [&](const SemanticOccurrence& occurrence) {
        return occurrence.function_index == callee_function_index &&
               occurrence.kind == SemanticNodeKind::value && occurrence.local_id == wrapped_index_value->id;
    });
    ASSERT_NE(wrapped_index, model.occurrences.end());
    const auto wrapped_index_occurrence = static_cast<std::uint32_t>(wrapped_index - model.occurrences.begin());

    const auto source_field = std::ranges::find_if(model.fields, [&](const SemanticFieldObservation& field) {
        return !field.projection_source_field && !field.is_write && field.byte_offset == 0x08 &&
               field.address_terms.size() == 1U && field.operation_occurrence < model.occurrences.size() &&
               model.occurrences[field.operation_occurrence].function_index == callee_function_index;
    });
    ASSERT_NE(source_field, model.fields.end());
    EXPECT_EQ(source_field->address_terms.front().index_occurrence, wrapped_index_occurrence)
        << "The lossy local expression remains the symbolic index; it is not replaced by its input formal.";
    const auto source_field_index = static_cast<std::uint32_t>(source_field - model.fields.begin());
    EXPECT_FALSE(std::ranges::any_of(model.fields, [&](const SemanticFieldObservation& field) {
        return field.projection_source_field == std::optional<std::uint32_t>{source_field_index};
    })) << "A wrapping index has no exact caller-coordinate projection.";
    ASSERT_TRUE(std::ranges::any_of(model.frontiers, [](const SemanticFrontier& frontier) {
        return frontier.reason == "field_projection_scalar_index_argument_unresolved";
    })) << "The missing exact caller coordinate must remain explicit in the model.";

    const auto caller_index_i = std::ranges::find_if(caller_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage &&
               value.storage->space.name() == "unique" && value.storage->offset == caller_entry + 0x110U;
    });
    const auto caller_index_j = std::ranges::find_if(caller_graph->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage &&
               value.storage->space.name() == "unique" && value.storage->offset == caller_entry + 0x118U;
    });
    ASSERT_NE(caller_index_i, caller_graph->values.end());
    ASSERT_NE(caller_index_j, caller_graph->values.end());
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        GlobalDfgSliceOrigin{caller.function.key, caller_index_i->id, false, caller_graph->graph_version},
        GlobalDfgSliceOrigin{caller.function.key, caller_index_j->id, false, caller_graph->graph_version},
    };
    const std::vector<SemanticReportFunction> report_functions{
        {caller, caller_graph,
         "struct Element { unsigned int reserved; unsigned int marker; unsigned int value; "
         "unsigned char tail[0x14]; };\n"
         "unsigned int use_elements(Element *base, unsigned int i, unsigned int j) {\n"
         "    (void)base->marker;\n"
         "    unsigned int first = read_wrapping_element_value(base, i);\n"
         "    unsigned int second = read_wrapping_element_value(base, j);\n"
         "    return first + second;\n"
         "}"},
        {callee, callee_graph,
         "unsigned int read_wrapping_element_value(Element *base, unsigned int index) {\n"
         "    unsigned int next = index + 1U; // wraps modulo 2^32\n"
         "    return base[next].value;\n"
         "}"},
    };
    verify_semantic_reports(
        *global_dfg, "RegularTypeGraphWrappingScalarIndexCallArgumentProjection",
        "The helper computes `index + 1` in the same 32-bit width as its input. At the maximum input this operation "
        "wraps, so field projection must preserve the local computed index and report an unresolved caller coordinate.",
        report_functions, model,
        {"The callee's original +0x08 LOAD remains visible with the computed local index as its affine term.",
         "The caller's two direct scalar argument bindings remain available independently of the field projection."},
        {"If the expression were widened before addition, it would fit the single-source affine subset."},
        {"No caller field view is published by substituting the wrapping expression with the original formal."},
        {}, traversal_origins,
        {"Forward and backward traversals start from each caller's captured index value and retain the arithmetic "
         "operation on the path to the callee field access."});

    const auto index_span = std::ranges::find(
        spans.spans(), "class_recovery.field_projection_scalar_argument_index",
        &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(index_span, spans.spans().end());
    const auto unresolved = std::ranges::find(
        index_span->attributes, "class_recovery.scalar_argument_projection_index.unresolved_count",
        &telemetry::Field::key);
    ASSERT_NE(unresolved, index_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(unresolved->value));
    EXPECT_EQ(std::get<std::int64_t>(unresolved->value), 2);
}

} // namespace recode::services::class_recovery::regular_type_graph_tests
