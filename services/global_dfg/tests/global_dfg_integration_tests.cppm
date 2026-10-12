// Module purpose: This module exercises the Global DFG service on demanding hand-authored Low P-code bodies and a
// three-function call chain. The fixtures adapt control-flow and partial-register shapes from the decompiler's
// integration suite while keeping graph construction independent of decompiler state and recovered types.
module;

#include <gtest/gtest.h>

export module global_dfg.integration_tests;

import std;
import recode.core.address;
import recode.core.contracts.global_dfg;
import recode.core.flow;
import recode.core.instruction;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.service.global_dfg;
import global_dfg.report_generator;
import global_dfg.test_support;

namespace recode::services::global_dfg::tests {

using namespace recode::core;
using namespace recode::core::contracts;

/// Assembles deterministic, one-operation-per-instruction Low P-code fixtures with symbolic branch labels.
/// The helper exists to keep the sizeable control-flow fixtures readable while emitting the same canonical core
/// instruction records consumed by production graph construction.
class LowPcodeFixture final {
public:
    /// Creates an empty fixture whose first instruction is the function entry.
    /// @param name Stable function entity and display name used by the graph service.
    /// @param entry First machine-code address in the fixture's code space.
    LowPcodeFixture(std::string name, std::uint64_t entry) : name_(std::move(name)), entry_(entry), next_(entry) {}

    /// Binds a symbolic label to the address of the next emitted instruction.
    /// @param name Unique block label used by a subsequent branch fixup.
    /// @return No value; a duplicate label is a fixture programming error caught during resolution.
    void label(std::string name) {
        labels_.insert_or_assign(std::move(name), next_);
    }

    /// Appends one ordinary Low P-code operation at the next byte address.
    /// @param low_operation Machine-derived operation and operands to preserve in the snapshot.
    /// @return Assigned instruction address for later assertion or branch targeting.
    std::uint64_t emit(PcodeOp low_operation) {
        return append(std::move(low_operation), FlowInfo{});
    }

    /// Appends an unconditional branch and records a label fixup for both flow and raw P-code target.
    /// @param target Label naming an instruction in this function body.
    /// @return Assigned address of the branch instruction.
    std::uint64_t branch(std::string target) {
        FlowInfo flow;
        flow.kind = FlowKind::branch;
        flow.has_fallthrough = false;
        flow.terminal = true;
        const auto address = append(operation(PcodeOpcode::branch, std::nullopt, {storage("const", 0U)}), flow);
        fixups_.emplace_back(instructions_.size() - 1U, std::move(target));
        return address;
    }

    /// Appends a conditional branch whose encoded target is taken when the condition is nonzero.
    /// @param target Label naming the taken-edge instruction.
    /// @param condition Low P-code storage consumed as the one-byte branch predicate.
    /// @return Assigned address of the conditional-branch instruction.
    std::uint64_t cbranch(std::string target, StorageLocation condition) {
        FlowInfo flow;
        flow.kind = FlowKind::conditional_branch;
        flow.has_fallthrough = true;
        const auto address = append(operation(PcodeOpcode::cbranch, std::nullopt,
                                             {storage("const", 0U), std::move(condition)}), flow);
        fixups_.emplace_back(instructions_.size() - 1U, std::move(target));
        return address;
    }

    /// Appends a direct call with the raw constant target and a normal local continuation.
    /// @param target_entry Absolute machine entry address encoded by the CALL operation.
    /// @return Assigned address of the call instruction.
    std::uint64_t call(std::uint64_t target_entry) {
        FlowInfo flow;
        flow.kind = FlowKind::call;
        flow.target = Address{AddressSpaceId{"ram"}, target_entry};
        flow.has_fallthrough = true;
        return append(operation(PcodeOpcode::call, std::nullopt, {storage("const", target_entry)}), flow);
    }

    /// Appends a terminal Low P-code RETURN operation.
    /// @return Assigned address of the return instruction.
    std::uint64_t return_from_function() {
        FlowInfo flow;
        flow.kind = FlowKind::return_op;
        flow.has_fallthrough = false;
        flow.terminal = true;
        return append(operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}), flow);
    }

    /// Resolves all labels and returns a complete standalone function input snapshot.
    /// @return Portable Low P-code input with exact in-function instruction membership.
    /// @errors Throws a fixture logic error if any symbolic branch names no emitted label.
    [[nodiscard]] GlobalDfgFunctionInput finish() {
        for (const auto& [instruction_index, label_name] : fixups_) {
            const auto label_position = labels_.find(label_name);
            if (label_position == labels_.end())
                throw std::logic_error("Unresolved fixture label: " + label_name);
            auto& target_instruction = instructions_.at(instruction_index);
            auto& low_operation = target_instruction.pcode.operations.front();
            low_operation.inputs.front() = storage("const", label_position->second);
            target_instruction.flow.target = Address{AddressSpaceId{"ram"}, label_position->second};
        }
        return function_input(name_, "ram", entry_, std::move(instructions_));
    }

private:
    /// Appends an instruction using the canonical one-byte fixture encoding.
    /// @param low_operation Raw operation to store as the instruction's only P-code operation.
    /// @param flow Provider control-flow fact associated with the decoded instruction.
    /// @return Address assigned before advancing the fixture cursor.
    std::uint64_t append(PcodeOp low_operation, FlowInfo flow) {
        const auto address = next_++;
        instructions_.push_back(one_operation_instruction(name_, "ram", address, std::move(low_operation),
                                                          std::move(flow)));
        return address;
    }

    /// Stable function label used for function and instruction entity identities.
    std::string name_;
    /// Function entry and first fixture address.
    std::uint64_t entry_{};
    /// Next one-byte instruction address to assign.
    std::uint64_t next_{};
    /// Low P-code instructions retained in exact construction order.
    std::vector<Instruction> instructions_;
    /// Symbolic block names mapped to their first instruction addresses.
    std::map<std::string, std::uint64_t> labels_;
    /// Branch instruction index and unresolved destination label pairs.
    std::vector<std::pair<std::size_t, std::string>> fixups_;
};

/// Counts occurrences of one raw opcode in an immutable local graph.
/// @param graph Function-local graph returned by the Global DFG builder.
/// @param opcode Low P-code opcode to count without relying on report output.
/// @return Number of operations retaining that exact opcode.
[[nodiscard]] static std::size_t count_opcode(const GlobalDfgLocalGraph& graph, PcodeOpcode opcode) {
    return static_cast<std::size_t>(std::ranges::count(graph.operations, opcode, [](const auto& item) {
        return item.low_pcode.opcode;
    }));
}

/// Builds the irreducible three-entry state machine adapted from the decompiler's Low P-code integration fixture.
/// @return Isolated Low P-code input whose A/B/C blocks form a multi-entry cyclic component.
[[nodiscard]] static GlobalDfgFunctionInput irreducible_state_machine_fixture() {
    constexpr std::uint64_t entry = 0x8000U;
    const auto state = storage("register", 0x80U, 4U);
    const auto left = storage("register", 0x88U, 4U);
    const auto start = storage("register", 0x90U, 4U);
    const auto bit = storage("register", 0x98U, 4U);
    const auto condition = storage("register", 0xa0U, 1U);
    LowPcodeFixture fixture{"irreducible_state_machine", entry};
    fixture.label("entry");
    fixture.emit(operation(PcodeOpcode::copy, state, {storage("register", 0x10U, 4U)}));
    fixture.emit(operation(PcodeOpcode::copy, left, {storage("register", 0x18U, 4U)}));
    fixture.emit(operation(PcodeOpcode::int_and, start, {storage("register", 0x20U, 4U), storage("const", 3U, 4U)}));
    fixture.emit(operation(PcodeOpcode::int_equal, condition, {start, storage("const", 0U, 4U)}));
    fixture.cbranch("A", condition);
    fixture.emit(operation(PcodeOpcode::int_equal, condition, {start, storage("const", 1U, 4U)}));
    fixture.cbranch("B", condition);
    fixture.branch("C");
    fixture.label("A");
    fixture.emit(operation(PcodeOpcode::int_equal, condition, {left, storage("const", 0U, 4U)}));
    fixture.cbranch("done", condition);
    fixture.emit(operation(PcodeOpcode::int_sub, left, {left, storage("const", 1U, 4U)}));
    fixture.emit(operation(PcodeOpcode::int_xor, state, {state, storage("const", 1U, 4U)}));
    fixture.emit(operation(PcodeOpcode::int_and, bit, {state, storage("const", 1U, 4U)}));
    fixture.emit(operation(PcodeOpcode::int_not_equal, condition, {bit, storage("const", 0U, 4U)}));
    fixture.cbranch("B", condition);
    fixture.branch("C");
    fixture.label("B");
    fixture.emit(operation(PcodeOpcode::int_equal, condition, {left, storage("const", 0U, 4U)}));
    fixture.cbranch("done", condition);
    fixture.emit(operation(PcodeOpcode::int_sub, left, {left, storage("const", 1U, 4U)}));
    fixture.emit(operation(PcodeOpcode::int_add, state, {state, storage("const", 3U, 4U)}));
    fixture.emit(operation(PcodeOpcode::int_and, bit, {state, storage("const", 3U, 4U)}));
    fixture.emit(operation(PcodeOpcode::int_equal, condition, {bit, storage("const", 0U, 4U)}));
    fixture.cbranch("C", condition);
    fixture.branch("A");
    fixture.label("C");
    fixture.emit(operation(PcodeOpcode::int_equal, condition, {left, storage("const", 0U, 4U)}));
    fixture.cbranch("done", condition);
    fixture.emit(operation(PcodeOpcode::int_sub, left, {left, storage("const", 1U, 4U)}));
    fixture.emit(operation(PcodeOpcode::int_mult, state, {state, storage("const", 5U, 4U)}));
    fixture.emit(operation(PcodeOpcode::int_add, state, {state, storage("const", 7U, 4U)}));
    fixture.emit(operation(PcodeOpcode::int_and, bit, {state, storage("const", 0x80000000U, 4U)}));
    fixture.emit(operation(PcodeOpcode::int_not_equal, condition, {bit, storage("const", 0U, 4U)}));
    fixture.cbranch("A", condition);
    fixture.branch("B");
    fixture.label("done");
    fixture.emit(operation(PcodeOpcode::copy, storage("register", 0U, 4U), {state}));
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds the overlapping subregister-write loop adapted from the decompiler's Low P-code integration fixture.
/// @return Input with wide and narrow register writes, a loop-carried value, and a five-byte extraction.
[[nodiscard]] static GlobalDfgFunctionInput overlapping_subregister_fixture() {
    constexpr std::uint64_t entry = 0x8400U;
    const auto whole = storage("register", 0x80U, 8U);
    const auto count = storage("register", 0x88U, 4U);
    const auto condition = storage("register", 0x90U, 1U);
    const auto before = storage("register", 0x98U, 8U);
    const auto bits = storage("register", 0xa0U, 8U);
    LowPcodeFixture fixture{"partial_register_feedback", entry};
    fixture.label("entry");
    fixture.emit(operation(PcodeOpcode::copy, whole, {storage("register", 0x10U, 8U)}));
    fixture.emit(operation(PcodeOpcode::copy, count, {storage("register", 0x28U, 4U)}));
    fixture.branch("head");
    fixture.label("head");
    fixture.emit(operation(PcodeOpcode::int_equal, condition, {count, storage("const", 0U, 4U)}));
    fixture.cbranch("done", condition);
    fixture.emit(operation(PcodeOpcode::copy, before, {whole}));
    fixture.emit(operation(PcodeOpcode::int_and, bits, {count, storage("const", 1U, 4U)}));
    fixture.emit(operation(PcodeOpcode::int_not_equal, condition, {bits, storage("const", 0U, 4U)}));
    fixture.cbranch("narrow", condition);
    fixture.label("wide");
    fixture.emit(operation(PcodeOpcode::copy, storage("register", 0x82U, 4U),
                           {storage("register", 0x20U, 4U)}));
    fixture.branch("join");
    fixture.label("narrow");
    fixture.emit(operation(PcodeOpcode::copy, storage("register", 0x81U, 2U),
                           {storage("register", 0x18U, 2U)}));
    fixture.label("join");
    fixture.emit(operation(PcodeOpcode::int_right, bits, {whole, storage("const", 1U, 4U)}));
    fixture.emit(operation(PcodeOpcode::int_xor, whole, {bits, before}));
    fixture.emit(operation(PcodeOpcode::int_sub, count, {count, storage("const", 1U, 4U)}));
    fixture.branch("head");
    fixture.label("done");
    const auto slice = storage("unique", 0x20U, 5U);
    fixture.emit(operation(PcodeOpcode::subpiece, slice, {whole, storage("const", 1U, 4U)}));
    fixture.emit(operation(PcodeOpcode::int_zext, storage("register", 0U, 8U), {slice}));
    fixture.return_from_function();
    auto input = fixture.finish();
    GlobalDfgMachineEffectProfile register_slices;
    register_slices.id = "fixture_explicit_preserving_register_slices";
    register_slices.register_write_rules = {
        GlobalDfgRegisterWriteRule{storage("register", 0x82U, 4U), whole,
                                  GlobalDfgRegisterWriteMode::preserve_unwritten_bits},
        GlobalDfgRegisterWriteRule{storage("register", 0x81U, 2U), whole,
                                  GlobalDfgRegisterWriteMode::preserve_unwritten_bits},
    };
    input.effect_profile = std::move(register_slices);
    return input;
}

/// Verifies explicit multi-entry loops and cyclic graph structure for the irreducible Low P-code body.
/// The report keeps every local operation, edge identity, sparse entry and PHI visible for regression review.
TEST(GlobalDfgLowPcodeReports, IrreducibleThreeEntryStateMachine) {
    auto input = irreducible_state_machine_fixture();
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto& graph = **built;
    EXPECT_GE(graph.blocks.size(), 7U);
    EXPECT_GE(graph.operations.size(), 30U);
    EXPECT_TRUE(std::ranges::any_of(graph.blocks, &GlobalDfgBlock::is_loop_header));
    EXPECT_EQ(count_opcode(graph, PcodeOpcode::int_mult), 1U);
    EXPECT_TRUE(std::ranges::any_of(graph.values, [](const auto& value) {
        return value.kind == GlobalDfgValueKind::phi;
    }));
    report::verify_function_report(
        "IrreducibleThreeEntryStateMachine",
        "A three-entry irreducible Low P-code loop updates a wrapping state and exits when its path budget reaches zero.",
        {{input, *built,
          {{"register:0x0:4", "return_value"}, {"register:0x10:4", "seed"},
           {"register:0x18:4", "left_input"}, {"register:0x20:4", "selector_input"},
           {"register:0x80:4", "state"}, {"register:0x88:4", "left"},
           {"register:0x90:4", "start"}, {"register:0x98:4", "bit"},
           {"register:0xa0:1", "condition"}},
         R"c(uint32_t irreducible_state_machine(uint32_t seed, uint32_t left_input, uint32_t selector_input) {
    // Keep the selector's low two bits so the entry can dispatch to three distinct regions.
    uint32_t state = seed;
    uint32_t left = left_input;
    uint32_t start = selector_input & 3U;
    uint32_t bit = 0U;

    // This dispatch deliberately enters A, B, or C directly; these entries form an irreducible loop.
    if (start == 0U) goto A;
    if (start == 1U) goto B;
    goto C;

A:
    // Every region consumes one unit of the shared budget before changing the rolling state.
    if (left == 0U) goto done;
    --left;
    state ^= 1U;
    bit = state & 1U;
    if (bit != 0U) goto B;
    goto C;

B:
    // B feeds either A or C based on the low two bits after adding three.
    if (left == 0U) goto done;
    --left;
    state += 3U;
    bit = state & 3U;
    if (bit == 0U) goto C;
    goto A;

C:
    // C applies an affine state update and chooses the next entry from its high bit.
    if (left == 0U) goto done;
    --left;
    state = state * 5U + 7U;
    bit = state & 0x80000000U;
    if (bit != 0U) goto A;
    goto B;

done:
    // The low-P-code fixture copies the final state into the return register.
    return state;
})c"}},
        {"The fixture preserves separate A/B/C branch destinations and cyclic back edges.",
         "Expected invariants: at least seven basic blocks, one INT_MULT operation, loop headers, and edge-indexed PHIs."});
}

/// Verifies the loop, overlapping register writes, and extraction operations in the adapted subregister fixture.
/// The graph retains each byte-range write and composes only the slices named by its explicit machine profile.
TEST(GlobalDfgLowPcodeReports, OverlappingSubregisterWritesThroughLoopJoins) {
    auto input = overlapping_subregister_fixture();
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto& graph = **built;
    EXPECT_TRUE(std::ranges::any_of(graph.blocks, &GlobalDfgBlock::is_loop_header));
    EXPECT_EQ(count_opcode(graph, PcodeOpcode::subpiece), 1U);
    EXPECT_EQ(count_opcode(graph, PcodeOpcode::int_right), 1U);
    EXPECT_TRUE(std::ranges::any_of(graph.operations, [](const auto& item) {
        return item.low_pcode.output == std::optional<StorageLocation>{storage("register", 0x82U, 4U)};
    }));
    EXPECT_TRUE(std::ranges::any_of(graph.operations, [](const auto& item) {
        return item.low_pcode.output == std::optional<StorageLocation>{storage("register", 0x81U, 2U)};
    }));
    report::verify_function_report(
        "OverlappingSubregisterWritesThroughLoopJoins",
        "Two branches write overlapping pieces of an eight-byte register before a loop-carried whole-register read and five-byte SUBPIECE.",
        {{input, *built,
          {{"register:0x0:8", "return_value"}, {"register:0x10:8", "initial_accumulator"},
           {"register:0x18:2", "accumulator bytes 0 through 1"}, {"register:0x20:4", "replacement"},
           {"register:0x28:4", "initial_count"}, {"register:0x80:8", "accumulator"},
           {"register:0x81:2", "accumulator bytes 1 through 2"}, {"register:0x82:4", "accumulator bytes 2 through 5"},
           {"register:0x88:4", "count"}, {"register:0x90:1", "condition"},
           {"register:0x98:8", "snapshot"}, {"register:0xa0:8", "mask"}},
         R"c(uint64_t partial_register_feedback(uint64_t initial_accumulator, uint32_t initial_count,
                                  uint16_t narrow_replacement, uint32_t wide_replacement) {
    uint64_t accumulator = initial_accumulator;
    uint32_t count = initial_count;

    // The loop snapshots the full register before selecting one of two overlapping byte-range writes.
    while (count != 0U) {
        uint64_t snapshot = accumulator;
        if ((count & 1U) != 0U) {
            // Model the two-byte write at byte offset one while preserving every other accumulator byte.
            const uint64_t mask = UINT64_C(0xffff) << 8U;
            accumulator = (accumulator & ~mask) | ((uint64_t)narrow_replacement << 8U);
        } else {
            // Model the four-byte write at byte offset two with the same preserve-unwritten-bits contract.
            const uint64_t mask = UINT64_C(0xffffffff) << 16U;
            accumulator = (accumulator & ~mask) | ((uint64_t)wide_replacement << 16U);
        }

        // The low-P-code loop shifts, mixes with the prior snapshot, and decrements its induction value.
        accumulator = (accumulator >> 1U) ^ snapshot;
        --count;
    }

    // SUBPIECE extracts five bytes beginning at byte one, then zero-extends them to the return width.
    return (accumulator >> 8U) & UINT64_C(0xffffffffff);
})c"}},
        {"The fixture adapts AdvancedOverlappingSubregisterWritesThroughLoopJoins from services/decompiler/tests/decompiler_integration_tests.cppm.",
         "The report applies two explicit preserve-unwritten-bits rules and keeps their alternatives on the join PHI; no other register mapping is inferred."});
}

/// Verifies that a transit-only register remains implicit in the middle function and resolves across A -> B -> C.
/// The report renders all three immutable local graphs separately and records the backward provenance query.
TEST(GlobalDfgLowPcodeReports, TransitRegisterAcrossThreeFunctions) {
    constexpr std::uint64_t a_entry = 0x9000U;
    constexpr std::uint64_t b_entry = 0xa000U;
    constexpr std::uint64_t c_entry = 0xb000U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto address = storage("unique", 0x20U, 8U);
    const auto loaded = storage("unique", 0x28U, 4U);
    LowPcodeFixture a{"transit_A", a_entry};
    a.emit(operation(PcodeOpcode::copy, rcx, {storage("const", 0x123400U, 8U)}));
    a.call(b_entry);
    a.return_from_function();
    auto function_a = a.finish();

    LowPcodeFixture b{"transit_B", b_entry};
    b.call(c_entry);
    b.return_from_function();
    auto function_b = b.finish();

    LowPcodeFixture c{"transit_C", c_entry};
    c.emit(operation(PcodeOpcode::int_add, address, {rcx, storage("const", 0x30U, 8U)}));
    c.emit(operation(PcodeOpcode::load, loaded, {storage("const", 1U), address}, memory_space("ram")));
    c.emit(operation(PcodeOpcode::copy, storage("register", 0U, 4U), {loaded}));
    c.return_from_function();
    auto function_c = c.finish();

    GlobalDataFlowService service;
    const auto graph_c = service.build_function(function_c);
    ASSERT_TRUE(graph_c);
    const auto graph_b = service.build_function(function_b);
    ASSERT_TRUE(graph_b);
    const auto graph_a = service.build_function(function_a);
    ASSERT_TRUE(graph_a);
    const auto call_a_b = std::ranges::find_if((*graph_a)->call_boundaries, [&](const auto& call) {
        return call.direct_target == b_entry;
    });
    const auto call_b_c = std::ranges::find_if((*graph_b)->call_boundaries, [&](const auto& call) {
        return call.direct_target == c_entry;
    });
    ASSERT_NE(call_a_b, (*graph_a)->call_boundaries.end());
    ASSERT_NE(call_b_c, (*graph_b)->call_boundaries.end());

    const auto b_local_read = service.local_may_read_input(function_b.function.key, rcx);
    ASSERT_TRUE(b_local_read);
    EXPECT_EQ(*b_local_read, GlobalDfgProofState::proven_no);
    EXPECT_FALSE(std::ranges::any_of((*graph_b)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rcx;
    }));
    const auto c_local_entry = std::ranges::find_if((*graph_c)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rcx;
    });
    ASSERT_NE(c_local_entry, (*graph_c)->values.end());
    const auto b_effective_read = service.effective_may_read_input(function_b.function.key, rcx);
    ASSERT_TRUE(b_effective_read);
    EXPECT_EQ(*b_effective_read, GlobalDfgProofState::may);

    const auto incoming_at_b = service.resolve_call_input(call_a_b->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(incoming_at_b);
    ASSERT_FALSE(incoming_at_b->alternatives.empty());
    ASSERT_EQ(incoming_at_b->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    ASSERT_TRUE(incoming_at_b->alternatives.front().value.value_id);
    const auto a_definition = std::ranges::find((*graph_a)->values,
                                                *incoming_at_b->alternatives.front().value.value_id,
                                                &GlobalDfgValue::id);
    ASSERT_NE(a_definition, (*graph_a)->values.end());
    ASSERT_TRUE(a_definition->defining_operation);
    const auto a_copy = std::ranges::find((*graph_a)->operations, *a_definition->defining_operation,
                                          &GlobalDfgOperation::id);
    ASSERT_NE(a_copy, (*graph_a)->operations.end());
    ASSERT_EQ(a_copy->low_pcode.inputs.front().space.name(), "const");
    EXPECT_EQ(a_copy->low_pcode.inputs.front().offset, 0x123400U);
    const auto incoming_at_c = service.resolve_call_input(call_b_c->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(incoming_at_c);
    ASSERT_FALSE(incoming_at_c->alternatives.empty());
    EXPECT_EQ(incoming_at_c->alternatives.front().value.kind, GlobalDfgValueKind::local_entry);
    EXPECT_FALSE(incoming_at_c->alternatives.front().value.value_id.has_value());
    EXPECT_FALSE(incoming_at_c->has_unresolved_remainder);

    const auto slice = service.backward_slice(
        GlobalDfgSliceOrigin{function_c.function.key, c_local_entry->id, false});
    EXPECT_TRUE(std::ranges::any_of(slice.nodes, [&](const GlobalDfgNodeRef& node) {
        return node.function.entity.value() == "transit_A";
    }));
    EXPECT_FALSE(slice.incomplete);
    report::verify_function_report(
        "TransitRegisterAcrossThreeFunctions",
        "A defines RCX, B neither consumes nor writes RCX locally, and C consumes RCX to address a four-byte field load.",
        {{function_a, *graph_a, {{"register:0x8:8", "RCX"}},
          R"c(extern uint64_t RCX;
void transit_B(void);

void transit_A(void) {
    // Establish a transit-only register value that the next function forwards implicitly.
    RCX = UINT64_C(0x123400);
    transit_B();
    return;
})c"},
         {function_b, *graph_b, {{"register:0x8:8", "RCX"}},
          R"c(void transit_C(void);

void transit_B(void) {
    // B does not read or write RCX; its only effect is to forward control to C.
    transit_C();
    return;
})c"},
         {function_c, *graph_c,
          {{"register:0x0:4", "return_value"}, {"register:0x8:8", "RCX"}},
          R"c(extern uint64_t RCX;

uint32_t transit_C(void) {
    // Consume the value that A placed in RCX to compute the address of a four-byte field.
    uintptr_t address = (uintptr_t)RCX + 0x30U;
    uint32_t loaded = *(const uint32_t *)address;

    // Return the loaded field; the graph records this as a local memory read.
    return loaded;
})c"}},
        {"A -> B call input RCX resolves to A's COPY output, whose raw Low P-code input is constant 0x123400.",
         "B -> C call input RCX is an implicit B entry; B stores no persistent RCX entry value.",
         "C's real RCX address use materializes one local entry value.",
         "B's effective MayReadInput(RCX) is may because C consumes the transit value.",
         "Backward slicing from C's local RCX entry crosses both call boundaries and reaches function transit_A.",
         "The load remains a local memory-access fact; its contents are not claimed to resolve to a concrete store."});
}

} // namespace recode::services::global_dfg::tests
