// Module purpose: This module exercises the Global DFG service on demanding hand-authored Low P-code bodies,
// including edge-indexed joins, partial-register writes, interprocedural register/stack argument flow, sequential
// return-register handoffs through empty callees, recursive call cycles, local object-discriminator branches, and
// externally resolved indirect-call candidate fan-out.
// The fixtures adapt selected shapes from the decompiler integration suite while keeping graph construction
// independent of decompiler state and recovered types.
module;

#include <gtest/gtest.h>

export module global_dfg.integration_tests;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.contracts.global_dfg;
import recode.core.flow;
import recode.core.instruction;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.observability.telemetry;
import recode.service.global_dfg;
import global_dfg.report_generator;
import global_dfg.test_support;

namespace recode::services::global_dfg::tests {

using namespace recode::core;
using namespace recode::core::contracts;
namespace telemetry = recode::observability::telemetry;

/// Finds the local call boundary for one constant direct target without depending on report text.
/// @param graph Immutable caller graph produced by the Global DFG builder.
/// @param target_entry Absolute machine entry encoded by a direct CALL operation.
/// @return Pointer to the matching boundary, or null when the fixture did not emit that call.
[[nodiscard]] static const GlobalDfgCallBoundary* find_direct_call(const GlobalDfgLocalGraph& graph,
                                                                   std::uint64_t target_entry) {
    const auto found = std::ranges::find(graph.call_boundaries, target_entry, &GlobalDfgCallBoundary::direct_target);
    return found == graph.call_boundaries.end() ? nullptr : &*found;
}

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

    /// Appends an indirect call whose target is a Low P-code storage value resolved by an analysis target overlay.
    /// @param target_value Value containing the function address; constant-space values model a fixed indirect slot.
    /// @return Assigned address of the indirect-call instruction.
    std::uint64_t indirect_call(StorageLocation target_value) {
        FlowInfo flow;
        flow.kind = FlowKind::indirect_call;
        flow.indirect_target = target_value;
        flow.has_fallthrough = true;
        return append(operation(PcodeOpcode::call_ind, std::nullopt, {std::move(target_value)}), flow);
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

/// Builds a 16-byte XMM memory round trip whose second float lane is multiplied and written back.
/// The profile makes the architectural preserve-unwritten-bits rule explicit so a later full-width XMM0 read
/// composes the updated Db lane with the original Da, Dc, and Dd bytes rather than inventing an alias mapping.
/// @return Portable Low P-code input with separate source and destination memory ranges and an exact XMM0 lane rule.
[[nodiscard]] static GlobalDfgFunctionInput xmm_second_lane_memory_fixture() {
    constexpr std::uint64_t entry = 0x11000U;
    const auto xmm0 = storage("register", 0x100U, 16U);
    const auto xmm0_db = storage("register", 0x104U, 4U);
    const auto loaded_vector = storage("unique", 0x140U, 16U);
    constexpr std::uint64_t source_address = 0x2000U;
    constexpr std::uint64_t destination_address = 0x3000U;
    constexpr std::uint64_t float_two_bits = 0x40000000U; // IEEE-754 binary32 representation of 2.0f.

    // This processor fact lets the local graph retain all untouched XMM0 bytes across the four-byte lane write.
    GlobalDfgMachineEffectProfile profile;
    profile.id = "x86_64_xmm_lane_preserves_other_vector_bytes";
    profile.register_write_rules.push_back(GlobalDfgRegisterWriteRule{
        xmm0_db, xmm0, GlobalDfgRegisterWriteMode::preserve_unwritten_bits});

    LowPcodeFixture fixture{"xmm_second_lane_memory", entry};
    fixture.emit(operation(PcodeOpcode::load, loaded_vector,
                          {storage("const", 1U, 8U), storage("const", source_address, 8U)}, memory_space("ram")));
    fixture.emit(operation(PcodeOpcode::copy, xmm0, {loaded_vector}));
    // SUBPIECE names the second 32-bit element explicitly; its output is the provider-range XMM0_Db slice.
    fixture.emit(operation(PcodeOpcode::subpiece, xmm0_db, {xmm0, storage("const", 4U, 4U)}));
    fixture.emit(operation(PcodeOpcode::float_mult, xmm0_db,
                          {xmm0_db, storage("const", float_two_bits, 4U)}));
    fixture.emit(operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U, 8U), storage("const", destination_address, 8U), xmm0},
                          memory_space("ram")));
    fixture.return_from_function();

    auto input = fixture.finish();
    input.effect_profile = std::move(profile);
    return input;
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
        service,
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
        service,
        "OverlappingSubregisterWritesThroughLoopJoins",
        "Two branches write overlapping pieces of an eight-byte register before a loop-carried whole-register read and five-byte SUBPIECE.",
        {{input, *built,
          {{"register:0x0:8", "return_value"}, {"register:0x10:8", "initial_accumulator"},
           {"register:0x18:2", "narrow_replacement"}, {"register:0x20:4", "wide_replacement"},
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
            // This input supplies the two bytes written at accumulator offset one; its register alias is kept
            // separate from the destination subregister so the report does not imply storage identity.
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

/// Verifies that global LOAD and STORE operations connect through one shared address-range node across functions.
/// The fixture includes a disjoint global as a negative control; May certainty and the unknown-order frontier prevent
/// the graph from claiming which writer executed last while both local and cross-function diagrams show the vertex.
TEST(GlobalDfgLowPcodeReports, GlobalVariableReadConnectsToWritersAcrossFunctions) {
    constexpr std::uint64_t global_address = 0x600000U;
    constexpr std::uint64_t unrelated_address = 0x600040U;
    constexpr std::uint64_t reader_entry = 0x18000U;
    constexpr std::uint64_t writer_a_entry = 0x18100U;
    constexpr std::uint64_t writer_b_entry = 0x18200U;
    constexpr std::uint64_t unrelated_writer_entry = 0x18300U;
    constexpr std::uint64_t unreachable_writer_entry = 0x18400U;
    const auto global_address_value = storage("const", global_address, 8U);

    LowPcodeFixture reader_fixture{"global_reader", reader_entry};
    const auto loaded_global = storage("unique", reader_entry + 0x20U, 8U);
    reader_fixture.emit(operation(PcodeOpcode::load, loaded_global,
                                  {storage("const", 1U), global_address_value}, memory_space("ram")));
    reader_fixture.emit(operation(PcodeOpcode::copy, storage("register", 0U, 8U), {loaded_global}));
    reader_fixture.return_from_function();
    const auto reader_input = reader_fixture.finish();

    /// Builds one fixed-address STORE fixture while preserving equal operation shapes across writer widths.
    /// @param name Function identity used by its graph and report.
    /// @param entry Entry address used to produce deterministic Low P-code locations.
    /// @param address Absolute RAM address written by this function.
    /// @param value Constant content copied into the STORE source.
    /// @param width Byte width of the source value and memory write.
    /// @return Portable Low P-code function input with one constant STORE and a normal return.
    const auto make_writer = [](std::string name, std::uint64_t entry, std::uint64_t address,
                                std::uint64_t value, std::uint32_t width) {
        LowPcodeFixture fixture{std::move(name), entry};
        const auto source = storage("unique", entry + 0x20U, width);
        fixture.emit(operation(PcodeOpcode::copy, source, {storage("const", value, width)}));
        fixture.emit(operation(PcodeOpcode::store, std::nullopt,
                               {storage("const", 1U), storage("const", address, 8U), source},
                               memory_space("ram")));
        fixture.return_from_function();
        return fixture.finish();
    };
    const auto writer_a_input = make_writer("global_writer_A", writer_a_entry, global_address,
                                            0x1122334455667788U, 8U);
    const auto writer_b_input = make_writer("global_writer_B", writer_b_entry, global_address + 4U,
                                            0xaabbccddU, 4U);
    const auto unrelated_writer_input = make_writer("unrelated_global_writer", unrelated_writer_entry,
                                                     unrelated_address, 0x8877665544332211U, 8U);
    LowPcodeFixture unreachable_writer_fixture{"unreachable_global_writer", unreachable_writer_entry};
    unreachable_writer_fixture.branch("live");
    unreachable_writer_fixture.label("dead");
    unreachable_writer_fixture.emit(operation(
        PcodeOpcode::store, std::nullopt,
        {storage("const", 1U), storage("const", global_address, 8U), storage("const", 0xdeadU, 8U)},
        memory_space("ram")));
    unreachable_writer_fixture.return_from_function();
    unreachable_writer_fixture.label("live");
    unreachable_writer_fixture.return_from_function();
    const auto unreachable_writer_input = unreachable_writer_fixture.finish();

    GlobalDataFlowService service;
    const auto reader_graph = service.build_function(reader_input);
    ASSERT_TRUE(reader_graph);
    const auto writer_a_graph = service.build_function(writer_a_input);
    ASSERT_TRUE(writer_a_graph);
    const auto writer_b_graph = service.build_function(writer_b_input);
    ASSERT_TRUE(writer_b_graph);
    const auto unrelated_writer_graph = service.build_function(unrelated_writer_input);
    ASSERT_TRUE(unrelated_writer_graph);
    const auto unreachable_writer_graph = service.build_function(unreachable_writer_input);
    ASSERT_TRUE(unreachable_writer_graph);

    const auto reader_load = std::ranges::find_if((*reader_graph)->operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load && candidate.memory_access.has_value();
    });
    ASSERT_NE(reader_load, (*reader_graph)->operations.end());
    const auto reader_access = std::ranges::find_if((*reader_graph)->memory_accesses, [&](const auto& candidate) {
        return candidate.operation == reader_load->id && !candidate.is_write;
    });
    ASSERT_NE(reader_access, (*reader_graph)->memory_accesses.end());
    ASSERT_TRUE(reader_access->content_value);
    EXPECT_EQ(reader_access->normalized_base,
              std::optional<StorageLocation>{storage("const", global_address)});
    EXPECT_EQ(reader_access->normalized_offset, 0);
    EXPECT_EQ(reader_access->size_bytes, 8U);
    ASSERT_TRUE(reader_access->memory_space);
    EXPECT_EQ(reader_access->memory_space->name(), "ram");

    const auto writer_a_access = std::ranges::find_if((*writer_a_graph)->memory_accesses,
                                                       [](const auto& candidate) { return candidate.is_write; });
    const auto writer_b_access = std::ranges::find_if((*writer_b_graph)->memory_accesses,
                                                       [](const auto& candidate) { return candidate.is_write; });
    const auto unrelated_access = std::ranges::find_if((*unrelated_writer_graph)->memory_accesses,
                                                         [](const auto& candidate) { return candidate.is_write; });
    ASSERT_NE(writer_a_access, (*writer_a_graph)->memory_accesses.end());
    ASSERT_NE(writer_b_access, (*writer_b_graph)->memory_accesses.end());
    ASSERT_NE(unrelated_access, (*unrelated_writer_graph)->memory_accesses.end());
    ASSERT_TRUE(writer_a_access->content_value);
    ASSERT_TRUE(writer_b_access->content_value);

    telemetry::SpanCaptureScope spans;
    const GlobalDfgSliceOrigin reader_origin{reader_input.function.key, *reader_access->content_value, false,
                                             (*reader_graph)->graph_version};
    const auto backward = service.backward_slice(reader_origin);
    ASSERT_TRUE(backward.incomplete);
    EXPECT_EQ(backward.incomplete_reason, "global_memory_order_unknown");
    const GlobalDfgNodeRef reader_load_ref{reader_input.function.key, (*reader_graph)->graph_version,
                                           reader_load->id, true};
    const auto writer_a_ref = GlobalDfgNodeRef{writer_a_input.function.key, (*writer_a_graph)->graph_version,
                                               writer_a_access->operation, true};
    const auto writer_b_ref = GlobalDfgNodeRef{writer_b_input.function.key, (*writer_b_graph)->graph_version,
                                               writer_b_access->operation, true};
    const auto global_node = std::ranges::find_if(backward.nodes, [](const auto& node) {
        return node.global_memory_location.has_value();
    });
    ASSERT_NE(global_node, backward.nodes.end());
    EXPECT_EQ(*global_node->global_memory_location,
              (GlobalDfgGlobalMemoryLocation{"ram", global_address, 8U}));
    EXPECT_TRUE(std::ranges::all_of(backward.nodes, [&](const auto& node) {
        return !node.global_memory_location || node.global_memory_location == global_node->global_memory_location;
    })) << "Overlapping accesses with different widths must share their connected global memory region node.";
    const auto global_edges = std::ranges::count(backward.edges, GlobalDfgEdgeKind::global_memory_content,
                                                 &GlobalDfgSliceEdge::kind);
    EXPECT_EQ(global_edges, 3U) << "The LOAD and both STOREs must attach to the shared global-memory vertex.";
    const auto writer_a_edge = std::ranges::find_if(backward.edges, [&](const auto& edge) {
        return edge.kind == GlobalDfgEdgeKind::global_memory_content && edge.dependency == writer_a_ref &&
               edge.dependent.global_memory_location == global_node->global_memory_location;
    });
    const auto writer_b_edge = std::ranges::find_if(backward.edges, [&](const auto& edge) {
        return edge.kind == GlobalDfgEdgeKind::global_memory_content && edge.dependency == writer_b_ref &&
               edge.dependent.global_memory_location == global_node->global_memory_location;
    });
    const auto reader_memory_edge = std::ranges::find_if(backward.edges, [&](const auto& edge) {
        return edge.kind == GlobalDfgEdgeKind::global_memory_content &&
               edge.dependency.global_memory_location == global_node->global_memory_location &&
               edge.dependent == reader_load_ref;
    });
    ASSERT_NE(writer_a_edge, backward.edges.end());
    ASSERT_NE(writer_b_edge, backward.edges.end());
    ASSERT_NE(reader_memory_edge, backward.edges.end());
    EXPECT_EQ(writer_a_edge->certainty, GlobalDfgProofState::may);
    EXPECT_EQ(writer_b_edge->certainty, GlobalDfgProofState::may);
    EXPECT_EQ(reader_memory_edge->certainty, GlobalDfgProofState::may);
    ASSERT_TRUE(writer_a_edge->global_memory_location);
    EXPECT_EQ(writer_a_edge->global_memory_location->storage,
              (StorageLocation{"const", global_address, 8U}));
    ASSERT_TRUE(writer_b_edge->global_memory_location);
    EXPECT_EQ(writer_b_edge->global_memory_location->storage,
              (StorageLocation{"const", global_address + 4U, 4U}));
    EXPECT_FALSE(std::ranges::any_of(backward.nodes, [&](const auto& node) {
        return node.function == unrelated_writer_input.function.key;
    })) << "A disjoint absolute address must not become a false global-memory source.";
    EXPECT_FALSE(std::ranges::any_of(backward.nodes, [&](const auto& node) {
        return node.function == unreachable_writer_input.function.key;
    })) << "A disconnected STORE must not become a global-memory source just because its address overlaps.";
    EXPECT_EQ(std::ranges::count_if(backward.alternatives, [&](const auto& alternative) {
                  return std::ranges::find(alternative.provenance, writer_a_ref) != alternative.provenance.end() ||
                         std::ranges::find(alternative.provenance, writer_b_ref) != alternative.provenance.end();
              }),
              2U) << "Both may-reaching writes must retain their writer provenance as separate alternatives.";

    const auto writer_a_forward = service.forward_slice(GlobalDfgSliceOrigin{
        writer_a_input.function.key, *writer_a_access->content_value, false, (*writer_a_graph)->graph_version});
    const auto writer_b_forward = service.forward_slice(GlobalDfgSliceOrigin{
        writer_b_input.function.key, *writer_b_access->content_value, false, (*writer_b_graph)->graph_version});
    const std::array forward_writers{std::pair{&writer_a_forward, &writer_a_ref},
                                     std::pair{&writer_b_forward, &writer_b_ref}};
    for (const auto& [forward, store_ref] : forward_writers) {
        const auto memory_node = std::ranges::find_if(forward->nodes, [](const auto& node) {
            return node.global_memory_location.has_value();
        });
        ASSERT_NE(memory_node, forward->nodes.end());
        EXPECT_TRUE(std::ranges::any_of(forward->edges, [&](const auto& edge) {
            return edge.kind == GlobalDfgEdgeKind::global_memory_content && edge.dependency == *store_ref &&
                   edge.dependent.global_memory_location == memory_node->global_memory_location;
        })) << "Forward STORE traversal must enter the shared global-memory vertex and leave it toward the LOAD.";
        EXPECT_TRUE(std::ranges::any_of(forward->edges, [&](const auto& edge) {
            return edge.kind == GlobalDfgEdgeKind::global_memory_content &&
                   edge.dependency.global_memory_location == memory_node->global_memory_location &&
                   edge.dependent == reader_load_ref;
        }));
        EXPECT_TRUE(forward->incomplete);
        EXPECT_EQ(forward->incomplete_reason, "global_memory_order_unknown");
    }

    GlobalDfgSliceOrigin global_memory_origin{};
    global_memory_origin.global_memory_location =
        GlobalDfgGlobalMemoryLocation{"ram", global_address, 8U};
    const auto global_backward = service.backward_slice(global_memory_origin);
    const auto global_forward = service.forward_slice(global_memory_origin);
    EXPECT_TRUE(std::ranges::any_of(global_backward.edges, [&](const auto& edge) {
        return edge.dependency == writer_a_ref || edge.dependency == writer_b_ref;
    })) << "A traversal rooted directly at the global node must enter both writer DFGs.";
    EXPECT_TRUE(std::ranges::any_of(global_forward.edges, [&](const auto& edge) {
        return edge.dependent == reader_load_ref;
    })) << "A traversal rooted directly at the global node must enter the reader DFG.";

    const auto encoded_snapshot = service.save_portable_snapshot();
    ASSERT_TRUE(encoded_snapshot);
    GlobalDataFlowService restored_service;
    ASSERT_TRUE(restored_service.load_portable_snapshot(*encoded_snapshot));
    const auto restored_reader_graph = restored_service.get_local_graph(reader_input.function.key);
    ASSERT_TRUE(restored_reader_graph);
    const auto restored_reader_access = std::ranges::find_if(
        (*restored_reader_graph)->memory_accesses, [](const auto& candidate) { return !candidate.is_write; });
    ASSERT_NE(restored_reader_access, (*restored_reader_graph)->memory_accesses.end());
    ASSERT_TRUE(restored_reader_access->content_value);
    const auto restored_backward = restored_service.backward_slice(GlobalDfgSliceOrigin{
        reader_input.function.key, *restored_reader_access->content_value, false,
        (*restored_reader_graph)->graph_version});
    EXPECT_EQ(std::ranges::count(restored_backward.edges, GlobalDfgEdgeKind::global_memory_content,
                                 &GlobalDfgSliceEdge::kind),
              3U) << "Snapshot reload must rebuild the cross-function interval index and shared-node routes.";

    /// Checks the bounded edge-count attribute emitted by a slice that discovered global memory routes.
    /// @param span Completed telemetry record being inspected.
    /// @param minimum Smallest accepted number of cross-function global-memory edges.
    /// @return True when the span carries an integer count at least as large as minimum.
    const auto has_global_edge_span = [](const telemetry::CapturedSpanRecord& span, std::int64_t minimum) {
        const auto attribute = std::ranges::find(span.attributes, "recode.global_dfg.global_memory_edge_count",
                                                 &telemetry::Field::key);
        return attribute != span.attributes.end() && std::holds_alternative<std::int64_t>(attribute->value) &&
               std::get<std::int64_t>(attribute->value) >= minimum;
    };
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [&](const auto& span) {
        return span.name == "global_dfg.query.backward_slice" && has_global_edge_span(span, 2);
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [&](const auto& span) {
        return span.name == "global_dfg.query.forward_slice" && has_global_edge_span(span, 1);
    }));
    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        const auto attribute = std::ranges::find(span.attributes, "recode.global_dfg.global_memory_node_count",
                                                 &telemetry::Field::key);
        return attribute != span.attributes.end() && std::holds_alternative<std::int64_t>(attribute->value) &&
               std::get<std::int64_t>(attribute->value) > 0;
    })) << "Slice spans must expose how many shared global-memory vertices they traversed.";

    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        reader_origin,
        GlobalDfgSliceOrigin{writer_a_input.function.key, *writer_a_access->content_value, false,
                             (*writer_a_graph)->graph_version},
        GlobalDfgSliceOrigin{writer_b_input.function.key, *writer_b_access->content_value, false,
                             (*writer_b_graph)->graph_version},
        global_memory_origin};
    report::verify_function_report(
        service, "GlobalMemoryVariableFlowsAcrossFunctions",
        "One function reads the eight-byte global at ram:0x600000. Two unrelated functions write overlapping ranges: "
        "writer A covers all eight bytes and writer B covers the upper four. A fourth function writes a disjoint "
        "global as a negative control, and an unreachable writer contains a dead STORE at the matching address. "
        "All overlapping accesses meet at one shared absolute-address DFG vertex; traversal can start from that "
        "vertex and continue into writer or reader function graphs. Routes are May edges because function order is "
        "not modeled.",
        {{reader_input, *reader_graph, {{"register:0x0:8", "RAX"}},
          R"c(extern uint64_t shared_state;

uint64_t global_reader(void) {
    return shared_state;
})c"},
         {writer_a_input, *writer_a_graph, {},
          R"c(extern uint64_t shared_state;

void global_writer_A(void) {
    shared_state = UINT64_C(0x1122334455667788);
})c"},
         {writer_b_input, *writer_b_graph, {},
          R"c(extern uint64_t shared_state;

void global_writer_B(void) {
    ((uint32_t *)&shared_state)[1] = UINT32_C(0xaabbccdd);
})c"},
         {unrelated_writer_input, *unrelated_writer_graph, {},
          R"c(extern uint64_t unrelated_state;

void unrelated_global_writer(void) {
    unrelated_state = UINT64_C(0x8877665544332211);
})c"},
         {unreachable_writer_input, *unreachable_writer_graph, {},
          R"c(extern uint64_t shared_state;

void unreachable_global_writer(void) {
    goto live;
dead:
    shared_state = UINT64_C(0xdead);
live:
    return;
})c"}},
        {"Backward traversal from global_reader's LOAD reaches both writer STORE operations through the shared global-memory vertex.",
         "Global writer A overlaps the full eight-byte read; global writer B overlaps only bytes [4,8).",
         "A disjoint constant-address STORE does not enter the reader's global-memory slice.",
         "A disconnected STORE remains visible in its local graph but does not enter the global-memory slice.",
         "Forward traversal from either writer's stored value passes through the shared node to the global reader LOAD.",
         "Starting traversal at the shared global-memory node reaches both writer DFGs backward and the reader DFG forward.",
         "Each access edge carries the exact intersecting byte range and reports global_memory_order_unknown."},
        false, {}, {}, traversal_origins);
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
    EXPECT_EQ(b_local_read->state, GlobalDfgProofState::proven_no);
    EXPECT_FALSE(std::ranges::any_of((*graph_b)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rcx;
    }));
    const auto c_local_entry = std::ranges::find_if((*graph_c)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rcx;
    });
    ASSERT_NE(c_local_entry, (*graph_c)->values.end());
    const auto b_effective_read = service.effective_may_read_input(function_b.function.key, rcx);
    ASSERT_TRUE(b_effective_read);
    EXPECT_EQ(b_effective_read->state, GlobalDfgProofState::may);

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
    const GlobalDfgNodeRef a_value_ref{function_a.function.key, (*graph_a)->graph_version,
                                       a_definition->id, false};
    const GlobalDfgNodeRef b_call_ref{function_b.function.key, (*graph_b)->graph_version,
                                      call_b_c->operation, true};
    const GlobalDfgNodeRef c_entry_ref{function_c.function.key, (*graph_c)->graph_version,
                                       c_local_entry->id, false};
    EXPECT_TRUE(std::ranges::any_of(slice.edges, [&](const auto& edge) {
        return edge.dependency == a_value_ref && edge.dependent == b_call_ref &&
               edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    })) << "The backward path must show A's definition entering B's transit call.";
    EXPECT_TRUE(std::ranges::any_of(slice.edges, [&](const auto& edge) {
        return edge.dependency == b_call_ref && edge.dependent == c_entry_ref &&
               edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    })) << "The backward path must show B's call forwarding the value into C.";
    EXPECT_FALSE(slice.incomplete);
    const auto forward_slice = service.forward_slice(
        GlobalDfgSliceOrigin{function_a.function.key, a_definition->id, false, (*graph_a)->graph_version});
    EXPECT_TRUE(std::ranges::find(forward_slice.nodes, c_entry_ref) != forward_slice.nodes.end())
        << "Forward traversal must resolve the transit-only B input and reach C's local entry.";
    EXPECT_TRUE(std::ranges::any_of(forward_slice.edges, [&](const auto& edge) {
        return edge.dependency == a_value_ref && edge.dependent == b_call_ref &&
               edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    }));
    EXPECT_TRUE(std::ranges::any_of(forward_slice.edges, [&](const auto& edge) {
        return edge.dependency == b_call_ref && edge.dependent == c_entry_ref &&
               edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    }));
    // C consumes the transit value, while its caller's completed exit query proves this value is not returned onward.
    EXPECT_FALSE(forward_slice.incomplete) << forward_slice.incomplete_reason;
    EXPECT_TRUE(forward_slice.incomplete_reason.empty());
    std::vector<GlobalDfgSliceOrigin> traversal_origins{
        GlobalDfgSliceOrigin{function_a.function.key, a_definition->id, false, (*graph_a)->graph_version},
        GlobalDfgSliceOrigin{function_c.function.key, c_local_entry->id, false, (*graph_c)->graph_version}};
    report::verify_function_report(
        service,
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
         "Forward slicing from A's RCX definition reaches C's RCX use and completes because a fully resolved caller exit proves the value is not returned onward.",
         "The load remains a local memory-access fact; its contents are not claimed to resolve to a concrete store."},
        false, {}, {}, std::move(traversal_origins));
}

/// Verifies the resolver carries a computed RAX return through a transit function with no local read or self-copy.
/// The report starts at A's real call effect so its backward diagram exposes B's CALL relay and C's producer.
TEST(GlobalDfgLowPcodeReports, TransitiveRaxReturnAcrossThreeFunctions) {
    constexpr std::uint64_t a_entry = 0x12000U;
    constexpr std::uint64_t b_entry = 0x12100U;
    constexpr std::uint64_t c_entry = 0x12200U;
    const auto rax = storage("register", 0U, 8U);
    const auto c_computed = storage("unique", 0x20U, 8U);
    const auto a_observed = storage("unique", 0x28U, 8U);

    // A consumes the result returned through B so both the call effect and an ordinary local use are observable.
    LowPcodeFixture a{"return_A", a_entry};
    a.call(b_entry);
    a.emit(operation(PcodeOpcode::copy, a_observed, {rax}));
    a.return_from_function();
    auto function_a = a.finish();

    // B has no synthetic self-copy: its post-call RAX is meaningful only through the resolver's callee-exit query.
    LowPcodeFixture b{"return_B", b_entry};
    b.call(c_entry);
    b.return_from_function();
    auto function_b = b.finish();

    // C computes a nontrivial result before placing the final value in the architectural return register.
    LowPcodeFixture c{"return_C", c_entry};
    c.emit(operation(PcodeOpcode::int_add, c_computed,
                     {storage("const", 0x20U, 8U), storage("const", 0x22U, 8U)}));
    c.emit(operation(PcodeOpcode::copy, rax, {c_computed}));
    c.return_from_function();
    auto function_c = c.finish();

    GlobalDataFlowService service;
    // Register callees before callers so each later direct call can be linked to a concrete immutable graph.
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

    // Select exact call and value identities so the test cannot pass by reaching a similarly named node.
    const auto c_return_value = std::ranges::find_if((*graph_c)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax;
    });
    const auto a_return_effect = std::ranges::find_if((*graph_a)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == call_a_b->id;
    });
    const auto b_call_operation = std::ranges::find_if((*graph_b)->operations, [](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::call;
    });
    const auto b_return_operation = std::ranges::find_if((*graph_b)->operations, [](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::return_op;
    });
    const auto a_observed_value = std::ranges::find_if((*graph_a)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == a_observed;
    });
    ASSERT_NE(c_return_value, (*graph_c)->values.end());
    ASSERT_NE(a_return_effect, (*graph_a)->values.end());
    ASSERT_NE(b_call_operation, (*graph_b)->operations.end());
    ASSERT_NE(b_return_operation, (*graph_b)->operations.end());
    ASSERT_NE(a_observed_value, (*graph_a)->values.end());
    ASSERT_TRUE(c_return_value->defining_operation);
    ASSERT_TRUE(a_observed_value->defining_operation);
    const auto a_observer_operation = std::ranges::find(
        (*graph_a)->operations, *a_observed_value->defining_operation, &GlobalDfgOperation::id);
    ASSERT_NE(a_observer_operation, (*graph_a)->operations.end());
    EXPECT_EQ((*graph_b)->operations.size(), 2U)
        << "The transit fixture must contain only CALL and RETURN, with no artificial RAX self-copy.";
    EXPECT_EQ(std::ranges::count_if((*graph_b)->values, [&](const auto& value) {
                  return value.storage == rax &&
                         (value.kind == GlobalDfgValueKind::operation_output ||
                          value.kind == GlobalDfgValueKind::call_effect);
              }), 0U)
        << "B has no local RAX read or write; its return must be obtained from the child call's exit state.";
    ASSERT_EQ(a_observer_operation->inputs.size(), 1U);
    EXPECT_EQ(a_observer_operation->inputs.front(), a_return_effect->id)
        << "A's observation must consume the call-to-B RAX effect.";

    // The child call's exit state, rather than a local RAX read in B, supplies the requested return-register value.
    const auto b_exit = service.resolve_value_at(
        function_b.function.key,
        GlobalDfgProgramPoint{b_return_operation->id, GlobalDfgPointPosition::after, (*graph_b)->graph_version},
        GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(b_exit);
    const auto b_call_return = service.resolve_call_output(call_b_c->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(b_call_return);
    telemetry::SpanCaptureScope return_relay_capture;
    const auto a_call_return = service.resolve_call_output(call_a_b->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(a_call_return);
    GlobalDfgQueryPolicy recursive_reference_policy;
    recursive_reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    const auto recursive_reference_return = service.resolve_call_output(
        call_a_b->id, GlobalDfgLocation{rax, false, {}}, recursive_reference_policy);
    ASSERT_TRUE(recursive_reference_return);
    const auto is_c_return = [&](const GlobalDfgResolutionAlternative& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function == std::optional<FunctionKey>{function_c.function.key} &&
               alternative.value.graph_version == (*graph_c)->graph_version &&
               alternative.value.value_id == c_return_value->id && alternative.value.storage == rax;
    };
    EXPECT_FALSE(b_exit->has_unresolved_remainder) << b_exit->incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(b_exit->alternatives, is_c_return))
        << "B's queried exit RAX must resolve to C's concrete RAX definition despite having no local RAX read.";
    EXPECT_FALSE(b_call_return->has_unresolved_remainder) << b_call_return->incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(b_call_return->alternatives, is_c_return));
    EXPECT_FALSE(a_call_return->has_unresolved_remainder) << a_call_return->incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(a_call_return->alternatives, is_c_return))
        << "The returned value must compose through B into A at query time.";
    const auto return_relay_span = std::ranges::find_if(return_relay_capture.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_return_relay_chain";
    });
    ASSERT_NE(return_relay_span, return_relay_capture.spans().end())
        << "The exact CALL/RETURN-only B function should use the iterative matched-continuation resolver.";
    EXPECT_EQ(return_relay_span->outcome, "ok");
    EXPECT_TRUE(std::ranges::any_of(return_relay_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.return_relay.frame_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 1;
    }));
    EXPECT_EQ(a_call_return->has_unresolved_remainder, recursive_reference_return->has_unresolved_remainder);
    EXPECT_EQ(a_call_return->incomplete_reason, recursive_reference_return->incomplete_reason);
    ASSERT_EQ(a_call_return->alternatives.size(), recursive_reference_return->alternatives.size());
    for (std::size_t index = 0U; index < a_call_return->alternatives.size(); ++index) {
        const auto& accelerated = a_call_return->alternatives[index];
        const auto& reference = recursive_reference_return->alternatives[index];
        EXPECT_EQ(accelerated.value.kind, reference.value.kind);
        EXPECT_EQ(accelerated.value.function, reference.value.function);
        EXPECT_EQ(accelerated.value.graph_version, reference.value.graph_version);
        EXPECT_EQ(accelerated.value.value_id, reference.value.value_id);
        EXPECT_EQ(accelerated.value.storage, reference.value.storage);
        EXPECT_EQ(accelerated.value.constant_value, reference.value.constant_value);
        EXPECT_EQ(accelerated.value.detail, reference.value.detail);
        EXPECT_EQ(accelerated.guard, reference.guard);
        EXPECT_EQ(accelerated.certainty, reference.certainty);
        EXPECT_EQ(accelerated.provenance, reference.provenance)
            << "Iterative relay summaries must preserve the recursive resolver's exact matched call-site route.";
    }

    const GlobalDfgNodeRef c_return_ref{function_c.function.key, (*graph_c)->graph_version,
                                        c_return_value->id, false};
    const GlobalDfgNodeRef b_call_operation_ref{function_b.function.key, (*graph_b)->graph_version,
                                                b_call_operation->id, true};
    const GlobalDfgNodeRef a_call_effect_ref{function_a.function.key, (*graph_a)->graph_version,
                                             a_return_effect->id, false};
    const auto a_call_operation = std::ranges::find(
        (*graph_a)->operations, call_a_b->operation, &GlobalDfgOperation::id);
    ASSERT_NE(a_call_operation, (*graph_a)->operations.end());
    const GlobalDfgNodeRef a_call_operation_ref{function_a.function.key, (*graph_a)->graph_version,
                                                a_call_operation->id, true};
    const GlobalDfgNodeRef a_observer_operation_ref{
        function_a.function.key, (*graph_a)->graph_version, *a_observed_value->defining_operation, true};

    // The forward query must materialize B's call instruction as the relay when no local call-effect value exists.
    const auto forward = service.forward_slice(GlobalDfgSliceOrigin{
        function_c.function.key, c_return_value->id, false, (*graph_c)->graph_version});
    EXPECT_FALSE(forward.incomplete) << forward.incomplete_reason;
    EXPECT_TRUE(std::ranges::find(forward.nodes, b_call_operation_ref) != forward.nodes.end())
        << "B has no local RAX effect node, so its CALL operation must visibly relay C's result.";
    EXPECT_TRUE(std::ranges::any_of(forward.edges, [&](const auto& edge) {
        return edge.dependency == c_return_ref && edge.dependent == b_call_operation_ref &&
               edge.kind == GlobalDfgEdgeKind::call_effect;
    })) << "C's RAX result must flow through B's CALL even though B has no local COPY.";
    EXPECT_TRUE(std::ranges::any_of(forward.edges, [&](const auto& edge) {
        return edge.dependency == b_call_operation_ref && edge.dependent == a_call_operation_ref &&
               edge.kind == GlobalDfgEdgeKind::call_effect;
    })) << "B's transit call must connect to the CALL B boundary in A.";
    EXPECT_TRUE(std::ranges::any_of(forward.edges, [&](const auto& edge) {
        return edge.dependency == a_call_operation_ref && edge.dependent == a_call_effect_ref &&
               edge.kind == GlobalDfgEdgeKind::call_effect;
    })) << "The caller-side RAX call effect must be derived from B's returned state.";
    EXPECT_TRUE(std::ranges::any_of(forward.edges, [&](const auto& edge) {
        return edge.dependency == a_call_effect_ref && edge.dependent == a_observer_operation_ref &&
               edge.kind == GlobalDfgEdgeKind::value_def_use;
    })) << "A's post-call COPY must consume the returned RAX call effect.";
    EXPECT_FALSE(std::ranges::any_of(forward.edges, [](const auto& edge) {
        return edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    })) << "A return-value path must not be mistaken for an input-argument binding.";

    // Reverse traversal from the caller's consumer must resolve both nested callee exits to C's producer.
    const auto backward = service.backward_slice(GlobalDfgSliceOrigin{
        function_a.function.key, a_observed_value->id, false, (*graph_a)->graph_version});
    EXPECT_FALSE(backward.incomplete) << backward.incomplete_reason;
    EXPECT_TRUE(std::ranges::find(backward.nodes, b_call_operation_ref) != backward.nodes.end());
    EXPECT_TRUE(std::ranges::find(backward.nodes, c_return_ref) != backward.nodes.end())
        << "The backward query must reach C's actual RAX producer through B's return.";
    EXPECT_TRUE(std::ranges::any_of(backward.edges, [&](const auto& edge) {
        return edge.dependency == c_return_ref && edge.dependent == b_call_operation_ref &&
               edge.kind == GlobalDfgEdgeKind::call_effect;
    }));
    EXPECT_TRUE(std::ranges::any_of(backward.edges, [&](const auto& edge) {
        return edge.dependency == b_call_operation_ref && edge.dependent == a_call_operation_ref &&
               edge.kind == GlobalDfgEdgeKind::call_effect;
    }));
    EXPECT_TRUE(std::ranges::any_of(backward.edges, [&](const auto& edge) {
        return edge.dependency == a_call_operation_ref && edge.dependent == a_call_effect_ref &&
               edge.kind == GlobalDfgEdgeKind::call_effect;
    }));

    // A's explicit post-call value is the nearest real SSA node; it exposes the resolved return path backward and its use forward.
    const GlobalDfgSliceOrigin return_effect_origin{
        function_a.function.key, a_return_effect->id, false, (*graph_a)->graph_version};
    const auto middle_backward = service.backward_slice(return_effect_origin);
    const auto middle_forward = service.forward_slice(return_effect_origin);
    EXPECT_TRUE(std::ranges::find(middle_backward.nodes, c_return_ref) != middle_backward.nodes.end());
    EXPECT_TRUE(std::ranges::any_of(middle_backward.edges, [&](const auto& edge) {
        return edge.dependency == c_return_ref && edge.dependent == b_call_operation_ref &&
               edge.kind == GlobalDfgEdgeKind::call_effect;
    }));
    EXPECT_TRUE(std::ranges::any_of(middle_forward.edges, [&](const auto& edge) {
        return edge.dependency == a_call_effect_ref && edge.dependent == a_observer_operation_ref &&
               edge.kind == GlobalDfgEdgeKind::value_def_use;
    }));

    // The report starts from A's real call-effect SSA node because B intentionally has no local RAX SSA value.
    std::vector<GlobalDfgSliceOrigin> traversal_origins{return_effect_origin};
    report::verify_function_report(
        service,
        "TransitiveRaxReturnAcrossThreeFunctions",
        "return_C computes 0x42 in RAX, return_B returns directly from its child call without a local RAX copy, and return_A observes the value after both direct calls.",
        {{function_a, *graph_a, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t return_B(void);

void return_A(void) {
    // Preserve the returned value in a local observation so the call effect has a real Low P-code consumer.
    uint64_t observed = return_B();
    (void)observed;
    return;
})c"},
         {function_b, *graph_b, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t return_C(void);

uint64_t return_B(void) {
    // The child call's RAX is the return state even though no local Low P-code instruction reads or copies it.
    return return_C();
})c"},
         {function_c, *graph_c, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t return_C(void) {
    // The Low P-code computes a concrete result, then copies it into the ABI return register RAX.
    return UINT64_C(0x20) + UINT64_C(0x22);
})c"}},
        {"C's arithmetic result is copied into the eight-byte RAX return slice.",
         "B contains only CALL and RETURN; no local read, write, or synthetic call-effect SSA value is created for RAX.",
         "A's query-time RAX resolution crosses B's exit, reaches C's concrete RAX definition, and returns that value to A.",
         "The forward and backward slices show B's CALL operation as the relay between C's value and A's caller-side call effect.",
         "The full forward slice reaches A's post-call COPY without inventing a B-local RAX definition.",
         "The backward slice from A's observation reaches C's producer through the transit-only B call boundary.",
         "B has no local entry-read row for RAX because its Low P-code has no RAX operand; query-time return resolution is a separate fact that reaches C's definition.",
         "A's post-call read consumes the caller-side effect; B's return value comes from query-time callee-exit resolution, not a parameter binding."},
        false, {}, {}, std::move(traversal_origins));
}

/// Verifies guarded alternatives from a branching callee survive a branchy, reconvergent relay and remain matched.
/// The relay's own diamond reads RCX but rejoins before its sole child call and RETURN.
TEST(GlobalDfgReturnRelaySummaries, PreservesGuardedBranchReturnsThroughTransitRelay) {
    constexpr std::uint64_t caller_entry = 0x2f2000U;
    constexpr std::uint64_t relay_entry = 0x2f2100U;
    constexpr std::uint64_t leaf_entry = 0x2f2200U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto condition = storage("unique", 0x20U, 1U);
    const auto observed = storage("unique", 0x28U, 8U);

    // The caller exposes the call result as a real Low P-code use for forward traversal and the report.
    LowPcodeFixture caller{"guarded_return_caller", caller_entry};
    caller.call(relay_entry);
    caller.emit(operation(PcodeOpcode::copy, observed, {rax}));
    caller.return_from_function();
    const auto caller_input = caller.finish();

    // Both RCX-dependent arms reconverge before the child call, so no branch context can select another return value.
    LowPcodeFixture relay{"guarded_return_relay", relay_entry};
    relay.cbranch("alternate_route", rcx);
    relay.branch("return_join");
    relay.label("alternate_route");
    relay.branch("return_join");
    relay.label("return_join");
    relay.call(leaf_entry);
    relay.return_from_function();
    const auto relay_input = relay.finish();

    // A zero RCX selects 0x42; every other input selects 0x21, with both values reaching one return block.
    LowPcodeFixture leaf{"guarded_return_leaf", leaf_entry};
    leaf.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
    leaf.cbranch("zero_case", condition);
    leaf.emit(operation(PcodeOpcode::copy, rax, {storage("const", 0x21U, 8U)}));
    leaf.branch("return_join");
    leaf.label("zero_case");
    leaf.emit(operation(PcodeOpcode::copy, rax, {storage("const", 0x42U, 8U)}));
    leaf.label("return_join");
    leaf.return_from_function();
    const auto leaf_input = leaf.finish();

    GlobalDataFlowService service;
    const auto leaf_graph = service.build_function(leaf_input);
    ASSERT_TRUE(leaf_graph);
    const auto relay_graph = service.build_function(relay_input);
    ASSERT_TRUE(relay_graph);
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph);

    const auto caller_call = find_direct_call(**caller_graph, relay_entry);
    const auto relay_call = find_direct_call(**relay_graph, leaf_entry);
    ASSERT_NE(caller_call, nullptr);
    ASSERT_NE(relay_call, nullptr);

    // Select each value by the exact constant COPY so nearby SSA outputs cannot satisfy the return checks.
    const auto find_return_copy = [&](const GlobalDfgLocalGraph& graph, std::uint64_t constant) {
        return std::ranges::find_if(graph.values, [&](const auto& value) {
            if (value.kind != GlobalDfgValueKind::operation_output || value.storage != rax ||
                !value.defining_operation)
                return false;
            const auto definition = std::ranges::find(graph.operations, *value.defining_operation,
                                                      &GlobalDfgOperation::id);
            return definition != graph.operations.end() && definition->low_pcode.opcode == PcodeOpcode::copy &&
                   !definition->low_pcode.inputs.empty() &&
                   definition->low_pcode.inputs.front().space.name() == "const" &&
                   definition->low_pcode.inputs.front().offset == constant;
        });
    };
    const auto nonzero_return = find_return_copy(**leaf_graph, 0x21U);
    const auto zero_return = find_return_copy(**leaf_graph, 0x42U);
    ASSERT_NE(nonzero_return, (*leaf_graph)->values.end());
    ASSERT_NE(zero_return, (*leaf_graph)->values.end());
    ASSERT_TRUE(nonzero_return->defining_operation);
    ASSERT_TRUE(zero_return->defining_operation);

    const auto caller_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == caller_call->id &&
               value.storage == rax;
    });
    const auto caller_observation = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == observed &&
               value.defining_operation;
    });
    ASSERT_NE(caller_effect, (*caller_graph)->values.end());
    ASSERT_NE(caller_observation, (*caller_graph)->values.end());
    const auto observation_operation = std::ranges::find(
        (*caller_graph)->operations, *caller_observation->defining_operation, &GlobalDfgOperation::id);
    ASSERT_NE(observation_operation, (*caller_graph)->operations.end());
    EXPECT_EQ(observation_operation->inputs, std::vector<GlobalDfgId>{caller_effect->id});

    telemetry::SpanCaptureScope return_summary_spans;
    const auto summarized = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(summarized);
    EXPECT_FALSE(summarized->has_unresolved_remainder) << summarized->incomplete_reason;
    EXPECT_EQ(summarized->alternatives.size(), 2U)
        << "Both branch-specific return values must remain available through the transit-only relay.";

    GlobalDfgQueryPolicy recursive_reference_policy;
    recursive_reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    const auto recursive_reference = service.resolve_call_output(
        caller_call->id, GlobalDfgLocation{rax, false, {}}, recursive_reference_policy);
    ASSERT_TRUE(recursive_reference);
    EXPECT_EQ(summarized->has_unresolved_remainder, recursive_reference->has_unresolved_remainder);
    EXPECT_EQ(summarized->alternatives.size(), recursive_reference->alternatives.size());

    // Compare the semantic values while accounting for the relay's exhaustive no-op diamond: raw recursion retains
    // its two RCX route predicates, while the structural summary existentially removes their proven full coverage.
    const auto normalized_guard = [](std::string_view guard) {
        std::string normalized;
        for (const auto character : guard)
            if (character != '(' && character != ')' && character != ' ')
                normalized.push_back(character);
        std::size_t identity = normalized.find("true&&");
        while (identity != std::string::npos) {
            normalized.erase(identity, 6U);
            identity = normalized.find("true&&");
        }
        return normalized;
    };
    for (const auto* producer : {&*nonzero_return, &*zero_return}) {
        const auto actual = std::ranges::find_if(summarized->alternatives, [&](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::operation_output &&
                   alternative.value.function == std::optional<FunctionKey>{leaf_input.function.key} &&
                   alternative.value.graph_version == (*leaf_graph)->graph_version &&
                   alternative.value.value_id == producer->id;
        });
        ASSERT_NE(actual, summarized->alternatives.end());
        const auto reference = std::ranges::find_if(recursive_reference->alternatives, [&](const auto& alternative) {
            return alternative.value.kind == actual->value.kind && alternative.value.function == actual->value.function &&
                   alternative.value.graph_version == actual->value.graph_version &&
                   alternative.value.value_id == actual->value.value_id &&
                   alternative.value.storage == actual->value.storage;
        });
        ASSERT_NE(reference, recursive_reference->alternatives.end());
        EXPECT_EQ(actual->certainty, reference->certainty);
        const auto summary_guard = normalized_guard(actual->guard);
        const auto reference_guard = normalized_guard(reference->guard);
        EXPECT_NE(reference_guard.find("register:8:8!=0"), std::string::npos)
            << "The recursive reference should retain the nonzero arm of the transit diamond.";
        EXPECT_NE(reference_guard.find("register:8:8==0"), std::string::npos)
            << "The recursive reference should retain the zero arm of the transit diamond.";
        EXPECT_EQ(summary_guard.find("register:8:8!=0"), std::string::npos)
            << "The summarized result should remove the transit predicate only after proving both arms reconverge.";
        EXPECT_EQ(summary_guard.find("register:8:8==0"), std::string::npos)
            << "The summarized result should not leak the relay's irrelevant branch predicate.";
        EXPECT_TRUE(std::ranges::any_of(actual->call_context_guards, [&](const auto& context) {
            return context.call_site == relay_call->id &&
                   context.expression.find("register:8:8") != std::string::npos;
        })) << "The relay's local branch context remains available separately from the value guard.";
        const bool returns_zero = producer == &*zero_return;
        const bool has_matching_predicate = returns_zero
            ? actual->guard.find("register:8:8 == 0x0:8") != std::string::npos ||
                  actual->guard.find("register:8:8 == const:0:8") != std::string::npos
            : actual->guard.find("register:8:8 != 0x0:8") != std::string::npos ||
                  actual->guard.find("register:8:8 != const:0:8") != std::string::npos;
        EXPECT_TRUE(has_matching_predicate)
            << "Each constant must keep the branch predicate that selects its own return path: " << actual->guard;

        const std::vector<GlobalDfgNodeRef> expected_route{
            GlobalDfgNodeRef{leaf_input.function.key, (*leaf_graph)->graph_version,
                             *producer->defining_operation, true},
            GlobalDfgNodeRef{relay_input.function.key, (*relay_graph)->graph_version, relay_call->operation, true},
            GlobalDfgNodeRef{caller_input.function.key, (*caller_graph)->graph_version,
                             caller_call->operation, true}};
        EXPECT_EQ(actual->provenance, expected_route)
            << "The leaf producer, transit CALL, and root CALL must remain a single matched return route.";
    }
    const auto relay_summary_span = std::ranges::find(return_summary_spans.spans(),
                                                       "global_dfg.solve_return_relay_chain",
                                                       &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(relay_summary_span, return_summary_spans.spans().end());
    EXPECT_EQ(relay_summary_span->outcome, "ok");
    const auto span_integer_attribute = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find(relay_summary_span->attributes, key,
                                                 &telemetry::Field::key);
        if (attribute == relay_summary_span->attributes.end() ||
            !std::holds_alternative<std::int64_t>(attribute->value))
            return std::nullopt;
        return std::get<std::int64_t>(attribute->value);
    };
    EXPECT_EQ(span_integer_attribute("recode.global_dfg.return_relay.frame_count"), 1);
    EXPECT_EQ(span_integer_attribute("recode.global_dfg.return_relay.branch_operation_count"), 3);
    EXPECT_EQ(span_integer_attribute("recode.global_dfg.return_relay.local_proof_work_item_count"), 16);

    const GlobalDfgSliceOrigin return_origin{
        caller_input.function.key, caller_effect->id, false, (*caller_graph)->graph_version};
    const auto backward = service.backward_slice(return_origin);
    const auto forward = service.forward_slice(return_origin);
    const GlobalDfgNodeRef nonzero_ref{leaf_input.function.key, (*leaf_graph)->graph_version, nonzero_return->id, false};
    const GlobalDfgNodeRef zero_ref{leaf_input.function.key, (*leaf_graph)->graph_version, zero_return->id, false};
    const GlobalDfgNodeRef relay_call_ref{relay_input.function.key, (*relay_graph)->graph_version,
                                          relay_call->operation, true};
    const GlobalDfgNodeRef caller_call_ref{caller_input.function.key, (*caller_graph)->graph_version,
                                           caller_call->operation, true};
    const GlobalDfgNodeRef caller_effect_ref{caller_input.function.key, (*caller_graph)->graph_version,
                                             caller_effect->id, false};
    const GlobalDfgNodeRef observation_operation_ref{
        caller_input.function.key, (*caller_graph)->graph_version, observation_operation->id, true};
    // Both guarded producers must enter the same call-effect chain, and that chain must reach the caller's real use.
    EXPECT_FALSE(backward.incomplete) << backward.incomplete_reason;
    EXPECT_FALSE(forward.incomplete) << forward.incomplete_reason;
    EXPECT_TRUE(std::ranges::find(backward.nodes, nonzero_ref) != backward.nodes.end());
    EXPECT_TRUE(std::ranges::find(backward.nodes, zero_ref) != backward.nodes.end());
    EXPECT_TRUE(std::ranges::find(backward.nodes, relay_call_ref) != backward.nodes.end());
    EXPECT_TRUE(std::ranges::any_of(backward.edges, [&](const auto& edge) {
        return edge.dependency == nonzero_ref && edge.dependent == relay_call_ref &&
               edge.kind == GlobalDfgEdgeKind::call_effect;
    }));
    EXPECT_TRUE(std::ranges::any_of(backward.edges, [&](const auto& edge) {
        return edge.dependency == zero_ref && edge.dependent == relay_call_ref &&
               edge.kind == GlobalDfgEdgeKind::call_effect;
    }));
    EXPECT_TRUE(std::ranges::any_of(backward.edges, [&](const auto& edge) {
        return edge.dependency == relay_call_ref && edge.dependent == caller_call_ref &&
               edge.kind == GlobalDfgEdgeKind::call_effect;
    }));
    EXPECT_TRUE(std::ranges::any_of(backward.edges, [&](const auto& edge) {
        return edge.dependency == caller_call_ref && edge.dependent == caller_effect_ref &&
               edge.kind == GlobalDfgEdgeKind::call_effect;
    }));
    EXPECT_TRUE(std::ranges::any_of(forward.nodes, [&](const auto& node) {
        return node.function == caller_input.function.key && node.id == *caller_observation->defining_operation &&
               node.is_operation;
    })) << "The call-effect return must continue to the caller's explicit RAX consumer.";
    EXPECT_TRUE(std::ranges::any_of(forward.edges, [&](const auto& edge) {
        return edge.dependency == caller_effect_ref && edge.dependent == observation_operation_ref &&
               edge.kind == GlobalDfgEdgeKind::value_def_use;
    }));

    // The report starts at the post-call RAX effect so its backward graph shows both guarded producer routes.
    report::verify_function_report(
        service, "GuardedBranchReturnsThroughTransitRelay",
        "guarded_return_caller calls a branchy relay whose diamond reconverges before the child CALL, then receives one of "
        "two RAX constants selected by the leaf's RCX == 0 check.",
        {{caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t guarded_return_relay(uint64_t value);

void guarded_return_caller(uint64_t value) {
    uint64_t observed = guarded_return_relay(value);
    (void)observed;
})c"},
         {relay_input, *relay_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t guarded_return_leaf(uint64_t value);

uint64_t guarded_return_relay(uint64_t value) {
    if (value != 0U) {
        // The empty arms reconverge before the child call.
    } else {
        // This arm reaches the same child call.
    }
    return guarded_return_leaf(value);
})c"},
         {leaf_input, *leaf_graph, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t guarded_return_leaf(uint64_t value) {
    if (value == 0U) {
        return UINT64_C(0x42);
    }
    return UINT64_C(0x21);
})c"}},
        {"The zero predicate selects the 0x42 RAX producer; the nonzero path selects 0x21.",
         "The transit function branches on RCX but both arms reconverge before its sole child CALL.",
         "The relay has no local RAX write, memory effect, loop, or exceptional edge.",
         "Both exact values cross the guarded_return_relay -> guarded_return_leaf and "
         "guarded_return_caller -> guarded_return_relay boundaries with independent guards.",
         "The backward traversal from the caller's call effect reaches both leaf COPY operations through the relay CALL.",
         "The forward traversal reaches the caller's post-call COPY without inventing a local relay definition."},
        false, {}, {}, {return_origin});
}

/// Summarizes a post-call diamond without losing the local conditions selecting its RETURN route.
/// The two edge predicates become one exact disjunctive guard on the unchanged child result.
TEST(GlobalDfgReturnRelaySummaries, SummarizesPostCallDiamondGuards) {
    constexpr std::uint64_t caller_entry = 0x2f3000U;
    constexpr std::uint64_t relay_entry = 0x2f3100U;
    constexpr std::uint64_t leaf_entry = 0x2f3200U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto caller_result = storage("unique", 0x20U, 8U);

    // A real post-call use makes the interprocedural return observable from the root function.
    LowPcodeFixture caller{"post_call_diamond_caller", caller_entry};
    caller.call(relay_entry);
    caller.emit(operation(PcodeOpcode::copy, caller_result, {rax}));
    caller.return_from_function();
    const auto caller_input = caller.finish();

    // Both post-call routes return the child result, so the summary retains their disjunction on that value.
    LowPcodeFixture relay{"post_call_diamond_relay", relay_entry};
    relay.call(leaf_entry);
    relay.cbranch("alternate_route", rcx);
    relay.branch("return_join");
    relay.label("alternate_route");
    relay.branch("return_join");
    relay.label("return_join");
    relay.return_from_function();
    const auto relay_input = relay.finish();

    LowPcodeFixture leaf{"post_call_diamond_leaf", leaf_entry};
    leaf.emit(operation(PcodeOpcode::copy, rax, {storage("const", 0x7dU, 8U)}));
    leaf.return_from_function();
    const auto leaf_input = leaf.finish();

    GlobalDataFlowService service;
    const auto leaf_graph = service.build_function(leaf_input);
    ASSERT_TRUE(leaf_graph);
    const auto relay_graph = service.build_function(relay_input);
    ASSERT_TRUE(relay_graph);
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph);
    const auto caller_call = find_direct_call(**caller_graph, relay_entry);
    ASSERT_NE(caller_call, nullptr);

    telemetry::SpanCaptureScope summary_spans;
    const GlobalDfgLocation return_location{rax, false, {}};
    const auto actual = service.resolve_call_output(caller_call->id, return_location);
    ASSERT_TRUE(actual);
    EXPECT_FALSE(actual->has_unresolved_remainder) << actual->incomplete_reason;

    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    const auto reference = service.resolve_call_output(caller_call->id, return_location, reference_policy);
    ASSERT_TRUE(reference);
    EXPECT_EQ(actual->has_unresolved_remainder, reference->has_unresolved_remainder);
    ASSERT_EQ(actual->alternatives.size(), 1U);
    ASSERT_EQ(reference->alternatives.size(), 2U);
    const auto relay_summary_span = std::ranges::find(summary_spans.spans(),
                                                       "global_dfg.solve_return_relay_chain",
                                                       &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(relay_summary_span, summary_spans.spans().end())
        << "A post-call diamond with independent guards is now an exact relay-summary case.";
    EXPECT_EQ(relay_summary_span->outcome, "ok");
    const auto span_integer_attribute = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find(relay_summary_span->attributes, key, &telemetry::Field::key);
        if (attribute == relay_summary_span->attributes.end() ||
            !std::holds_alternative<std::int64_t>(attribute->value))
            return std::nullopt;
        return std::get<std::int64_t>(attribute->value);
    };
    EXPECT_EQ(span_integer_attribute("recode.global_dfg.return_relay.return_site_count"), 1);
    EXPECT_EQ(span_integer_attribute("recode.global_dfg.return_relay.post_call_route_count"), 2);

    const auto& summary_guard = actual->alternatives.front().guard;
    EXPECT_NE(summary_guard.find("value:v1 != 0"), std::string::npos) << summary_guard;
    EXPECT_NE(summary_guard.find("value:v1 == 0"), std::string::npos) << summary_guard;
    EXPECT_FALSE(std::ranges::any_of(summary_spans.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_return_relay_chain" && captured.outcome != "ok";
    })) << "A rejected summary attempt must not be mistaken for an exact result.";

    bool saw_nonzero_relay_route{};
    bool saw_zero_relay_route{};
    const auto leaf_value_exists = [&](const GlobalDfgResolutionAlternative& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{leaf_input.function.key} &&
               alternative.value.graph_version == (*leaf_graph)->graph_version &&
               alternative.value.storage == rax;
    };
    for (const auto& alternative : reference->alternatives) {
        ASSERT_TRUE(leaf_value_exists(alternative));
        saw_nonzero_relay_route = saw_nonzero_relay_route ||
                                  alternative.guard.find("value:v1 != 0") != std::string::npos;
        saw_zero_relay_route = saw_zero_relay_route ||
                               alternative.guard.find("value:v1 == 0") != std::string::npos;
        EXPECT_EQ(alternative.value.kind, actual->alternatives.front().value.kind);
        EXPECT_EQ(alternative.value.value_id, actual->alternatives.front().value.value_id);
        EXPECT_EQ(alternative.certainty, actual->alternatives.front().certainty);
        EXPECT_EQ(alternative.provenance, actual->alternatives.front().provenance);
    }
    EXPECT_TRUE(saw_nonzero_relay_route);
    EXPECT_TRUE(saw_zero_relay_route);
}

/// Rejects a post-call branch summary when the condition reads the returned register itself.
/// The output value controls whether the function reaches one RETURN or another, so leaf-independent guards are unsafe.
TEST(GlobalDfgReturnRelaySummaries, KeepsReturnDependentPostCallBranchOnReferencePath) {
    constexpr std::uint64_t caller_entry = 0x2f4000U;
    constexpr std::uint64_t relay_entry = 0x2f4100U;
    constexpr std::uint64_t leaf_entry = 0x2f4200U;
    const auto rax = storage("register", 0x00U, 8U);
    const auto caller_result = storage("unique", 0x20U, 8U);

    // Observe the relay result in the caller so the query traverses the full return boundary.
    LowPcodeFixture caller{"return_dependent_branch_caller", caller_entry};
    caller.call(relay_entry);
    caller.emit(operation(PcodeOpcode::copy, caller_result, {rax}));
    caller.return_from_function();
    const auto caller_input = caller.finish();

    // Both arms return the same implicit child result, but branch reachability depends on that result's bits.
    LowPcodeFixture relay{"return_dependent_branch_relay", relay_entry};
    relay.call(leaf_entry);
    relay.cbranch("nonzero_return", rax);
    relay.return_from_function();
    relay.label("nonzero_return");
    relay.return_from_function();
    const auto relay_input = relay.finish();

    LowPcodeFixture leaf{"return_dependent_branch_leaf", leaf_entry};
    leaf.emit(operation(PcodeOpcode::copy, rax, {storage("const", 0x7dU, 8U)}));
    leaf.return_from_function();
    const auto leaf_input = leaf.finish();

    GlobalDataFlowService service;
    ASSERT_TRUE(service.build_function(leaf_input));
    ASSERT_TRUE(service.build_function(relay_input));
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph);
    const auto caller_call = find_direct_call(**caller_graph, relay_entry);
    ASSERT_NE(caller_call, nullptr);

    telemetry::SpanCaptureScope summary_spans;
    const GlobalDfgLocation return_location{rax, false, {}};
    const auto actual = service.resolve_call_output(caller_call->id, return_location);
    ASSERT_TRUE(actual);
    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    const auto reference = service.resolve_call_output(caller_call->id, return_location, reference_policy);
    ASSERT_TRUE(reference);
    EXPECT_EQ(actual->has_unresolved_remainder, reference->has_unresolved_remainder);
    EXPECT_EQ(actual->incomplete_reason, reference->incomplete_reason);
    EXPECT_EQ(actual->alternatives.size(), reference->alternatives.size());
    EXPECT_FALSE(std::ranges::any_of(summary_spans.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_return_relay_chain";
    })) << "A result-dependent branch cannot be summarized by leaf-independent relay guards.";
}

/// Retains both branch-selected RETURN sites while resolving the child value through an iterative relay summary.
/// The report includes the local CFG and query-time RAX traversal so the two exit routes are visible together.
TEST(GlobalDfgReturnRelaySummaries, SummarizesGuardedMultipleReturnSitesThroughTransitRelay) {
    constexpr std::uint64_t caller_entry = 0x2f5000U;
    constexpr std::uint64_t relay_entry = 0x2f5100U;
    constexpr std::uint64_t leaf_entry = 0x2f5200U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto caller_result = storage("unique", 0x20U, 8U);
    const auto saved_condition = storage("unique", 0x28U, 8U);

    // Materialize the call result as a local SSA value so both traversal and report generation have a real origin.
    LowPcodeFixture caller{"multiple_return_caller", caller_entry};
    caller.call(relay_entry);
    caller.emit(operation(PcodeOpcode::copy, caller_result, {rax}));
    caller.return_from_function();
    const auto caller_input = caller.finish();

    // Snapshot RCX before the call so this route condition is independent of every child return register.
    LowPcodeFixture relay{"multiple_return_relay", relay_entry};
    relay.emit(operation(PcodeOpcode::copy, saved_condition, {rcx}));
    relay.branch("child_call");
    relay.label("child_call");
    relay.call(leaf_entry);
    relay.cbranch("nonzero_return", saved_condition);
    relay.return_from_function();
    relay.label("nonzero_return");
    relay.return_from_function();
    const auto relay_input = relay.finish();

    // The leaf supplies one concrete value that both local return sites forward unchanged.
    LowPcodeFixture leaf{"multiple_return_leaf", leaf_entry};
    leaf.emit(operation(PcodeOpcode::copy, rax, {storage("const", 0x91U, 8U)}));
    leaf.return_from_function();
    const auto leaf_input = leaf.finish();

    GlobalDataFlowService service;
    const auto leaf_graph = service.build_function(leaf_input);
    ASSERT_TRUE(leaf_graph);
    const auto relay_graph = service.build_function(relay_input);
    ASSERT_TRUE(relay_graph);
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph);
    EXPECT_EQ(std::ranges::count_if((*relay_graph)->operations, [](const auto& candidate) {
                  return candidate.low_pcode.opcode == PcodeOpcode::return_op;
              }),
              2U);
    const auto caller_call = find_direct_call(**caller_graph, relay_entry);
    const auto relay_call = find_direct_call(**relay_graph, leaf_entry);
    ASSERT_NE(caller_call, nullptr);
    ASSERT_NE(relay_call, nullptr);

    const auto call_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == caller_call->id &&
               value.storage == rax;
    });
    ASSERT_NE(call_effect, (*caller_graph)->values.end());

    telemetry::SpanCaptureScope summary_spans;
    const GlobalDfgLocation return_location{rax, false, {}};
    const auto summarized = service.resolve_call_output(caller_call->id, return_location);
    ASSERT_TRUE(summarized);
    EXPECT_FALSE(summarized->has_unresolved_remainder) << summarized->incomplete_reason;
    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    const auto reference = service.resolve_call_output(caller_call->id, return_location, reference_policy);
    ASSERT_TRUE(reference);
    EXPECT_FALSE(reference->has_unresolved_remainder) << reference->incomplete_reason;
    ASSERT_EQ(summarized->alternatives.size(), 1U);
    ASSERT_EQ(reference->alternatives.size(), 2U);

    const auto summary = std::ranges::find(summary_spans.spans(), "global_dfg.solve_return_relay_chain",
                                           &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(summary, summary_spans.spans().end());
    EXPECT_EQ(summary->outcome, "ok");
    // Span counters are optional in the test helper so a telemetry regression reports an assertion, not a crash.
    const auto integer_attribute = [&](std::string_view key) -> std::optional<std::int64_t> {
        const auto attribute = std::ranges::find(summary->attributes, key, &telemetry::Field::key);
        if (attribute == summary->attributes.end() || !std::holds_alternative<std::int64_t>(attribute->value))
            return std::nullopt;
        return std::get<std::int64_t>(attribute->value);
    };
    EXPECT_EQ(integer_attribute("recode.global_dfg.return_relay.return_site_count"), 2);
    EXPECT_EQ(integer_attribute("recode.global_dfg.return_relay.post_call_route_count"), 2);
    EXPECT_EQ(integer_attribute("recode.global_dfg.return_relay.transparent_unique_copy_count"), 1);

    // Locate the exact constant-producing COPY so a nearby RAX definition cannot satisfy the return oracle.
    const auto leaf_value = std::ranges::find_if((*leaf_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax &&
               value.defining_operation && std::ranges::any_of((*leaf_graph)->operations, [&](const auto& op) {
                   return op.id == *value.defining_operation && op.low_pcode.opcode == PcodeOpcode::copy &&
                          !op.low_pcode.inputs.empty() && op.low_pcode.inputs.front().space.name() == "const" &&
                          op.low_pcode.inputs.front().offset == 0x91U;
               });
    });
    ASSERT_NE(leaf_value, (*leaf_graph)->values.end());
    const auto& actual = summarized->alternatives.front();
    EXPECT_EQ(actual.value.function, std::optional<FunctionKey>{leaf_input.function.key});
    EXPECT_EQ(actual.value.graph_version, (*leaf_graph)->graph_version);
    EXPECT_EQ(actual.value.value_id, leaf_value->id);
    const auto& guard = actual.guard;
    EXPECT_NE(guard.find("register:8:8 != 0"), std::string::npos) << guard;
    EXPECT_NE(guard.find("register:8:8 == 0"), std::string::npos) << guard;
    bool saw_nonzero_route{};
    bool saw_zero_route{};
    for (const auto& expected_route : reference->alternatives) {
        EXPECT_EQ(expected_route.value.function, actual.value.function);
        EXPECT_EQ(expected_route.value.graph_version, actual.value.graph_version);
        EXPECT_EQ(expected_route.value.value_id, actual.value.value_id);
        EXPECT_EQ(expected_route.certainty, actual.certainty);
        EXPECT_EQ(expected_route.provenance, actual.provenance);
        saw_nonzero_route = saw_nonzero_route || expected_route.guard.find("register:8:8 != 0") != std::string::npos;
        saw_zero_route = saw_zero_route || expected_route.guard.find("register:8:8 == 0") != std::string::npos;
    }
    EXPECT_TRUE(saw_nonzero_route);
    EXPECT_TRUE(saw_zero_route);

    const GlobalDfgSliceOrigin return_origin{
        caller_input.function.key, call_effect->id, false, (*caller_graph)->graph_version};
    const auto backward = service.backward_slice(return_origin);
    const auto forward = service.forward_slice(return_origin);
    EXPECT_FALSE(backward.incomplete) << backward.incomplete_reason;
    EXPECT_FALSE(forward.incomplete) << forward.incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(backward.nodes, [&](const auto& node) {
        return node.function == relay_input.function.key && node.id == relay_call->operation && node.is_operation;
    }));
    EXPECT_TRUE(std::ranges::any_of(backward.nodes, [&](const auto& node) {
        return node.function == leaf_input.function.key && node.id == leaf_value->id && !node.is_operation;
    }));

    // Keep one compact report focused on route shape, return-site guards, and query-time interprocedural traversal.
    report::verify_function_report(
        service, "GuardedMultipleReturnSitesThroughTransitRelay",
        "A transit relay calls one leaf, then uses RCX to choose between two RETURN sites that forward the same implicit RAX value.",
        {{caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t multiple_return_relay(uint64_t value);

void multiple_return_caller(uint64_t value) {
    uint64_t observed = multiple_return_relay(value);
    (void)observed;
})c"},
         {relay_input, *relay_graph, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t multiple_return_leaf(void);

uint64_t multiple_return_relay(uint64_t value) {
    uint64_t saved_condition = value;
    uint64_t child_result = multiple_return_leaf();
    if (saved_condition != 0U) {
        return child_result;
    }
    return child_result;
})c"},
         {leaf_input, *leaf_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t multiple_return_leaf(uint64_t value) {
    return UINT64_C(0x91);
})c"}},
        {"Both local RETURN sites forward the exact same concrete leaf RAX definition.",
         "The two RCX branch routes remain a disjunction on the summarized RAX result.",
         "The backward traversal reaches the leaf producer through the relay and caller call effects.",
         "The traversal is complete because this fixture has closed direct targets and an acyclic relay body."},
        false, {}, {}, {return_origin});
}

/// Proves that a long exact return-relay route is resolved iteratively and remains matched to each caller site.
/// The two root calls share one callee graph; their returned value is equal, but their outermost provenance frames
/// must remain distinct so one invocation cannot inherit the other's continuation.
TEST(GlobalDfgReturnRelaySummaries, ResolvesTenThousandRelaysAndKeepsRepeatedCallSitesSeparate) {
    constexpr std::size_t relay_count = 10'000U;
    constexpr std::uint64_t code_base = 0x200000U;
    const auto rax = storage("register", 0U, 8U);
    const auto leaf_entry = code_base + static_cast<std::uint64_t>(relay_count) * 4U;
    const auto return_constant = 0x5a17U;
    std::vector<GlobalDfgFunctionInput> functions;
    functions.reserve(relay_count + 1U);

    // Each body is deliberately only CALL followed by RETURN, which is the exact shape accepted by the relay proof.
    for (std::size_t index = 0U; index < relay_count; ++index) {
        const auto entry = code_base + static_cast<std::uint64_t>(index) * 4U;
        LowPcodeFixture relay{"return_relay_" + std::to_string(index), entry};
        relay.call(entry + 4U);
        relay.return_from_function();
        functions.push_back(relay.finish());
    }
    LowPcodeFixture leaf{"return_relay_leaf", leaf_entry};
    leaf.emit(operation(PcodeOpcode::copy, rax, {storage("const", return_constant, 8U)}));
    leaf.return_from_function();
    functions.push_back(leaf.finish());

    GlobalDataFlowService service;
    telemetry::SpanCaptureScope batch_spans;
    const auto published = service.build_functions(functions);
    ASSERT_TRUE(published);
    ASSERT_EQ(published->size(), relay_count + 1U);
    EXPECT_EQ(std::ranges::count_if(batch_spans.spans(), [](const auto& captured) {
                  return captured.name == "global_dfg.build_local_graph" ||
                         captured.name == "global_dfg.build_cfg" ||
                         captured.name == "global_dfg.build_sparse_ssa";
              }),
              0U)
        << "A 10,000-function publication must remain observable through its aggregate batch span, not per-function stages.";
    EXPECT_EQ(std::ranges::count_if(batch_spans.spans(), [](const auto& captured) {
                  return captured.name == "global_dfg.service.build_functions";
              }),
              1U);

    // Two statically distinct root call sites exercise one shared callee chain with separate matched continuations.
    const auto caller_entry = leaf_entry + 0x100U;
    LowPcodeFixture caller{"return_relay_two_call_sites", caller_entry};
    caller.call(code_base);
    caller.call(code_base);
    caller.return_from_function();
    const auto caller_input = caller.finish();
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph);
    std::vector<const GlobalDfgCallBoundary*> root_calls;
    for (const auto& boundary : (*caller_graph)->call_boundaries) {
        if (boundary.direct_target == code_base)
            root_calls.push_back(&boundary);
    }
    ASSERT_EQ(root_calls.size(), 2U);
    const auto leaf_output = std::ranges::find_if((*published).back()->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax;
    });
    ASSERT_NE(leaf_output, (*published).back()->values.end());
    ASSERT_TRUE(leaf_output->defining_operation);
    const auto leaf_write = std::ranges::find_if((*published).back()->operations, [&](const auto& operation) {
        return operation.id == *leaf_output->defining_operation;
    });
    ASSERT_NE(leaf_write, (*published).back()->operations.end());
    ASSERT_EQ(leaf_write->low_pcode.inputs.size(), 1U);
    EXPECT_EQ(leaf_write->low_pcode.inputs.front().offset, return_constant);

    GlobalDfgQueryPolicy policy;
    // The existing depth contract charges both the callee-exit frame and its nested call boundary per relay.
    policy.maximum_call_depth = relay_count * 2U + 2U;
    policy.maximum_visited_states = relay_count + 32U;
    telemetry::SpanCaptureScope span_capture;
    const auto first = service.resolve_call_output(root_calls[0]->id, GlobalDfgLocation{rax, false, {}}, policy);
    const auto second = service.resolve_call_output(root_calls[1]->id, GlobalDfgLocation{rax, false, {}}, policy);
    ASSERT_TRUE(first);
    ASSERT_TRUE(second);
    for (const auto* result : {&*first, &*second}) {
        ASSERT_FALSE(result->has_unresolved_remainder) << result->incomplete_reason;
        ASSERT_EQ(result->alternatives.size(), 1U);
        EXPECT_EQ(result->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
        EXPECT_EQ(result->alternatives.front().value.function,
                  std::optional<FunctionKey>{functions.back().function.key});
        EXPECT_EQ(result->alternatives.front().value.value_id, leaf_output->id);
        ASSERT_EQ(result->alternatives.front().provenance.size(), relay_count + 2U)
            << "The full route includes one leaf definition, one leaf-call continuation, and every summarized relay.";
        EXPECT_FALSE(result->alternatives.front().guard.starts_with("unknown"))
            << "The bounded guard renderer must not turn a complete exact direct-call route into an unknown guard.";
    }
    const auto first_root_operation = std::ranges::find(
        (*caller_graph)->operations, root_calls[0]->operation, &GlobalDfgOperation::id);
    const auto second_root_operation = std::ranges::find(
        (*caller_graph)->operations, root_calls[1]->operation, &GlobalDfgOperation::id);
    ASSERT_NE(first_root_operation, (*caller_graph)->operations.end());
    ASSERT_NE(second_root_operation, (*caller_graph)->operations.end());
    EXPECT_EQ(first->alternatives.front().provenance.back(),
              (GlobalDfgNodeRef{caller_input.function.key, (*caller_graph)->graph_version,
                                first_root_operation->id, true}));
    EXPECT_EQ(second->alternatives.front().provenance.back(),
              (GlobalDfgNodeRef{caller_input.function.key, (*caller_graph)->graph_version,
                                second_root_operation->id, true}));
    EXPECT_NE(first->alternatives.front().provenance.back(), second->alternatives.front().provenance.back());

    const auto relay_spans = std::ranges::count_if(span_capture.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_return_relay_chain" && captured.outcome == "ok";
    });
    EXPECT_EQ(relay_spans, 2U);
    EXPECT_TRUE(std::ranges::any_of(span_capture.spans(), [&](const auto& captured) {
        return captured.name == "global_dfg.solve_return_relay_chain" &&
               std::ranges::any_of(captured.attributes, [](const auto& attribute) {
                   return attribute.key == "recode.global_dfg.return_relay.frame_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == static_cast<std::int64_t>(relay_count);
               });
    }));
}

/// Verifies iterative relay summaries honor explicit depth and work budgets without caching partial results.
/// The same three-relay route is queried with insufficient depth, insufficient visited states, and then the default
/// policy; the bounded queries must expose their exact frontier reason while the later query still reaches the leaf.
TEST(GlobalDfgReturnRelaySummaries, ReturnRelayHonorsBudgetsAndDoesNotCachePartialResults) {
    constexpr std::size_t relay_count = 3U;
    constexpr std::uint64_t code_base = 0x2f1b00U;
    constexpr std::uint64_t caller_entry = code_base + 0x500U;
    constexpr std::uint64_t return_constant = 0x5a17U;
    const auto rax = storage("register", 0U, 8U);
    std::vector<GlobalDfgFunctionInput> functions;
    std::vector<std::uint64_t> relay_entries;
    functions.reserve(relay_count + 2U);
    relay_entries.reserve(relay_count);

    // Give each relay a separate entry and one exact CALL/RETURN continuation so every summarized frame is matched.
    for (std::size_t index = 0U; index < relay_count; ++index) {
        const auto entry = code_base + static_cast<std::uint64_t>(index) * 0x100U;
        const auto target = code_base + static_cast<std::uint64_t>(index + 1U) * 0x100U;
        LowPcodeFixture relay{"budget_return_relay_" + std::to_string(index), entry};
        relay.call(target);
        relay.return_from_function();
        relay_entries.push_back(entry);
        functions.push_back(relay.finish());
    }
    const auto leaf_entry = code_base + static_cast<std::uint64_t>(relay_count) * 0x100U;
    LowPcodeFixture leaf_fixture{"budget_return_leaf", leaf_entry};
    leaf_fixture.emit(operation(PcodeOpcode::copy, rax, {storage("const", return_constant, 8U)}));
    leaf_fixture.return_from_function();
    const auto leaf_input = leaf_fixture.finish();
    functions.push_back(leaf_input);

    LowPcodeFixture caller_fixture{"budget_return_caller", caller_entry};
    caller_fixture.call(relay_entries.front());
    caller_fixture.emit(operation(PcodeOpcode::copy, storage("unique", caller_entry + 0x20U, 8U), {rax}));
    caller_fixture.return_from_function();
    const auto caller_input = caller_fixture.finish();
    functions.push_back(caller_input);

    GlobalDataFlowService service;
    const auto publication = service.build_functions(functions);
    ASSERT_TRUE(publication);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(caller_graph);
    const auto* caller_call = find_direct_call(**caller_graph, relay_entries.front());
    ASSERT_NE(caller_call, nullptr);

    /// Confirms one summary span records a requested bounded incompleteness category.
    /// @param captured Spans emitted by one isolated call-output query.
    /// @param reason Stable budget reason expected on the summary span.
    /// @return True when the iterative solver reported the same reason as its result envelope.
    const auto has_budget_span = [](const auto& captured, std::string_view reason) {
        return std::ranges::any_of(captured, [&](const auto& span) {
            if (span.name != "global_dfg.solve_return_relay_chain" || span.outcome != "partial")
                return false;
            return std::ranges::any_of(span.attributes, [&](const auto& attribute) {
                return attribute.key == "recode.global_dfg.return_relay.incomplete_reason" &&
                       std::holds_alternative<std::string>(attribute.value) &&
                       std::get<std::string>(attribute.value) == reason;
            });
        });
    };

    GlobalDfgQueryPolicy depth_limited_policy;
    depth_limited_policy.maximum_call_depth = relay_count * 2U;
    telemetry::SpanCaptureScope depth_spans;
    const auto depth_limited = service.resolve_call_output(
        caller_call->id, GlobalDfgLocation{rax, false, {}}, depth_limited_policy);
    ASSERT_TRUE(depth_limited);
    EXPECT_TRUE(depth_limited->has_unresolved_remainder);
    EXPECT_EQ(depth_limited->incomplete_reason, "call_depth_budget");
    EXPECT_LE(depth_limited->visited_states, depth_limited_policy.maximum_visited_states);
    EXPECT_TRUE(has_budget_span(depth_spans.spans(), "call_depth_budget"));

    GlobalDfgQueryPolicy state_limited_policy;
    state_limited_policy.maximum_call_depth = relay_count * 2U + 8U;
    state_limited_policy.maximum_visited_states = relay_count;
    telemetry::SpanCaptureScope state_spans;
    const auto state_limited = service.resolve_call_output(
        caller_call->id, GlobalDfgLocation{rax, false, {}}, state_limited_policy);
    ASSERT_TRUE(state_limited);
    EXPECT_TRUE(state_limited->has_unresolved_remainder);
    EXPECT_EQ(state_limited->incomplete_reason, "visited_state_budget");
    EXPECT_LE(state_limited->visited_states, state_limited_policy.maximum_visited_states);
    EXPECT_TRUE(has_budget_span(state_spans.spans(), "visited_state_budget"));

    // A complete follow-up on the same static root must solve the full route rather than replaying either frontier.
    const auto complete = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(complete);
    EXPECT_FALSE(complete->has_unresolved_remainder) << complete->incomplete_reason;
    ASSERT_EQ(complete->alternatives.size(), 1U);
    EXPECT_EQ(complete->alternatives.front().value.function, std::optional<FunctionKey>{leaf_input.function.key});
    const auto leaf_graph = service.get_local_graph(leaf_input.function.key);
    ASSERT_TRUE(leaf_graph);
    const auto leaf_return = std::ranges::find_if((*leaf_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax;
    });
    ASSERT_NE(leaf_return, (*leaf_graph)->values.end());
    EXPECT_EQ(complete->alternatives.front().value.graph_version, (*leaf_graph)->graph_version);
    EXPECT_EQ(complete->alternatives.front().value.value_id, std::optional<GlobalDfgId>{leaf_return->id});

    const auto call_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == caller_call->id &&
               value.storage == rax;
    });
    ASSERT_NE(call_effect, (*caller_graph)->values.end());
    const std::vector traversal_origins{GlobalDfgSliceOrigin{
        caller_input.function.key, call_effect->id, false, (*caller_graph)->graph_version}};
    std::vector<report::GlobalDfgReportFunction> report_functions;
    report_functions.push_back(report::GlobalDfgReportFunction{
        caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
        "uint64_t budget_return_caller(void) {\n    return budget_return_relay_0();\n}"});
    for (std::size_t index = 0U; index < relay_count; ++index) {
        const auto& relay_input = functions[index];
        const auto relay_graph = service.get_local_graph(relay_input.function.key);
        ASSERT_TRUE(relay_graph);
        const auto next_name = index + 1U == relay_count
                                   ? std::string{"budget_return_leaf"}
                                   : "budget_return_relay_" + std::to_string(index + 1U);
        report_functions.push_back(report::GlobalDfgReportFunction{
            relay_input, *relay_graph, {{"register:0x0:8", "RAX"}},
            "uint64_t budget_return_relay_" + std::to_string(index) + "(void) {\n    return " + next_name +
                "();\n}"});
    }
    report_functions.push_back(report::GlobalDfgReportFunction{
        leaf_input, *leaf_graph, {{"register:0x0:8", "RAX"}},
        "uint64_t budget_return_leaf(void) { return 0x5a17; }"});
    report::verify_function_report(
        service, "ReturnRelayHonorsBudgetsAndDoesNotCachePartialResults",
        "One exact three-relay route is queried with a call-depth limit and a visited-state limit that stop before "
        "the leaf. Both results expose their matching budget frontiers. A later default-policy query on the same "
        "caller reaches the exact leaf return, demonstrating that partial bounded results are query-local.",
        std::move(report_functions),
        {"The depth-limited query returns a call_depth_budget frontier without exceeding its configured call depth.",
         "The state-limited query returns a visited_state_budget frontier without exceeding its state allowance.",
         "Both partial outcomes are recorded on the iterative relay summary span with the matching reason.",
         "A subsequent complete query on the same root reaches the exact leaf RAX output.",
         "Backward traversal reaches the leaf constant through all three matched call continuations; forward "
         "traversal reaches the caller's post-call observation."},
        false, {}, {}, std::vector<GlobalDfgSliceOrigin>{traversal_origins.front()}, true);
}

/// Verifies harmless full-width COPY aliases between a nested call and RETURN remain eligible for iterative summaries.
/// The accelerated result must match the recursive reference and preserve the leaf definition and caller continuation.
TEST(GlobalDfgReturnRelaySummaries, SummarizesFullWidthCopyAliasesAroundNestedReturn) {
    constexpr std::uint64_t caller_entry = 0x2f1000U;
    constexpr std::uint64_t relay_entry = 0x2f1100U;
    constexpr std::uint64_t leaf_entry = 0x2f1200U;
    constexpr std::uint64_t returned_constant = 0x6b2dU;
    const auto rax = storage("register", 0U, 8U);
    const auto relay_temporary = storage("unique", relay_entry + 0x20U, 8U);
    const auto caller_result = storage("unique", caller_entry + 0x20U, 8U);

    LowPcodeFixture leaf{"copy_relay_leaf", leaf_entry};
    leaf.emit(operation(PcodeOpcode::copy, rax, {storage("const", returned_constant, 8U)}));
    leaf.return_from_function();
    LowPcodeFixture relay{"copy_relay_wrapper", relay_entry};
    relay.call(leaf_entry);
    // A full-width read-only COPY captures RAX in a unique temporary without changing the returned register.
    relay.emit(operation(PcodeOpcode::copy, relay_temporary, {rax}));
    relay.return_from_function();
    LowPcodeFixture caller{"copy_relay_caller", caller_entry};
    caller.call(relay_entry);
    caller.emit(operation(PcodeOpcode::copy, caller_result, {rax}));
    caller.return_from_function();

    const auto leaf_input = leaf.finish();
    const auto relay_input = relay.finish();
    const auto caller_input = caller.finish();
    GlobalDataFlowService service;
    const std::array inputs{leaf_input, relay_input, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    ASSERT_EQ(published->size(), inputs.size());
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    const auto relay_graph = service.get_local_graph(relay_input.function.key);
    const auto leaf_graph = service.get_local_graph(leaf_input.function.key);
    ASSERT_TRUE(caller_graph);
    ASSERT_TRUE(relay_graph);
    ASSERT_TRUE(leaf_graph);
    const auto* caller_call = find_direct_call(**caller_graph, relay_entry);
    ASSERT_NE(caller_call, nullptr);
    const auto relay_call = std::ranges::find_if((*relay_graph)->call_boundaries, [&](const auto& boundary) {
        return boundary.direct_target == leaf_entry;
    });
    ASSERT_NE(relay_call, (*relay_graph)->call_boundaries.end());
    const auto leaf_output = std::ranges::find_if((*leaf_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax;
    });
    ASSERT_NE(leaf_output, (*leaf_graph)->values.end());
    const auto caller_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == caller_call->id &&
               value.storage == rax;
    });
    ASSERT_NE(caller_effect, (*caller_graph)->values.end());

    telemetry::SpanCaptureScope span_capture;
    const auto accelerated = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(accelerated);
    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    const auto reference = service.resolve_call_output(
        caller_call->id, GlobalDfgLocation{rax, false, {}}, reference_policy);
    ASSERT_TRUE(reference);
    ASSERT_FALSE(accelerated->has_unresolved_remainder) << accelerated->incomplete_reason;
    ASSERT_FALSE(reference->has_unresolved_remainder) << reference->incomplete_reason;
    ASSERT_EQ(accelerated->alternatives.size(), 1U);
    ASSERT_EQ(reference->alternatives.size(), 1U);
    const auto& actual = accelerated->alternatives.front();
    const auto& expected = reference->alternatives.front();
    EXPECT_EQ(actual.value.function, std::optional<FunctionKey>{leaf_input.function.key});
    EXPECT_EQ(actual.value.value_id, leaf_output->id);
    EXPECT_EQ(actual.value.function, expected.value.function);
    EXPECT_EQ(actual.value.graph_version, expected.value.graph_version);
    EXPECT_EQ(actual.value.value_id, expected.value.value_id);
    EXPECT_EQ(actual.guard, expected.guard);
    EXPECT_EQ(actual.certainty, expected.certainty);
    EXPECT_EQ(actual.provenance, expected.provenance);

    const auto relay_span = std::ranges::find_if(span_capture.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_return_relay_chain";
    });
    ASSERT_NE(relay_span, span_capture.spans().end())
        << "One proven full-width COPY into a unique temporary must not disable the iterative relay summary.";
    EXPECT_EQ(relay_span->outcome, "ok");
    EXPECT_TRUE(std::ranges::any_of(relay_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.return_relay.frame_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 1;
    }));
    EXPECT_TRUE(std::ranges::any_of(relay_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.return_relay.transparent_unique_copy_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 1;
    })) << "The iterative span must explain that it admitted one harmless full-width temporary copy.";

    report::verify_function_report(
        service, "ReturnRelaySummaryAcceptsFullWidthCopyAliases",
        "The caller invokes a transit wrapper whose Low P-code copies the call result into an eight-byte unique "
        "temporary without writing RAX. The exact full-width read preserves the leaf result and must remain eligible "
        "for the iterative matched-continuation summary.",
        {{caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
          "uint64_t copy_relay_caller(void) {\n    return copy_relay_wrapper();\n}"},
         {relay_input, *relay_graph, {{"register:0x0:8", "RAX"}},
          "uint64_t copy_relay_wrapper(void) {\n    // Low P-code copies RAX to a unique temporary without changing it.\n    return copy_relay_leaf();\n}"},
         {leaf_input, *leaf_graph, {{"register:0x0:8", "RAX"}},
          "uint64_t copy_relay_leaf(void) {\n    return 0x6b2d;\n}"}},
        {"The wrapper's full-width COPY reads RAX into unique space and does not write the returned register.",
         "The accelerated query and recursive reference resolve to the same leaf RAX definition and provenance.",
         "The matched caller-to-wrapper continuation remains present in the returned route."},
        false, {}, {},
        {GlobalDfgSliceOrigin{caller_input.function.key, caller_effect->id, false,
                              (*caller_graph)->graph_version}},
        true);
}

/// Keeps return-relay acceleration limited to copies that provably leave machine return state unchanged.
/// This differential fixture rejects a partial-width temporary read, a computed temporary, and a local RAX write.
TEST(GlobalDfgReturnRelaySummaries, RejectsPartialComputedAndRegisterWritingCopyAliases) {
    constexpr std::uint64_t leaf_entry = 0x2f2200U;
    constexpr std::uint64_t partial_relay_entry = 0x2f2300U;
    constexpr std::uint64_t computed_relay_entry = 0x2f2400U;
    constexpr std::uint64_t register_write_relay_entry = 0x2f2500U;
    constexpr std::uint64_t partial_caller_entry = 0x2f2600U;
    constexpr std::uint64_t computed_caller_entry = 0x2f2700U;
    constexpr std::uint64_t register_write_caller_entry = 0x2f2800U;
    constexpr std::uint64_t returned_constant = 0x6b2dU;
    constexpr std::uint64_t overwritten_constant = 0x7719U;
    const auto rax = storage("register", 0U, 8U);

    LowPcodeFixture leaf_fixture{"unsafe_relay_leaf", leaf_entry};
    leaf_fixture.emit(operation(PcodeOpcode::copy, rax, {storage("const", returned_constant, 8U)}));
    leaf_fixture.return_from_function();
    LowPcodeFixture partial_relay_fixture{"partial_copy_relay", partial_relay_entry};
    partial_relay_fixture.call(leaf_entry);
    partial_relay_fixture.emit(operation(PcodeOpcode::copy,
                                         storage("unique", partial_relay_entry + 0x20U, 4U), {rax}));
    partial_relay_fixture.return_from_function();
    LowPcodeFixture computed_relay_fixture{"computed_copy_relay", computed_relay_entry};
    computed_relay_fixture.call(leaf_entry);
    computed_relay_fixture.emit(operation(PcodeOpcode::int_add,
                                          storage("unique", computed_relay_entry + 0x20U, 8U),
                                          {rax, storage("const", 0U, 8U)}));
    computed_relay_fixture.return_from_function();
    LowPcodeFixture register_write_relay_fixture{"register_write_relay", register_write_relay_entry};
    register_write_relay_fixture.call(leaf_entry);
    register_write_relay_fixture.emit(operation(
        PcodeOpcode::copy, rax, {storage("const", overwritten_constant, 8U)}));
    register_write_relay_fixture.return_from_function();

    LowPcodeFixture partial_caller_fixture{"partial_copy_caller", partial_caller_entry};
    partial_caller_fixture.call(partial_relay_entry);
    partial_caller_fixture.emit(operation(PcodeOpcode::copy,
                                         storage("unique", partial_caller_entry + 0x20U, 8U), {rax}));
    partial_caller_fixture.return_from_function();
    LowPcodeFixture computed_caller_fixture{"computed_copy_caller", computed_caller_entry};
    computed_caller_fixture.call(computed_relay_entry);
    computed_caller_fixture.emit(operation(PcodeOpcode::copy,
                                           storage("unique", computed_caller_entry + 0x20U, 8U), {rax}));
    computed_caller_fixture.return_from_function();
    LowPcodeFixture register_write_caller_fixture{"register_write_caller", register_write_caller_entry};
    register_write_caller_fixture.call(register_write_relay_entry);
    register_write_caller_fixture.emit(operation(PcodeOpcode::copy,
                                                 storage("unique", register_write_caller_entry + 0x20U, 8U),
                                                 {rax}));
    register_write_caller_fixture.return_from_function();

    const auto leaf_input = leaf_fixture.finish();
    const auto partial_relay_input = partial_relay_fixture.finish();
    const auto computed_relay_input = computed_relay_fixture.finish();
    const auto register_write_relay_input = register_write_relay_fixture.finish();
    const auto partial_caller_input = partial_caller_fixture.finish();
    const auto computed_caller_input = computed_caller_fixture.finish();
    const auto register_write_caller_input = register_write_caller_fixture.finish();
    const std::array inputs{leaf_input, partial_relay_input, computed_relay_input,
                            register_write_relay_input, partial_caller_input, computed_caller_input,
                            register_write_caller_input};
    GlobalDataFlowService service;
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    ASSERT_EQ(published->size(), inputs.size());

    const auto partial_caller_graph = service.get_local_graph(partial_caller_input.function.key);
    const auto computed_caller_graph = service.get_local_graph(computed_caller_input.function.key);
    const auto register_write_caller_graph = service.get_local_graph(register_write_caller_input.function.key);
    const auto partial_relay_graph = service.get_local_graph(partial_relay_input.function.key);
    const auto computed_relay_graph = service.get_local_graph(computed_relay_input.function.key);
    const auto register_write_relay_graph = service.get_local_graph(register_write_relay_input.function.key);
    const auto leaf_graph = service.get_local_graph(leaf_input.function.key);
    ASSERT_TRUE(partial_caller_graph);
    ASSERT_TRUE(computed_caller_graph);
    ASSERT_TRUE(register_write_caller_graph);
    ASSERT_TRUE(partial_relay_graph);
    ASSERT_TRUE(computed_relay_graph);
    ASSERT_TRUE(register_write_relay_graph);
    ASSERT_TRUE(leaf_graph);

    const auto leaf_return = std::ranges::find_if((*leaf_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax;
    });
    const auto overwritten_return = std::ranges::find_if((*register_write_relay_graph)->values,
                                                          [&](const auto& value) {
        if (value.kind != GlobalDfgValueKind::operation_output || value.storage != rax ||
            !value.defining_operation)
            return false;
        const auto definition = std::ranges::find((*register_write_relay_graph)->operations,
                                                  *value.defining_operation, &GlobalDfgOperation::id);
        return definition != (*register_write_relay_graph)->operations.end() &&
               definition->low_pcode.opcode == PcodeOpcode::copy &&
               definition->low_pcode.inputs.size() == 1U &&
               definition->low_pcode.inputs.front().space.name() == "const" &&
               definition->low_pcode.inputs.front().offset == overwritten_constant;
    });
    ASSERT_NE(leaf_return, (*leaf_graph)->values.end());
    ASSERT_NE(overwritten_return, (*register_write_relay_graph)->values.end());

    struct RelayQuery final {
        /// Caller graph and call site used to resolve one relay result.
        const GlobalDfgLocalGraph* caller_graph{};
        /// Call site whose post-call RAX value is checked in both resolver modes.
        const GlobalDfgCallBoundary* caller_call{};
        /// Function owning the precise RAX producer expected from the fixture path.
        FunctionKey expected_value_function;
        /// SSA value identity that proves which leaf or relay definition reaches the caller.
        GlobalDfgId expected_value_id{};
        /// Stable explanation of the rejected body shape.
        std::string_view rejection_reason;
    };
    const auto* partial_call = find_direct_call(**partial_caller_graph, partial_relay_entry);
    const auto* computed_call = find_direct_call(**computed_caller_graph, computed_relay_entry);
    const auto* register_write_call = find_direct_call(**register_write_caller_graph,
                                                       register_write_relay_entry);
    ASSERT_NE(partial_call, nullptr);
    ASSERT_NE(computed_call, nullptr);
    ASSERT_NE(register_write_call, nullptr);
    const std::array queries{
        RelayQuery{partial_caller_graph->get(), partial_call, leaf_input.function.key, leaf_return->id,
                   "four-byte COPY cannot stand in for the full eight-byte return slice"},
        RelayQuery{computed_caller_graph->get(), computed_call, leaf_input.function.key, leaf_return->id,
                   "INT_ADD is a computation even when its literal happens to be zero"},
        RelayQuery{register_write_caller_graph->get(), register_write_call,
                   register_write_relay_input.function.key, overwritten_return->id,
                   "a local write to RAX changes the machine return state and must remain visible"},
    };
    std::vector<GlobalDfgSliceOrigin> return_origins;
    return_origins.reserve(queries.size());
    for (const auto& query : queries) {
        const auto call_effect = std::ranges::find_if(query.caller_graph->values, [&](const auto& value) {
            return value.kind == GlobalDfgValueKind::call_effect && value.call_site == query.caller_call->id &&
                   value.storage == rax;
        });
        ASSERT_NE(call_effect, query.caller_graph->values.end());
        return_origins.push_back(GlobalDfgSliceOrigin{query.caller_graph->function, call_effect->id, false,
                                                      query.caller_graph->graph_version});

        telemetry::SpanCaptureScope span_capture;
        const auto accelerated = service.resolve_call_output(query.caller_call->id,
                                                             GlobalDfgLocation{rax, false, {}});
        ASSERT_TRUE(accelerated) << query.rejection_reason;
        GlobalDfgQueryPolicy reference_policy;
        reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
        const auto reference = service.resolve_call_output(query.caller_call->id,
                                                           GlobalDfgLocation{rax, false, {}}, reference_policy);
        ASSERT_TRUE(reference) << query.rejection_reason;
        EXPECT_EQ(accelerated->has_unresolved_remainder, reference->has_unresolved_remainder)
            << query.rejection_reason;
        EXPECT_EQ(accelerated->incomplete_reason, reference->incomplete_reason) << query.rejection_reason;
        ASSERT_EQ(accelerated->alternatives.size(), 1U) << query.rejection_reason;
        EXPECT_EQ(accelerated->alternatives.front().value.function,
                  std::optional<FunctionKey>{query.expected_value_function}) << query.rejection_reason;
        EXPECT_EQ(accelerated->alternatives.front().value.value_id,
                  std::optional<GlobalDfgId>{query.expected_value_id}) << query.rejection_reason;
        ASSERT_EQ(accelerated->alternatives.size(), reference->alternatives.size()) << query.rejection_reason;
        for (std::size_t index = 0U; index < accelerated->alternatives.size(); ++index) {
            const auto& actual = accelerated->alternatives[index];
            const auto& expected = reference->alternatives[index];
            EXPECT_EQ(actual.value.kind, expected.value.kind) << query.rejection_reason;
            EXPECT_EQ(actual.value.function, expected.value.function) << query.rejection_reason;
            EXPECT_EQ(actual.value.graph_version, expected.value.graph_version) << query.rejection_reason;
            EXPECT_EQ(actual.value.value_id, expected.value.value_id) << query.rejection_reason;
            EXPECT_EQ(actual.value.constant_value, expected.value.constant_value) << query.rejection_reason;
            EXPECT_EQ(actual.value.storage, expected.value.storage) << query.rejection_reason;
            EXPECT_EQ(actual.guard, expected.guard) << query.rejection_reason;
            EXPECT_EQ(actual.certainty, expected.certainty) << query.rejection_reason;
            EXPECT_EQ(actual.provenance, expected.provenance) << query.rejection_reason;
        }
        EXPECT_FALSE(std::ranges::any_of(span_capture.spans(), [](const auto& captured) {
            return captured.name == "global_dfg.solve_return_relay_chain";
        })) << "Rejected relay bodies must use the general resolver, not claim the iterative shortcut.";
    }

    report::verify_function_report(
        service, "UnsafeReturnRelayAliasesStayOnGeneralResolver",
        "Three CALL/RETURN candidates contain respectively a partial-width COPY, an arithmetic result, and a local "
        "RAX write. The first two do not alter RAX but are outside the exact full-width-copy proof; the third changes "
        "the returned machine state. Every accelerated query is compared to the recursive reference.",
        {{partial_caller_input, *partial_caller_graph, {{"register:0x0:8", "RAX"}},
          "void partial_copy_caller(void) {\n    uint64_t observed = partial_copy_relay();\n    (void)observed;\n}"},
         {partial_relay_input, *partial_relay_graph, {{"register:0x0:8", "RAX"}},
          "uint64_t partial_copy_relay(void) {\n    uint64_t value = unsafe_relay_leaf();\n"
          "    // Low P-code captures only the low four bytes in unique space.\n    return value;\n}"},
         {computed_caller_input, *computed_caller_graph, {{"register:0x0:8", "RAX"}},
          "void computed_copy_caller(void) {\n    uint64_t observed = computed_copy_relay();\n    (void)observed;\n}"},
         {computed_relay_input, *computed_relay_graph, {{"register:0x0:8", "RAX"}},
          "uint64_t computed_copy_relay(void) {\n    uint64_t value = unsafe_relay_leaf();\n"
          "    uint64_t discarded = value + 0;\n    return value;\n}"},
         {register_write_caller_input, *register_write_caller_graph, {{"register:0x0:8", "RAX"}},
          "void register_write_caller(void) {\n    uint64_t observed = register_write_relay();\n"
          "    (void)observed;\n}"},
         {register_write_relay_input, *register_write_relay_graph, {{"register:0x0:8", "RAX"}},
          "uint64_t register_write_relay(void) {\n    (void)unsafe_relay_leaf();\n"
          "    // Low P-code replaces RAX after the child returns.\n    return 0x7719;\n}"},
         {leaf_input, *leaf_graph, {{"register:0x0:8", "RAX"}},
          "uint64_t unsafe_relay_leaf(void) { return 0x6b2d; }"}},
        {"A partial-width unique COPY is not mistaken for a full-width transparent read.",
         "An INT_ADD by zero remains a computed operation and stays on the general resolver path.",
         "A local RAX write is preserved as the actual return value rather than the child's value.",
         "The first two cases resolve to the leaf's RAX producer; the write case resolves to the relay's 0x7719 producer.",
         "All three general results match the recursive-reference values, guards, certainty, and provenance.",
         "No rejected relay emits the iterative return-relay summary span."},
        false, {}, {}, std::move(return_origins), true);
}

/// Ensures replacing a callee body invalidates the proof shape used by an earlier return-relay query.
/// The first wrapper revision is a valid transparent unique-copy relay; the replacement writes RAX after its child
/// returns. Re-querying the unchanged caller must expose the replacement definition and must not reuse stale proof.
TEST(GlobalDfgReturnRelaySummaries, ReplacedRelayBodyInvalidatesSummaryAndUsesNewReturnDefinition) {
    constexpr std::uint64_t leaf_entry = 0x2f1800U;
    constexpr std::uint64_t relay_entry = 0x2f1900U;
    constexpr std::uint64_t caller_entry = 0x2f1a00U;
    constexpr std::uint64_t leaf_constant = 0x6b2dU;
    constexpr std::uint64_t replacement_constant = 0x7719U;
    const auto rax = storage("register", 0U, 8U);
    const auto relay_temporary = storage("unique", relay_entry + 0x20U, 8U);
    const auto caller_observation = storage("unique", caller_entry + 0x20U, 8U);

    /// Rebuilds the exact same function identity with either a transparent read or a real architectural return write.
    /// @param overwrite_return Whether this revision writes the child result's RAX after the call.
    /// @return Portable Low P-code input for the requested relay revision.
    const auto make_relay = [&](bool overwrite_return) {
        LowPcodeFixture relay{"revisioned_return_relay", relay_entry};
        relay.call(leaf_entry);
        relay.emit(operation(PcodeOpcode::copy, relay_temporary, {rax}));
        if (overwrite_return)
            relay.emit(operation(PcodeOpcode::copy, rax, {storage("const", replacement_constant, 8U)}));
        relay.return_from_function();
        return relay.finish();
    };

    LowPcodeFixture leaf_fixture{"revisioned_return_leaf", leaf_entry};
    leaf_fixture.emit(operation(PcodeOpcode::copy, rax, {storage("const", leaf_constant, 8U)}));
    leaf_fixture.return_from_function();
    const auto leaf_input = leaf_fixture.finish();
    const auto initial_relay_input = make_relay(false);
    LowPcodeFixture caller_fixture{"revisioned_return_caller", caller_entry};
    caller_fixture.call(relay_entry);
    caller_fixture.emit(operation(PcodeOpcode::copy, caller_observation, {rax}));
    caller_fixture.return_from_function();
    const auto caller_input = caller_fixture.finish();

    GlobalDataFlowService service;
    const std::array initial_functions{leaf_input, initial_relay_input, caller_input};
    const auto initial_publication = service.build_functions(initial_functions);
    ASSERT_TRUE(initial_publication);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    const auto initial_relay_graph = service.get_local_graph(initial_relay_input.function.key);
    ASSERT_TRUE(caller_graph);
    ASSERT_TRUE(initial_relay_graph);
    const auto* caller_call = find_direct_call(**caller_graph, relay_entry);
    ASSERT_NE(caller_call, nullptr);

    std::optional<GlobalDfgResolutionResult> initial_result;
    bool initial_summary_observed{};
    {
        telemetry::SpanCaptureScope summary_capture;
        const auto result = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
        ASSERT_TRUE(result);
        initial_result = *result;
        initial_summary_observed = std::ranges::any_of(summary_capture.spans(), [](const auto& captured) {
            return captured.name == "global_dfg.solve_return_relay_chain" && captured.outcome == "ok";
        });
    }
    ASSERT_TRUE(initial_summary_observed)
        << "The original CALL/COPY-unique/RETURN body must be certified as a safe transparent relay.";
    ASSERT_FALSE(initial_result->has_unresolved_remainder) << initial_result->incomplete_reason;
    ASSERT_EQ(initial_result->alternatives.size(), 1U);
    EXPECT_EQ(initial_result->alternatives.front().value.function,
              std::optional<FunctionKey>{leaf_input.function.key});
    const auto previous_revision = (*initial_relay_graph)->graph_version;

    // Replacing the graph at the same entry keeps the caller boundary stable but must retract the old relay proof.
    const auto replacement_relay_input = make_relay(true);
    const auto replacement_publication = service.build_function(replacement_relay_input);
    ASSERT_TRUE(replacement_publication);
    const auto replacement_relay_graph = service.get_local_graph(replacement_relay_input.function.key);
    const auto current_leaf_graph = service.get_local_graph(leaf_input.function.key);
    ASSERT_TRUE(replacement_relay_graph);
    ASSERT_TRUE(current_leaf_graph);
    EXPECT_NE((*replacement_relay_graph)->graph_version, previous_revision);
    const auto replacement_output = std::ranges::find_if((*replacement_relay_graph)->values,
                                                          [&](const auto& value) {
        if (value.kind != GlobalDfgValueKind::operation_output || value.storage != rax ||
            !value.defining_operation)
            return false;
        const auto definition = std::ranges::find((*replacement_relay_graph)->operations,
                                                  *value.defining_operation, &GlobalDfgOperation::id);
        return definition != (*replacement_relay_graph)->operations.end() &&
               definition->low_pcode.opcode == PcodeOpcode::copy &&
               definition->low_pcode.inputs.size() == 1U &&
               definition->low_pcode.inputs.front().space.name() == "const" &&
               definition->low_pcode.inputs.front().offset == replacement_constant;
    });
    ASSERT_NE(replacement_output, (*replacement_relay_graph)->values.end());

    std::optional<GlobalDfgResolutionResult> replacement_result;
    bool stale_summary_observed{};
    {
        telemetry::SpanCaptureScope summary_capture;
        const auto result = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
        ASSERT_TRUE(result);
        replacement_result = *result;
        stale_summary_observed = std::ranges::any_of(summary_capture.spans(), [](const auto& captured) {
            return captured.name == "global_dfg.solve_return_relay_chain";
        });
    }
    ASSERT_FALSE(stale_summary_observed)
        << "A changed return-state definition must invalidate the previous exact relay shape certificate.";
    ASSERT_FALSE(replacement_result->has_unresolved_remainder) << replacement_result->incomplete_reason;
    ASSERT_EQ(replacement_result->alternatives.size(), 1U);
    const auto& replacement_value = replacement_result->alternatives.front().value;
    EXPECT_EQ(replacement_value.kind, GlobalDfgValueKind::operation_output);
    EXPECT_EQ(replacement_value.function, std::optional<FunctionKey>{replacement_relay_input.function.key});
    EXPECT_EQ(replacement_value.graph_version, (*replacement_relay_graph)->graph_version);
    EXPECT_EQ(replacement_value.value_id, std::optional<GlobalDfgId>{replacement_output->id});
    EXPECT_NE(replacement_value.function, initial_result->alternatives.front().value.function)
        << "The old leaf result must not survive as the replacement body's returned value.";

    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    const auto reference = service.resolve_call_output(
        caller_call->id, GlobalDfgLocation{rax, false, {}}, reference_policy);
    ASSERT_TRUE(reference);
    ASSERT_EQ(reference->alternatives.size(), replacement_result->alternatives.size());
    EXPECT_EQ(reference->has_unresolved_remainder, replacement_result->has_unresolved_remainder);
    EXPECT_EQ(reference->incomplete_reason, replacement_result->incomplete_reason);
    EXPECT_EQ(reference->alternatives.front().value.function, replacement_value.function);
    EXPECT_EQ(reference->alternatives.front().value.graph_version, replacement_value.graph_version);
    EXPECT_EQ(reference->alternatives.front().value.value_id, replacement_value.value_id);
    EXPECT_EQ(reference->alternatives.front().guard, replacement_result->alternatives.front().guard);
    EXPECT_EQ(reference->alternatives.front().certainty, replacement_result->alternatives.front().certainty);
    EXPECT_EQ(reference->alternatives.front().provenance, replacement_result->alternatives.front().provenance);

    const auto current_caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(current_caller_graph);
    const auto* current_caller_call = find_direct_call(**current_caller_graph, relay_entry);
    ASSERT_NE(current_caller_call, nullptr);
    const auto call_effect = std::ranges::find_if((*current_caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == current_caller_call->id &&
               value.storage == rax;
    });
    ASSERT_NE(call_effect, (*current_caller_graph)->values.end());
    const std::array traversal_origins{GlobalDfgSliceOrigin{
        caller_input.function.key, call_effect->id, false, (*current_caller_graph)->graph_version}};
    report::verify_function_report(
        service, "ReplacedRelayBodyInvalidatesSummaryAndUsesNewReturnDefinition",
        "The caller first resolves a CALL/COPY-unique/RETURN wrapper whose full-width temporary read qualifies for "
        "an iterative relay summary. The wrapper body is then replaced at the same function identity with a real "
        "RAX write after its nested call. The unchanged caller call site must use the new graph revision, retract "
        "the stale relay proof, and resolve the replacement RAX producer exactly.",
        {{caller_input, *current_caller_graph, {{"register:0x0:8", "RAX"}},
          "uint64_t revisioned_return_caller(void) {\n    return revisioned_return_relay();\n}"},
         {replacement_relay_input, *replacement_relay_graph, {{"register:0x0:8", "RAX"}},
          "uint64_t revisioned_return_relay(void) {\n    (void)revisioned_return_leaf();\n"
          "    // The replacement body writes its own return register after the child call.\n"
          "    return 0x7719;\n}"},
         {leaf_input, *current_leaf_graph, {{"register:0x0:8", "RAX"}},
          "uint64_t revisioned_return_leaf(void) { return 0x6b2d; }"}},
        {"The first graph revision qualifies for a full-width unique-copy relay summary.",
         "The replacement retains the same function identity but has a distinct graph revision.",
         "The replacement's RAX COPY is the exact result returned to the unchanged caller.",
         "The accelerated query matches the recursive reference after graph replacement.",
         "No stale iterative relay span is emitted for the replacement body."},
        false, {}, {}, std::vector<GlobalDfgSliceOrigin>{traversal_origins.front()}, true);
}

/// Ensures an exact call/return cycle without any grounded producer remains Unknown instead of supporting itself.
TEST(GlobalDfgReturnRelaySummaries, PureReturnCycleProducesUnknownWithoutCyclicSelfSupport) {
    constexpr std::uint64_t function_a_entry = 0x2f0000U;
    constexpr std::uint64_t function_b_entry = 0x2f0100U;
    const auto rax = storage("register", 0U, 8U);
    LowPcodeFixture function_a{"pure_return_cycle_A", function_a_entry};
    function_a.call(function_b_entry);
    function_a.return_from_function();
    LowPcodeFixture function_b{"pure_return_cycle_B", function_b_entry};
    function_b.call(function_a_entry);
    function_b.return_from_function();
    const auto input_a = function_a.finish();
    const auto input_b = function_b.finish();
    const std::array inputs{input_a, input_b};

    GlobalDataFlowService service;
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto call_a_b = find_direct_call(*(*published)[0], function_b_entry);
    ASSERT_NE(call_a_b, nullptr);
    telemetry::SpanCaptureScope span_capture;
    const auto result = service.resolve_call_output(call_a_b->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(result);
    EXPECT_TRUE(result->has_unresolved_remainder);
    EXPECT_EQ(result->incomplete_reason, "return_relay_cycle");
    ASSERT_EQ(result->alternatives.size(), 1U);
    EXPECT_EQ(result->alternatives.front().value.kind, GlobalDfgValueKind::unknown);
    EXPECT_TRUE(std::ranges::none_of(result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output ||
               alternative.value.kind == GlobalDfgValueKind::constant;
    })) << "A cycle with no return producer cannot fabricate a concrete value from its own prior iteration.";
    EXPECT_TRUE(std::ranges::any_of(span_capture.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_return_relay_chain" && captured.outcome == "partial" &&
               std::ranges::any_of(captured.attributes, [](const auto& attribute) {
                   return attribute.key == "recode.global_dfg.return_relay.outcome" &&
                          std::holds_alternative<std::string>(attribute.value) &&
                          std::get<std::string>(attribute.value) == "cycle";
               });
    }));
}

/// Verifies a self-recursive return relay uses the least fixed point grounded by a real base RETURN.
/// The fixture's only recursive continuation returns the call's RAX unchanged; its independent base exit is the
/// sole source of a value. Comparing against reference mode ensures the summary adds no value unsupported by raw
/// traversal, while the report makes the widened recursive route and its terminal producer visible.
TEST(GlobalDfgLowPcodeReports, GroundedRecursiveReturnFixedPointUsesTerminalValue) {
    constexpr std::uint64_t recursive_entry = 0x2f1000U;
    constexpr std::uint64_t caller_entry = 0x2f1100U;
    constexpr std::uint64_t returned_constant = 0x42U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto condition = storage("unique", 0x20U, 1U);
    const auto decremented = storage("unique", 0x28U, 8U);

    // One finite base route returns a concrete value; the only recursive route decrements RCX and relays RAX.
    LowPcodeFixture recursive{"grounded_recursive_return", recursive_entry};
    recursive.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
    recursive.cbranch("base_case", condition);
    recursive.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
    recursive.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
    recursive.call(recursive_entry);
    recursive.return_from_function();
    recursive.label("base_case");
    const auto base_copy_address = recursive.emit(
        operation(PcodeOpcode::copy, rax, {storage("const", returned_constant, 8U)}));
    recursive.return_from_function();
    const auto recursive_input = recursive.finish();

    // The caller observes the ABI return register immediately after the recursive boundary.
    LowPcodeFixture caller{"grounded_recursive_return_caller", caller_entry};
    const auto call_address = caller.call(recursive_entry);
    caller.return_from_function();
    const auto caller_input = caller.finish();

    telemetry::SpanCaptureScope summary_spans;
    GlobalDataFlowService service;
    const std::array inputs{recursive_input, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto recursive_graph = service.get_local_graph(recursive_input.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(recursive_graph);
    ASSERT_TRUE(caller_graph);
    const auto* recursive_call = find_direct_call(**recursive_graph, recursive_entry);
    const auto* caller_call = find_direct_call(**caller_graph, recursive_entry);
    ASSERT_NE(recursive_call, nullptr);
    ASSERT_NE(caller_call, nullptr);
    const auto base_copy = std::ranges::find_if((*recursive_graph)->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == base_copy_address;
    });
    ASSERT_NE(base_copy, (*recursive_graph)->operations.end());
    const auto base_return_value = std::ranges::find_if((*recursive_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax &&
               value.defining_operation == std::optional<GlobalDfgId>{base_copy->id};
    });
    ASSERT_NE(base_return_value, (*recursive_graph)->values.end());
    const auto caller_call_operation = std::ranges::find_if((*caller_graph)->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == call_address;
    });
    ASSERT_NE(caller_call_operation, (*caller_graph)->operations.end());
    EXPECT_EQ(caller_call->operation, caller_call_operation->id);

    const auto summarized = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(summarized);
    const auto recursive_summary_span = std::ranges::find_if(summary_spans.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_grounded_recursive_return_fixed_point";
    });
    ASSERT_NE(recursive_summary_span, summary_spans.spans().end())
        << "The structural proof should recognize this direct self-call plus independent base-return shape.";
    const auto fixed_point_outcome = std::ranges::find_if(recursive_summary_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recursive_return.outcome";
    });
    ASSERT_NE(fixed_point_outcome, recursive_summary_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(fixed_point_outcome->value));
    const auto fixed_point_reason = std::ranges::find_if(recursive_summary_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recursive_return.incomplete_reason";
    });
    ASSERT_NE(fixed_point_reason, recursive_summary_span->attributes.end());
    EXPECT_EQ(std::get<std::string>(fixed_point_outcome->value), "complete")
        << "fixed-point rejection reason: " << std::get<std::string>(fixed_point_reason->value);
    ASSERT_FALSE(summarized->has_unresolved_remainder) << summarized->incomplete_reason;
    ASSERT_EQ(summarized->alternatives.size(), 1U);
    const auto& fixed_point_value = summarized->alternatives.front();
    EXPECT_EQ(fixed_point_value.value.kind, GlobalDfgValueKind::operation_output);
    EXPECT_EQ(fixed_point_value.value.function,
              std::optional<FunctionKey>{recursive_input.function.key});
    EXPECT_EQ(fixed_point_value.value.graph_version, (*recursive_graph)->graph_version);
    EXPECT_EQ(fixed_point_value.value.value_id, std::optional<GlobalDfgId>{base_return_value->id});
    EXPECT_EQ(fixed_point_value.guard.find("register:8:8 =="), std::string::npos)
        << "A base guard belongs to the activation that eventually stops recursion, not necessarily the caller.";
    EXPECT_EQ(fixed_point_value.certainty, GlobalDfgProofState::may);
    EXPECT_TRUE(std::ranges::find(fixed_point_value.provenance,
                                 GlobalDfgNodeRef{recursive_input.function.key, (*recursive_graph)->graph_version,
                                                  recursive_call->operation, true}) !=
                fixed_point_value.provenance.end())
        << "The finite provenance chain records the recursive equation edge once rather than expanding forever.";

    // The reference resolver deliberately keeps a cycle frontier; its known values must still match the least
    // fixed point, while the fixed point excludes the non-returning self-support route from returned values.
    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    const auto reference = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}},
                                                       reference_policy);
    ASSERT_TRUE(reference);
    EXPECT_TRUE(reference->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(reference->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    EXPECT_TRUE(std::ranges::any_of(reference->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == fixed_point_value.value.kind &&
               alternative.value.function == fixed_point_value.value.function &&
               alternative.value.graph_version == fixed_point_value.value.graph_version &&
               alternative.value.value_id == fixed_point_value.value.value_id;
    })) << "Every fixed-point producer must also be present in the bounded raw recursive expansion.";
    EXPECT_TRUE(std::ranges::any_of(summary_spans.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_grounded_recursive_return_fixed_point" &&
               std::ranges::any_of(captured.attributes, [](const auto& attribute) {
                   if (attribute.key == "recode.global_dfg.recursive_return.outcome" &&
                       std::holds_alternative<std::string>(attribute.value))
                       return std::get<std::string>(attribute.value) == "complete";
                   return false;
               }) &&
               std::ranges::any_of(captured.attributes, [](const auto& attribute) {
                   return attribute.key == "recode.global_dfg.recursive_return.grounded_alternative_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 1;
               });
    })) << "The span should prove that one grounded terminal value closed the recursive return equation.";

    const GlobalDfgSliceOrigin traversal_origin{recursive_input.function.key, base_return_value->id, false,
                                                (*recursive_graph)->graph_version};
    std::vector<std::string> query_observations{
        "The recursive body has one exact direct self-call, one independent base RETURN, and no local CFG cycle.",
        "The least fixed point contains only the real RAX producer for 0x42; no value is derived from the recursive edge itself.",
        "The returned value guard is widened to true because a stopping predicate from a deeper activation is not a caller-local guard.",
        "The canonical forward slice still shows its bounded cycle frontier; the return summary is query-time and does not rewrite the local DFG.",
        "The recursive-reference query retains an explicit cycle Unknown but contains the same grounded producer.",
        "Arithmetic after the recursive call, open targets, unsupported exits, and local loops are outside this proof shape."};
    query_observations.push_back(std::format(
        "`resolve_call_output` returned `RAX` producer V{} from the literal COPY at ram:0x{:x}, guard `{}`, "
        "certainty `May`, and no unresolved returned-value remainder.",
        base_return_value->id, base_copy_address, fixed_point_value.guard));
    query_observations.push_back(std::format(
        "The raw recursive-reference result had {} alternatives and remained incomplete with `{}`; it still "
        "contained the same V{} producer.", reference->alternatives.size(), reference->incomplete_reason,
        base_return_value->id));
    report::verify_function_report(
        service, "GroundedRecursiveReturnFixedPointUsesTerminalValue",
        "A self-recursive function returns 0x42 on its base route. Its other route decrements RCX, calls itself, "
        "and returns the child's RAX unchanged. The iterative resolver solves the return equation from the grounded "
        "base producer and omits the non-returning recursive route from the returned value set.",
        {{recursive_input, *recursive_graph, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t grounded_recursive_return(uint64_t value) {
    if (value == 0U) {
        return UINT64_C(0x42);
    }
    --value;
    return grounded_recursive_return(value);
})c"},
         {caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t caller(void) {
    return grounded_recursive_return(unknown_input);
})c"}},
        std::move(query_observations),
        false, {}, {}, {traversal_origin}, true);
}

/// Verifies a mutually recursive call component joins independent return values without deriving one from the cycle.
/// Each member contributes one branch-local constant base result and relays the next member's RAX on its recursive
/// route; the query must find all three grounded producers while retaining no self-supporting Unknown.
TEST(GlobalDfgLowPcodeReports, GroundedMutualRecursiveReturnComponentUsesAllTerminalValues) {
    constexpr std::uint64_t function_a_entry = 0x2f3000U;
    constexpr std::uint64_t function_b_entry = 0x2f3100U;
    constexpr std::uint64_t function_c_entry = 0x2f3200U;
    constexpr std::uint64_t caller_entry = 0x2f3300U;
    constexpr std::array<std::uint64_t, 3U> terminal_constants{0x41U, 0x52U, 0x63U};
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto condition = storage("unique", 0x20U, 1U);
    const auto decremented = storage("unique", 0x28U, 8U);

    /// Builds one exact direct-call member with a grounded local return and an unchanged recursive RAX route.
    /// @param name Stable function name used for the graph identity and report label.
    /// @param entry Machine entry address assigned to the function body.
    /// @param recursive_target Entry address of the next member in the closed recursive cycle.
    /// @param terminal_value Independent constant returned by this member's base branch.
    /// @return Low P-code function plus the instruction address of its exact terminal COPY.
    const auto make_member = [&](std::string name, std::uint64_t entry, std::uint64_t recursive_target,
                                 std::uint64_t terminal_value) {
        LowPcodeFixture fixture{std::move(name), entry};
        fixture.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
        fixture.cbranch("base_case", condition);
        fixture.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
        fixture.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
        fixture.call(recursive_target);
        fixture.return_from_function();
        fixture.label("base_case");
        const auto terminal_copy = fixture.emit(
            operation(PcodeOpcode::copy, rax, {storage("const", terminal_value, 8U)}));
        fixture.return_from_function();
        return std::pair{fixture.finish(), terminal_copy};
    };

    // A -> B -> C -> A is one SCC. Every member has its own finite base result, so the component fixed point has
    // three independent terminal producers rather than a value supported only by recursive edges.
    const auto member_a = make_member("grounded_mutual_return_A", function_a_entry, function_b_entry,
                                     terminal_constants[0]);
    const auto member_b = make_member("grounded_mutual_return_B", function_b_entry, function_c_entry,
                                     terminal_constants[1]);
    const auto member_c = make_member("grounded_mutual_return_C", function_c_entry, function_a_entry,
                                     terminal_constants[2]);
    const auto observed = storage("unique", 0x40U, 8U);
    LowPcodeFixture caller_fixture{"grounded_mutual_return_caller", caller_entry};
    caller_fixture.call(function_a_entry);
    const auto caller_observer_address = caller_fixture.emit(operation(PcodeOpcode::copy, observed, {rax}));
    caller_fixture.return_from_function();
    const auto caller_input = caller_fixture.finish();

    telemetry::SpanCaptureScope summary_spans;
    GlobalDataFlowService service;
    const std::array inputs{member_a.first, member_b.first, member_c.first, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto graph_a = service.get_local_graph(member_a.first.function.key);
    const auto graph_b = service.get_local_graph(member_b.first.function.key);
    const auto graph_c = service.get_local_graph(member_c.first.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(graph_a);
    ASSERT_TRUE(graph_b);
    ASSERT_TRUE(graph_c);
    ASSERT_TRUE(caller_graph);
    const auto* call_a_to_b = find_direct_call(**graph_a, function_b_entry);
    const auto* call_b_to_c = find_direct_call(**graph_b, function_c_entry);
    const auto* call_c_to_a = find_direct_call(**graph_c, function_a_entry);
    const auto* caller_call = find_direct_call(**caller_graph, function_a_entry);
    ASSERT_NE(call_a_to_b, nullptr);
    ASSERT_NE(call_b_to_c, nullptr);
    ASSERT_NE(call_c_to_a, nullptr);
    ASSERT_NE(caller_call, nullptr);
    const auto caller_call_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == std::optional<GlobalDfgCallSiteId>{caller_call->id};
    });
    ASSERT_NE(caller_call_effect, (*caller_graph)->values.end());
    const auto caller_observer = std::ranges::find_if((*caller_graph)->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == caller_observer_address;
    });
    ASSERT_NE(caller_observer, (*caller_graph)->operations.end());

    /// Locates the RAX version created by one known literal COPY in its own graph revision.
    /// @param graph Immutable local graph for one recursive component member.
    /// @param copy_address Instruction address recorded while constructing the member fixture.
    /// @return Iterator to the matching SSA value, or the graph's end iterator when the COPY is absent.
    const auto find_terminal_value = [&](const GlobalDfgLocalGraph& graph, std::uint64_t copy_address) {
        const auto operation = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
            return candidate.instruction_address.offset == copy_address;
        });
        if (operation == graph.operations.end())
            return graph.values.end();
        return std::ranges::find_if(graph.values, [&](const auto& value) {
            return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax &&
                   value.defining_operation == std::optional<GlobalDfgId>{operation->id};
        });
    };
    const auto terminal_a = find_terminal_value(**graph_a, member_a.second);
    const auto terminal_b = find_terminal_value(**graph_b, member_b.second);
    const auto terminal_c = find_terminal_value(**graph_c, member_c.second);
    ASSERT_NE(terminal_a, (*graph_a)->values.end());
    ASSERT_NE(terminal_b, (*graph_b)->values.end());
    ASSERT_NE(terminal_c, (*graph_c)->values.end());

    const auto summarized = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(summarized);
    ASSERT_FALSE(summarized->has_unresolved_remainder) << summarized->incomplete_reason;
    ASSERT_EQ(summarized->alternatives.size(), terminal_constants.size());
    const std::array expected_values{
        std::tuple{member_a.first.function.key, (*graph_a)->graph_version, terminal_a->id},
        std::tuple{member_b.first.function.key, (*graph_b)->graph_version, terminal_b->id},
        std::tuple{member_c.first.function.key, (*graph_c)->graph_version, terminal_c->id}};
    for (const auto& [expected_function, expected_revision, expected_value] : expected_values) {
        const auto alternative = std::ranges::find_if(summarized->alternatives, [&](const auto& candidate) {
            return candidate.value.kind == GlobalDfgValueKind::operation_output &&
                   candidate.value.function == std::optional<FunctionKey>{expected_function} &&
                   candidate.value.graph_version == expected_revision &&
                   candidate.value.value_id == std::optional<GlobalDfgId>{expected_value};
        });
        ASSERT_NE(alternative, summarized->alternatives.end());
        EXPECT_TRUE(alternative->guard.starts_with("target("));
        EXPECT_EQ(alternative->guard.find("register:8:8 =="), std::string::npos)
            << "Only the caller's exact target selector remains; recursive activation predicates are widened.";
        EXPECT_EQ(alternative->certainty, GlobalDfgProofState::may);
    }
    EXPECT_TRUE(std::ranges::none_of(summarized->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    })) << "The fixed point must not retain a cycle-only value after grounding all member exits.";

    const auto component_span = std::ranges::find_if(summary_spans.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_grounded_recursive_return_component";
    });
    ASSERT_NE(component_span, summary_spans.spans().end());
    const auto component_outcome = std::ranges::find_if(component_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recursive_return.outcome";
    });
    ASSERT_NE(component_outcome, component_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(component_outcome->value));
    EXPECT_EQ(std::get<std::string>(component_outcome->value), "complete");
    EXPECT_TRUE(std::ranges::any_of(component_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recursive_return.component_member_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 3;
    }));
    EXPECT_TRUE(std::ranges::any_of(component_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recursive_return.grounded_alternative_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 3;
    }));

    // The bounded raw evaluator may retain a cycle frontier, but every grounded member producer must agree.
    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    reference_policy.maximum_call_depth = 12U;
    reference_policy.maximum_visited_states = 4096U;
    const auto reference = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}},
                                                       reference_policy);
    ASSERT_TRUE(reference);
    EXPECT_TRUE(reference->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(reference->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    for (const auto& [expected_function, expected_revision, expected_value] : expected_values) {
        EXPECT_TRUE(std::ranges::any_of(reference->alternatives, [&](const auto& candidate) {
            return candidate.value.kind == GlobalDfgValueKind::operation_output &&
                   candidate.value.function == std::optional<FunctionKey>{expected_function} &&
                   candidate.value.graph_version == expected_revision &&
                   candidate.value.value_id == std::optional<GlobalDfgId>{expected_value};
        })) << "A fixed-point terminal must also occur in the bounded recursive-reference expansion.";
    }

    const GlobalDfgSliceOrigin traversal_origin{caller_input.function.key, caller_call_effect->id, false,
                                                (*caller_graph)->graph_version};
    const auto backward = service.backward_slice(traversal_origin);
    const auto forward = service.forward_slice(traversal_origin);
    const auto caller_observer_ref = GlobalDfgNodeRef{caller_input.function.key, (*caller_graph)->graph_version,
                                                      caller_observer->id, true};
    EXPECT_TRUE(std::ranges::find(forward.nodes, caller_observer_ref) != forward.nodes.end())
        << "Forward traversal from the caller's return effect must reach its local RAX consumer.";
    for (const auto& [member_input, member_graph, terminal_value] :
         {std::tuple{&member_a.first, &graph_a, terminal_a},
          std::tuple{&member_b.first, &graph_b, terminal_b},
          std::tuple{&member_c.first, &graph_c, terminal_c}}) {
        const auto terminal_ref = GlobalDfgNodeRef{member_input->function.key, (**member_graph)->graph_version,
                                                   terminal_value->id, false};
        EXPECT_TRUE(std::ranges::find(backward.nodes, terminal_ref) != backward.nodes.end())
            << "Backward traversal from the caller's RAX return effect must reach every grounded SCC member.";
    }
    std::vector<std::string> query_observations{
        "The pinned call-component index places A, B, and C in one exact closed SCC; each local CFG has one direct internal CALL and no local cycle.",
        "A returns 0x41, B returns 0x52, and C returns 0x63 on independent base routes; their recursive routes relay RAX unchanged.",
        "All three grounded SSA producers are retained as May values; recursive activation predicates are widened while the caller's exact target selector remains, and no terminal depends on a recursive call effect.",
        "The recursive-reference mode independently contains all three grounded producers and an explicit Unknown cycle frontier.",
        "Backward traversal starts at the caller's RAX call effect and reaches the three component base producers; forward traversal reaches the caller's local RAX consumer.",
        "Arithmetic after a component CALL, indirect/open component edges, multiple local calls, and ungrounded cycles remain on the conservative resolver path."};
    query_observations.push_back(std::format(
        "The component summary returned {} alternatives from functions A, B, and C; the bounded reference result retained {} alternatives and reason `{}`.",
        summarized->alternatives.size(), reference->alternatives.size(), reference->incomplete_reason));
    report::verify_function_report(
        service, "GroundedMutualRecursiveReturnComponentUsesAllTerminalValues",
        "Three functions call one another in a cycle. Each has a branch-local base return and otherwise returns the next function's RAX unchanged. The component fixed point must recover all three grounded return producers without treating the cycle itself as a source.",
        {{member_a.first, *graph_a, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t return_A(uint64_t value) {
    if (value == 0U) return UINT64_C(0x41);
    return return_B(value - 1U);
})c"},
         {member_b.first, *graph_b, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t return_B(uint64_t value) {
    if (value == 0U) return UINT64_C(0x52);
    return return_C(value - 1U);
})c"},
         {member_c.first, *graph_c, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t return_C(uint64_t value) {
    if (value == 0U) return UINT64_C(0x63);
    return return_A(value - 1U);
})c"},
         {caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t caller(void) {
    uint64_t result = return_A(unknown_input);
    return result;
})c"}},
        std::move(query_observations), false, {}, {}, {traversal_origin}, true);
}

/// Verifies a recursive SCC with two distinct recursive successors is solved through their exclusive return routes.
/// A branches to B or C, both return unchanged recursive RAX from A, and each member has an independent base value;
/// provenance must choose a real root-to-producer route without inventing a cycle-only result.
TEST(GlobalDfgLowPcodeReports, GroundedBranchingMutualRecursiveReturnComponentUsesEveryBaseValue) {
    constexpr std::uint64_t function_a_entry = 0x2f5000U;
    constexpr std::uint64_t function_b_entry = 0x2f5100U;
    constexpr std::uint64_t function_c_entry = 0x2f5200U;
    constexpr std::uint64_t caller_entry = 0x2f5300U;
    constexpr std::array<std::uint64_t, 3U> terminal_constants{0xa1U, 0xb2U, 0xc3U};
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto base_condition = storage("unique", 0x20U, 1U);
    const auto successor_condition = storage("unique", 0x21U, 1U);
    const auto decremented = storage("unique", 0x28U, 8U);

    /// Builds a direct recursive member with one base value and a branch-selected successor call.
    /// @param name Stable function name used for the graph identity and report label.
    /// @param entry Machine entry address assigned to the function body.
    /// @param recursive_target Entry address of the member's recursive successor.
    /// @param terminal_value Independent constant returned when RCX reaches zero.
    /// @return Low P-code function and the instruction address of its exact terminal COPY.
    const auto make_single_successor_member = [&](std::string name, std::uint64_t entry,
                                                   std::uint64_t recursive_target,
                                                   std::uint64_t terminal_value) {
        LowPcodeFixture fixture{std::move(name), entry};
        fixture.emit(operation(PcodeOpcode::int_equal, base_condition, {rcx, storage("const", 0U, 8U)}));
        fixture.cbranch("base_case", base_condition);
        fixture.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
        fixture.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
        fixture.call(recursive_target);
        fixture.return_from_function();
        fixture.label("base_case");
        const auto terminal_copy = fixture.emit(
            operation(PcodeOpcode::copy, rax, {storage("const", terminal_value, 8U)}));
        fixture.return_from_function();
        return std::pair{fixture.finish(), terminal_copy};
    };

    LowPcodeFixture function_a_fixture{"grounded_branching_return_A", function_a_entry};
    function_a_fixture.emit(operation(PcodeOpcode::int_equal, base_condition, {rcx, storage("const", 0U, 8U)}));
    function_a_fixture.cbranch("base_case", base_condition);
    function_a_fixture.emit(
        operation(PcodeOpcode::int_equal, successor_condition, {rcx, storage("const", 1U, 8U)}));
    function_a_fixture.cbranch("successor_C", successor_condition);
    function_a_fixture.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
    function_a_fixture.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
    function_a_fixture.call(function_b_entry);
    function_a_fixture.return_from_function();
    function_a_fixture.label("successor_C");
    function_a_fixture.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
    function_a_fixture.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
    function_a_fixture.call(function_c_entry);
    function_a_fixture.return_from_function();
    function_a_fixture.label("base_case");
    const auto terminal_a_address = function_a_fixture.emit(
        operation(PcodeOpcode::copy, rax, {storage("const", terminal_constants[0], 8U)}));
    function_a_fixture.return_from_function();
    const auto function_a = function_a_fixture.finish();
    const auto member_b = make_single_successor_member("grounded_branching_return_B", function_b_entry,
                                                        function_a_entry, terminal_constants[1]);
    const auto member_c = make_single_successor_member("grounded_branching_return_C", function_c_entry,
                                                        function_a_entry, terminal_constants[2]);

    const auto observed = storage("unique", 0x40U, 8U);
    LowPcodeFixture caller_fixture{"grounded_branching_return_caller", caller_entry};
    caller_fixture.call(function_a_entry);
    const auto observer_address = caller_fixture.emit(operation(PcodeOpcode::copy, observed, {rax}));
    caller_fixture.return_from_function();
    const auto caller_input = caller_fixture.finish();

    telemetry::SpanCaptureScope summary_spans;
    GlobalDataFlowService service;
    const std::array inputs{function_a, member_b.first, member_c.first, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto graph_a = service.get_local_graph(function_a.function.key);
    const auto graph_b = service.get_local_graph(member_b.first.function.key);
    const auto graph_c = service.get_local_graph(member_c.first.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(graph_a);
    ASSERT_TRUE(graph_b);
    ASSERT_TRUE(graph_c);
    ASSERT_TRUE(caller_graph);
    const auto* call_a_to_b = find_direct_call(**graph_a, function_b_entry);
    const auto* call_a_to_c = find_direct_call(**graph_a, function_c_entry);
    const auto* call_b_to_a = find_direct_call(**graph_b, function_a_entry);
    const auto* call_c_to_a = find_direct_call(**graph_c, function_a_entry);
    const auto* caller_call = find_direct_call(**caller_graph, function_a_entry);
    ASSERT_NE(call_a_to_b, nullptr);
    ASSERT_NE(call_a_to_c, nullptr);
    ASSERT_NE(call_b_to_a, nullptr);
    ASSERT_NE(call_c_to_a, nullptr);
    ASSERT_NE(caller_call, nullptr);
    const auto caller_call_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == std::optional<GlobalDfgCallSiteId>{caller_call->id};
    });
    ASSERT_NE(caller_call_effect, (*caller_graph)->values.end());
    const auto caller_observer = std::ranges::find_if((*caller_graph)->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == observer_address;
    });
    ASSERT_NE(caller_observer, (*caller_graph)->operations.end());

    /// Locates the RAX SSA version created by one known literal COPY in the owning graph revision.
    /// @param graph Immutable local graph for one recursive component member.
    /// @param copy_address Instruction address recorded while constructing the member fixture.
    /// @return Iterator to the matching SSA value, or the graph's end iterator when no definition exists.
    const auto find_terminal_value = [&](const GlobalDfgLocalGraph& graph, std::uint64_t copy_address) {
        const auto operation = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
            return candidate.instruction_address.offset == copy_address;
        });
        if (operation == graph.operations.end())
            return graph.values.end();
        return std::ranges::find_if(graph.values, [&](const auto& value) {
            return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax &&
                   value.defining_operation == std::optional<GlobalDfgId>{operation->id};
        });
    };
    const auto terminal_a = find_terminal_value(**graph_a, terminal_a_address);
    const auto terminal_b = find_terminal_value(**graph_b, member_b.second);
    const auto terminal_c = find_terminal_value(**graph_c, member_c.second);
    ASSERT_NE(terminal_a, (*graph_a)->values.end());
    ASSERT_NE(terminal_b, (*graph_b)->values.end());
    ASSERT_NE(terminal_c, (*graph_c)->values.end());

    const auto summarized = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(summarized);
    ASSERT_FALSE(summarized->has_unresolved_remainder) << summarized->incomplete_reason;
    ASSERT_EQ(summarized->alternatives.size(), terminal_constants.size());
    const std::array expected_values{
        std::tuple{function_a.function.key, (*graph_a)->graph_version, terminal_a->id},
        std::tuple{member_b.first.function.key, (*graph_b)->graph_version, terminal_b->id},
        std::tuple{member_c.first.function.key, (*graph_c)->graph_version, terminal_c->id}};
    for (const auto& [expected_function, expected_revision, expected_value] : expected_values) {
        const auto alternative = std::ranges::find_if(summarized->alternatives, [&](const auto& candidate) {
            return candidate.value.kind == GlobalDfgValueKind::operation_output &&
                   candidate.value.function == std::optional<FunctionKey>{expected_function} &&
                   candidate.value.graph_version == expected_revision &&
                   candidate.value.value_id == std::optional<GlobalDfgId>{expected_value};
        });
        ASSERT_NE(alternative, summarized->alternatives.end());
        EXPECT_TRUE(alternative->guard.starts_with("target("));
        EXPECT_EQ(alternative->certainty, GlobalDfgProofState::may);
    }
    EXPECT_TRUE(std::ranges::none_of(summarized->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));

    const auto component_span = std::ranges::find_if(summary_spans.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_grounded_recursive_return_component";
    });
    ASSERT_NE(component_span, summary_spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(component_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recursive_return.outcome" &&
               std::holds_alternative<std::string>(attribute.value) &&
               std::get<std::string>(attribute.value) == "complete";
    }));
    EXPECT_TRUE(std::ranges::any_of(component_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recursive_return.recursive_edge_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 4;
    }));

    // Recursive-reference mode is the differential oracle: it must contain each finite base and retain its cycle frontier.
    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    reference_policy.maximum_call_depth = 12U;
    reference_policy.maximum_visited_states = 4096U;
    const auto reference = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}},
                                                       reference_policy);
    ASSERT_TRUE(reference);
    EXPECT_TRUE(reference->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(reference->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    for (const auto& [expected_function, expected_revision, expected_value] : expected_values) {
        EXPECT_TRUE(std::ranges::any_of(reference->alternatives, [&](const auto& candidate) {
            return candidate.value.kind == GlobalDfgValueKind::operation_output &&
                   candidate.value.function == std::optional<FunctionKey>{expected_function} &&
                   candidate.value.graph_version == expected_revision &&
                   candidate.value.value_id == std::optional<GlobalDfgId>{expected_value};
        }));
    }

    const GlobalDfgSliceOrigin traversal_origin{caller_input.function.key, caller_call_effect->id, false,
                                                (*caller_graph)->graph_version};
    const auto backward = service.backward_slice(traversal_origin);
    const auto forward = service.forward_slice(traversal_origin);
    EXPECT_TRUE(std::ranges::find(forward.nodes,
                                  GlobalDfgNodeRef{caller_input.function.key, (*caller_graph)->graph_version,
                                                   caller_observer->id, true}) != forward.nodes.end());
    EXPECT_TRUE(std::ranges::find(backward.nodes,
                                  GlobalDfgNodeRef{function_a.function.key, (*graph_a)->graph_version,
                                                   terminal_a->id, false}) != backward.nodes.end());
    EXPECT_TRUE(std::ranges::find(backward.nodes,
                                  GlobalDfgNodeRef{member_b.first.function.key, (*graph_b)->graph_version,
                                                   terminal_b->id, false}) != backward.nodes.end());
    EXPECT_TRUE(std::ranges::find(backward.nodes,
                                  GlobalDfgNodeRef{member_c.first.function.key, (*graph_c)->graph_version,
                                                   terminal_c->id, false}) != backward.nodes.end());

    std::vector<std::string> query_observations{
        "The SCC is not one successor cycle: A has separate branches to B and C, while both B and C call back to A.",
        "A's two recursive call sites use disjoint return paths, while B and C each relay their result through an unchanged direct call.",
        "The fixed point retains the grounded A, B, and C base producers as May values and preserves the caller's exact target selector.",
        "The recursive-reference evaluator contains all three base producers plus its explicit cycle frontier.",
        "Backward traversal from the caller's RAX effect reaches each terminal producer; forward traversal reaches the local consumer.",
        "Shared identity-only return merges are also supported; computed transforms, indirect/open SCC targets, and ungrounded components remain conservative."};
    report::verify_function_report(
        service, "GroundedBranchingMutualRecursiveReturnComponentUsesEveryBaseValue",
        "A has a base return and two mutually exclusive recursive routes: one calls B and one calls C. B and C each have a base return and recurse to A. Each recursive CALL result is returned unchanged on a disjoint CFG continuation, so the SCC fixed point should collect all three grounded constants.",
        {{function_a, *graph_a, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t return_B(uint64_t value);
uint64_t return_C(uint64_t value);
uint64_t return_A(uint64_t value) {
    if (value == 0U) return UINT64_C(0xa1);
    if (value == 1U) return return_C(value - 1U);
    return return_B(value - 1U);
})c"},
         {member_b.first, *graph_b, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t return_A(uint64_t value);
uint64_t return_B(uint64_t value) {
    if (value == 0U) return UINT64_C(0xb2);
    return return_A(value - 1U);
})c"},
         {member_c.first, *graph_c, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t return_A(uint64_t value);
uint64_t return_C(uint64_t value) {
    if (value == 0U) return UINT64_C(0xc3);
    return return_A(value - 1U);
})c"},
         {caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t caller(void) {
    return return_A(unknown_input);
})c"}},
        std::move(query_observations), false, {}, {}, {traversal_origin}, true);
}

/// Verifies a branching SCC whose recursive identity results merge at one shared RETURN block.
/// Backward exit resolution enumerates each predecessor path, so the fixed point can retain A's grounded base value
/// while cutting only exact recursive frontiers instead of rejecting a harmless PHI join.
TEST(GlobalDfgLowPcodeReports, GroundedBranchingMutualRecursiveReturnComponentMergesAtSharedReturn) {
    constexpr std::uint64_t function_a_entry = 0x2f6000U;
    constexpr std::uint64_t function_b_entry = 0x2f6100U;
    constexpr std::uint64_t function_c_entry = 0x2f6200U;
    constexpr std::uint64_t caller_entry = 0x2f6300U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto condition = storage("unique", 0x20U, 1U);

    // Both recursive results and the base constant join at one RETURN; no instruction changes RAX on either call path.
    LowPcodeFixture function_a_fixture{"merged_branching_return_A", function_a_entry};
    function_a_fixture.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
    function_a_fixture.cbranch("base_case", condition);
    function_a_fixture.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 1U, 8U)}));
    function_a_fixture.cbranch("call_C", condition);
    function_a_fixture.call(function_b_entry);
    function_a_fixture.branch("shared_return");
    function_a_fixture.label("call_C");
    function_a_fixture.call(function_c_entry);
    function_a_fixture.branch("shared_return");
    function_a_fixture.label("base_case");
    const auto terminal_copy_address =
        function_a_fixture.emit(operation(PcodeOpcode::copy, rax, {storage("const", 0xd4U, 8U)}));
    function_a_fixture.branch("shared_return");
    function_a_fixture.label("shared_return");
    function_a_fixture.return_from_function();
    const auto function_a = function_a_fixture.finish();

    LowPcodeFixture function_b_fixture{"merged_branching_return_B", function_b_entry};
    function_b_fixture.call(function_a_entry);
    function_b_fixture.return_from_function();
    const auto function_b = function_b_fixture.finish();
    LowPcodeFixture function_c_fixture{"merged_branching_return_C", function_c_entry};
    function_c_fixture.call(function_a_entry);
    function_c_fixture.return_from_function();
    const auto function_c = function_c_fixture.finish();
    LowPcodeFixture caller_fixture{"merged_branching_return_caller", caller_entry};
    caller_fixture.call(function_a_entry);
    const auto observed = storage("unique", 0x40U, 8U);
    caller_fixture.emit(operation(PcodeOpcode::copy, observed, {rax}));
    const auto caller_input = caller_fixture.finish();

    telemetry::SpanCaptureScope summary_spans;
    GlobalDataFlowService service;
    const std::array inputs{function_a, function_b, function_c, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto graph_a = service.get_local_graph(function_a.function.key);
    const auto graph_b = service.get_local_graph(function_b.function.key);
    const auto graph_c = service.get_local_graph(function_c.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(graph_a);
    ASSERT_TRUE(graph_b);
    ASSERT_TRUE(graph_c);
    ASSERT_TRUE(caller_graph);
    const auto* call_b_to_a = find_direct_call(**graph_b, function_a_entry);
    const auto* call_c_to_a = find_direct_call(**graph_c, function_a_entry);
    const auto* caller_call = find_direct_call(**caller_graph, function_a_entry);
    ASSERT_NE(call_b_to_a, nullptr);
    ASSERT_NE(call_c_to_a, nullptr);
    ASSERT_NE(caller_call, nullptr);
    const auto caller_call_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == std::optional<GlobalDfgCallSiteId>{caller_call->id};
    });
    ASSERT_NE(caller_call_effect, (*caller_graph)->values.end());
    const auto caller_observer = std::ranges::find_if((*caller_graph)->operations, [&](const auto& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{observed};
    });
    ASSERT_NE(caller_observer, (*caller_graph)->operations.end());
    const auto result = service.resolve_call_output(caller_call->id,
                                                    GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(result);
    ASSERT_FALSE(result->has_unresolved_remainder) << result->incomplete_reason;
    ASSERT_EQ(result->alternatives.size(), 1U);
    const auto component_span = std::ranges::find_if(summary_spans.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_grounded_recursive_return_component";
    });
    ASSERT_NE(component_span, summary_spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(component_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recursive_return.outcome" &&
               std::holds_alternative<std::string>(attribute.value) &&
               std::get<std::string>(attribute.value) == "complete";
    }));
    EXPECT_TRUE(std::ranges::any_of(component_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recursive_return.recursive_edge_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 4;
    }));

    const auto terminal_operation = std::ranges::find_if((*graph_a)->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == terminal_copy_address;
    });
    ASSERT_NE(terminal_operation, (*graph_a)->operations.end());
    const auto terminal_value = std::ranges::find_if((*graph_a)->values, [&](const auto& candidate) {
        return candidate.kind == GlobalDfgValueKind::operation_output && candidate.storage == rax &&
               candidate.defining_operation == std::optional<GlobalDfgId>{terminal_operation->id};
    });
    ASSERT_NE(terminal_value, (*graph_a)->values.end());
    EXPECT_TRUE(std::ranges::any_of(result->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{function_a.function.key} &&
               alternative.value.graph_version == (*graph_a)->graph_version &&
               alternative.value.value_id == std::optional<GlobalDfgId>{terminal_value->id} &&
               alternative.certainty == GlobalDfgProofState::may;
    })) << "The recursive join must resolve to A's real finite base value.";

    // Recursive-reference mode is the differential oracle and must preserve its explicit cycle frontier.
    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    reference_policy.maximum_call_depth = 12U;
    reference_policy.maximum_visited_states = 4096U;
    const auto reference = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}},
                                                       reference_policy);
    ASSERT_TRUE(reference);
    ASSERT_TRUE(reference->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(reference->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    EXPECT_TRUE(std::ranges::any_of(reference->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{function_a.function.key} &&
               alternative.value.graph_version == (*graph_a)->graph_version &&
               alternative.value.value_id == std::optional<GlobalDfgId>{terminal_value->id};
    }));

    const GlobalDfgSliceOrigin traversal_origin{caller_input.function.key, caller_call_effect->id, false,
                                                (*caller_graph)->graph_version};
    GlobalDfgQueryPolicy traversal_policy;
    traversal_policy.maximum_call_depth = 5U;
    traversal_policy.maximum_visited_states = 256U;
    const auto backward = service.backward_slice(traversal_origin, traversal_policy);
    const auto forward = service.forward_slice(traversal_origin, traversal_policy);
    // The output resolver closes the return equation, but ordinary graph traversal remains bounded and renders the
    // recursive B/C call sites as frontiers rather than pretending to enumerate an infinite call expansion.
    EXPECT_TRUE(backward.incomplete);
    EXPECT_EQ(backward.incomplete_reason, "call_depth_or_cycle");
    EXPECT_FALSE(backward.frontiers_truncated);
    EXPECT_TRUE(std::ranges::find(backward.nodes,
                                  GlobalDfgNodeRef{function_a.function.key, (*graph_a)->graph_version,
                                                   terminal_value->id, false}) != backward.nodes.end())
        << "The bounded traversal must reach A's finite base before exposing recursive-call frontiers.";
    EXPECT_EQ(backward.frontiers.size(), 2U);
    EXPECT_TRUE(std::ranges::any_of(backward.frontiers, [&](const auto& frontier) {
        return frontier.reason == "call_depth_or_cycle" && frontier.node &&
               frontier.node->function == function_b.function.key &&
               frontier.node->graph_version == (*graph_b)->graph_version &&
               frontier.node->id == call_b_to_a->operation;
    }));
    EXPECT_TRUE(std::ranges::any_of(backward.frontiers, [&](const auto& frontier) {
        return frontier.reason == "call_depth_or_cycle" && frontier.node &&
               frontier.node->function == function_c.function.key &&
               frontier.node->graph_version == (*graph_c)->graph_version &&
               frontier.node->id == call_c_to_a->operation;
    }));
    EXPECT_TRUE(std::ranges::find(forward.nodes,
                                  GlobalDfgNodeRef{caller_input.function.key, (*caller_graph)->graph_version,
                                                   caller_observer->id, true}) != forward.nodes.end());
    EXPECT_FALSE(forward.incomplete) << forward.incomplete_reason;

    const std::vector<std::string> query_observations{
        "A branches to B, C, or its grounded base; all three paths enter the same RETURN block.",
        "The exit resolver walks backward over every incoming CFG edge, so the shared join contributes each path alternative without inventing an exact copy.",
        "The bounded component fixed point cuts all four exact SCC call edges and returns A's grounded base as a May value.",
        "The summary result is complete; bounded graph traversal reaches the grounded producer and reports its cycle limit separately.",
        "Computed operations after a recursive CALL remain outside this identity-only proof and are covered by the transform fallback report."};
    report::verify_function_report(
        service, "GroundedBranchingMutualRecursiveReturnComponentMergesAtSharedReturn",
        "A chooses among a grounded base, B, and C, then all three RAX alternatives merge at one shared RETURN. The path-sensitive exit resolver must preserve each incoming alternative and the grounded component summary must resolve the shared join without treating it as a computed value.",
        {{function_a, *graph_a, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t return_B(uint64_t value);
uint64_t return_C(uint64_t value);
uint64_t return_A(uint64_t value) {
    if (value == 0U) return UINT64_C(0xd4);
    return value == 1U ? return_C(value) : return_B(value);
})c"},
         {function_b, *graph_b, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t return_A(uint64_t value);
uint64_t return_B(uint64_t value) { return return_A(value); }
)c"},
         {function_c, *graph_c, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t return_A(uint64_t value);
uint64_t return_C(uint64_t value) { return return_A(value); }
)c"},
         {caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t caller(void) { return return_A(unknown_input); })c"}},
        query_observations, false, {}, {}, {traversal_origin}, true, {}, {}, traversal_policy);
}

/// Verifies replacing an SCC member reopens the grounded return summary against the new local graph revision.
/// The unchanged caller is queried before and after replacement; summaries and traversals must use the new producer.
TEST(GlobalDfgLowPcodeReports, ReplacedRecursiveComponentMemberUsesNewGroundedReturnProducer) {
    constexpr std::uint64_t function_a_entry = 0x2f7000U;
    constexpr std::uint64_t function_b_entry = 0x2f7100U;
    constexpr std::uint64_t caller_entry = 0x2f7200U;
    constexpr std::uint64_t a_terminal_constant = 0xa1U;
    constexpr std::uint64_t initial_b_terminal_constant = 0xb2U;
    constexpr std::uint64_t replacement_b_terminal_constant = 0xc3U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto condition = storage("unique", 0x20U, 1U);
    const auto caller_observation = storage("unique", 0x40U, 8U);

    /// Builds one member with a literal base edge and an exact direct recursive call on the other edge.
    /// @param name Stable name retained across the function's graph revisions.
    /// @param entry Fixed entry address retained across the function's graph revisions.
    /// @param recursive_target Entry address of the other SCC member.
    /// @param terminal_value Literal returned from this member's independently grounded base edge.
    /// @return The portable Low P-code function and address of its exact terminal COPY.
    const auto make_recursive_member = [&](std::string name, std::uint64_t entry,
                                           std::uint64_t recursive_target, std::uint64_t terminal_value) {
        LowPcodeFixture fixture{std::move(name), entry};
        fixture.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
        fixture.cbranch("base_case", condition);
        fixture.call(recursive_target);
        fixture.return_from_function();
        fixture.label("base_case");
        const auto terminal_copy = fixture.emit(
            operation(PcodeOpcode::copy, rax, {storage("const", terminal_value, 8U)}));
        fixture.return_from_function();
        return std::pair{fixture.finish(), terminal_copy};
    };

    const auto function_a = make_recursive_member(
        "revisioned_component_A", function_a_entry, function_b_entry, a_terminal_constant);
    const auto initial_function_b = make_recursive_member(
        "revisioned_component_B", function_b_entry, function_a_entry, initial_b_terminal_constant);
    LowPcodeFixture caller_fixture{"revisioned_component_caller", caller_entry};
    caller_fixture.call(function_a_entry);
    const auto caller_observer_address = caller_fixture.emit(
        operation(PcodeOpcode::copy, caller_observation, {rax}));
    caller_fixture.return_from_function();
    const auto caller_input = caller_fixture.finish();

    GlobalDataFlowService service;
    const std::array initial_functions{function_a.first, initial_function_b.first, caller_input};
    const auto initial_publication = service.build_functions(initial_functions);
    ASSERT_TRUE(initial_publication);
    const auto initial_a_graph = service.get_local_graph(function_a.first.function.key);
    const auto initial_b_graph = service.get_local_graph(initial_function_b.first.function.key);
    const auto initial_caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(initial_a_graph);
    ASSERT_TRUE(initial_b_graph);
    ASSERT_TRUE(initial_caller_graph);
    const auto* initial_caller_call = find_direct_call(**initial_caller_graph, function_a_entry);
    ASSERT_NE(initial_caller_call, nullptr);

    /// Finds an exact RAX output made by a known full-width literal COPY in one immutable graph revision.
    /// @param graph Graph snapshot whose SSA values are searched.
    /// @param copy_address Low P-code address recorded when the fixture emitted the terminal COPY.
    /// @return Matching graph-local value iterator, or the graph's end iterator when absent.
    const auto find_terminal_output = [&](const GlobalDfgLocalGraph& graph, std::uint64_t copy_address) {
        const auto definition = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
            return candidate.instruction_address.offset == copy_address &&
                   candidate.low_pcode.opcode == PcodeOpcode::copy;
        });
        if (definition == graph.operations.end())
            return graph.values.end();
        return std::ranges::find_if(graph.values, [&](const auto& value) {
            return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax &&
                   value.defining_operation == std::optional<GlobalDfgId>{definition->id};
        });
    };
    const auto initial_a_terminal = find_terminal_output(**initial_a_graph, function_a.second);
    const auto initial_b_terminal = find_terminal_output(**initial_b_graph, initial_function_b.second);
    ASSERT_NE(initial_a_terminal, (*initial_a_graph)->values.end());
    ASSERT_NE(initial_b_terminal, (*initial_b_graph)->values.end());

    std::optional<GlobalDfgResolutionResult> initial_result;
    bool initial_component_complete{};
    {
        telemetry::SpanCaptureScope component_spans;
        const auto result = service.resolve_call_output(initial_caller_call->id, GlobalDfgLocation{rax, false, {}});
        ASSERT_TRUE(result);
        initial_result = *result;
        initial_component_complete = std::ranges::any_of(component_spans.spans(), [](const auto& span) {
            return span.name == "global_dfg.solve_grounded_recursive_return_component" &&
                   std::ranges::any_of(span.attributes, [](const auto& attribute) {
                       return attribute.key == "recode.global_dfg.recursive_return.outcome" &&
                              std::holds_alternative<std::string>(attribute.value) &&
                              std::get<std::string>(attribute.value) == "complete";
                   });
        });
    }
    ASSERT_TRUE(initial_component_complete);
    ASSERT_FALSE(initial_result->has_unresolved_remainder) << initial_result->incomplete_reason;
    ASSERT_EQ(initial_result->alternatives.size(), 2U);
    const auto initial_a_revision = (*initial_a_graph)->graph_version;
    const auto initial_b_revision = (*initial_b_graph)->graph_version;
    EXPECT_TRUE(std::ranges::any_of(initial_result->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{function_a.first.function.key} &&
               alternative.value.graph_version == initial_a_revision &&
               alternative.value.value_id == std::optional<GlobalDfgId>{initial_a_terminal->id};
    }));
    EXPECT_TRUE(std::ranges::any_of(initial_result->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{initial_function_b.first.function.key} &&
               alternative.value.graph_version == initial_b_revision &&
               alternative.value.value_id == std::optional<GlobalDfgId>{initial_b_terminal->id};
    }));

    // Publish the same function identity with a different base producer to exercise dependent component refresh.
    const auto replacement_function_b = make_recursive_member(
        "revisioned_component_B", function_b_entry, function_a_entry, replacement_b_terminal_constant);
    const auto replacement_publication = service.build_function(replacement_function_b.first);
    ASSERT_TRUE(replacement_publication);
    const auto current_a_graph = service.get_local_graph(function_a.first.function.key);
    const auto current_b_graph = service.get_local_graph(replacement_function_b.first.function.key);
    const auto current_caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(current_a_graph);
    ASSERT_TRUE(current_b_graph);
    ASSERT_TRUE(current_caller_graph);
    EXPECT_EQ((*current_a_graph)->graph_version, initial_a_revision);
    EXPECT_NE((*current_b_graph)->graph_version, initial_b_revision);
    const auto* current_caller_call = find_direct_call(**current_caller_graph, function_a_entry);
    ASSERT_NE(current_caller_call, nullptr);
    const auto current_b_terminal = find_terminal_output(**current_b_graph, replacement_function_b.second);
    ASSERT_NE(current_b_terminal, (*current_b_graph)->values.end());

    std::optional<GlobalDfgResolutionResult> replacement_result;
    bool replacement_component_complete{};
    std::int64_t replacement_component_edge_count{};
    {
        telemetry::SpanCaptureScope component_spans;
        const auto result = service.resolve_call_output(current_caller_call->id,
                                                        GlobalDfgLocation{rax, false, {}});
        ASSERT_TRUE(result);
        replacement_result = *result;
        const auto component_span = std::ranges::find_if(component_spans.spans(), [](const auto& span) {
            return span.name == "global_dfg.solve_grounded_recursive_return_component";
        });
        ASSERT_NE(component_span, component_spans.spans().end());
        replacement_component_complete = std::ranges::any_of(
            component_span->attributes, [](const auto& attribute) {
                return attribute.key == "recode.global_dfg.recursive_return.outcome" &&
                       std::holds_alternative<std::string>(attribute.value) &&
                       std::get<std::string>(attribute.value) == "complete";
            });
        for (const auto& attribute : component_span->attributes) {
            if (attribute.key == "recode.global_dfg.recursive_return.recursive_edge_count" &&
                std::holds_alternative<std::int64_t>(attribute.value))
                replacement_component_edge_count = std::get<std::int64_t>(attribute.value);
        }
    }
    ASSERT_TRUE(replacement_component_complete);
    EXPECT_EQ(replacement_component_edge_count, 2);
    ASSERT_FALSE(replacement_result->has_unresolved_remainder) << replacement_result->incomplete_reason;
    ASSERT_EQ(replacement_result->alternatives.size(), 2U);
    EXPECT_TRUE(std::ranges::any_of(replacement_result->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{function_a.first.function.key} &&
               alternative.value.graph_version == (*current_a_graph)->graph_version &&
               alternative.value.value_id == std::optional<GlobalDfgId>{initial_a_terminal->id};
    }));
    EXPECT_TRUE(std::ranges::any_of(replacement_result->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{replacement_function_b.first.function.key} &&
               alternative.value.graph_version == (*current_b_graph)->graph_version &&
               alternative.value.value_id == std::optional<GlobalDfgId>{current_b_terminal->id};
    }));
    EXPECT_TRUE(std::ranges::none_of(replacement_result->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{initial_function_b.first.function.key} &&
               alternative.value.graph_version == initial_b_revision;
    })) << "No producer from the replaced member revision may survive in the new fixed point.";

    // The reference evaluator must observe the current member body while retaining its explicit recursion frontier.
    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    reference_policy.maximum_call_depth = 12U;
    reference_policy.maximum_visited_states = 4096U;
    const auto reference = service.resolve_call_output(current_caller_call->id, GlobalDfgLocation{rax, false, {}},
                                                       reference_policy);
    ASSERT_TRUE(reference);
    ASSERT_TRUE(reference->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(reference->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    EXPECT_TRUE(std::ranges::any_of(reference->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{function_a.first.function.key} &&
               alternative.value.graph_version == (*current_a_graph)->graph_version &&
               alternative.value.value_id == std::optional<GlobalDfgId>{initial_a_terminal->id};
    }));
    EXPECT_TRUE(std::ranges::any_of(reference->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{replacement_function_b.first.function.key} &&
               alternative.value.graph_version == (*current_b_graph)->graph_version &&
               alternative.value.value_id == std::optional<GlobalDfgId>{current_b_terminal->id};
    }));
    EXPECT_TRUE(std::ranges::none_of(reference->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{initial_function_b.first.function.key} &&
               alternative.value.graph_version == initial_b_revision;
    }));

    const auto caller_effect = std::ranges::find_if((*current_caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == std::optional<GlobalDfgCallSiteId>{current_caller_call->id};
    });
    ASSERT_NE(caller_effect, (*current_caller_graph)->values.end());
    const auto caller_observer = std::ranges::find_if((*current_caller_graph)->operations, [&](const auto& item) {
        return item.instruction_address.offset == caller_observer_address;
    });
    ASSERT_NE(caller_observer, (*current_caller_graph)->operations.end());
    const GlobalDfgSliceOrigin traversal_origin{caller_input.function.key, caller_effect->id, false,
                                                (*current_caller_graph)->graph_version};
    GlobalDfgQueryPolicy traversal_policy;
    traversal_policy.maximum_call_depth = 5U;
    traversal_policy.maximum_visited_states = 256U;
    const auto backward = service.backward_slice(traversal_origin, traversal_policy);
    const auto forward = service.forward_slice(traversal_origin, traversal_policy);
    EXPECT_FALSE(backward.incomplete) << backward.incomplete_reason;
    EXPECT_FALSE(forward.incomplete) << forward.incomplete_reason;
    EXPECT_TRUE(std::ranges::find(backward.nodes,
                                  GlobalDfgNodeRef{function_a.first.function.key,
                                                   (*current_a_graph)->graph_version,
                                                   initial_a_terminal->id, false}) != backward.nodes.end());
    EXPECT_TRUE(std::ranges::find(backward.nodes,
                                  GlobalDfgNodeRef{replacement_function_b.first.function.key,
                                                   (*current_b_graph)->graph_version,
                                                   current_b_terminal->id, false}) != backward.nodes.end());
    EXPECT_TRUE(std::ranges::none_of(backward.nodes, [&](const auto& node) {
        return node.function == initial_function_b.first.function.key && node.graph_version == initial_b_revision;
    }));
    EXPECT_TRUE(std::ranges::find(forward.nodes,
                                  GlobalDfgNodeRef{caller_input.function.key,
                                                   (*current_caller_graph)->graph_version,
                                                   caller_observer->id, true}) != forward.nodes.end());

    const std::vector<std::string> query_observations{
        "The initial A/B SCC summary resolves A's 0xa1 and B's 0xb2 terminal producers.",
        "B is replaced in the same live service under the same function identity but with a new graph revision.",
        "The rebuilt fixed point contains A's unchanged 0xa1 and B's replacement 0xc3 producer, with two recursive edges.",
        "Neither the summary, recursive-reference result, nor backward traversal retains a producer from B's previous revision.",
        "Backward traversal reaches the current A/B producers; forward traversal reaches the unchanged caller's observation."};
    report::verify_function_report(
        service, "ReplacedRecursiveComponentMemberUsesNewGroundedReturnProducer",
        "A and B form a direct recursive return component with independently grounded constant exits. After the first query, B is replaced at the same function identity with a different base constant. The query-time fixed point, differential recursive reference, and caller-rooted traversal must use B's new graph revision and must not retain the replaced producer.",
        {{caller_input, *current_caller_graph, {{"register:0x0:8", "RAX"}},
          "uint64_t revisioned_component_A(uint64_t value);\n"
          "uint64_t revisioned_component_caller(void) {\n"
          "    return revisioned_component_A(unknown_input);\n"
          "}"},
         {function_a.first, *current_a_graph, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          "uint64_t revisioned_component_B(uint64_t value);\n"
          "uint64_t revisioned_component_A(uint64_t value) {\n"
          "    if (value == 0U) return UINT64_C(0xa1);\n"
          "    return revisioned_component_B(value);\n"
          "}"},
         {replacement_function_b.first, *current_b_graph,
          {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          "uint64_t revisioned_component_A(uint64_t value);\n"
          "uint64_t revisioned_component_B(uint64_t value) {\n"
          "    if (value == 0U) return UINT64_C(0xc3);\n"
          "    return revisioned_component_A(value);\n"
          "}"}},
        query_observations, false, {}, {}, {traversal_origin}, true, {}, {}, traversal_policy);
}

/// Verifies that a target-overlay revision rebuilds the call SCC and enables a newly closed grounded component.
/// The first query has an unresolved C continuation; closing C -> A must replace that open frontier with a complete
/// three-member fixed point, and the generated snapshot documents the final caller-to-producer routes.
TEST(GlobalDfgLowPcodeReports, ClosingTargetOverlayBuildsGroundedRecursiveReturnComponent) {
    constexpr std::uint64_t function_a_entry = 0x2f5000U;
    constexpr std::uint64_t function_b_entry = 0x2f5100U;
    constexpr std::uint64_t function_c_entry = 0x2f5200U;
    constexpr std::uint64_t caller_entry = 0x2f5300U;
    constexpr std::array<std::uint64_t, 3U> terminal_constants{0xa1U, 0xb2U, 0xc3U};
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto indirect_target = storage("register", 0x50U, 8U);
    const auto condition = storage("unique", 0x20U, 1U);
    const auto observed = storage("unique", 0x40U, 8U);

    /// Builds one guarded indirect-call member whose target relation can be revised without changing its body.
    /// @param name Stable function name used for graph identity and the generated report.
    /// @param entry Entry address assigned to the function body.
    /// @param terminal_value Independent RAX value returned on the finite base path.
    /// @return Low P-code function and the address of its indirect call instruction.
    const auto make_member = [&](std::string name, std::uint64_t entry, std::uint64_t terminal_value) {
        LowPcodeFixture fixture{std::move(name), entry};
        fixture.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
        fixture.cbranch("base_case", condition);
        const auto call_address = fixture.indirect_call(indirect_target);
        fixture.return_from_function();
        fixture.label("base_case");
        fixture.emit(operation(PcodeOpcode::copy, rax, {storage("const", terminal_value, 8U)}));
        fixture.return_from_function();
        return std::pair{fixture.finish(), call_address};
    };

    // Before C's target is known, the service sees an open A -> B -> C chain and must retain its frontier.
    const auto member_a = make_member("overlay_cycle_A", function_a_entry, terminal_constants[0]);
    const auto member_b = make_member("overlay_cycle_B", function_b_entry, terminal_constants[1]);
    const auto member_c = make_member("overlay_cycle_C", function_c_entry, terminal_constants[2]);
    LowPcodeFixture caller_fixture{"overlay_cycle_caller", caller_entry};
    const auto caller_call_address = caller_fixture.call(function_a_entry);
    const auto caller_observer_address = caller_fixture.emit(operation(PcodeOpcode::copy, observed, {rax}));
    caller_fixture.return_from_function();
    const auto caller_input = caller_fixture.finish();

    GlobalDataFlowService service;
    const std::array inputs{member_a.first, member_b.first, member_c.first, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto graph_a = service.get_local_graph(member_a.first.function.key);
    const auto graph_b = service.get_local_graph(member_b.first.function.key);
    const auto graph_c = service.get_local_graph(member_c.first.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(graph_a);
    ASSERT_TRUE(graph_b);
    ASSERT_TRUE(graph_c);
    ASSERT_TRUE(caller_graph);

    /// Finds the only indirect boundary in a member and reports an end iterator when the fixture is malformed.
    /// @param graph Immutable local graph that owns one member's indirect call.
    /// @return Iterator to its indirect call boundary, or the graph boundary end.
    const auto find_indirect_call = [](const GlobalDfgLocalGraph& graph) {
        return std::ranges::find(graph.call_boundaries, GlobalDfgCallKind::indirect,
                                 &GlobalDfgCallBoundary::kind);
    };
    const auto call_a_to_b = find_indirect_call(**graph_a);
    const auto call_b_to_c = find_indirect_call(**graph_b);
    const auto call_c_open = find_indirect_call(**graph_c);
    const auto* caller_call = find_direct_call(**caller_graph, function_a_entry);
    ASSERT_NE(call_a_to_b, (*graph_a)->call_boundaries.end());
    ASSERT_NE(call_b_to_c, (*graph_b)->call_boundaries.end());
    ASSERT_NE(call_c_open, (*graph_c)->call_boundaries.end());
    ASSERT_NE(caller_call, nullptr);
    /// Checks that a boundary resolves back to the instruction address recorded while building its fixture.
    /// @param graph Local graph owning the call operation.
    /// @param boundary Call boundary whose operation identity must be checked.
    /// @param expected_address Instruction address returned by the fixture builder.
    /// @return True when the graph operation exists and carries the expected address.
    const auto boundary_matches_address = [](const GlobalDfgLocalGraph& graph, const GlobalDfgCallBoundary& boundary,
                                             std::uint64_t expected_address) {
        const auto operation = std::ranges::find(graph.operations, boundary.operation, &GlobalDfgOperation::id);
        return operation != graph.operations.end() && operation->instruction_address.offset == expected_address;
    };
    EXPECT_TRUE(boundary_matches_address(**graph_a, *call_a_to_b, member_a.second));
    EXPECT_TRUE(boundary_matches_address(**graph_b, *call_b_to_c, member_b.second));
    EXPECT_TRUE(boundary_matches_address(**graph_c, *call_c_open, member_c.second));
    EXPECT_TRUE(boundary_matches_address(**caller_graph, *caller_call, caller_call_address));

    const std::string target_producer{"test.grounded_recursive_return.targets"};
    const auto open_target_revision = service.replace_analysis_call_targets(
        target_producer,
        {{call_a_to_b->id, {member_b.first.function.key}, {}, false},
         {call_b_to_c->id, {member_c.first.function.key}, {}, false},
         {call_c_open->id, {}, {}, true}});
    ASSERT_TRUE(open_target_revision);

    /// Looks up the caller's RAX call effect so both the report and traversal start from the actual call result.
    /// @param graph Caller graph containing the direct A call.
    /// @param call_id Stable call-site identity for that boundary.
    /// @return Iterator to the RAX call-effect value, or the graph value end when it is absent.
    const auto find_caller_effect = [&](const GlobalDfgLocalGraph& graph, const GlobalDfgCallSiteId& call_id) {
        return std::ranges::find_if(graph.values, [&](const auto& value) {
            return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
                   value.call_site == std::optional<GlobalDfgCallSiteId>{call_id};
        });
    };
    const auto caller_call_effect = find_caller_effect(**caller_graph, caller_call->id);
    ASSERT_NE(caller_call_effect, (*caller_graph)->values.end());
    const auto caller_observer = std::ranges::find_if((*caller_graph)->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == caller_observer_address;
    });
    ASSERT_NE(caller_observer, (*caller_graph)->operations.end());

    // The first query observes a genuinely open path, proving the later result is caused by the target revision.
    const auto open_result = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(open_result);
    EXPECT_TRUE(open_result->has_unresolved_remainder) << open_result->incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(open_result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    // Closing C -> A changes only derived target state; the immutable function bodies and graph revisions stay fixed.
    const auto closed_target_revision = service.replace_analysis_call_targets(
        target_producer,
        {{call_a_to_b->id, {member_b.first.function.key}, {}, false},
         {call_b_to_c->id, {member_c.first.function.key}, {}, false},
         {call_c_open->id, {member_a.first.function.key}, {}, false}});
    ASSERT_TRUE(closed_target_revision);
    const auto final_targets = service.get_call_targets(call_c_open->id);
    ASSERT_TRUE(final_targets);
    EXPECT_FALSE(final_targets->residual_unknown);
    EXPECT_EQ(final_targets->functions, (std::vector<FunctionKey>{member_a.first.function.key}));

    const GlobalDfgSliceOrigin traversal_origin{caller_input.function.key, caller_call_effect->id, false,
                                                (*caller_graph)->graph_version};
    GlobalDfgResolutionResult summarized;
    {
        telemetry::SpanCaptureScope component_spans;
        const auto result = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
        ASSERT_TRUE(result);
        summarized = *result;
        EXPECT_FALSE(summarized.has_unresolved_remainder) << summarized.incomplete_reason;
        EXPECT_GT(summarized.target_snapshot_version, open_result->target_snapshot_version);
        EXPECT_GT(*closed_target_revision, *open_target_revision);
        ASSERT_EQ(summarized.alternatives.size(), terminal_constants.size());

        const std::array expected_members{
            std::pair{member_a.first.function.key, *graph_a},
            std::pair{member_b.first.function.key, *graph_b},
            std::pair{member_c.first.function.key, *graph_c}};
        for (const auto& [expected_function, expected_graph] : expected_members) {
            const auto terminal_operation = std::ranges::find_if(expected_graph->operations, [&](const auto& operation) {
                if (operation.low_pcode.opcode != PcodeOpcode::copy ||
                    operation.low_pcode.inputs.size() != 1U ||
                    operation.low_pcode.inputs.front().space.name() != "const")
                    return false;
                return std::ranges::find(terminal_constants, operation.low_pcode.inputs.front().offset) !=
                       terminal_constants.end();
            });
            ASSERT_NE(terminal_operation, expected_graph->operations.end());
            const auto terminal_value = std::ranges::find_if(expected_graph->values, [&](const auto& value) {
                return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax &&
                       value.defining_operation == std::optional<GlobalDfgId>{terminal_operation->id};
            });
            ASSERT_NE(terminal_value, expected_graph->values.end());
            EXPECT_TRUE(std::ranges::any_of(summarized.alternatives, [&](const auto& alternative) {
                return alternative.value.kind == GlobalDfgValueKind::operation_output &&
                       alternative.value.function == std::optional<FunctionKey>{expected_function} &&
                       alternative.value.graph_version == expected_graph->graph_version &&
                       alternative.value.value_id == std::optional<GlobalDfgId>{terminal_value->id};
            })) << "Every newly reachable member's finite producer must be present in the rebuilt SCC result.";
        }
        EXPECT_TRUE(std::ranges::none_of(summarized.alternatives, [](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::unknown;
        }));

        const auto component_span = std::ranges::find_if(component_spans.spans(), [](const auto& captured) {
            return captured.name == "global_dfg.solve_grounded_recursive_return_component";
        });
        ASSERT_NE(component_span, component_spans.spans().end());
        EXPECT_TRUE(std::ranges::any_of(component_span->attributes, [](const auto& attribute) {
            return attribute.key == "recode.global_dfg.recursive_return.outcome" &&
                   std::holds_alternative<std::string>(attribute.value) &&
                   std::get<std::string>(attribute.value) == "complete";
        }));
        EXPECT_TRUE(std::ranges::any_of(component_span->attributes, [](const auto& attribute) {
            return attribute.key == "recode.global_dfg.recursive_return.component_member_count" &&
                   std::holds_alternative<std::int64_t>(attribute.value) &&
                   std::get<std::int64_t>(attribute.value) == 3;
        }));
    }

    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    const auto reference = service.resolve_call_output(
        caller_call->id, GlobalDfgLocation{rax, false, {}}, reference_policy);
    ASSERT_TRUE(reference);
    EXPECT_TRUE(reference->has_unresolved_remainder)
        << "The raw recursive reference must preserve its explicit cycle frontier.";
    EXPECT_FALSE(summarized.has_unresolved_remainder)
        << "The generated summary may discharge only the cycle frontier proved by all finite member exits.";
    EXPECT_TRUE(std::ranges::any_of(reference->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    // Raw depth-first expansion can encounter one static terminal producer at several recursive activations;
    // compare producer identities rather than counting those activation-specific alternatives as distinct values.
    std::vector<const GlobalDfgResolutionAlternative*> distinct_reference_producers;
    for (const auto& alternative : reference->alternatives) {
        if (alternative.value.kind == GlobalDfgValueKind::unknown)
            continue;
        const bool already_present = std::ranges::any_of(
            distinct_reference_producers, [&](const auto* existing) {
                return existing->value.kind == alternative.value.kind &&
                       existing->value.function == alternative.value.function &&
                       existing->value.graph_version == alternative.value.graph_version &&
                       existing->value.value_id == alternative.value.value_id &&
                       existing->value.storage == alternative.value.storage &&
                       existing->value.constant_value == alternative.value.constant_value;
            });
        if (!already_present)
            distinct_reference_producers.push_back(&alternative);
    }
    EXPECT_EQ(distinct_reference_producers.size(), summarized.alternatives.size())
        << "The raw resolver and fixed point must expose the same distinct finite producer identities.";
    for (const auto& raw : reference->alternatives) {
        if (raw.value.kind == GlobalDfgValueKind::unknown)
            continue;
        EXPECT_TRUE(std::ranges::any_of(summarized.alternatives, [&](const auto& fixed_point) {
            return raw.value.function == fixed_point.value.function &&
                   raw.value.graph_version == fixed_point.value.graph_version &&
                   raw.value.value_id == fixed_point.value.value_id;
        })) << "The raw resolver must not contribute a concrete producer absent from the fixed point.";
    }
    for (const auto& actual : summarized.alternatives) {
        EXPECT_TRUE(std::ranges::any_of(reference->alternatives, [&](const auto& expected) {
            return actual.value.kind == expected.value.kind && actual.value.function == expected.value.function &&
                   actual.value.graph_version == expected.value.graph_version &&
                   actual.value.value_id == expected.value.value_id;
        })) << "Every concrete fixed-point producer must also be visible to the raw recursive reference.";
    }

    GlobalDfgQueryPolicy traversal_policy;
    traversal_policy.maximum_call_depth = 8U;
    traversal_policy.maximum_visited_states = 512U;
    const auto backward = service.backward_slice(traversal_origin, traversal_policy);
    const auto forward = service.forward_slice(traversal_origin, traversal_policy);
    EXPECT_TRUE(std::ranges::any_of(backward.nodes, [&](const auto& node) {
        return node.function == member_a.first.function.key || node.function == member_b.first.function.key ||
               node.function == member_c.first.function.key;
    }));
    EXPECT_TRUE(std::ranges::find(forward.nodes,
                                  GlobalDfgNodeRef{caller_input.function.key, (*caller_graph)->graph_version,
                                                   caller_observer->id, true}) != forward.nodes.end());

    const std::vector<std::string> query_observations{
        "The first target snapshot contains a grounded A -> B -> C chain with C's indirect continuation unresolved.",
        "Replacing the analysis-owned target facts to close C -> A advances the target snapshot without rebuilding any local graph.",
        "The rebuilt call-component index recognizes one three-member recursive SCC and resolves all three exact base producers.",
        "The raw recursive reference retains an explicit cycle frontier; the fixed-point result has the same concrete producers and removes only that proved frontier.",
        "Backward traversal from the caller's RAX call effect reaches the recursive component, and forward traversal reaches the caller's local RAX observer."};
    report::verify_function_report(
        service, "ClosingTargetOverlayBuildsGroundedRecursiveReturnComponent",
        "A, B, and C each return a distinct constant on a finite base path. Their indirect calls initially form an open A -> B -> C chain; an analysis-owned target update later closes C -> A. The recursive-return solver must rebuild its call-component index for the new target snapshot and resolve all grounded exits without reusing the earlier Unknown frontier.",
        {{caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
          "uint64_t overlay_cycle_A(uint64_t value);\n"
          "uint64_t overlay_cycle_caller(void) {\n"
          "    uint64_t result = overlay_cycle_A(unknown_input);\n"
          "    return result;\n"
          "}"},
         {member_a.first, *graph_a, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          "uint64_t overlay_cycle_B(uint64_t value);\n"
          "uint64_t overlay_cycle_A(uint64_t value) {\n"
          "    if (value == 0U) return UINT64_C(0xa1);\n"
          "    return overlay_cycle_B(value);\n"
          "}"},
         {member_b.first, *graph_b, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          "uint64_t overlay_cycle_C(uint64_t value);\n"
          "uint64_t overlay_cycle_B(uint64_t value) {\n"
          "    if (value == 0U) return UINT64_C(0xb2);\n"
          "    return overlay_cycle_C(value);\n"
          "}"},
         {member_c.first, *graph_c, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          "uint64_t overlay_cycle_A(uint64_t value);\n"
          "uint64_t overlay_cycle_C(uint64_t value) {\n"
          "    if (value == 0U) return UINT64_C(0xc3);\n"
          "    return overlay_cycle_A(value);\n"
          "}"}},
        query_observations, false, {}, {}, {traversal_origin}, true, {}, {}, traversal_policy);

    // A completed proof is valid only for the closed target epoch that produced it. Widening C's target set with an
    // unresolved alternative must reopen that exact boundary without discarding the three grounded finite exits.
    const auto widened_target_revision = service.replace_analysis_call_targets(
        target_producer,
        {{call_a_to_b->id, {member_b.first.function.key}, {}, false},
         {call_b_to_c->id, {member_c.first.function.key}, {}, false},
         {call_c_open->id, {member_a.first.function.key}, {}, true}});
    ASSERT_TRUE(widened_target_revision);
    EXPECT_GT(*widened_target_revision, *closed_target_revision);
    const auto widened_targets = service.get_call_targets(call_c_open->id);
    ASSERT_TRUE(widened_targets);
    EXPECT_EQ(widened_targets->functions, (std::vector<FunctionKey>{member_a.first.function.key}));
    EXPECT_TRUE(widened_targets->residual_unknown);

    GlobalDfgResolutionResult widened;
    {
        telemetry::SpanCaptureScope widened_spans;
        const auto result = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
        ASSERT_TRUE(result);
        widened = *result;
        EXPECT_TRUE(widened.has_unresolved_remainder) << widened.incomplete_reason;
        EXPECT_GT(widened.target_snapshot_version, summarized.target_snapshot_version);
        EXPECT_TRUE(std::ranges::any_of(widened.alternatives, [](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::unknown;
        })) << "A residual target must not inherit the previous epoch's complete SCC certificate.";
        for (const auto& finite_producer : summarized.alternatives) {
            EXPECT_TRUE(std::ranges::any_of(widened.alternatives, [&](const auto& alternative) {
                return alternative.value.kind == finite_producer.value.kind &&
                       alternative.value.function == finite_producer.value.function &&
                       alternative.value.graph_version == finite_producer.value.graph_version &&
                       alternative.value.value_id == finite_producer.value.value_id &&
                       alternative.value.storage == finite_producer.value.storage &&
                       alternative.value.constant_value == finite_producer.value.constant_value;
            })) << "Widening uncertainty must retain every finite producer proved in the prior epoch.";
        }
        const auto query_span = std::ranges::find_if(widened_spans.spans(), [](const auto& captured) {
            return captured.name == "global_dfg.query.resolve_call_output";
        });
        ASSERT_NE(query_span, widened_spans.spans().end());
        EXPECT_TRUE(std::ranges::any_of(query_span->attributes, [](const auto& attribute) {
            return attribute.key == "recode.global_dfg.target_snapshot_version" &&
                   std::holds_alternative<std::int64_t>(attribute.value);
        })) << "The new query span must expose its target-snapshot epoch.";
    }

    const auto widened_reference = service.resolve_call_output(
        caller_call->id, GlobalDfgLocation{rax, false, {}}, reference_policy);
    ASSERT_TRUE(widened_reference);
    EXPECT_TRUE(widened_reference->has_unresolved_remainder) << widened_reference->incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(widened_reference->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    std::vector<const GlobalDfgResolutionAlternative*> distinct_widened_producers;
    for (const auto& alternative : widened.alternatives) {
        if (alternative.value.kind == GlobalDfgValueKind::unknown)
            continue;
        const bool already_present = std::ranges::any_of(
            distinct_widened_producers, [&](const auto* existing) {
                return existing->value.kind == alternative.value.kind &&
                       existing->value.function == alternative.value.function &&
                       existing->value.graph_version == alternative.value.graph_version &&
                       existing->value.value_id == alternative.value.value_id &&
                       existing->value.storage == alternative.value.storage &&
                       existing->value.constant_value == alternative.value.constant_value;
            });
        if (!already_present)
            distinct_widened_producers.push_back(&alternative);
    }
    std::vector<const GlobalDfgResolutionAlternative*> distinct_widened_reference_producers;
    for (const auto& alternative : widened_reference->alternatives) {
        if (alternative.value.kind == GlobalDfgValueKind::unknown)
            continue;
        const bool already_present = std::ranges::any_of(
            distinct_widened_reference_producers, [&](const auto* existing) {
                return existing->value.kind == alternative.value.kind &&
                       existing->value.function == alternative.value.function &&
                       existing->value.graph_version == alternative.value.graph_version &&
                       existing->value.value_id == alternative.value.value_id &&
                       existing->value.storage == alternative.value.storage &&
                       existing->value.constant_value == alternative.value.constant_value;
            });
        if (!already_present)
            distinct_widened_reference_producers.push_back(&alternative);
    }
    EXPECT_EQ(distinct_widened_producers.size(), summarized.alternatives.size());
    EXPECT_EQ(distinct_widened_reference_producers.size(), distinct_widened_producers.size())
        << "The raw resolver and generated summary must retain the same concrete producers after widening.";
    for (const auto* actual : distinct_widened_producers) {
        EXPECT_TRUE(std::ranges::any_of(distinct_widened_reference_producers, [&](const auto* expected) {
            return actual->value.kind == expected->value.kind && actual->value.function == expected->value.function &&
                   actual->value.graph_version == expected->value.graph_version &&
                   actual->value.value_id == expected->value.value_id && actual->value.storage == expected->value.storage &&
                   actual->value.constant_value == expected->value.constant_value;
        })) << "The raw resolver must keep every concrete producer visible after target-set widening.";
    }

    const std::vector<std::string> widened_observations{
        "The closed target snapshot previously certified one grounded A -> B -> C -> A component with three finite base producers.",
        "The next target snapshot keeps C -> A and adds a residual unknown target without changing any local graph body.",
        "The new query advances to that target epoch, restores an explicit Unknown alternative, and preserves all three finite producers.",
        "The raw recursive-reference resolver and generated SCC result agree on the concrete producer set under the widened target view."};
    report::verify_function_report(
        service, "WidenedTargetOverlayInvalidatesGroundedRecursiveReturnComponent",
        "After a grounded A -> B -> C -> A return component has produced a complete summary, C's analysis-owned indirect target set is widened with a residual unknown alternative. The cached proof is specific to the earlier closed target epoch: a fresh query must expose Unknown again while retaining the three independently grounded base producers, and the raw recursive reference must agree on those concrete producers.",
        {{caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
          "uint64_t overlay_cycle_A(uint64_t value);\n"
          "uint64_t overlay_cycle_caller(void) {\n"
          "    uint64_t result = overlay_cycle_A(unknown_input);\n"
          "    return result;\n"
          "}"},
         {member_a.first, *graph_a, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          "uint64_t overlay_cycle_B(uint64_t value);\n"
          "uint64_t overlay_cycle_A(uint64_t value) {\n"
          "    if (value == 0U) return UINT64_C(0xa1);\n"
          "    return overlay_cycle_B(value);\n"
          "}"},
         {member_b.first, *graph_b, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          "uint64_t overlay_cycle_C(uint64_t value);\n"
          "uint64_t overlay_cycle_B(uint64_t value) {\n"
          "    if (value == 0U) return UINT64_C(0xb2);\n"
          "    return overlay_cycle_C(value);\n"
          "}"},
         {member_c.first, *graph_c, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          "uint64_t overlay_cycle_A(uint64_t value);\n"
          "uint64_t overlay_cycle_C(uint64_t value) {\n"
          "    if (value == 0U) return UINT64_C(0xc3);\n"
          "    return overlay_cycle_A(value);\n"
          "}"}},
        widened_observations, false, {}, {}, {traversal_origin}, true, {}, {}, traversal_policy);
}

/// Verifies exact indirect-call SCC edges still cannot support a return value without an independent producer.
/// The members stage different RAX constants before their CALLIND instructions, but those call effects overwrite the
/// staged values; the component solver must reject this cyclic self-support and preserve Unknown.
TEST(GlobalDfgLowPcodeReports, UngroundedIndirectRecursiveReturnComponentRemainsUnknown) {
    constexpr std::uint64_t function_a_entry = 0x2f6000U;
    constexpr std::uint64_t function_b_entry = 0x2f6100U;
    constexpr std::uint64_t caller_entry = 0x2f6200U;
    constexpr std::array<std::uint64_t, 2U> staged_constants{0xd1U, 0xe2U};
    const auto rax = storage("register", 0x00U, 8U);
    const auto indirect_target = storage("register", 0x50U, 8U);
    const auto observed = storage("unique", 0x40U, 8U);

    /// Builds a function whose only apparent constant return is overwritten by an exact recursive CALLIND.
    /// @param name Stable function name used for graph identity and the generated report.
    /// @param entry Machine entry address assigned to this member.
    /// @param staged_value Constant written before the recursive call; it must not count as an exit value.
    /// @return Low P-code function and the instruction address of its indirect recursive call.
    const auto make_member = [&](std::string name, std::uint64_t entry, std::uint64_t staged_value) {
        LowPcodeFixture fixture{std::move(name), entry};
        fixture.emit(operation(PcodeOpcode::copy, rax, {storage("const", staged_value, 8U)}));
        const auto recursive_call_address = fixture.indirect_call(indirect_target);
        fixture.return_from_function();
        return std::pair{fixture.finish(), recursive_call_address};
    };
    const auto member_a = make_member("ungrounded_indirect_A", function_a_entry, staged_constants[0]);
    const auto member_b = make_member("ungrounded_indirect_B", function_b_entry, staged_constants[1]);
    LowPcodeFixture caller_fixture{"ungrounded_indirect_caller", caller_entry};
    const auto caller_call_address = caller_fixture.call(function_a_entry);
    const auto observer_address = caller_fixture.emit(operation(PcodeOpcode::copy, observed, {rax}));
    caller_fixture.return_from_function();
    const auto caller_input = caller_fixture.finish();

    telemetry::SpanCaptureScope component_spans;
    GlobalDataFlowService service;
    const std::array inputs{member_a.first, member_b.first, caller_input};
    ASSERT_TRUE(service.build_functions(inputs));
    const auto graph_a = service.get_local_graph(member_a.first.function.key);
    const auto graph_b = service.get_local_graph(member_b.first.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(graph_a);
    ASSERT_TRUE(graph_b);
    ASSERT_TRUE(caller_graph);

    /// Finds the single indirect recursive edge in one member's immutable local graph.
    /// @param graph Member graph containing exactly one CALLIND fixture operation.
    /// @return The boundary iterator, or graph.call_boundaries.end() if the body is malformed.
    const auto find_indirect_call = [](const GlobalDfgLocalGraph& graph) {
        return std::ranges::find(graph.call_boundaries, GlobalDfgCallKind::indirect,
                                 &GlobalDfgCallBoundary::kind);
    };
    const auto call_a_to_b = find_indirect_call(**graph_a);
    const auto call_b_to_a = find_indirect_call(**graph_b);
    const auto* caller_call = find_direct_call(**caller_graph, function_a_entry);
    ASSERT_NE(call_a_to_b, (*graph_a)->call_boundaries.end());
    ASSERT_NE(call_b_to_a, (*graph_b)->call_boundaries.end());
    ASSERT_NE(caller_call, nullptr);

    /// Verifies one boundary's operation identity points to the fixture's recorded machine address.
    /// @param graph Graph that owns the boundary operation.
    /// @param boundary Call boundary whose operation is checked.
    /// @param expected_address Address returned by the fixture builder.
    /// @return True when the call operation exists at the expected address.
    const auto boundary_matches_address = [](const GlobalDfgLocalGraph& graph,
                                             const GlobalDfgCallBoundary& boundary,
                                             std::uint64_t expected_address) {
        const auto operation = std::ranges::find(graph.operations, boundary.operation, &GlobalDfgOperation::id);
        return operation != graph.operations.end() && operation->instruction_address.offset == expected_address;
    };
    EXPECT_TRUE(boundary_matches_address(**graph_a, *call_a_to_b, member_a.second));
    EXPECT_TRUE(boundary_matches_address(**graph_b, *call_b_to_a, member_b.second));
    EXPECT_TRUE(boundary_matches_address(**caller_graph, *caller_call, caller_call_address));

    const auto target_revision = service.replace_analysis_call_targets(
        "test.ungrounded_indirect_recursive_return.targets",
        {{call_a_to_b->id, {member_b.first.function.key}, {}, false},
         {call_b_to_a->id, {member_a.first.function.key}, {}, false}});
    ASSERT_TRUE(target_revision);
    const auto caller_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == std::optional<GlobalDfgCallSiteId>{caller_call->id};
    });
    ASSERT_NE(caller_effect, (*caller_graph)->values.end());
    const auto observer = std::ranges::find_if((*caller_graph)->operations, [&](const auto& operation) {
        return operation.instruction_address.offset == observer_address;
    });
    ASSERT_NE(observer, (*caller_graph)->operations.end());

    const auto result = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(result);
    EXPECT_TRUE(result->has_unresolved_remainder) << result->incomplete_reason;
    ASSERT_EQ(result->alternatives.size(), 1U);
    EXPECT_EQ(result->alternatives.front().value.kind, GlobalDfgValueKind::unknown);
    const auto component_span = std::ranges::find_if(component_spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.solve_grounded_recursive_return_component";
    });
    ASSERT_NE(component_span, component_spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(component_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recursive_return.outcome" &&
               std::holds_alternative<std::string>(attribute.value) &&
               std::get<std::string>(attribute.value) == "ungrounded_component";
    }));
    EXPECT_TRUE(std::ranges::none_of(component_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recursive_return.grounded_alternative_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) != 0;
    }));

    const GlobalDfgSliceOrigin traversal_origin{caller_input.function.key, caller_effect->id, false,
                                                (*caller_graph)->graph_version};
    const auto backward = service.backward_slice(traversal_origin);
    const auto forward = service.forward_slice(traversal_origin);
    EXPECT_TRUE(backward.incomplete) << backward.incomplete_reason;
    EXPECT_TRUE(std::ranges::find(forward.nodes,
                                  GlobalDfgNodeRef{caller_input.function.key, (*caller_graph)->graph_version,
                                                   observer->id, true}) != forward.nodes.end());

    const std::vector<std::string> query_observations{
        "A and B form one exact two-member CALLIND component after the producer publishes closed target facts.",
        "Each member writes a constant before CALLIND, but the call effect replaces RAX before RETURN.",
        "The fixed-point proof reports ungrounded_component and emits no concrete terminal producer.",
        "The caller retains one Unknown cycle frontier; backward traversal stops conservatively while forward traversal reaches its local RAX consumer."};
    report::verify_function_report(
        service, "UngroundedIndirectRecursiveReturnComponentRemainsUnknown",
        "Two functions form an exact recursive CALLIND cycle using closed analysis-owned target facts. Each writes a different RAX constant before its call, but the call effect overwrites that state. Neither function has an independent return producer, so the solver must not treat the constants or the recursive edges as a grounded value.",
        {{caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
          "uint64_t ungrounded_indirect_A(void);\n"
          "uint64_t ungrounded_indirect_caller(void) {\n"
          "    return ungrounded_indirect_A();\n"
          "}"},
         {member_a.first, *graph_a, {{"register:0x0:8", "RAX"}},
          "uint64_t ungrounded_indirect_B(void);\n"
          "uint64_t ungrounded_indirect_A(void) {\n"
          "    // The staged constant is overwritten by CALLIND before RETURN.\n"
          "    return ungrounded_indirect_B();\n"
          "}"},
         {member_b.first, *graph_b, {{"register:0x0:8", "RAX"}},
          "uint64_t ungrounded_indirect_A(void);\n"
          "uint64_t ungrounded_indirect_B(void) {\n"
          "    // The staged constant is overwritten by CALLIND before RETURN.\n"
          "    return ungrounded_indirect_A();\n"
          "}"}},
        query_observations, false, {}, {}, {traversal_origin}, true);
}

/// Verifies a multi-function recursive SCC without any finite base producer cannot support a return value by itself.
/// Both members relay the other member's RAX forever; the component solver must decline and preserve an explicit
/// Unknown cycle frontier for the caller.
TEST(GlobalDfgLowPcodeReports, UngroundedMutualRecursiveReturnComponentRemainsUnknown) {
    constexpr std::uint64_t function_a_entry = 0x2f4000U;
    constexpr std::uint64_t function_b_entry = 0x2f4100U;
    constexpr std::uint64_t caller_entry = 0x2f4200U;
    const auto rax = storage("register", 0x00U, 8U);
    const auto observed = storage("unique", 0x40U, 8U);

    // Each member stages RAX before CALL, but the recursive CALL effect overwrites that state before RETURN; neither
    // pre-call constant is a terminal producer for the cycle's returned value.
    LowPcodeFixture function_a_fixture{"ungrounded_mutual_return_A", function_a_entry};
    function_a_fixture.emit(operation(PcodeOpcode::copy, rax, {storage("const", 0xa0U, 8U)}));
    function_a_fixture.call(function_b_entry);
    function_a_fixture.return_from_function();
    const auto function_a = function_a_fixture.finish();
    LowPcodeFixture function_b_fixture{"ungrounded_mutual_return_B", function_b_entry};
    function_b_fixture.emit(operation(PcodeOpcode::copy, rax, {storage("const", 0xb0U, 8U)}));
    function_b_fixture.call(function_a_entry);
    function_b_fixture.return_from_function();
    const auto function_b = function_b_fixture.finish();
    LowPcodeFixture caller_fixture{"ungrounded_mutual_return_caller", caller_entry};
    caller_fixture.call(function_a_entry);
    const auto observer_address = caller_fixture.emit(operation(PcodeOpcode::copy, observed, {rax}));
    caller_fixture.return_from_function();
    const auto caller_input = caller_fixture.finish();

    telemetry::SpanCaptureScope summary_spans;
    GlobalDataFlowService service;
    const std::array inputs{function_a, function_b, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto graph_a = service.get_local_graph(function_a.function.key);
    const auto graph_b = service.get_local_graph(function_b.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(graph_a);
    ASSERT_TRUE(graph_b);
    ASSERT_TRUE(caller_graph);
    const auto* caller_call = find_direct_call(**caller_graph, function_a_entry);
    ASSERT_NE(caller_call, nullptr);
    const auto call_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == std::optional<GlobalDfgCallSiteId>{caller_call->id};
    });
    ASSERT_NE(call_effect, (*caller_graph)->values.end());
    const auto observer = std::ranges::find_if((*caller_graph)->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == observer_address;
    });
    ASSERT_NE(observer, (*caller_graph)->operations.end());

    const auto result = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(result);
    ASSERT_TRUE(result->has_unresolved_remainder);
    ASSERT_EQ(result->alternatives.size(), 1U);
    EXPECT_EQ(result->alternatives.front().value.kind, GlobalDfgValueKind::unknown);
    const auto component_span = std::ranges::find_if(summary_spans.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_grounded_recursive_return_component";
    });
    ASSERT_NE(component_span, summary_spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(component_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recursive_return.outcome" &&
               std::holds_alternative<std::string>(attribute.value) &&
               std::get<std::string>(attribute.value) == "ungrounded_component";
    }));
    EXPECT_TRUE(std::ranges::none_of(component_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recursive_return.grounded_alternative_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) != 0;
    }));

    const GlobalDfgSliceOrigin traversal_origin{caller_input.function.key, call_effect->id, false,
                                                (*caller_graph)->graph_version};
    const auto backward = service.backward_slice(traversal_origin);
    const auto forward = service.forward_slice(traversal_origin);
    EXPECT_TRUE(backward.incomplete) << backward.incomplete_reason;
    EXPECT_TRUE(std::ranges::find(forward.nodes,
                                  GlobalDfgNodeRef{caller_input.function.key, (*caller_graph)->graph_version,
                                                   observer->id, true}) != forward.nodes.end());

    std::vector<std::string> query_observations{
        "The call-component index identifies a two-member direct recursive SCC with no base RETURN producer; each pre-call RAX constant is overwritten by CALL.",
        "The fixed-point proof reports ungrounded_component and emits no concrete RAX alternative.",
        "The bounded resolver preserves one Unknown cycle frontier instead of deriving a value from A -> B -> A.",
        "Backward traversal from the caller's RAX call effect remains partial at that cycle; forward traversal still reaches the caller's local consumer."};
    query_observations.push_back(std::format(
        "The result contains {} alternative(s), unresolved reason `{}`, and no grounded terminal value.",
        result->alternatives.size(), result->incomplete_reason));
    report::verify_function_report(
        service, "UngroundedMutualRecursiveReturnComponentRemainsUnknown",
        "Two functions stage unrelated constants in RAX before calling each other, but each CALL overwrites that state and neither function has an independent terminal return producer. The service must preserve an Unknown cycle rather than invent a fixed-point value.",
        {{function_a, *graph_a, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t cycle_B(void);
uint64_t cycle_A(void) {
    // Low P-code stages RAX = 0xa0 before the call; CALL replaces that return state.
    return cycle_B();
})c"},
         {function_b, *graph_b, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t cycle_A(void);
uint64_t cycle_B(void) {
    // Low P-code stages RAX = 0xb0 before the call; CALL replaces that return state.
    return cycle_A();
})c"},
         {caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t caller(void) {
    uint64_t result = cycle_A();
    return result;
})c"}},
        std::move(query_observations), false, {}, {}, {traversal_origin}, true);
}

/// Verifies a one-call recursive arithmetic equation retains its operation and grounded base as separate producers.
/// The component proof may summarize the exact transform, but it must not treat it as an unchanged return relay.
TEST(GlobalDfgLowPcodeReports, RecursiveReturnValueTransformRejectsGroundedRelayFixedPoint) {
    constexpr std::uint64_t recursive_entry = 0x2f2000U;
    constexpr std::uint64_t caller_entry = 0x2f2100U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto condition = storage("unique", 0x20U, 1U);

    // The recursive route computes child_RAX + 1, which cannot be collapsed into the callee's terminal value.
    LowPcodeFixture recursive{"computed_recursive_return", recursive_entry};
    recursive.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
    recursive.cbranch("base_case", condition);
    recursive.call(recursive_entry);
    const auto add_address = recursive.emit(operation(PcodeOpcode::int_add, rax, {rax, storage("const", 1U, 8U)}));
    recursive.return_from_function();
    recursive.label("base_case");
    const auto base_copy_address = recursive.emit(operation(PcodeOpcode::copy, rax, {storage("const", 0x41U, 8U)}));
    recursive.return_from_function();
    const auto recursive_input = recursive.finish();

    LowPcodeFixture caller{"computed_recursive_return_caller", caller_entry};
    const auto call_address = caller.call(recursive_entry);
    caller.return_from_function();
    const auto caller_input = caller.finish();

    telemetry::SpanCaptureScope summary_spans;
    GlobalDataFlowService service;
    const std::array inputs{recursive_input, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto recursive_graph = service.get_local_graph(recursive_input.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(recursive_graph);
    ASSERT_TRUE(caller_graph);
    const auto* caller_call = find_direct_call(**caller_graph, recursive_entry);
    ASSERT_NE(caller_call, nullptr);
    const auto add_operation = std::ranges::find_if((*recursive_graph)->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == add_address;
    });
    ASSERT_NE(add_operation, (*recursive_graph)->operations.end());
    const auto base_copy = std::ranges::find_if((*recursive_graph)->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == base_copy_address;
    });
    ASSERT_NE(base_copy, (*recursive_graph)->operations.end());
    const auto computed_return_value = std::ranges::find_if((*recursive_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax &&
               value.defining_operation == std::optional<GlobalDfgId>{add_operation->id};
    });
    ASSERT_NE(computed_return_value, (*recursive_graph)->values.end());
    const auto base_value = std::ranges::find_if((*recursive_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax &&
               value.defining_operation == std::optional<GlobalDfgId>{base_copy->id};
    });
    ASSERT_NE(base_value, (*recursive_graph)->values.end());

    const auto result = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(result);
    EXPECT_FALSE(result->alternatives.empty());
    EXPECT_FALSE(result->has_unresolved_remainder) << result->incomplete_reason;
    const auto computed_alternative = std::ranges::find_if(result->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function == std::optional<FunctionKey>{recursive_input.function.key} &&
               alternative.value.value_id == std::optional<GlobalDfgId>{computed_return_value->id};
    });
    ASSERT_NE(computed_alternative, result->alternatives.end())
        << "The computed return producer must remain visible instead of being reported as a copy of the base.";
    const auto base_alternative = std::ranges::find_if(result->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function == std::optional<FunctionKey>{recursive_input.function.key} &&
               alternative.value.value_id == std::optional<GlobalDfgId>{base_value->id};
    });
    ASSERT_NE(base_alternative, result->alternatives.end())
        << "The independent literal route must remain a separate producer in the symbolic equation summary.";
    EXPECT_FALSE(std::ranges::any_of(summary_spans.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_grounded_recursive_return_fixed_point";
    })) << "The exact-relay proof must reject the post-call INT_ADD before attempting fixed-point substitution.";
    const auto captured = summary_spans.snapshot_spans();
    const auto symbolic_component = std::ranges::find_if(captured, [](const auto& span) {
        const auto outcome = std::ranges::find(span.attributes, "recode.global_dfg.recursive_return.outcome",
                                               &telemetry::Field::key);
        const auto kind = std::ranges::find(span.attributes, "recode.global_dfg.recursive_return.summary_kind",
                                            &telemetry::Field::key);
        const auto transforms = std::ranges::find(
            span.attributes, "recode.global_dfg.recursive_return.symbolic_transform_count",
            &telemetry::Field::key);
        return span.name == "global_dfg.solve_grounded_recursive_return_component" &&
               outcome != span.attributes.end() && std::holds_alternative<std::string>(outcome->value) &&
               std::get<std::string>(outcome->value) == "complete" && kind != span.attributes.end() &&
               std::holds_alternative<std::string>(kind->value) &&
               std::get<std::string>(kind->value) == "symbolic_recursive_transform_equations" &&
               transforms != span.attributes.end() && std::holds_alternative<std::int64_t>(transforms->value) &&
               std::get<std::int64_t>(transforms->value) == 1;
    });
    ASSERT_NE(symbolic_component, captured.end())
        << "One exact computed self-call with an independent base must use the grounded symbolic equation path.";

    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    reference_policy.maximum_call_depth = 16U;
    reference_policy.maximum_visited_states = 8192U;
    const auto reference = service.resolve_call_output(
        caller_call->id, GlobalDfgLocation{rax, false, {}}, reference_policy);
    ASSERT_TRUE(reference);
    for (const auto expected : {computed_return_value->id, base_value->id}) {
        const auto summarized_alternative = std::ranges::find_if(
            result->alternatives, [&](const auto& alternative) {
                return alternative.value.value_id == std::optional<GlobalDfgId>{expected};
            });
        const auto reference_alternative = std::ranges::find_if(
            reference->alternatives, [&](const auto& alternative) {
                return alternative.value.value_id == std::optional<GlobalDfgId>{expected};
            });
        ASSERT_NE(summarized_alternative, result->alternatives.end());
        ASSERT_NE(reference_alternative, reference->alternatives.end());
        EXPECT_EQ(summarized_alternative->guard, reference_alternative->guard);
    }
    const GlobalDfgSliceOrigin traversal_origin{recursive_input.function.key, computed_return_value->id, false,
                                                (*recursive_graph)->graph_version};
    std::vector<std::string> query_observations{
        "The post-call INT_ADD writes RAX and therefore falls outside the exact identity-relay proof.",
        "The grounded component equation accepts this one exact self-call because its independent 0x41 base grounds the recurrence.",
        "The summary retains the INT_ADD output and base COPY as distinct producers; it does not substitute or fold the arithmetic.",
        "The raw recursive-reference mode contains the same finite producer identities and guards.",
        "Backward traversal from the computed return follows its actual inputs; no exact-copy relation is introduced.",
        "The canonical traversal keeps an explicit recursive budget frontier while the bounded summary enumerates grounded producers."};
    query_observations.push_back(std::format(
        "`resolve_call_output` retained computed producer V{} from O{} at ram:0x{:x} beside the independent base; "
        "the backward DFG traversal remains partial at the recursive dependency.",
        computed_return_value->id, add_operation->id, add_address));
    GlobalDfgQueryPolicy report_policy;
    report_policy.maximum_call_depth = 1U;
    report_policy.maximum_visited_states = 32U;
    report::verify_function_report(
        service, "RecursiveReturnValueTransformRejectsGroundedRelayFixedPoint",
        "The function returns 0x41 on its base route, but adds one to RAX after the recursive call on the other "
        "route. The grounded recursive-return equation must keep the computed INT_ADD as a symbolic producer, "
        "alongside the independent base, without pretending the arithmetic is an identity relay.",
        {{recursive_input, *recursive_graph, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t computed_recursive_return(uint64_t value) {
    if (value == 0U) {
        return UINT64_C(0x41);
    }
    return computed_recursive_return(value) + 1U;
})c"},
         {caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t caller(void) {
    return computed_recursive_return(unknown_input);
})c"}},
        std::move(query_observations),
        false, {}, {}, {traversal_origin}, true, {}, std::nullopt, report_policy);
}

/// Verifies one computed self-call without a separate base cannot ground its own recursive return equation.
TEST(GlobalDfgLowPcodeReports, SingleCallComputedRecursiveReturnWithoutBaseRemainsUnknown) {
    constexpr std::uint64_t recursive_entry = 0x2f2200U;
    constexpr std::uint64_t caller_entry = 0x2f2300U;
    const auto rax = storage("register", 0x00U, 8U);

    LowPcodeFixture recursive{"ungrounded_single_call_computed_return", recursive_entry};
    recursive.call(recursive_entry);
    const auto add_address = recursive.emit(operation(PcodeOpcode::int_add, rax, {rax, storage("const", 1U, 8U)}));
    recursive.return_from_function();
    const auto recursive_input = recursive.finish();

    LowPcodeFixture caller{"ungrounded_single_call_computed_return_caller", caller_entry};
    caller.call(recursive_entry);
    caller.return_from_function();
    const auto caller_input = caller.finish();

    GlobalDataFlowService service;
    const std::array inputs{recursive_input, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto recursive_graph = service.get_local_graph(recursive_input.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(recursive_graph);
    ASSERT_TRUE(caller_graph);
    const auto* caller_call = find_direct_call(**caller_graph, recursive_entry);
    ASSERT_NE(caller_call, nullptr);

    telemetry::SpanCaptureScope summary_spans;
    const auto result = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(result);
    EXPECT_TRUE(result->has_unresolved_remainder)
        << "A transform-only recursive cycle has no finite return producer and must remain incomplete.";
    EXPECT_TRUE(std::ranges::any_of(result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    EXPECT_FALSE(std::ranges::any_of(result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant && alternative.value.constant_value;
    })) << "The recursive INT_ADD cannot manufacture a grounded constant.";
    const auto optimized_spans = summary_spans.snapshot_spans();
    const auto has_complete_symbolic_summary = std::ranges::any_of(optimized_spans, [](const auto& captured) {
        const auto kind = std::ranges::find(captured.attributes,
            "recode.global_dfg.recursive_return.summary_kind", &telemetry::Field::key);
        const auto outcome = std::ranges::find(captured.attributes,
            "recode.global_dfg.recursive_return.outcome", &telemetry::Field::key);
        return captured.name == "global_dfg.solve_grounded_recursive_return_component" &&
               kind != captured.attributes.end() && std::get_if<std::string>(&kind->value) &&
               *std::get_if<std::string>(&kind->value) == "symbolic_recursive_transform_equations" &&
               outcome != captured.attributes.end() && std::get_if<std::string>(&outcome->value) &&
               *std::get_if<std::string>(&outcome->value) == "complete";
    });
    EXPECT_FALSE(has_complete_symbolic_summary)
        << "A symbolic component summary requires an independently reachable base return.";

    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    reference_policy.maximum_call_depth = 8U;
    reference_policy.maximum_visited_states = 512U;
    const auto reference = service.resolve_call_output(
        caller_call->id, GlobalDfgLocation{rax, false, {}}, reference_policy);
    ASSERT_TRUE(reference);
    EXPECT_FALSE(std::ranges::any_of(reference->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant && alternative.value.constant_value;
    }));

    const auto add_operation = std::ranges::find_if((*recursive_graph)->operations, [&](const auto& operation) {
        return operation.instruction_address.offset == add_address;
    });
    ASSERT_NE(add_operation, (*recursive_graph)->operations.end());
    ASSERT_TRUE(add_operation->output);
    const GlobalDfgSliceOrigin traversal_origin{recursive_input.function.key, *add_operation->output, false,
                                                (*recursive_graph)->graph_version};
    GlobalDfgQueryPolicy report_policy;
    report_policy.maximum_call_depth = 1U;
    report_policy.maximum_visited_states = 32U;
    std::vector<std::string> observations{
        "The only return path calls the same function and then adds one to the child RAX value.",
        "There is no independently reachable RETURN producer after removing the recursive call block.",
        "The optimized query retains an Unknown cycle frontier; the raw recursive reference also produces no constant.",
        "No constant or complete symbolic recursive-return summary is derived from the arithmetic-only cycle."};
    observations.push_back(std::format(
        "The recursive operation O{} at ram:0x{:x} is preserved as a computed node, but it has no grounded exit.",
        add_operation->id, add_address));
    report::verify_function_report(
        service, "SingleCallComputedRecursiveReturnWithoutBaseRemainsUnknown",
        "A function returns its own recursive call result plus one, with no base case. A singleton SCC summary must not use the computed cycle to ground itself.",
        {{caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t ungrounded_single_call_computed_return(void);
uint64_t caller(void) { return ungrounded_single_call_computed_return(); })c"},
         {recursive_input, *recursive_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t ungrounded_single_call_computed_return(void) {
    return ungrounded_single_call_computed_return() + 1U;
})c"}},
        std::move(observations), false, {}, {}, {traversal_origin}, true, {}, std::nullopt, report_policy);
}

/// Verifies mutually recursive value-producing returns remain symbolic and retain matched call-site provenance.
/// Each member returns a local constant on its base edge and transforms the child RAX on its recursive edge; the
/// resolver must preserve the finite machine-expression nodes instead of replacing them with a false identity relay.
/// Verifies that branch-selected recursive arithmetic returns retain distinct guards and operation producers.
TEST(GlobalDfgLowPcodeReports, GuardedBranchingRecursiveComputedReturnRoutesPreserveEachGuard) {
    constexpr std::uint64_t function_entry = 0x2f8100U;
    constexpr std::uint64_t caller_entry = 0x2f8200U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto base_condition = storage("unique", 0x20U, 1U);
    const auto second_condition = storage("unique", 0x21U, 1U);
    const auto decremented = storage("unique", 0x28U, 8U);

    LowPcodeFixture recursive_fixture{"guarded_recursive_computed_return", function_entry};
    recursive_fixture.emit(operation(PcodeOpcode::int_equal, base_condition, {rcx, storage("const", 0U, 8U)}));
    recursive_fixture.cbranch("base_case", base_condition);
    recursive_fixture.emit(operation(PcodeOpcode::int_equal, second_condition, {rcx, storage("const", 1U, 8U)}));
    recursive_fixture.cbranch("subtract_route", second_condition);
    recursive_fixture.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
    recursive_fixture.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
    const auto add_call_address = recursive_fixture.call(function_entry);
    const auto add_address = recursive_fixture.emit(
        operation(PcodeOpcode::int_add, rax, {rax, storage("const", 3U, 8U)}));
    recursive_fixture.return_from_function();
    recursive_fixture.label("subtract_route");
    recursive_fixture.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
    recursive_fixture.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
    const auto subtract_call_address = recursive_fixture.call(function_entry);
    const auto subtract_address = recursive_fixture.emit(
        operation(PcodeOpcode::int_sub, rax, {rax, storage("const", 2U, 8U)}));
    recursive_fixture.return_from_function();
    recursive_fixture.label("base_case");
    const auto base_address = recursive_fixture.emit(
        operation(PcodeOpcode::copy, rax, {storage("const", 0x51U, 8U)}));
    recursive_fixture.return_from_function();
    const auto recursive_input = recursive_fixture.finish();

    const auto observed = storage("unique", 0x40U, 8U);
    LowPcodeFixture caller_fixture{"guarded_recursive_computed_return_caller", caller_entry};
    const auto caller_call_address = caller_fixture.call(function_entry);
    const auto observer_address = caller_fixture.emit(operation(PcodeOpcode::copy, observed, {rax}));
    caller_fixture.return_from_function();
    const auto caller_input = caller_fixture.finish();

    telemetry::SpanCaptureScope summary_spans;
    GlobalDataFlowService service;
    const std::array inputs{recursive_input, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto recursive_graph = service.get_local_graph(recursive_input.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(recursive_graph);
    ASSERT_TRUE(caller_graph);

    /// Finds the boundary owned by one exact call instruction.
    /// @param graph Immutable graph that owns the boundary and its operation row.
    /// @param address Fixture instruction address returned by the call emitter.
    /// @return The matching call-boundary iterator, or the table end when absent.
    const auto call_at = [&](const GlobalDfgLocalGraph& graph, std::uint64_t address) {
        return std::ranges::find_if(graph.call_boundaries, [&](const auto& boundary) {
            const auto operation = std::ranges::find(graph.operations, boundary.operation, &GlobalDfgOperation::id);
            return operation != graph.operations.end() && operation->instruction_address.offset == address;
        });
    };
    const auto add_call = call_at(**recursive_graph, add_call_address);
    const auto subtract_call = call_at(**recursive_graph, subtract_call_address);
    const auto caller_call = call_at(**caller_graph, caller_call_address);
    ASSERT_NE(add_call, (*recursive_graph)->call_boundaries.end());
    ASSERT_NE(subtract_call, (*recursive_graph)->call_boundaries.end());
    ASSERT_NE(caller_call, (*caller_graph)->call_boundaries.end());

    /// Finds the RAX SSA output created by one exact fixture instruction.
    /// @param graph Immutable local graph containing the defining operation and value.
    /// @param address Instruction address recorded for that operation.
    /// @return The matching output value iterator, or the value table end when absent.
    const auto output_at = [&](const GlobalDfgLocalGraph& graph, std::uint64_t address) {
        const auto operation = std::ranges::find_if(graph.operations, [&](const auto& row) {
            return row.instruction_address.offset == address;
        });
        if (operation == graph.operations.end())
            return graph.values.end();
        return std::ranges::find_if(graph.values, [&](const auto& value) {
            return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax &&
                   value.defining_operation == std::optional<GlobalDfgId>{operation->id};
        });
    };
    const auto add_output = output_at(**recursive_graph, add_address);
    const auto subtract_output = output_at(**recursive_graph, subtract_address);
    const auto base_output = output_at(**recursive_graph, base_address);
    ASSERT_NE(add_output, (*recursive_graph)->values.end());
    ASSERT_NE(subtract_output, (*recursive_graph)->values.end());
    ASSERT_NE(base_output, (*recursive_graph)->values.end());

    const auto call_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == std::optional<GlobalDfgCallSiteId>{caller_call->id};
    });
    ASSERT_NE(call_effect, (*caller_graph)->values.end());
    const auto observer = std::ranges::find_if((*caller_graph)->operations, [&](const auto& row) {
        return row.instruction_address.offset == observer_address;
    });
    ASSERT_NE(observer, (*caller_graph)->operations.end());

    const auto summarized = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(summarized);
    ASSERT_FALSE(summarized->has_unresolved_remainder) << summarized->incomplete_reason;
    ASSERT_EQ(summarized->alternatives.size(), 3U);

    /// Finds one exact recursive-member producer in the caller-visible summary.
    /// @param value_id Local SSA output ID expected from the recursive function.
    /// @return The matching alternative iterator, or the alternatives end when lost.
    const auto alternative_for = [&](GlobalDfgId value_id) {
        return std::ranges::find_if(summarized->alternatives, [&](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::operation_output &&
                   alternative.value.function == std::optional<FunctionKey>{recursive_input.function.key} &&
                   alternative.value.graph_version == (*recursive_graph)->graph_version &&
                   alternative.value.value_id == std::optional<GlobalDfgId>{value_id};
        });
    };
    const auto add_alternative = alternative_for(add_output->id);
    const auto subtract_alternative = alternative_for(subtract_output->id);
    const auto base_alternative = alternative_for(base_output->id);
    ASSERT_NE(add_alternative, summarized->alternatives.end());
    ASSERT_NE(subtract_alternative, summarized->alternatives.end());
    ASSERT_NE(base_alternative, summarized->alternatives.end());

    /// Creates a revision-qualified operation reference for exact provenance assertions.
    /// @param graph Immutable graph that owns the operation.
    /// @param operation_id Stable local operation identifier.
    /// @return The exact Global DFG operation reference.
    const auto operation_ref = [](const GlobalDfgLocalGraph& graph, GlobalDfgId operation_id) {
        return GlobalDfgNodeRef{graph.function, graph.graph_version, operation_id, true};
    };
    EXPECT_TRUE(std::ranges::find(add_alternative->provenance,
                                  operation_ref(**recursive_graph, add_call->operation)) !=
                add_alternative->provenance.end());
    EXPECT_TRUE(std::ranges::find(subtract_alternative->provenance,
                                  operation_ref(**recursive_graph, subtract_call->operation)) !=
                subtract_alternative->provenance.end());
    EXPECT_TRUE(std::ranges::find(add_alternative->provenance,
                                  operation_ref(**recursive_graph, add_output->defining_operation.value())) !=
                add_alternative->provenance.end());
    EXPECT_TRUE(std::ranges::find(subtract_alternative->provenance,
                                  operation_ref(**recursive_graph, subtract_output->defining_operation.value())) !=
                subtract_alternative->provenance.end());
    EXPECT_FALSE(add_alternative->guard.empty());
    EXPECT_FALSE(subtract_alternative->guard.empty());
    EXPECT_NE(add_alternative->guard, subtract_alternative->guard)
        << "Disjoint branch-selected recursive call sites must keep separate path guards.";
    EXPECT_NE(add_alternative->guard, base_alternative->guard);
    EXPECT_NE(subtract_alternative->guard, base_alternative->guard);
    EXPECT_TRUE(std::ranges::none_of(summarized->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant;
    })) << "Computed return values remain symbolic operation outputs, never guessed constants.";

    const auto captured = summary_spans.snapshot_spans();
    const auto symbolic_summary = std::ranges::find_if(captured, [](const auto& span) {
        const auto outcome = std::ranges::find(span.attributes, "recode.global_dfg.recursive_return.outcome",
                                               &telemetry::Field::key);
        const auto kind = std::ranges::find(span.attributes, "recode.global_dfg.recursive_return.summary_kind",
                                            &telemetry::Field::key);
        return span.name == "global_dfg.solve_grounded_recursive_return_component" &&
               outcome != span.attributes.end() && std::holds_alternative<std::string>(outcome->value) &&
               std::get<std::string>(outcome->value) == "complete" && kind != span.attributes.end() &&
               std::holds_alternative<std::string>(kind->value) &&
               std::get<std::string>(kind->value) == "symbolic_recursive_transform_equations";
    });
    std::string telemetry_diagnostics;
    for (const auto& span : captured) {
        telemetry_diagnostics += span.name + ":";
        for (const auto& attribute : span.attributes) {
            if (attribute.key.ends_with("outcome") || attribute.key.ends_with("incomplete_reason") ||
                attribute.key.ends_with("summary_kind")) {
                if (std::holds_alternative<std::string>(attribute.value))
                    telemetry_diagnostics += " " + attribute.key + "=" + std::get<std::string>(attribute.value);
            }
        }
        telemetry_diagnostics += "; ";
    }
    ASSERT_NE(symbolic_summary, captured.end()) << telemetry_diagnostics;
    EXPECT_TRUE(std::ranges::any_of(symbolic_summary->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recursive_return.symbolic_transform_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 2;
    }));
    EXPECT_TRUE(std::ranges::any_of(symbolic_summary->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recursive_return.component_member_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 1;
    }));
    EXPECT_TRUE(std::ranges::any_of(symbolic_summary->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recursive_return.recursive_edge_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 2;
    }));

    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    reference_policy.maximum_call_depth = 16U;
    reference_policy.maximum_visited_states = 8192U;
    const auto reference = service.resolve_call_output(
        caller_call->id, GlobalDfgLocation{rax, false, {}}, reference_policy);
    ASSERT_TRUE(reference);
    EXPECT_EQ(reference->has_unresolved_remainder, summarized->has_unresolved_remainder);
    for (const auto expected : {add_output->id, subtract_output->id, base_output->id}) {
        const auto reference_alternative = std::ranges::find_if(
            reference->alternatives, [&](const auto& alternative) {
                return alternative.value.kind == GlobalDfgValueKind::operation_output &&
                       alternative.value.function == std::optional<FunctionKey>{recursive_input.function.key} &&
                       alternative.value.graph_version == (*recursive_graph)->graph_version &&
                       alternative.value.value_id == std::optional<GlobalDfgId>{expected};
            });
        ASSERT_NE(reference_alternative, reference->alternatives.end());
        EXPECT_EQ(reference_alternative->guard, alternative_for(expected)->guard);
    }

    const GlobalDfgSliceOrigin traversal_origin{
        caller_input.function.key, call_effect->id, false, (*caller_graph)->graph_version};
    const auto backward = service.backward_slice(traversal_origin);
    const auto forward = service.forward_slice(traversal_origin);
    EXPECT_TRUE(std::ranges::find(backward.nodes, GlobalDfgNodeRef{
        recursive_input.function.key, (*recursive_graph)->graph_version, add_output->id, false}) !=
        backward.nodes.end());
    EXPECT_TRUE(std::ranges::find(backward.nodes, GlobalDfgNodeRef{
        recursive_input.function.key, (*recursive_graph)->graph_version, subtract_output->id, false}) !=
        backward.nodes.end());
    EXPECT_TRUE(std::ranges::find(backward.nodes, GlobalDfgNodeRef{
        recursive_input.function.key, (*recursive_graph)->graph_version, base_output->id, false}) !=
        backward.nodes.end());
    EXPECT_TRUE(std::ranges::find(forward.nodes, GlobalDfgNodeRef{
        caller_input.function.key, (*caller_graph)->graph_version, observer->id, true}) != forward.nodes.end());

    GlobalDfgQueryPolicy report_policy;
    report_policy.maximum_call_depth = 3U;
    report_policy.maximum_visited_states = 512U;
    std::vector<std::string> query_observations{
        "One recursive function has three exclusive return paths: a literal base, recursive RAX + 3, and recursive RAX - 2.",
        "The optimized SCC summary retains all exact SSA producers and keeps the arithmetic branches under distinct guards.",
        "The arithmetic operations and their own recursive call instructions remain provenance; no computed path is made into a literal.",
        "The recursive-reference mode retains the same three producers and agrees on their route guards for this finite fixture.",
        "Backward traversal from the caller RAX effect reaches each branch producer, and forward traversal reaches its consumer."};
    report::verify_function_report(
        service, "GuardedBranchingRecursiveComputedReturnRoutesPreserveEachGuard",
        "A self-recursive function returns a literal at zero. One branch recursively returns the child value minus two; another returns the child value plus three. The resolver must retain branch-specific symbolic producers, guards, and call provenance.",
        {{recursive_input, *recursive_graph, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t guarded_recursive_computed_return(uint64_t value) {
    if (value == 0U) return UINT64_C(0x51);
    if (value == 1U) return guarded_recursive_computed_return(value - 1U) - 2U;
    return guarded_recursive_computed_return(value - 1U) + 3U;
})c"},
         {caller_input, *caller_graph, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t caller(void) {
    return guarded_recursive_computed_return(unknown_value);
})c"}},
        std::move(query_observations), false, {}, {}, {traversal_origin}, true, {}, std::nullopt, report_policy);
}

/// Verifies grounded recursive return summaries preserve full-width bit-vector transform chains.
/// Each recursive route applies deterministic integer arithmetic, bitwise, or shift operations with literal operands.
/// Narrow shift-count constants are included so the solver must retain the actual P-code operation and its provenance.
TEST(GlobalDfgLowPcodeReports, GuardedRecursiveBitVectorTransformChainsKeepOperationsAndProvenance) {
    constexpr std::uint64_t function_entry = 0x2f8300U;
    constexpr std::uint64_t caller_entry = 0x2f8400U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto base_condition = storage("unique", 0x20U, 1U);
    const auto bitwise_condition = storage("unique", 0x21U, 1U);
    const auto decremented = storage("unique", 0x28U, 8U);

    LowPcodeFixture recursive_fixture{"recursive_bitvector_transform_return", function_entry};
    recursive_fixture.emit(operation(PcodeOpcode::int_equal, base_condition, {rcx, storage("const", 0U, 8U)}));
    recursive_fixture.cbranch("base_case", base_condition);
    recursive_fixture.emit(operation(PcodeOpcode::int_equal, bitwise_condition, {rcx, storage("const", 1U, 8U)}));
    recursive_fixture.cbranch("bitwise_route", bitwise_condition);

    recursive_fixture.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
    recursive_fixture.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
    const auto multiply_call_address = recursive_fixture.call(function_entry);
    const auto multiply_address = recursive_fixture.emit(
        operation(PcodeOpcode::int_mult, rax, {rax, storage("const", 3U, 8U)}));
    const auto or_address = recursive_fixture.emit(
        operation(PcodeOpcode::int_or, rax, {rax, storage("const", 0x10U, 8U)}));
    const auto left_shift_address = recursive_fixture.emit(
        operation(PcodeOpcode::int_left, rax, {rax, storage("const", 2U, 4U)}));
    const auto right_shift_address = recursive_fixture.emit(
        operation(PcodeOpcode::int_right, rax, {rax, storage("const", 1U, 4U)}));
    recursive_fixture.return_from_function();

    recursive_fixture.label("bitwise_route");
    recursive_fixture.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
    recursive_fixture.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
    const auto xor_call_address = recursive_fixture.call(function_entry);
    const auto xor_address = recursive_fixture.emit(
        operation(PcodeOpcode::int_xor, rax, {rax, storage("const", 0x55U, 8U)}));
    const auto signed_right_shift_address = recursive_fixture.emit(
        operation(PcodeOpcode::int_sright, rax, {rax, storage("const", 1U, 4U)}));
    const auto and_address = recursive_fixture.emit(
        operation(PcodeOpcode::int_and, rax, {rax, storage("const", 0xffU, 8U)}));
    recursive_fixture.return_from_function();

    recursive_fixture.label("base_case");
    const auto base_address = recursive_fixture.emit(
        operation(PcodeOpcode::copy, rax, {storage("const", 0x41U, 8U)}));
    recursive_fixture.return_from_function();
    const auto recursive_input = recursive_fixture.finish();

    const auto observed = storage("unique", 0x40U, 8U);
    LowPcodeFixture caller_fixture{"recursive_bitvector_transform_caller", caller_entry};
    const auto caller_call_address = caller_fixture.call(function_entry);
    const auto observer_address = caller_fixture.emit(operation(PcodeOpcode::copy, observed, {rax}));
    caller_fixture.return_from_function();
    const auto caller_input = caller_fixture.finish();

    telemetry::SpanCaptureScope summary_spans;
    GlobalDataFlowService service;
    const std::array inputs{recursive_input, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto recursive_graph = service.get_local_graph(recursive_input.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(recursive_graph);
    ASSERT_TRUE(caller_graph);

    const auto boundary_at = [](const GlobalDfgLocalGraph& graph, std::uint64_t instruction_address) {
        return std::ranges::find_if(graph.call_boundaries, [&](const auto& boundary) {
            const auto operation = std::ranges::find(graph.operations, boundary.operation,
                                                       &GlobalDfgOperation::id);
            return operation != graph.operations.end() &&
                   operation->instruction_address.offset == instruction_address;
        });
    };
    const auto multiply_call = boundary_at(**recursive_graph, multiply_call_address);
    const auto xor_call = boundary_at(**recursive_graph, xor_call_address);
    const auto caller_call = boundary_at(**caller_graph, caller_call_address);
    ASSERT_NE(multiply_call, (*recursive_graph)->call_boundaries.end());
    ASSERT_NE(xor_call, (*recursive_graph)->call_boundaries.end());
    ASSERT_NE(caller_call, (*caller_graph)->call_boundaries.end());

    const auto output_at = [&](const GlobalDfgLocalGraph& graph, std::uint64_t instruction_address) {
        const auto operation = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
            return candidate.instruction_address.offset == instruction_address;
        });
        if (operation == graph.operations.end())
            return graph.values.end();
        return std::ranges::find_if(graph.values, [&](const auto& value) {
            return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax &&
                   value.defining_operation == std::optional<GlobalDfgId>{operation->id};
        });
    };
    const auto multiply_output = output_at(**recursive_graph, multiply_address);
    const auto or_output = output_at(**recursive_graph, or_address);
    const auto left_shift_output = output_at(**recursive_graph, left_shift_address);
    const auto right_shift_output = output_at(**recursive_graph, right_shift_address);
    const auto xor_output = output_at(**recursive_graph, xor_address);
    const auto signed_right_shift_output = output_at(**recursive_graph, signed_right_shift_address);
    const auto and_output = output_at(**recursive_graph, and_address);
    const auto base_output = output_at(**recursive_graph, base_address);
    ASSERT_NE(multiply_output, (*recursive_graph)->values.end());
    ASSERT_NE(or_output, (*recursive_graph)->values.end());
    ASSERT_NE(left_shift_output, (*recursive_graph)->values.end());
    ASSERT_NE(right_shift_output, (*recursive_graph)->values.end());
    ASSERT_NE(xor_output, (*recursive_graph)->values.end());
    ASSERT_NE(signed_right_shift_output, (*recursive_graph)->values.end());
    ASSERT_NE(and_output, (*recursive_graph)->values.end());
    ASSERT_NE(base_output, (*recursive_graph)->values.end());

    const auto call_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == std::optional<GlobalDfgCallSiteId>{caller_call->id};
    });
    ASSERT_NE(call_effect, (*caller_graph)->values.end());
    const auto observer = std::ranges::find_if((*caller_graph)->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == observer_address;
    });
    ASSERT_NE(observer, (*caller_graph)->operations.end());

    const auto summarized = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(summarized);
    EXPECT_FALSE(summarized->has_unresolved_remainder) << summarized->incomplete_reason;
    ASSERT_EQ(summarized->alternatives.size(), 3U);

    const auto alternative_for = [&](GlobalDfgId value_id) {
        return std::ranges::find_if(summarized->alternatives, [&](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::operation_output &&
                   alternative.value.function == std::optional<FunctionKey>{recursive_input.function.key} &&
                   alternative.value.graph_version == (*recursive_graph)->graph_version &&
                   alternative.value.value_id == std::optional<GlobalDfgId>{value_id};
        });
    };
    const auto multiply_alternative = alternative_for(right_shift_output->id);
    const auto bitwise_alternative = alternative_for(and_output->id);
    const auto base_alternative = alternative_for(base_output->id);
    ASSERT_NE(multiply_alternative, summarized->alternatives.end());
    ASSERT_NE(bitwise_alternative, summarized->alternatives.end());
    ASSERT_NE(base_alternative, summarized->alternatives.end());
    EXPECT_NE(multiply_alternative->guard, bitwise_alternative->guard);
    EXPECT_NE(base_alternative->guard, multiply_alternative->guard);
    EXPECT_NE(base_alternative->guard, bitwise_alternative->guard);

    const auto operation_ref = [&](GlobalDfgId id) {
        return GlobalDfgNodeRef{recursive_input.function.key, (*recursive_graph)->graph_version, id, true};
    };
    const auto assert_route_provenance = [&](const auto& alternative, const auto& call,
                                             const std::vector<GlobalDfgId>& transforms) {
        EXPECT_NE(std::ranges::find(alternative->provenance, operation_ref(call->operation)),
                  alternative->provenance.end());
        for (const auto transform : transforms)
            EXPECT_NE(std::ranges::find(alternative->provenance, operation_ref(transform)),
                      alternative->provenance.end());
    };
    assert_route_provenance(multiply_alternative, multiply_call,
                            {*multiply_output->defining_operation, *or_output->defining_operation,
                             *left_shift_output->defining_operation, *right_shift_output->defining_operation});
    assert_route_provenance(bitwise_alternative, xor_call,
                            {*xor_output->defining_operation, *signed_right_shift_output->defining_operation,
                             *and_output->defining_operation});

    const auto captured = summary_spans.snapshot_spans();
    const auto transform_summary = std::ranges::find_if(captured, [](const auto& span) {
        const auto outcome = std::ranges::find(span.attributes, "recode.global_dfg.recursive_return.outcome",
                                               &telemetry::Field::key);
        const auto count = std::ranges::find(span.attributes,
            "recode.global_dfg.recursive_return.symbolic_transform_count", &telemetry::Field::key);
        return span.name == "global_dfg.solve_grounded_recursive_return_component" &&
               outcome != span.attributes.end() && std::holds_alternative<std::string>(outcome->value) &&
               std::get<std::string>(outcome->value) == "complete" && count != span.attributes.end() &&
               std::holds_alternative<std::int64_t>(count->value) &&
               std::get<std::int64_t>(count->value) == 7;
    });
    ASSERT_NE(transform_summary, captured.end());

    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    reference_policy.maximum_call_depth = 16U;
    reference_policy.maximum_visited_states = 8192U;
    const auto reference = service.resolve_call_output(
        caller_call->id, GlobalDfgLocation{rax, false, {}}, reference_policy);
    ASSERT_TRUE(reference);
    EXPECT_EQ(reference->has_unresolved_remainder, summarized->has_unresolved_remainder);
    for (const auto expected : {right_shift_output->id, and_output->id, base_output->id}) {
        const auto summarized_alternative = std::ranges::find_if(
            summarized->alternatives, [&](const auto& candidate) {
                return candidate.value.value_id == std::optional<GlobalDfgId>{expected};
            });
        const auto reference_alternative = std::ranges::find_if(
            reference->alternatives, [&](const auto& candidate) {
                return candidate.value.value_id == std::optional<GlobalDfgId>{expected};
            });
        ASSERT_NE(summarized_alternative, summarized->alternatives.end());
        ASSERT_NE(reference_alternative, reference->alternatives.end());
        EXPECT_EQ(summarized_alternative->guard, reference_alternative->guard);
    }

    const GlobalDfgSliceOrigin traversal_origin{
        caller_input.function.key, call_effect->id, false, (*caller_graph)->graph_version};
    const auto backward = service.backward_slice(traversal_origin);
    const auto forward = service.forward_slice(traversal_origin);
    for (const auto* output : {multiply_output.operator->(), or_output.operator->(),
                                left_shift_output.operator->(), right_shift_output.operator->(),
                                xor_output.operator->(), signed_right_shift_output.operator->(),
                                and_output.operator->(), base_output.operator->()}) {
        EXPECT_NE(std::ranges::find(backward.nodes, GlobalDfgNodeRef{
            recursive_input.function.key, (*recursive_graph)->graph_version, output->id, false}),
            backward.nodes.end());
    }
    EXPECT_NE(std::ranges::find(forward.nodes, GlobalDfgNodeRef{
        caller_input.function.key, (*caller_graph)->graph_version, observer->id, true}), forward.nodes.end());

    GlobalDfgQueryPolicy report_policy;
    report_policy.maximum_call_depth = 1U;
    report_policy.maximum_visited_states = 512U;
    std::vector<std::string> query_observations{
        "The recursive function has an independent 0x41 base and two guarded recursive return routes.",
        "One route multiplies and ORs before left/right shifting with four-byte shift-count constants; the other XORs, arithmetic-right-shifts, and masks.",
        "The summary preserves every real arithmetic, bitwise, and shift operation plus the exact matched recursive call site.",
        "The optimized summary and recursive-reference resolver agree on the base and final computed producers and their guards.",
        "Backward traversal reaches both complete transform chains and the base producer; forward traversal reaches the caller's consumer."};
    report::verify_function_report(
        service, "GuardedRecursiveBitVectorTransformChainsKeepOperationsAndProvenance",
        "A self-recursive function has a literal base return and two guarded recursive routes. Each route applies a full-width bit-vector transform chain to the exact child RAX result. The Global DFG summary must preserve the actual operation nodes and matched call provenance.",
        {{recursive_input, *recursive_graph, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t recursive_bitvector_transform_return(uint64_t value) {
    if (value == 0U) return UINT64_C(0x41);
    if (value == 1U) return ((int64_t)(recursive_bitvector_transform_return(value - 1U) ^ UINT64_C(0x55)) >> 1) & UINT64_C(0xff);
    return (((recursive_bitvector_transform_return(value - 1U) * 3U) | UINT64_C(0x10)) << 2U) >> 1U;
})c"},
         {caller_input, *caller_graph, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t caller(void) {
    return recursive_bitvector_transform_return(unknown_value);
})c"}},
        std::move(query_observations), false, {}, {}, {traversal_origin}, true, {}, std::nullopt, report_policy);
}

TEST(GlobalDfgLowPcodeReports, MutualRecursiveComputedReturnsKeepBothSymbolicExpressionRoutes) {
    constexpr std::uint64_t function_a_entry = 0x2f7100U;
    constexpr std::uint64_t function_b_entry = 0x2f7200U;
    constexpr std::uint64_t caller_entry = 0x2f7300U;
    constexpr std::uint64_t function_a_base = 0xa1U;
    constexpr std::uint64_t function_b_base = 0xb2U;
    constexpr std::uint64_t function_a_delta = 3U;
    constexpr std::uint64_t function_b_delta = 5U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto condition = storage("unique", 0x20U, 1U);
    const auto decremented = storage("unique", 0x28U, 8U);

    /// Builds one mutually recursive function with a grounded base and a two-operation child-return route.
    /// @param name Stable identity label for the Low P-code function.
    /// @param entry Function entry address in the test image.
    /// @param recursive_target Entry address of the other SCC member.
    /// @param delta Constant added to the recursive callee result.
    /// @param base_value Independent constant returned when the input reaches zero.
    /// @return The fixture, recursive call address, ordered transform instruction addresses, and base COPY address.
    const auto make_member = [&](std::string name, std::uint64_t entry, std::uint64_t recursive_target,
                                 std::uint64_t delta, std::uint64_t base_value) {
        LowPcodeFixture fixture{std::move(name), entry};
        fixture.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
        fixture.cbranch("base_case", condition);
        fixture.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
        fixture.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
        const auto call_address = fixture.call(recursive_target);
        const auto first_transform_address = fixture.emit(operation(
            PcodeOpcode::int_add, rax, {rax, storage("const", delta, 8U)}));
        const auto final_transform_address = fixture.emit(operation(
            PcodeOpcode::int_sub, rax, {rax, storage("const", 1U, 8U)}));
        fixture.return_from_function();
        fixture.label("base_case");
        const auto base_address = fixture.emit(
            operation(PcodeOpcode::copy, rax, {storage("const", base_value, 8U)}));
        fixture.return_from_function();
        return std::tuple{fixture.finish(), call_address, first_transform_address,
                          final_transform_address, base_address};
    };
    const auto member_a = make_member("computed_scc_A", function_a_entry, function_b_entry,
                                      function_a_delta, function_a_base);
    const auto member_b = make_member("computed_scc_B", function_b_entry, function_a_entry,
                                      function_b_delta, function_b_base);
    const auto& input_a = std::get<0>(member_a);
    const auto& input_b = std::get<0>(member_b);

    const auto caller_observed = storage("unique", 0x40U, 8U);
    LowPcodeFixture caller_fixture{"computed_scc_caller", caller_entry};
    const auto caller_call_address = caller_fixture.call(function_a_entry);
    const auto caller_observer_address = caller_fixture.emit(
        operation(PcodeOpcode::copy, caller_observed, {rax}));
    caller_fixture.return_from_function();
    const auto caller_input = caller_fixture.finish();

    GlobalDataFlowService service;
    const std::array inputs{input_a, input_b, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto graph_a = service.get_local_graph(input_a.function.key);
    const auto graph_b = service.get_local_graph(input_b.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(graph_a);
    ASSERT_TRUE(graph_b);
    ASSERT_TRUE(caller_graph);
    const auto* call_a_to_b = find_direct_call(**graph_a, function_b_entry);
    const auto* call_b_to_a = find_direct_call(**graph_b, function_a_entry);
    const auto* caller_call = find_direct_call(**caller_graph, function_a_entry);
    ASSERT_NE(call_a_to_b, nullptr);
    ASSERT_NE(call_b_to_a, nullptr);
    ASSERT_NE(caller_call, nullptr);
    const auto caller_call_operation = std::ranges::find_if((*caller_graph)->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == caller_call_address;
    });
    ASSERT_NE(caller_call_operation, (*caller_graph)->operations.end());
    EXPECT_EQ(caller_call->operation, caller_call_operation->id);

    /// Resolves the defining value for one exact machine instruction in a local graph revision.
    /// @param graph Immutable body that owns the instruction and its SSA projection.
    /// @param instruction_address Address recorded when the fixture emitted the operation.
    /// @return The operation-output value iterator, or the graph end when the expected definition is absent.
    const auto output_value_at = [&](const GlobalDfgLocalGraph& graph, std::uint64_t instruction_address) {
        const auto operation_row = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
            return candidate.instruction_address.offset == instruction_address;
        });
        if (operation_row == graph.operations.end())
            return graph.values.end();
        return std::ranges::find_if(graph.values, [&](const auto& value) {
            return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax &&
                   value.defining_operation == std::optional<GlobalDfgId>{operation_row->id};
        });
    };
    const auto a_intermediate = output_value_at(**graph_a, std::get<2>(member_a));
    const auto b_intermediate = output_value_at(**graph_b, std::get<2>(member_b));
    const auto a_computed = output_value_at(**graph_a, std::get<3>(member_a));
    const auto b_computed = output_value_at(**graph_b, std::get<3>(member_b));
    const auto a_base = output_value_at(**graph_a, std::get<4>(member_a));
    const auto b_base = output_value_at(**graph_b, std::get<4>(member_b));
    ASSERT_NE(a_intermediate, (*graph_a)->values.end());
    ASSERT_NE(b_intermediate, (*graph_b)->values.end());
    ASSERT_TRUE(a_intermediate->defining_operation);
    ASSERT_TRUE(b_intermediate->defining_operation);
    ASSERT_TRUE(a_computed->defining_operation);
    ASSERT_TRUE(b_computed->defining_operation);
    ASSERT_NE(a_computed, (*graph_a)->values.end());
    ASSERT_NE(b_computed, (*graph_b)->values.end());
    ASSERT_NE(a_base, (*graph_a)->values.end());
    ASSERT_NE(b_base, (*graph_b)->values.end());

    telemetry::SpanCaptureScope recursive_summary_spans;
    const auto a_result = service.resolve_call_output(
        call_a_to_b->id, GlobalDfgLocation{rax, false, {}});
    const auto b_result = service.resolve_call_output(
        call_b_to_a->id, GlobalDfgLocation{rax, false, {}});
    const auto caller_result = service.resolve_call_output(
        caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(a_result);
    ASSERT_TRUE(b_result);
    ASSERT_TRUE(caller_result);
    const auto captured_recursive_spans = recursive_summary_spans.snapshot_spans();

    /// Finds the first low-cardinality string attribute attached to a captured span.
    /// @param span Captured operation span whose outcome is being checked.
    /// @param key Stable attribute key emitted by the Global DFG solver.
    /// @return An owned string copy when the span carries the requested attribute, or an empty string otherwise.
    const auto string_attribute = [](const telemetry::CapturedSpanRecord& span, std::string_view key) {
        const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
        if (attribute == span.attributes.end() || !std::holds_alternative<std::string>(attribute->value))
            return std::string{};
        return std::get<std::string>(attribute->value);
    };
    const auto integer_attribute = [](const telemetry::CapturedSpanRecord& span, std::string_view key) {
        const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
        if (attribute == span.attributes.end() || !std::holds_alternative<std::int64_t>(attribute->value))
            return std::int64_t{};
        return std::get<std::int64_t>(attribute->value);
    };
    const auto computed_component_summary = std::ranges::find_if(
        captured_recursive_spans, [&](const auto& captured) {
            return captured.name == "global_dfg.solve_grounded_recursive_return_component" &&
                   string_attribute(captured, "recode.global_dfg.recursive_return.outcome") ==
                       "complete" &&
                   string_attribute(captured, "recode.global_dfg.recursive_return.summary_kind") ==
                       "symbolic_recursive_transform_equations";
        });
    std::string recursive_summary_diagnostics;
    for (const auto& captured : captured_recursive_spans) {
        if (captured.name != "global_dfg.solve_grounded_recursive_return_component")
            continue;
        recursive_summary_diagnostics += std::format(
            "span outcome={} reason={} kind={} transforms={} grounded={} iterations={}; ",
            string_attribute(captured, "recode.global_dfg.recursive_return.outcome"),
            string_attribute(captured, "recode.global_dfg.recursive_return.incomplete_reason"),
            string_attribute(captured, "recode.global_dfg.recursive_return.summary_kind"),
            integer_attribute(captured, "recode.global_dfg.recursive_return.symbolic_transform_count"),
            integer_attribute(captured, "recode.global_dfg.recursive_return.grounded_member_count"),
            integer_attribute(captured, "recode.global_dfg.recursive_return.fixed_point_iteration_count"));
    }
    ASSERT_NE(computed_component_summary, captured_recursive_spans.end())
        << "A bounded symbolic SCC summary should retain the real add operations while grounding both function "
           "equations from their independent base returns. Captured attempts: " << recursive_summary_diagnostics;
    EXPECT_EQ(integer_attribute(*computed_component_summary,
                                "recode.global_dfg.recursive_return.symbolic_transform_count"), 2);
    EXPECT_GT(integer_attribute(*computed_component_summary,
                                "recode.global_dfg.recursive_return.fixed_point_iteration_count"), 0);
    EXPECT_EQ(integer_attribute(*computed_component_summary,
                                "recode.global_dfg.recursive_return.grounded_member_count"), 2);

    /// Checks one resolver result for an exact local return producer owned by the expected graph revision.
    /// @param result Query result whose alternatives represent the requested call output.
    /// @param function Stable identity of the function owning the expression node.
    /// @param graph_revision Immutable local graph revision for that expression.
    /// @param value_id Operation-output ID returned by the local exit resolver.
    /// @return True when the result keeps this exact symbolic producer.
    const auto has_symbolic_output = [](const GlobalDfgResolutionResult& result, const FunctionKey& function,
                                        std::uint64_t graph_revision, GlobalDfgId value_id) {
        return std::ranges::any_of(result.alternatives, [&](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::operation_output &&
                   alternative.value.function == std::optional<FunctionKey>{function} &&
                   alternative.value.graph_version == graph_revision &&
                   alternative.value.value_id == std::optional<GlobalDfgId>{value_id};
        });
    };
    EXPECT_TRUE(has_symbolic_output(*a_result, input_b.function.key, (*graph_b)->graph_version, b_computed->id));
    EXPECT_TRUE(has_symbolic_output(*a_result, input_b.function.key, (*graph_b)->graph_version, b_base->id));
    EXPECT_TRUE(has_symbolic_output(*b_result, input_a.function.key, (*graph_a)->graph_version, a_computed->id));
    EXPECT_TRUE(has_symbolic_output(*b_result, input_a.function.key, (*graph_a)->graph_version, a_base->id));
    EXPECT_TRUE(has_symbolic_output(*caller_result, input_a.function.key, (*graph_a)->graph_version, a_computed->id));
    EXPECT_TRUE(has_symbolic_output(*caller_result, input_a.function.key, (*graph_a)->graph_version, a_base->id));
    /// Checks that every operation in a proved chain remains available as explicit provenance on its result.
    /// @param result Query result containing the chain's terminal expression output.
    /// @param graph Immutable function graph that owns the transform operation.
    /// @param operation_id Exact operation in the ordered Low P-code transform chain.
    /// @return True when the exact operation reference survives in at least one result alternative.
    const auto has_operation_provenance = [](const GlobalDfgResolutionResult& result,
                                             const GlobalDfgLocalGraph& graph, GlobalDfgId operation_id) {
        const GlobalDfgNodeRef operation_ref{graph.function, graph.graph_version, operation_id, true};
        return std::ranges::any_of(result.alternatives, [&](const auto& alternative) {
            return std::ranges::find(alternative.provenance, operation_ref) != alternative.provenance.end();
        });
    };
    EXPECT_TRUE(has_operation_provenance(*a_result, **graph_b, *b_intermediate->defining_operation));
    EXPECT_TRUE(has_operation_provenance(*a_result, **graph_b, *b_computed->defining_operation));
    EXPECT_TRUE(has_operation_provenance(*b_result, **graph_a, *a_intermediate->defining_operation));
    EXPECT_TRUE(has_operation_provenance(*b_result, **graph_a, *a_computed->defining_operation));
    EXPECT_TRUE(has_operation_provenance(*caller_result, **graph_a, *a_intermediate->defining_operation));
    EXPECT_TRUE(has_operation_provenance(*caller_result, **graph_a, *a_computed->defining_operation));
    /// Requires each result alternative to retain the precise call instruction that selected its callee.
    /// @param result Resolved alternatives whose matched call boundary is being checked.
    /// @param boundary Exact caller-owned boundary used for this resolver query.
    /// @param caller_graph Immutable graph revision that owns boundary.operation.
    /// @return True only when every alternative names the exact caller operation in its provenance.
    const auto has_exact_call_provenance = [](const GlobalDfgResolutionResult& result,
                                               const GlobalDfgCallBoundary& boundary,
                                               const GlobalDfgLocalGraph& caller_graph) {
        const GlobalDfgNodeRef call_ref{caller_graph.function, caller_graph.graph_version, boundary.operation, true};
        return std::ranges::all_of(result.alternatives, [&](const auto& alternative) {
            return std::ranges::find(alternative.provenance, call_ref) != alternative.provenance.end();
        });
    };
    EXPECT_TRUE(has_exact_call_provenance(*a_result, *call_a_to_b, **graph_a));
    EXPECT_TRUE(has_exact_call_provenance(*b_result, *call_b_to_a, **graph_b));
    EXPECT_TRUE(has_exact_call_provenance(*caller_result, *caller_call, **caller_graph));
    EXPECT_FALSE(std::ranges::any_of(caller_result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    })) << "The top-level function's local exit should expose the finite symbolic expression, not a guessed literal.";
    EXPECT_FALSE(std::ranges::any_of(caller_result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant && alternative.value.constant_value &&
               *alternative.value.constant_value != function_a_base;
    })) << "Computed recursive values remain operation outputs and must not be folded into guessed constants.";

    GlobalDfgQueryPolicy raw_policy;
    raw_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    raw_policy.maximum_call_depth = 24U;
    raw_policy.maximum_visited_states = 8192U;
    const auto raw_caller_result = service.resolve_call_output(
        caller_call->id, GlobalDfgLocation{rax, false, {}}, raw_policy);
    ASSERT_TRUE(raw_caller_result);
    EXPECT_EQ(raw_caller_result->has_unresolved_remainder, caller_result->has_unresolved_remainder);
    EXPECT_EQ(raw_caller_result->incomplete_reason, caller_result->incomplete_reason);
    EXPECT_TRUE(has_symbolic_output(*raw_caller_result, input_a.function.key, (*graph_a)->graph_version,
                                    a_computed->id))
        << "The raw recursive evaluator must retain the same symbolic computed producer as the optimized mode.";
    EXPECT_TRUE(has_symbolic_output(*raw_caller_result, input_a.function.key, (*graph_a)->graph_version,
                                    a_base->id));
    /// Compares semantic endpoint and context fields while intentionally ignoring route-specific provenance order.
    /// @param left Alternative returned by the iterative-summary query mode.
    /// @param right Alternative returned by the recursive-reference query mode.
    /// @return True when both modes agree on producer identity, guard, proof state, and caller contexts.
    const auto same_symbolic_alternative = [](const GlobalDfgResolutionAlternative& left,
                                               const GlobalDfgResolutionAlternative& right) {
        return left.value.kind == right.value.kind && left.value.function == right.value.function &&
               left.value.graph_version == right.value.graph_version && left.value.value_id == right.value.value_id &&
               left.value.storage == right.value.storage && left.value.constant_value == right.value.constant_value &&
               left.guard == right.guard && left.certainty == right.certainty &&
               left.call_context_guards == right.call_context_guards;
    };
    EXPECT_EQ(raw_caller_result->alternatives.size(), caller_result->alternatives.size());
    for (const auto& optimized_alternative : caller_result->alternatives) {
        EXPECT_TRUE(std::ranges::any_of(raw_caller_result->alternatives, [&](const auto& raw_alternative) {
            return same_symbolic_alternative(optimized_alternative, raw_alternative);
        })) << "Summary and raw modes must agree on every symbolic producer, guard, certainty, and call context.";
    }

    const auto caller_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == std::optional<GlobalDfgCallSiteId>{caller_call->id};
    });
    const auto caller_observer = std::ranges::find_if((*caller_graph)->operations, [&](const auto& candidate) {
        return candidate.instruction_address.offset == caller_observer_address;
    });
    ASSERT_NE(caller_effect, (*caller_graph)->values.end());
    ASSERT_NE(caller_observer, (*caller_graph)->operations.end());
    const GlobalDfgSliceOrigin caller_origin{caller_input.function.key, caller_effect->id, false,
                                             (*caller_graph)->graph_version};
    const auto backward = service.backward_slice(caller_origin);
    const auto forward = service.forward_slice(GlobalDfgSliceOrigin{
        input_a.function.key, a_computed->id, false, (*graph_a)->graph_version});
    const auto node_is_present = [](const GlobalDfgSliceResult& slice, const FunctionKey& function,
                                    std::uint64_t graph_revision, GlobalDfgId id, bool operation_node) {
        return std::ranges::any_of(slice.nodes, [&](const GlobalDfgNodeRef& node) {
            return node.function == function && node.graph_version == graph_revision && node.id == id &&
                   node.is_operation == operation_node;
        });
    };
    EXPECT_TRUE(node_is_present(backward, input_a.function.key, (*graph_a)->graph_version, a_computed->id, false));
    EXPECT_TRUE(node_is_present(backward, input_b.function.key, (*graph_b)->graph_version, b_computed->id, false));
    EXPECT_TRUE(node_is_present(forward, caller_input.function.key, (*caller_graph)->graph_version,
                                caller_observer->id, true));

    std::vector<std::string> query_observations{
        "A returns 0xa1 on its base branch; its recursive branch obtains B's symbolic RAX, adds 3, then subtracts 1.",
        "B returns 0xb2 on its base branch; its recursive branch obtains A's symbolic RAX, adds 5, then subtracts 1.",
        "Each call-output query retains both the independent base producer and exact computed operation-output identity/content revision for that function.",
        "The bounded SCC solver grounds both members from their independent literal-copy bases and retains each ordered INT_ADD -> INT_SUB chain as original operation outputs and provenance references.",
        "The recursive-reference mode agrees on every caller producer, guard, certainty, and call context; no mode invents numeric values for the recursive equations.",
        "Backward traversal from the caller's RAX call effect reaches both computed SCC members; forward traversal from A's computed result reaches the caller's RAX consumer.",
        "Arithmetic results remain symbolic operation outputs. The report must not substitute them with constants or exact-copy relations."};
    query_observations.push_back(std::format(
        "The symbolic component summary completed with {} grounded members and {} transform(s); caller resolution is {} with {} alternatives "
        "(raw reference: {} alternatives, {}), and the bounded backward slice visited {} states.",
        integer_attribute(*computed_component_summary,
                          "recode.global_dfg.recursive_return.grounded_member_count"),
        integer_attribute(*computed_component_summary,
                          "recode.global_dfg.recursive_return.symbolic_transform_count"),
        caller_result->has_unresolved_remainder ? "partial" : "complete", caller_result->alternatives.size(),
        raw_caller_result->alternatives.size(), raw_caller_result->has_unresolved_remainder ? "partial" : "complete",
        backward.visited_states));
    report::verify_function_report(
        service, "MutualRecursiveComputedReturnsKeepBothSymbolicExpressionRoutes",
        "Two functions call one another with a decreasing RCX argument. Each has a grounded constant base return and a recursive path that adds a different constant to the other function's RAX and then subtracts one. The query and traversal must preserve both operations in each finite symbolic expression chain without claiming a numeric fixed point.",
        {{caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t computed_scc_A(uint64_t value);
uint64_t computed_scc_caller(void) {
    return computed_scc_A(unknown_input);
})c"},
         {input_a, *graph_a, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
    R"c(uint64_t computed_scc_B(uint64_t value);
uint64_t computed_scc_A(uint64_t value) {
    if (value == 0U) return UINT64_C(0xa1);
    return (computed_scc_B(value - 1U) + 3U) - 1U;
})c"},
         {input_b, *graph_b, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t computed_scc_A(uint64_t value);
uint64_t computed_scc_B(uint64_t value) {
    if (value == 0U) return UINT64_C(0xb2);
    return (computed_scc_A(value - 1U) + 5U) - 1U;
})c"}},
        std::move(query_observations), false, {}, {}, {caller_origin}, true);
}

/// Verifies a recursive SCC may combine unchanged-return edges and computed edges without conflating activation guards.
TEST(GlobalDfgLowPcodeReports, MixedIdentityAndComputedRecursiveReturnsKeepInvocationContexts) {
    constexpr std::uint64_t function_a_entry = 0x2fa100U;
    constexpr std::uint64_t function_b_entry = 0x2fa200U;
    constexpr std::uint64_t caller_entry = 0x2fa300U;
    constexpr std::uint64_t function_a_base = 0xa5U;
    constexpr std::uint64_t function_b_base = 0xb6U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto condition_zero = storage("unique", 0x20U, 1U);
    const auto condition_one = storage("unique", 0x21U, 1U);
    const auto decremented = storage("unique", 0x28U, 8U);

    /// Builds member A with both an unchanged call-result route and a separate computed recursive route.
    /// @return The completed Low P-code graph and instruction addresses for its calls and exact producers.
    const auto make_function_a = [&] {
        LowPcodeFixture fixture{"mixed_recursive_A", function_a_entry};
        fixture.emit(operation(PcodeOpcode::int_equal, condition_zero, {rcx, storage("const", 0U, 8U)}));
        fixture.cbranch("base_case", condition_zero);
        fixture.emit(operation(PcodeOpcode::int_equal, condition_one, {rcx, storage("const", 1U, 8U)}));
        fixture.cbranch("identity_case", condition_one);
        fixture.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
        fixture.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
        const auto computed_call_address = fixture.call(function_b_entry);
        const auto computed_operation_address = fixture.emit(
            operation(PcodeOpcode::int_add, rax, {rax, storage("const", 5U, 8U)}));
        fixture.return_from_function();
        fixture.label("identity_case");
        fixture.emit(operation(PcodeOpcode::copy, rcx, {storage("const", 0U, 8U)}));
        const auto identity_call_address = fixture.call(function_b_entry);
        fixture.return_from_function();
        fixture.label("base_case");
        const auto base_operation_address = fixture.emit(
            operation(PcodeOpcode::copy, rax, {storage("const", function_a_base, 8U)}));
        fixture.return_from_function();
        return std::tuple{fixture.finish(), computed_call_address, identity_call_address,
                          computed_operation_address, base_operation_address};
    };

    /// Builds member B with one independent base and a computed edge back to A, closing the multi-function SCC.
    /// @return The completed Low P-code graph and instruction addresses for its call and exact producers.
    const auto make_function_b = [&] {
        LowPcodeFixture fixture{"mixed_recursive_B", function_b_entry};
        fixture.emit(operation(PcodeOpcode::int_equal, condition_zero, {rcx, storage("const", 0U, 8U)}));
        fixture.cbranch("base_case", condition_zero);
        fixture.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
        fixture.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
        const auto computed_call_address = fixture.call(function_a_entry);
        const auto computed_operation_address = fixture.emit(
            operation(PcodeOpcode::int_add, rax, {rax, storage("const", 11U, 8U)}));
        fixture.return_from_function();
        fixture.label("base_case");
        const auto base_operation_address = fixture.emit(
            operation(PcodeOpcode::copy, rax, {storage("const", function_b_base, 8U)}));
        fixture.return_from_function();
        return std::tuple{fixture.finish(), computed_call_address,
                          computed_operation_address, base_operation_address};
    };

    const auto member_a = make_function_a();
    const auto member_b = make_function_b();
    const auto& input_a = std::get<0>(member_a);
    const auto& input_b = std::get<0>(member_b);
    const auto caller_observed = storage("unique", 0x40U, 8U);
    LowPcodeFixture caller_fixture{"mixed_recursive_caller", caller_entry};
    caller_fixture.emit(operation(PcodeOpcode::copy, rcx, {storage("const", 2U, 8U)}));
    const auto caller_call_address = caller_fixture.call(function_a_entry);
    caller_fixture.emit(operation(PcodeOpcode::copy, caller_observed, {rax}));
    caller_fixture.return_from_function();
    const auto caller_input = caller_fixture.finish();

    GlobalDataFlowService service;
    const std::array inputs{caller_input, input_a, input_b};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto graph_a = service.get_local_graph(input_a.function.key);
    const auto graph_b = service.get_local_graph(input_b.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(graph_a);
    ASSERT_TRUE(graph_b);
    ASSERT_TRUE(caller_graph);

    /// Locates the boundary for an exact fixture call instruction when two callsites share one target.
    /// @param graph Immutable function body containing the call operation.
    /// @param instruction_address Address assigned by the Low P-code fixture to that call.
    /// @return Matching call boundary, or null when the instruction did not produce one.
    const auto boundary_at = [](const GlobalDfgLocalGraph& graph, std::uint64_t instruction_address)
        -> const GlobalDfgCallBoundary* {
        const auto operation_row = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
            return candidate.instruction_address.offset == instruction_address &&
                   (candidate.low_pcode.opcode == PcodeOpcode::call ||
                    candidate.low_pcode.opcode == PcodeOpcode::call_ind);
        });
        if (operation_row == graph.operations.end())
            return nullptr;
        const auto boundary = std::ranges::find(graph.call_boundaries, operation_row->id,
                                                &GlobalDfgCallBoundary::operation);
        return boundary == graph.call_boundaries.end() ? nullptr : &*boundary;
    };
    const auto* a_computed_call = boundary_at(**graph_a, std::get<1>(member_a));
    const auto* a_identity_call = boundary_at(**graph_a, std::get<2>(member_a));
    const auto* b_computed_call = boundary_at(**graph_b, std::get<1>(member_b));
    const auto* caller_call = boundary_at(**caller_graph, caller_call_address);
    ASSERT_NE(a_computed_call, nullptr);
    ASSERT_NE(a_identity_call, nullptr);
    ASSERT_NE(b_computed_call, nullptr);
    ASSERT_NE(caller_call, nullptr);

    /// Finds one graph-local RAX output for a known fixture operation address.
    /// @param graph Immutable graph containing the requested operation.
    /// @param instruction_address Address assigned by the fixture to the operation.
    /// @return Exact SSA value iterator, or the graph's end iterator when no output exists.
    const auto rax_output_at = [&](const GlobalDfgLocalGraph& graph, std::uint64_t instruction_address) {
        const auto operation_row = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
            return candidate.instruction_address.offset == instruction_address;
        });
        if (operation_row == graph.operations.end())
            return graph.values.end();
        return std::ranges::find_if(graph.values, [&](const auto& value) {
            return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax &&
                   value.defining_operation == std::optional<GlobalDfgId>{operation_row->id};
        });
    };
    const auto a_computed = rax_output_at(**graph_a, std::get<3>(member_a));
    const auto a_base = rax_output_at(**graph_a, std::get<4>(member_a));
    const auto b_computed = rax_output_at(**graph_b, std::get<2>(member_b));
    const auto b_base = rax_output_at(**graph_b, std::get<3>(member_b));
    ASSERT_NE(a_computed, (*graph_a)->values.end());
    ASSERT_NE(a_base, (*graph_a)->values.end());
    ASSERT_NE(b_computed, (*graph_b)->values.end());
    ASSERT_NE(b_base, (*graph_b)->values.end());
    const auto a_identity_guard = (*graph_a)->operation_guards.find(a_identity_call->operation);
    ASSERT_NE(a_identity_guard, (*graph_a)->operation_guards.end());
    ASSERT_TRUE(a_identity_guard->second.complete);

    telemetry::SpanCaptureScope summary_spans;
    const auto summarized = service.resolve_call_output(
        caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(summarized);
    EXPECT_FALSE(summarized->has_unresolved_remainder) << summarized->incomplete_reason;
    EXPECT_FALSE(std::ranges::any_of(summarized->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    })) << "A closed, grounded mixed SCC must replace only its proven internal cycle frontiers.";

    /// Checks that a query exposes one exact local SSA producer from its owning graph revision.
    /// @param result Completed recursive query result.
    /// @param graph Immutable function graph owning the producer.
    /// @param value_id Local SSA output identity.
    /// @return True when an alternative retains this exact symbolic producer.
    const auto has_producer = [](const GlobalDfgResolutionResult& result, const GlobalDfgLocalGraph& graph,
                                 GlobalDfgId value_id) {
        return std::ranges::any_of(result.alternatives, [&](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::operation_output &&
                   alternative.value.function == std::optional<FunctionKey>{graph.function} &&
                   alternative.value.graph_version == graph.graph_version &&
                   alternative.value.value_id == std::optional<GlobalDfgId>{value_id};
        });
    };
    EXPECT_TRUE(has_producer(*summarized, **graph_a, a_base->id));
    EXPECT_TRUE(has_producer(*summarized, **graph_a, a_computed->id));
    EXPECT_TRUE(has_producer(*summarized, **graph_b, b_base->id));
    EXPECT_TRUE(has_producer(*summarized, **graph_b, b_computed->id));

    const auto b_base_alternative = std::ranges::find_if(summarized->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{input_b.function.key} &&
               alternative.value.graph_version == (*graph_b)->graph_version &&
               alternative.value.value_id == std::optional<GlobalDfgId>{b_base->id};
    });
    ASSERT_NE(b_base_alternative, summarized->alternatives.end());
    EXPECT_TRUE(std::ranges::any_of(b_base_alternative->provenance, [&](const GlobalDfgNodeRef& reference) {
        return reference.function == input_a.function.key && reference.graph_version == (*graph_a)->graph_version &&
               reference.id == a_identity_call->operation && reference.is_operation;
    })) << "A's unchanged-return callsite must remain in the source producer's provenance.";
    EXPECT_TRUE(std::ranges::any_of(b_base_alternative->call_context_guards, [&](const auto& context) {
        return context.call_site == a_identity_call->id && context.expression == a_identity_guard->second.expression;
    })) << "The caller's branch predicate must remain attached to its own recursive activation.";
    EXPECT_EQ(b_base_alternative->certainty, GlobalDfgProofState::may);
    EXPECT_EQ(b_base_alternative->guard.find(a_identity_guard->second.expression), std::string::npos)
        << "The A-local branch must not be conjoined with B's local guard as if both RCX values were one activation.";

    const auto captured_spans = summary_spans.snapshot_spans();
    const auto mixed_summary = std::ranges::find_if(captured_spans, [](const auto& captured) {
        return captured.name == "global_dfg.solve_grounded_recursive_return_component" &&
               std::ranges::any_of(captured.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "recode.global_dfg.recursive_return.summary_kind" &&
                          std::get_if<std::string>(&attribute.value) &&
                          *std::get_if<std::string>(&attribute.value) ==
                              "symbolic_recursive_mixed_identity_transform_equations";
               });
    });
    ASSERT_NE(mixed_summary, captured_spans.end());
    /// Reads one integer attribute without exposing test-only OTel value storage details.
    /// @param span Captured solver span carrying the bounded component outcome.
    /// @param key Exact low-cardinality attribute key.
    /// @return The attribute value, or zero when the span omitted or mistyped it.
    const auto integer_attribute = [](const telemetry::CapturedSpanRecord& span, std::string_view key) {
        const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
        if (attribute == span.attributes.end())
            return std::int64_t{};
        const auto value = std::get_if<std::int64_t>(&attribute->value);
        return value ? *value : std::int64_t{};
    };
    EXPECT_EQ(integer_attribute(*mixed_summary,
        "recode.global_dfg.recursive_return.symbolic_identity_route_count"), 1);
    EXPECT_EQ(integer_attribute(*mixed_summary,
        "recode.global_dfg.recursive_return.symbolic_identity_route_state_count"), 2);
    EXPECT_EQ(integer_attribute(*mixed_summary,
        "recode.global_dfg.recursive_return.grounded_member_count"), 2);

    GlobalDfgQueryPolicy raw_policy;
    raw_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    const auto raw = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}}, raw_policy);
    ASSERT_TRUE(raw);
    for (const auto* expected : {&*a_base, &*a_computed, &*b_base, &*b_computed}) {
        const auto& owner = expected == &*a_base || expected == &*a_computed ? **graph_a : **graph_b;
        EXPECT_TRUE(has_producer(*raw, owner, expected->id))
            << "The recursive-reference resolver should expose each exact terminal producer even when it retains a "
               "cycle frontier.";
    }

    const auto caller_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == std::optional<GlobalDfgCallSiteId>{caller_call->id};
    });
    ASSERT_NE(caller_effect, (*caller_graph)->values.end());
    const GlobalDfgSliceOrigin caller_origin{caller_input.function.key, caller_effect->id, false,
                                             (*caller_graph)->graph_version};
    const auto query_observations = std::vector<std::string>{
        "A has a base return, an unchanged call-result route to B, and a separate computed B()+5 route; B has a base return and a computed A()+11 route.",
        "The identity-only subgraph is acyclic (A -> B), while computed routes close the A <-> B call-graph SCC.",
        "The iterative query retains A's base and computed producers plus B's base and computed producers reached through A's unchanged-return call.",
        "B's source-local guard stays on the producer; A's identity-call branch predicate is attached as a separate invocation context, not conjoined across activations.",
        "Every returned producer preserves exact operation/callsite provenance. Identity-transferred alternatives are MAY, and no arithmetic result is folded or labeled as a copy.",
        "The recursive-reference mode exposes the same four concrete producer identities, while it may retain a conservative cycle frontier."};
    report::verify_function_report(
        service, "MixedIdentityAndComputedRecursiveReturnsKeepInvocationContexts",
        "This grounded A <-> B Low P-code SCC mixes an unchanged recursive return edge with computed return edges. The report should show all exact terminal producer paths while keeping caller and callee guards in their own invocation contexts.",
        {{caller_input, *caller_graph, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t mixed_recursive_A(uint64_t n);
uint64_t mixed_recursive_caller(void) { return mixed_recursive_A(2); })c"},
         {input_a, *graph_a, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t mixed_recursive_B(uint64_t n);
uint64_t mixed_recursive_A(uint64_t n) {
    if (n == 0) return UINT64_C(0xa5);
    if (n == 1) return mixed_recursive_B(0);
    return mixed_recursive_B(n - 1) + 5;
})c"},
         {input_b, *graph_b, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t mixed_recursive_A(uint64_t n);
uint64_t mixed_recursive_B(uint64_t n) {
    if (n == 0) return UINT64_C(0xb6);
    return mixed_recursive_A(n - 1) + 11;
})c"}},
        query_observations, false, {}, {}, {caller_origin}, true);
}

/// Verifies grounded mixed returns remain useful when identity propagation itself closes a cycle.
TEST(GlobalDfgLowPcodeReports, MixedRecursiveIdentityCycleReturnKeepsGroundedProducersAndFrontier) {
    constexpr std::uint64_t function_a_entry = 0x2fc100U;
    constexpr std::uint64_t function_b_entry = 0x2fc200U;
    constexpr std::uint64_t caller_entry = 0x2fc300U;
    const auto rax = storage("register", 0U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto condition = storage("unique", 0x20U, 1U);
    const auto observed = storage("unique", 0x28U, 8U);
    const auto decremented = storage("unique", 0x30U, 8U);

    /// Builds A with a local base, an identity edge to B, and a computed edge to B.
    /// @return Function input and the exact call/producer addresses used by the assertions.
    const auto make_function_a = [&] {
        LowPcodeFixture fixture{"mixed_cycle_recursive_A", function_a_entry};
        fixture.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
        fixture.cbranch("base_return", condition);
        fixture.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 1U, 8U)}));
        fixture.cbranch("identity_return", condition);
        fixture.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
        fixture.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
        const auto computed_call = fixture.call(function_b_entry);
        const auto computed_output = fixture.emit(operation(PcodeOpcode::int_add, rax,
                                                             {rax, storage("const", 5U, 8U)}));
        fixture.return_from_function();
        fixture.label("base_return");
        const auto base_output = fixture.emit(operation(PcodeOpcode::copy, rax, {storage("const", 0xa5U, 8U)}));
        fixture.return_from_function();
        fixture.label("identity_return");
        fixture.emit(operation(PcodeOpcode::copy, rcx, {storage("const", 2U, 8U)}));
        const auto identity_call = fixture.call(function_b_entry);
        fixture.return_from_function();
        return std::tuple{fixture.finish(), computed_call, computed_output, base_output, identity_call};
    };

    /// Builds B with a local base, an identity edge to A, and a computed edge back to A.
    /// @return Function input and the exact call/producer addresses used by the assertions.
    const auto make_function_b = [&] {
        LowPcodeFixture fixture{"mixed_cycle_recursive_B", function_b_entry};
        fixture.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
        fixture.cbranch("base_return", condition);
        fixture.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 2U, 8U)}));
        fixture.cbranch("identity_return", condition);
        fixture.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
        fixture.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
        const auto computed_call = fixture.call(function_a_entry);
        const auto computed_output = fixture.emit(operation(PcodeOpcode::int_add, rax,
                                                             {rax, storage("const", 11U, 8U)}));
        fixture.return_from_function();
        fixture.label("base_return");
        const auto base_output = fixture.emit(operation(PcodeOpcode::copy, rax, {storage("const", 0xb6U, 8U)}));
        fixture.return_from_function();
        fixture.label("identity_return");
        fixture.emit(operation(PcodeOpcode::copy, rcx, {storage("const", 1U, 8U)}));
        const auto identity_call = fixture.call(function_a_entry);
        fixture.return_from_function();
        return std::tuple{fixture.finish(), computed_call, computed_output, base_output, identity_call};
    };

    const auto member_a = make_function_a();
    const auto member_b = make_function_b();
    const auto& input_a = std::get<0>(member_a);
    const auto& input_b = std::get<0>(member_b);
    LowPcodeFixture caller_fixture{"mixed_cycle_recursive_caller", caller_entry};
    caller_fixture.emit(operation(PcodeOpcode::copy, rcx, {storage("const", 1U, 8U)}));
    const auto caller_call_address = caller_fixture.call(function_a_entry);
    caller_fixture.emit(operation(PcodeOpcode::copy, observed, {rax}));
    caller_fixture.return_from_function();
    const auto caller_input = caller_fixture.finish();

    GlobalDataFlowService service;
    const std::array inputs{caller_input, input_a, input_b};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto graph_a = service.get_local_graph(input_a.function.key);
    const auto graph_b = service.get_local_graph(input_b.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(graph_a);
    ASSERT_TRUE(graph_b);
    ASSERT_TRUE(caller_graph);

    /// Locates the exact call boundary for one Low P-code fixture address.
    /// @param graph Immutable function graph owning the call operation.
    /// @param address Exact instruction address assigned by the fixture.
    /// @return Matching call boundary or null when no boundary was built.
    const auto boundary_at = [](const GlobalDfgLocalGraph& graph, std::uint64_t address)
        -> const GlobalDfgCallBoundary* {
        const auto operation_row = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
            return candidate.instruction_address.offset == address && candidate.low_pcode.opcode == PcodeOpcode::call;
        });
        if (operation_row == graph.operations.end())
            return nullptr;
        const auto boundary = std::ranges::find(graph.call_boundaries, operation_row->id,
                                                &GlobalDfgCallBoundary::operation);
        return boundary == graph.call_boundaries.end() ? nullptr : &*boundary;
    };
    const auto* caller_call = boundary_at(**caller_graph, caller_call_address);
    const auto* a_computed_call = boundary_at(**graph_a, std::get<1>(member_a));
    const auto* a_identity_call = boundary_at(**graph_a, std::get<4>(member_a));
    const auto* b_computed_call = boundary_at(**graph_b, std::get<1>(member_b));
    const auto* b_identity_call = boundary_at(**graph_b, std::get<4>(member_b));
    ASSERT_NE(caller_call, nullptr);
    ASSERT_NE(a_computed_call, nullptr);
    ASSERT_NE(a_identity_call, nullptr);
    ASSERT_NE(b_computed_call, nullptr);
    ASSERT_NE(b_identity_call, nullptr);

    /// Finds the output value defined by one exact fixture instruction.
    /// @param graph Immutable graph containing the output definition.
    /// @param address Defining Low P-code instruction address.
    /// @return Exact operation-output row, or the graph end iterator if absent.
    const auto output_at = [&](const GlobalDfgLocalGraph& graph, std::uint64_t address) {
        const auto operation_row = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
            return candidate.instruction_address.offset == address;
        });
        if (operation_row == graph.operations.end())
            return graph.values.end();
        return std::ranges::find_if(graph.values, [&](const auto& value) {
            return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax &&
                   value.defining_operation == std::optional<GlobalDfgId>{operation_row->id};
        });
    };
    const auto a_computed = output_at(**graph_a, std::get<2>(member_a));
    const auto a_base = output_at(**graph_a, std::get<3>(member_a));
    const auto b_computed = output_at(**graph_b, std::get<2>(member_b));
    const auto b_base = output_at(**graph_b, std::get<3>(member_b));
    ASSERT_NE(a_computed, (*graph_a)->values.end());
    ASSERT_NE(a_base, (*graph_a)->values.end());
    ASSERT_NE(b_computed, (*graph_b)->values.end());
    ASSERT_NE(b_base, (*graph_b)->values.end());

    const auto a_guard = (*graph_a)->operation_guards.find(a_identity_call->operation);
    const auto b_guard = (*graph_b)->operation_guards.find(b_identity_call->operation);
    ASSERT_NE(a_guard, (*graph_a)->operation_guards.end());
    ASSERT_NE(b_guard, (*graph_b)->operation_guards.end());
    ASSERT_TRUE(a_guard->second.complete);
    ASSERT_TRUE(b_guard->second.complete);
    EXPECT_NE(a_guard->second.expression, b_guard->second.expression);

    telemetry::SpanCaptureScope summary_spans;
    const auto summarized = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(summarized);
    EXPECT_TRUE(summarized->has_unresolved_remainder);
    EXPECT_EQ(summarized->incomplete_reason, "identity_route_cycle_context_widening_required");

    /// Checks that one exact local SSA output survives as a grounded producer.
    /// @param result Recursive summary result under test.
    /// @param graph Immutable graph revision that defines the expected value.
    /// @param value_id Exact graph-local SSA output identity.
    /// @return True when the result contains this exact function/revision/value identity.
    const auto has_producer = [](const GlobalDfgResolutionResult& result, const GlobalDfgLocalGraph& graph,
                                 GlobalDfgId value_id) {
        return std::ranges::any_of(result.alternatives, [&](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::operation_output &&
                   alternative.value.function == std::optional<FunctionKey>{graph.function} &&
                   alternative.value.graph_version == graph.graph_version &&
                   alternative.value.value_id == std::optional<GlobalDfgId>{value_id};
        });
    };
    EXPECT_TRUE(has_producer(*summarized, **graph_a, a_base->id));
    EXPECT_TRUE(has_producer(*summarized, **graph_a, a_computed->id));
    EXPECT_TRUE(has_producer(*summarized, **graph_b, b_base->id));
    EXPECT_TRUE(has_producer(*summarized, **graph_b, b_computed->id));

    const auto cycle_frontier = std::ranges::find_if(summarized->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown &&
               alternative.value.detail.find("identity recursive route revisits") != std::string::npos;
    });
    ASSERT_NE(cycle_frontier, summarized->alternatives.end());
    ASSERT_EQ(cycle_frontier->call_context_guards.size(), 3U);
    EXPECT_EQ(cycle_frontier->call_context_guards[0].call_site, b_identity_call->id);
    EXPECT_EQ(cycle_frontier->call_context_guards[1].call_site, a_identity_call->id);
    EXPECT_EQ(cycle_frontier->call_context_guards[2].call_site, caller_call->id);
    EXPECT_EQ(cycle_frontier->call_context_guards[0].expression, b_guard->second.expression);
    EXPECT_EQ(cycle_frontier->call_context_guards[1].expression, a_guard->second.expression);
    EXPECT_EQ(cycle_frontier->call_context_guards[2].expression, "true");
    EXPECT_TRUE(std::ranges::any_of(cycle_frontier->provenance, [&](const auto& reference) {
        return reference.function == input_a.function.key && reference.graph_version == (*graph_a)->graph_version &&
               reference.id == a_identity_call->operation;
    }));
    EXPECT_TRUE(std::ranges::any_of(cycle_frontier->provenance, [&](const auto& reference) {
        return reference.function == input_b.function.key && reference.graph_version == (*graph_b)->graph_version &&
               reference.id == b_identity_call->operation;
    }));

    const auto captured_spans = summary_spans.snapshot_spans();
    const auto partial_summary = std::ranges::find_if(captured_spans, [](const auto& captured) {
        return captured.name == "global_dfg.solve_grounded_recursive_return_component" &&
               std::ranges::any_of(captured.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "recode.global_dfg.recursive_return.outcome" &&
                          std::get_if<std::string>(&attribute.value) &&
                          *std::get_if<std::string>(&attribute.value) == "partial";
               });
    });
    ASSERT_NE(partial_summary, captured_spans.end());
    /// Reads a low-cardinality integer counter from a captured solver span.
    /// @param span Captured recursive-return solver span.
    /// @param key Exact counter attribute name.
    /// @return The counter value, or zero if it is missing or has another type.
    const auto integer_attribute = [](const telemetry::CapturedSpanRecord& span, std::string_view key) {
        const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
        if (attribute == span.attributes.end())
            return std::int64_t{};
        const auto value = std::get_if<std::int64_t>(&attribute->value);
        return value ? *value : std::int64_t{};
    };
    EXPECT_EQ(integer_attribute(*partial_summary,
        "recode.global_dfg.recursive_return.recursive_frontier_count"), 3);
    EXPECT_EQ(integer_attribute(*partial_summary,
        "recode.global_dfg.recursive_return.symbolic_identity_route_state_count"), 2);
    EXPECT_EQ(integer_attribute(*partial_summary,
        "recode.global_dfg.recursive_return.symbolic_identity_cycle_frontier_count"), 1);

    const auto caller_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == std::optional<GlobalDfgCallSiteId>{caller_call->id};
    });
    ASSERT_NE(caller_effect, (*caller_graph)->values.end());
    const GlobalDfgSliceOrigin caller_origin{caller_input.function.key, caller_effect->id, false,
                                             (*caller_graph)->graph_version};
    const std::vector<std::string> query_observations{
        "The caller seeds RCX=1. A and B each have an independent literal base, one unchanged call-result route to the other member, and one computed ADD route.",
        "The identity-only A <-> B subgraph is cyclic. The bounded solver emits the root's and B's exact base/computed producers along the simple A-to-B prefix.",
        "The B-to-A identity back-edge becomes one explicit Unknown frontier instead of recursively repeating call contexts or declaring the summary complete.",
        "The frontier retains both exact call nodes and their separate invocation predicates in inner-to-outer order; concrete producer guards stay activation-local.",
        "The report traversal is capped at three call frames to show the recursive frontier without expanding repeated activations; the direct resolver assertions above check the bounded summary result."};
    GlobalDfgQueryPolicy report_policy;
    report_policy.maximum_call_depth = 3U;
    report_policy.maximum_visited_states = 512U;
    report::verify_function_report(
        service, "MixedRecursiveIdentityCycleReturnKeepsGroundedProducersAndFrontier",
        "This grounded mixed A <-> B fixture has identity and computed recursive routes. Its identity-only subgraph also contains a cycle; the summary keeps finite known producers and discloses the loop as a partial frontier.",
        {{caller_input, *caller_graph, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t mixed_cycle_recursive_A(uint64_t n);
uint64_t mixed_cycle_recursive_caller(void) { return mixed_cycle_recursive_A(1); })c"},
         {input_a, *graph_a, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t mixed_cycle_recursive_B(uint64_t n);
uint64_t mixed_cycle_recursive_A(uint64_t n) {
    if (n == 0) return UINT64_C(0xa5);
    if (n == 1) { n = 2; return mixed_cycle_recursive_B(n); }
    return mixed_cycle_recursive_B(n - 1) + 5;
})c"},
         {input_b, *graph_b, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t mixed_cycle_recursive_A(uint64_t n);
uint64_t mixed_cycle_recursive_B(uint64_t n) {
    if (n == 0) return UINT64_C(0xb6);
    if (n == 2) { n = 1; return mixed_cycle_recursive_A(n); }
    return mixed_cycle_recursive_A(n - 1) + 11;
})c"}},
        query_observations, false, {}, {}, {caller_origin}, true, {}, std::nullopt, report_policy);
}

/// Verifies an SCC mixing unchanged and computed recursive routes cannot ground itself without any independent return.
TEST(GlobalDfgLowPcodeReports, MixedIdentityAndComputedRecursiveReturnsWithoutBaseRemainUngrounded) {
    constexpr std::uint64_t function_a_entry = 0x2fb100U;
    constexpr std::uint64_t function_b_entry = 0x2fb200U;
    constexpr std::uint64_t caller_entry = 0x2fb300U;
    const auto rax = storage("register", 0U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto condition = storage("unique", 0x20U, 1U);
    const auto observed = storage("unique", 0x28U, 8U);

    /// Builds A with one identity call route and one computed route, neither of which has a base return.
    /// @return The function graph and the exact identity/computed call addresses.
    const auto make_function_a = [&] {
        LowPcodeFixture fixture{"ungrounded_mixed_recursive_A", function_a_entry};
        fixture.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
        fixture.cbranch("identity_route", condition);
        const auto computed_call_address = fixture.call(function_b_entry);
        fixture.emit(operation(PcodeOpcode::int_add, rax, {rax, storage("const", 7U, 8U)}));
        fixture.return_from_function();
        fixture.label("identity_route");
        const auto identity_call_address = fixture.call(function_b_entry);
        fixture.return_from_function();
        return std::tuple{fixture.finish(), computed_call_address, identity_call_address};
    };

    /// Builds B with a computed recursive route back to A and no independent return.
    /// @return The complete Low P-code function fixture.
    const auto make_function_b = [&] {
        LowPcodeFixture fixture{"ungrounded_mixed_recursive_B", function_b_entry};
        fixture.call(function_a_entry);
        fixture.emit(operation(PcodeOpcode::int_add, rax, {rax, storage("const", 11U, 8U)}));
        fixture.return_from_function();
        return fixture.finish();
    };

    const auto member_a = make_function_a();
    const auto input_a = std::get<0>(member_a);
    const auto input_b = make_function_b();
    LowPcodeFixture caller_fixture{"ungrounded_mixed_recursive_caller", caller_entry};
    const auto caller_call_address = caller_fixture.call(function_a_entry);
    caller_fixture.emit(operation(PcodeOpcode::copy, observed, {rax}));
    caller_fixture.return_from_function();
    const auto caller_input = caller_fixture.finish();

    GlobalDataFlowService service;
    const std::array inputs{caller_input, input_a, input_b};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto graph_a = service.get_local_graph(input_a.function.key);
    const auto graph_b = service.get_local_graph(input_b.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(graph_a);
    ASSERT_TRUE(graph_b);
    ASSERT_TRUE(caller_graph);
    const auto caller_call_operation = std::ranges::find_if((*caller_graph)->operations,
        [&](const auto& operation_row) {
            return operation_row.instruction_address.offset == caller_call_address;
        });
    ASSERT_NE(caller_call_operation, (*caller_graph)->operations.end());
    const auto caller_call = std::ranges::find((*caller_graph)->call_boundaries, caller_call_operation->id,
                                               &GlobalDfgCallBoundary::operation);
    ASSERT_NE(caller_call, (*caller_graph)->call_boundaries.end());

    telemetry::SpanCaptureScope summary_spans;
    const auto result = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(result);
    EXPECT_TRUE(result->has_unresolved_remainder)
        << "An SCC with identity and computed equations but no independent producer must remain incomplete.";
    EXPECT_TRUE(std::ranges::any_of(result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    EXPECT_FALSE(std::ranges::any_of(result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant && alternative.value.constant_value;
    }));

    const auto captured_spans = summary_spans.snapshot_spans();
    const auto ungrounded_mixed_summary = std::ranges::find_if(captured_spans, [](const auto& captured) {
        bool mixed_kind{};
        bool ungrounded{};
        for (const auto& attribute : captured.attributes) {
            if (attribute.key == "recode.global_dfg.recursive_return.summary_kind")
                mixed_kind = std::get_if<std::string>(&attribute.value) &&
                    *std::get_if<std::string>(&attribute.value) ==
                        "symbolic_recursive_mixed_identity_transform_equations";
            if (attribute.key == "recode.global_dfg.recursive_return.outcome")
                ungrounded = std::get_if<std::string>(&attribute.value) &&
                    *std::get_if<std::string>(&attribute.value) == "ungrounded_component";
        }
        return captured.name == "global_dfg.solve_grounded_recursive_return_component" && mixed_kind && ungrounded;
    });
    ASSERT_NE(ungrounded_mixed_summary, captured_spans.end());
    /// Reads one integer attribute without assuming that every unsuccessful proof emits every counter.
    /// @param span Captured solver span carrying the ungrounded SCC result.
    /// @param key Exact low-cardinality attribute key.
    /// @return The attribute value, or zero when it is absent or has another type.
    const auto integer_attribute = [](const telemetry::CapturedSpanRecord& span, std::string_view key) {
        const auto attribute = std::ranges::find(span.attributes, key, &telemetry::Field::key);
        if (attribute == span.attributes.end())
            return std::int64_t{};
        const auto value = std::get_if<std::int64_t>(&attribute->value);
        return value ? *value : std::int64_t{};
    };
    EXPECT_EQ(integer_attribute(*ungrounded_mixed_summary,
        "recode.global_dfg.recursive_return.symbolic_identity_route_count"), 1);

    const auto caller_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == std::optional<GlobalDfgCallSiteId>{caller_call->id};
    });
    ASSERT_NE(caller_effect, (*caller_graph)->values.end());
    const GlobalDfgSliceOrigin caller_origin{caller_input.function.key, caller_effect->id, false,
                                             (*caller_graph)->graph_version};
    const std::vector<std::string> query_observations{
        "A has one identity and one computed return route to B; B returns A's result plus 11. There is no independent RETURN producer in either member.",
        "The component is structurally mixed, but neither an identity relay nor arithmetic can seed the least grounding fixed point.",
        "The caller receives a partial Unknown cycle frontier; the solver does not report a constant or complete transform result."};
    report::verify_function_report(
        service, "MixedIdentityAndComputedRecursiveReturnsWithoutBaseRemainUngrounded",
        "This negative A <-> B recursive SCC includes both an unchanged result route and computed arithmetic, but no independent return base. The bounded summary must stay ungrounded.",
        {{caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t ungrounded_mixed_recursive_A(uint64_t n);
uint64_t ungrounded_mixed_recursive_caller(void) { return ungrounded_mixed_recursive_A(unknown); })c"},
         {input_a, *graph_a, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t ungrounded_mixed_recursive_B(uint64_t n);
uint64_t ungrounded_mixed_recursive_A(uint64_t n) {
    if (n == 0) return ungrounded_mixed_recursive_B(n);
    return ungrounded_mixed_recursive_B(n) + 7;
})c"},
         {input_b, *graph_b, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t ungrounded_mixed_recursive_A(uint64_t n);
uint64_t ungrounded_mixed_recursive_B(uint64_t n) { return ungrounded_mixed_recursive_A(n) + 11; })c"}},
        query_observations, false, {}, {}, {caller_origin}, true);
}

/// Verifies computed recursive SCC equations without an independent base remain unresolved instead of self-grounding.
TEST(GlobalDfgLowPcodeReports, MutualRecursiveComputedReturnsWithoutBaseRemainUngrounded) {
    constexpr std::uint64_t function_a_entry = 0x2f8100U;
    constexpr std::uint64_t function_b_entry = 0x2f8200U;
    constexpr std::uint64_t caller_entry = 0x2f8300U;
    const auto rax = storage("register", 0U, 8U);
    const auto observed = storage("unique", 0x20U, 8U);

    /// Builds one member whose only modeled return depends on another member in the same recursive SCC.
    /// @param name Stable Low P-code function identity.
    /// @param entry Function entry address in the test image.
    /// @param recursive_target Entry address called before the computed return expression.
    /// @param delta Literal added to the recursive child result.
    /// @return Complete fixture input containing one call, one computed producer, and one RETURN.
    const auto make_member = [&](std::string name, std::uint64_t entry, std::uint64_t recursive_target,
                                 std::uint64_t delta) {
        LowPcodeFixture fixture{std::move(name), entry};
        fixture.call(recursive_target);
        fixture.emit(operation(PcodeOpcode::int_add, rax, {rax, storage("const", delta, 8U)}));
        fixture.return_from_function();
        return fixture.finish();
    };
    const auto input_a = make_member("ungrounded_computed_scc_A", function_a_entry, function_b_entry, 7U);
    const auto input_b = make_member("ungrounded_computed_scc_B", function_b_entry, function_a_entry, 11U);

    LowPcodeFixture caller_fixture{"ungrounded_computed_scc_caller", caller_entry};
    caller_fixture.call(function_a_entry);
    caller_fixture.emit(operation(PcodeOpcode::copy, observed, {rax}));
    caller_fixture.return_from_function();
    const auto caller_input = caller_fixture.finish();

    GlobalDataFlowService service;
    const std::array inputs{input_a, input_b, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto graph_a = service.get_local_graph(input_a.function.key);
    const auto graph_b = service.get_local_graph(input_b.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(graph_a);
    ASSERT_TRUE(graph_b);
    ASSERT_TRUE(caller_graph);
    const auto* caller_call = find_direct_call(**caller_graph, function_a_entry);
    ASSERT_NE(caller_call, nullptr);

    telemetry::SpanCaptureScope summary_spans;
    const auto result = service.resolve_call_output(caller_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(result);
    EXPECT_TRUE(result->has_unresolved_remainder)
        << "A return equation with no finite base producer must retain an unresolved cycle frontier.";
    EXPECT_TRUE(std::ranges::any_of(result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));
    EXPECT_FALSE(std::ranges::any_of(result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant && alternative.value.constant_value;
    })) << "Recursive arithmetic alone cannot manufacture a grounded constant return.";

    const auto captured_spans = summary_spans.snapshot_spans();
    const auto ungrounded_summary = std::ranges::find_if(captured_spans, [](const auto& captured) {
        return captured.name == "global_dfg.solve_grounded_recursive_return_component" &&
               std::ranges::any_of(captured.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "recode.global_dfg.recursive_return.outcome" &&
                          std::get_if<std::string>(&attribute.value) &&
                          *std::get_if<std::string>(&attribute.value) == "ungrounded_component";
               });
    });
    ASSERT_NE(ungrounded_summary, captured_spans.end());
    EXPECT_FALSE(std::ranges::any_of(captured_spans, [&](const auto& captured) {
        return captured.name == "global_dfg.solve_grounded_recursive_return_component" &&
               std::ranges::any_of(captured.attributes, [&captured](const telemetry::Field& attribute) {
                   return attribute.key == "recode.global_dfg.recursive_return.summary_kind" &&
                          std::get_if<std::string>(&attribute.value) &&
                          *std::get_if<std::string>(&attribute.value) ==
                              "symbolic_recursive_transform_equations" &&
                          std::ranges::any_of(captured.attributes, [&captured](const telemetry::Field& outcome) {
                              return outcome.key == "recode.global_dfg.recursive_return.outcome" &&
                                     std::get_if<std::string>(&outcome.value) &&
                                     *std::get_if<std::string>(&outcome.value) == "complete";
                          });
               });
    })) << "The solver must not publish a complete symbolic summary without a grounded base producer.";

    const auto caller_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == std::optional<GlobalDfgCallSiteId>{caller_call->id};
    });
    ASSERT_NE(caller_effect, (*caller_graph)->values.end());
    const GlobalDfgSliceOrigin caller_origin{caller_input.function.key, caller_effect->id, false,
                                             (*caller_graph)->graph_version};
    std::vector<std::string> query_observations{
        "A's only return is RAX = B() + 7; B's only return is RAX = A() + 11. Neither function has a base branch.",
        "The component proof reports an ungrounded SCC because no return remains reachable after deleting recursive call blocks.",
        "The call-output query stays partial and includes an Unknown cycle frontier; no constant is derived from the arithmetic-only cycle.",
        "The solver does not count a computed operation that depends on an ungrounded call effect as independent evidence."};
    report::verify_function_report(
        service, "MutualRecursiveComputedReturnsWithoutBaseRemainUngrounded",
        "Two functions return a computed expression over one another's recursive call result, but neither has an independent base return. This fixture checks that symbolic arithmetic does not let an SCC prove itself grounded.",
        {{caller_input, *caller_graph, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t ungrounded_computed_scc_A(void);
uint64_t ungrounded_computed_scc_caller(void) {
    return ungrounded_computed_scc_A();
})c"},
         {input_a, *graph_a, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t ungrounded_computed_scc_B(void);
uint64_t ungrounded_computed_scc_A(void) {
    return ungrounded_computed_scc_B() + 7U;
})c"},
         {input_b, *graph_b, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t ungrounded_computed_scc_A(void);
uint64_t ungrounded_computed_scc_B(void) {
    return ungrounded_computed_scc_A() + 11U;
})c"}},
        std::move(query_observations), false, {}, {}, {caller_origin}, true);
}

/// Verifies a closed singleton CALLIND relay is summarized and later target-set growth preserves every candidate.
/// The first query uses one exhaustive indirect target; the second adds another target and compares all return
/// alternatives with the recursive reference so relay acceleration cannot freeze a stale or incomplete target view.
TEST(GlobalDfgReturnRelaySummaries, IndirectReturnRelaySummaryTracksTargetOverlayChanges) {
    constexpr std::uint64_t leaf_entry = 0x24100U;
    constexpr std::uint64_t second_leaf_entry = 0x24180U;
    constexpr std::uint64_t relay_entry = 0x24200U;
    constexpr std::uint64_t caller_entry = 0x24300U;
    constexpr std::uint64_t returned_constant = 0x4d31U;
    constexpr std::uint64_t second_returned_constant = 0x9c72U;
    const auto rax = storage("register", 0U, 8U);
    const auto observed = storage("unique", 0x20U, 8U);
    AbiCallingConventionProfile return_profile;
    return_profile.id = "indirect-return-relay-v1";
    return_profile.compiler_spec_id = "fixture-abi";
    return_profile.return_register_slots.push_back(
        AbiRegisterSlot{0U, AbiValueClass::integer_or_pointer, rax});
    return_profile.stack_argument_alignment = 16U;

    LowPcodeFixture leaf_fixture{"indirect_return_leaf", leaf_entry};
    leaf_fixture.emit(operation(PcodeOpcode::copy, rax, {storage("const", returned_constant, 8U)}));
    leaf_fixture.return_from_function();
    auto leaf = leaf_fixture.finish();
    leaf.calling_convention_profile = return_profile;

    LowPcodeFixture second_leaf_fixture{"indirect_return_second_leaf", second_leaf_entry};
    second_leaf_fixture.emit(operation(PcodeOpcode::copy, rax, {storage("const", second_returned_constant, 8U)}));
    second_leaf_fixture.return_from_function();
    auto second_leaf = second_leaf_fixture.finish();
    second_leaf.calling_convention_profile = return_profile;

    LowPcodeFixture relay_fixture{"indirect_return_relay", relay_entry};
    relay_fixture.indirect_call(storage("const", leaf_entry, 8U));
    relay_fixture.return_from_function();
    auto relay = relay_fixture.finish();
    relay.calling_convention_profile = return_profile;

    LowPcodeFixture caller_fixture{"indirect_return_caller", caller_entry};
    caller_fixture.call(relay_entry);
    caller_fixture.emit(operation(PcodeOpcode::copy, observed, {rax}));
    caller_fixture.return_from_function();
    auto caller = caller_fixture.finish();
    caller.calling_convention_profile = return_profile;

    GlobalDataFlowService service;
    const auto leaf_graph = service.build_function(leaf);
    ASSERT_TRUE(leaf_graph);
    const auto second_leaf_graph = service.build_function(second_leaf);
    ASSERT_TRUE(second_leaf_graph);
    const auto relay_graph = service.build_function(relay);
    ASSERT_TRUE(relay_graph);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto indirect_call = std::ranges::find((*relay_graph)->call_boundaries, GlobalDfgCallKind::indirect,
                                                 &GlobalDfgCallBoundary::kind);
    ASSERT_NE(indirect_call, (*relay_graph)->call_boundaries.end());
    ASSERT_TRUE(service.update_call_targets(indirect_call->id, {leaf.function.key}, false));
    const auto* outer_call = find_direct_call(**caller_graph, relay_entry);
    ASSERT_NE(outer_call, nullptr);
    const auto outer_call_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == outer_call->id &&
               value.storage == rax;
    });
    ASSERT_NE(outer_call_effect, (*caller_graph)->values.end());
    const auto leaf_output = std::ranges::find_if((*leaf_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax;
    });
    ASSERT_NE(leaf_output, (*leaf_graph)->values.end());
    ASSERT_TRUE(leaf_output->defining_operation);
    const auto leaf_writer = std::ranges::find((*leaf_graph)->operations, *leaf_output->defining_operation,
                                               &GlobalDfgOperation::id);
    ASSERT_NE(leaf_writer, (*leaf_graph)->operations.end());
    ASSERT_EQ(leaf_writer->low_pcode.inputs.size(), 1U);
    EXPECT_EQ(leaf_writer->low_pcode.inputs.front().offset, returned_constant);
    telemetry::SpanCaptureScope span_capture;
    const auto accelerated = service.resolve_call_output(outer_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(accelerated);
    GlobalDfgQueryPolicy recursive_reference_policy;
    recursive_reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    const auto reference = service.resolve_call_output(
        outer_call->id, GlobalDfgLocation{rax, false, {}}, recursive_reference_policy);
    ASSERT_TRUE(reference);
    EXPECT_EQ(accelerated->target_snapshot_version, reference->target_snapshot_version);
    EXPECT_FALSE(accelerated->has_unresolved_remainder) << accelerated->incomplete_reason;
    EXPECT_EQ(accelerated->has_unresolved_remainder, reference->has_unresolved_remainder);
    EXPECT_EQ(accelerated->incomplete_reason, reference->incomplete_reason);
    ASSERT_EQ(accelerated->alternatives.size(), 1U);
    ASSERT_EQ(reference->alternatives.size(), accelerated->alternatives.size());
    const auto& returned = accelerated->alternatives.front();
    EXPECT_EQ(returned.value.kind, GlobalDfgValueKind::operation_output);
    EXPECT_EQ(returned.value.function, std::optional<FunctionKey>{leaf.function.key});
    EXPECT_EQ(returned.value.graph_version, (*leaf_graph)->graph_version);
    EXPECT_EQ(returned.value.value_id, leaf_output->id);
    EXPECT_EQ(returned.value.kind, reference->alternatives.front().value.kind);
    EXPECT_EQ(returned.value.function, reference->alternatives.front().value.function);
    EXPECT_EQ(returned.value.graph_version, reference->alternatives.front().value.graph_version);
    EXPECT_EQ(returned.value.value_id, reference->alternatives.front().value.value_id);
    EXPECT_EQ(returned.guard, reference->alternatives.front().guard);
    EXPECT_EQ(returned.certainty, reference->alternatives.front().certainty);
    EXPECT_EQ(returned.provenance, reference->alternatives.front().provenance);
    EXPECT_FALSE(returned.provenance.empty());
    const auto exact_target_summary = std::ranges::find_if(span_capture.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_return_relay_chain";
    });
    ASSERT_NE(exact_target_summary, span_capture.spans().end())
        << "A structurally exact CALLIND/RETURN relay with a closed target set should use the iterative summary.";
    EXPECT_EQ(exact_target_summary->outcome, "ok");
    EXPECT_TRUE(std::ranges::any_of(exact_target_summary->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.return_relay.frame_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) == 1;
    }));

    // The report captures the exhaustive singleton overlay used by this first, visibly accelerated query.
    report::verify_function_report(
        service, "IndirectReturnRelaySummaryTracksTargetOverlayChanges",
        "A direct caller invokes a CALL/RETURN relay whose child is a CALLIND. At this report's query snapshot, the "
        "analysis overlay lists one exhaustive target; a later test query expands it and checks both candidates.",
        {{caller, *caller_graph, {{"register:0x0:8", "RAX"}}, "uint64_t indirect_return_caller(void) {\n"
                                                               "    return indirect_return_relay();\n"
                                                               "}"},
         {relay, *relay_graph, {{"register:0x0:8", "RAX"}}, "uint64_t indirect_return_relay(void) {\n"
                                                               "    return indirect_target();\n"
                                                               "}"},
         {leaf, *leaf_graph, {{"register:0x0:8", "RAX"}}, "uint64_t indirect_return_leaf(void) {\n"
                                                              "    return 0x4d31;\n"
                                                              "}"}},
        {"The caller's RAX result reaches the concrete leaf through the transit CALLIND's one closed candidate.",
         "The return-relay span confirms that the exact CALL/RETURN body was summarized without dropping provenance."},
        false, {}, {},
        {GlobalDfgSliceOrigin{caller.function.key, outer_call_effect->id, false, (*caller_graph)->graph_version}});

    ASSERT_TRUE(service.update_call_targets(
        indirect_call->id, {leaf.function.key, second_leaf.function.key}, false));
    telemetry::SpanCaptureScope multiple_target_spans;
    const auto multiple_target_result = service.resolve_call_output(
        outer_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(multiple_target_result);
    const auto multiple_target_reference = service.resolve_call_output(
        outer_call->id, GlobalDfgLocation{rax, false, {}}, recursive_reference_policy);
    ASSERT_TRUE(multiple_target_reference);
    EXPECT_FALSE(multiple_target_result->has_unresolved_remainder) << multiple_target_result->incomplete_reason;
    EXPECT_EQ(multiple_target_result->has_unresolved_remainder, multiple_target_reference->has_unresolved_remainder);
    EXPECT_EQ(multiple_target_result->incomplete_reason, multiple_target_reference->incomplete_reason);
    EXPECT_EQ(multiple_target_result->target_snapshot_version, multiple_target_reference->target_snapshot_version);
    EXPECT_GT(multiple_target_result->target_snapshot_version, accelerated->target_snapshot_version);
    ASSERT_EQ(multiple_target_result->alternatives.size(), 2U);
    ASSERT_EQ(multiple_target_result->alternatives.size(), multiple_target_reference->alternatives.size());
    EXPECT_TRUE(std::ranges::any_of(multiple_target_result->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{leaf.function.key} &&
               alternative.value.graph_version == (*leaf_graph)->graph_version && alternative.value.value_id ==
                   leaf_output->id;
    }));
    const auto second_leaf_output = std::ranges::find_if((*second_leaf_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax;
    });
    ASSERT_NE(second_leaf_output, (*second_leaf_graph)->values.end());
    EXPECT_TRUE(std::ranges::any_of(multiple_target_result->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{second_leaf.function.key} &&
               alternative.value.graph_version == (*second_leaf_graph)->graph_version && alternative.value.value_id ==
                   second_leaf_output->id;
    })) << "A newly added indirect target must appear beside the pre-existing leaf return value.";
    for (std::size_t index = 0U; index < multiple_target_result->alternatives.size(); ++index) {
        const auto& actual = multiple_target_result->alternatives[index];
        const auto& expected = multiple_target_reference->alternatives[index];
        EXPECT_EQ(actual.value.kind, expected.value.kind);
        EXPECT_EQ(actual.value.function, expected.value.function);
        EXPECT_EQ(actual.value.graph_version, expected.value.graph_version);
        EXPECT_EQ(actual.value.value_id, expected.value.value_id);
        EXPECT_EQ(actual.value.storage, expected.value.storage);
        EXPECT_EQ(actual.value.constant_value, expected.value.constant_value);
        EXPECT_EQ(actual.value.detail, expected.value.detail);
        EXPECT_EQ(actual.value.memory_components, expected.value.memory_components);
        EXPECT_EQ(actual.value.memory_reaches_entry, expected.value.memory_reaches_entry);
        EXPECT_EQ(actual.guard, expected.guard);
        EXPECT_EQ(actual.certainty, expected.certainty);
        EXPECT_EQ(actual.provenance, expected.provenance);
    }
    EXPECT_TRUE(std::ranges::any_of(multiple_target_spans.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_return_relay_chain" && captured.outcome == "ok";
    })) << "The wrapper can be summarized while the inner CALLIND resolver preserves its full candidate set.";

    // The second machine report makes the expanded candidate fan-out and both return-value routes visible.
    report::verify_function_report(
        service, "IndirectReturnRelaySummaryTracksTwoTargetOverlayCandidates",
        "After the indirect-target overlay expands, the same transit CALLIND has two exhaustive candidate leaves. "
        "The bounded return query keeps both concrete RAX definitions and their separate call provenance.",
        {{caller, *caller_graph, {{"register:0x0:8", "RAX"}}, "uint64_t indirect_return_caller(void) {\n"
                                                               "    return indirect_return_relay();\n"
                                                               "}"},
         {relay, *relay_graph, {{"register:0x0:8", "RAX"}}, "uint64_t indirect_return_relay(void) {\n"
                                                               "    // Both implementations remain possible in this analysis snapshot.\n"
                                                               "    return indirect_target();\n"
                                                               "}"},
         {leaf, *leaf_graph, {{"register:0x0:8", "RAX"}}, "uint64_t indirect_return_leaf(void) {\n"
                                                              "    return 0x4d31;\n"
                                                              "}"},
         {second_leaf, *second_leaf_graph, {{"register:0x0:8", "RAX"}},
          "uint64_t indirect_return_second_leaf(void) {\n"
          "    return 0x9c72;\n"
          "}"}},
        {"The transit function's CALLIND has two separately listed exhaustive targets in the captured call graph.",
         "Backward traversal from the caller's RAX call effect retains both target-specific return-value routes."},
        false, {}, {},
        {GlobalDfgSliceOrigin{caller.function.key, outer_call_effect->id, false, (*caller_graph)->graph_version}});

    ASSERT_TRUE(service.update_call_targets(indirect_call->id, {leaf.function.key, second_leaf.function.key}, true));
    telemetry::SpanCaptureScope residual_target_spans;
    const auto residual_target_result = service.resolve_call_output(
        outer_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(residual_target_result);
    const auto residual_target_reference = service.resolve_call_output(
        outer_call->id, GlobalDfgLocation{rax, false, {}}, recursive_reference_policy);
    ASSERT_TRUE(residual_target_reference);
    EXPECT_TRUE(residual_target_result->has_unresolved_remainder) << residual_target_result->incomplete_reason;
    EXPECT_EQ(residual_target_result->has_unresolved_remainder, residual_target_reference->has_unresolved_remainder);
    EXPECT_EQ(residual_target_result->incomplete_reason, residual_target_reference->incomplete_reason);
    EXPECT_EQ(residual_target_result->target_snapshot_version, residual_target_reference->target_snapshot_version);
    EXPECT_GT(residual_target_result->target_snapshot_version, multiple_target_result->target_snapshot_version);
    const auto unresolved_target = std::ranges::find_if(residual_target_result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    });
    ASSERT_NE(unresolved_target, residual_target_result->alternatives.end())
        << "The open residual target must remain visible beside both known candidate values.";
    EXPECT_EQ(unresolved_target->value.storage, std::optional<StorageLocation>{rax});
    EXPECT_EQ(unresolved_target->guard, "unknown");
    EXPECT_FALSE(unresolved_target->provenance.empty())
        << "The summary must retain its proven caller-to-relay frame even for the residual Unknown.";
    const GlobalDfgNodeRef outer_relay_frame{caller.function.key, (*caller_graph)->graph_version,
                                             outer_call->operation, true};
    EXPECT_TRUE(std::ranges::find(unresolved_target->provenance, outer_relay_frame) !=
                unresolved_target->provenance.end());
    EXPECT_TRUE(std::ranges::any_of(residual_target_result->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{leaf.function.key} &&
               alternative.value.graph_version == (*leaf_graph)->graph_version && alternative.value.value_id ==
                   leaf_output->id;
    }));
    EXPECT_TRUE(std::ranges::any_of(residual_target_result->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{second_leaf.function.key} &&
               alternative.value.graph_version == (*second_leaf_graph)->graph_version &&
               alternative.value.value_id == second_leaf_output->id;
    }));
    ASSERT_EQ(residual_target_result->alternatives.size(), residual_target_reference->alternatives.size());
    for (std::size_t index = 0U; index < residual_target_result->alternatives.size(); ++index) {
        const auto& actual = residual_target_result->alternatives[index];
        const auto& expected = residual_target_reference->alternatives[index];
        EXPECT_EQ(actual.value.kind, expected.value.kind);
        EXPECT_EQ(actual.value.storage, expected.value.storage);
        EXPECT_EQ(actual.guard, expected.guard);
        EXPECT_EQ(actual.certainty, expected.certainty);
        if (actual.value.kind != GlobalDfgValueKind::unknown) {
            // Grounded candidate values must remain byte-for-byte equivalent to the recursive reference route.
            EXPECT_EQ(actual.value.function, expected.value.function);
            EXPECT_EQ(actual.value.graph_version, expected.value.graph_version);
            EXPECT_EQ(actual.value.value_id, expected.value.value_id);
            EXPECT_EQ(actual.value.constant_value, expected.value.constant_value);
            EXPECT_EQ(actual.value.detail, expected.value.detail);
            EXPECT_EQ(actual.value.memory_components, expected.value.memory_components);
            EXPECT_EQ(actual.value.memory_reaches_entry, expected.value.memory_reaches_entry);
            EXPECT_EQ(actual.provenance, expected.provenance);
        } else {
            // Unknown diagnostics and provenance may be richer after summary unwind; its existence and guard agree.
            EXPECT_EQ(expected.value.kind, GlobalDfgValueKind::unknown);
            EXPECT_FALSE(actual.provenance.empty());
        }
    }
    EXPECT_TRUE(std::ranges::any_of(residual_target_spans.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_return_relay_chain" && captured.outcome == "partial";
    })) << "An iterative wrapper summary must propagate the child's residual-target incompleteness.";

    // The unresolved route stops at the relay's CALLIND boundary; attaching it to a discovered leaf would falsely
    // claim that the concrete constant is where analysis ran out of information.
    const auto residual_slice = service.backward_slice(GlobalDfgSliceOrigin{
        caller.function.key, outer_call_effect->id, false, (*caller_graph)->graph_version});
    EXPECT_TRUE(residual_slice.incomplete);
    EXPECT_TRUE(std::ranges::any_of(residual_slice.frontiers, [&](const auto& frontier) {
        return frontier.node && frontier.node->function == relay.function.key &&
               frontier.node->graph_version == (*relay_graph)->graph_version && frontier.node->is_operation &&
               frontier.node->id == indirect_call->operation && frontier.reason == "residual_call_target";
    })) << "An open CALLIND remainder must identify its own operation as the traversal frontier.";
    EXPECT_EQ(std::ranges::count_if(residual_slice.frontiers, [&](const auto& frontier) {
                  return frontier.node && frontier.node->function == relay.function.key &&
                         frontier.node->is_operation && frontier.node->id == indirect_call->operation &&
                         frontier.reason == "residual_call_target";
              }),
              1U) << "One residual target set must produce one frontier independent of known sibling candidates.";
    EXPECT_FALSE(std::ranges::any_of(residual_slice.frontiers, [&](const auto& frontier) {
        return frontier.node && frontier.node->function == leaf.function.key &&
               frontier.node->id == leaf_output->id;
    })) << "A concrete leaf value must not be mislabeled as the stop point for a sibling unknown target.";

    // The final report makes the unresolved remainder visible beside both candidate return routes.
    report::verify_function_report(
        service, "IndirectReturnRelaySummaryRetainsResidualTargetFrontier",
        "The same transit CALLIND now has two listed leaves plus a residual unknown target. The return summary must "
        "keep the two grounded RAX values and the explicit unresolved remainder together.",
        {{caller, *caller_graph, {{"register:0x0:8", "RAX"}}, "uint64_t indirect_return_caller(void) {\n"
                                                               "    return indirect_return_relay();\n"
                                                               "}"},
         {relay, *relay_graph, {{"register:0x0:8", "RAX"}}, "uint64_t indirect_return_relay(void) {\n"
                                                               "    // Two known implementations remain, plus an unknown target.\n"
                                                               "    return indirect_target();\n"
                                                               "}"},
         {leaf, *leaf_graph, {{"register:0x0:8", "RAX"}}, "uint64_t indirect_return_leaf(void) {\n"
                                                              "    return 0x4d31;\n"
                                                              "}"},
         {second_leaf, *second_leaf_graph, {{"register:0x0:8", "RAX"}},
          "uint64_t indirect_return_second_leaf(void) {\n"
          "    return 0x9c72;\n"
          "}"}},
        {"The query result retains both concrete target returns and an Unknown alternative for residual targets.",
         "Backward traversal marks the residual unresolved frontier while preserving both known provenance routes."},
        false, {}, {},
        {GlobalDfgSliceOrigin{caller.function.key, outer_call_effect->id, false, (*caller_graph)->graph_version}});
}

/// Verifies an explicit exception edge prevents a CALL/RETURN body from entering the value-only relay accelerator.
/// A provider can model both normal completion and an exceptional transfer from the same call instruction, so the
/// general resolver must retain the CFG route and its uncertainty even when both paths reach one RETURN block.
TEST(GlobalDfgReturnRelaySummaries, ExceptionalEdgeDisqualifiesReturnRelaySummary) {
    constexpr std::uint64_t leaf_entry = 0x24400U;
    constexpr std::uint64_t relay_entry = 0x24500U;
    constexpr std::uint64_t caller_entry = 0x24600U;
    constexpr std::uint64_t returned_constant = 0x8e21U;
    const auto rax = storage("register", 0U, 8U);
    const auto observed = storage("unique", 0x20U, 8U);
    AbiCallingConventionProfile return_profile;
    return_profile.id = "exceptional-return-relay-v1";
    return_profile.compiler_spec_id = "fixture-abi";
    return_profile.return_register_slots.push_back(
        AbiRegisterSlot{0U, AbiValueClass::integer_or_pointer, rax});
    return_profile.stack_argument_alignment = 16U;

    LowPcodeFixture leaf_fixture{"exceptional_return_leaf", leaf_entry};
    leaf_fixture.emit(operation(PcodeOpcode::copy, rax, {storage("const", returned_constant, 8U)}));
    leaf_fixture.return_from_function();
    auto leaf = leaf_fixture.finish();
    leaf.calling_convention_profile = return_profile;

    LowPcodeFixture relay_fixture{"exceptional_return_relay", relay_entry};
    relay_fixture.call(leaf_entry);
    relay_fixture.return_from_function();
    auto relay = relay_fixture.finish();
    relay.calling_convention_profile = return_profile;
    relay.explicit_successors.push_back(GlobalDfgControlSuccessor{
        Address{AddressSpaceId{"ram"}, relay_entry}, Address{AddressSpaceId{"ram"}, relay_entry + 1U},
        GlobalDfgEdgePredicate::unknown, std::nullopt, "unknown(exceptional_completion)",
        GlobalDfgControlTransferKind::exceptional});

    LowPcodeFixture caller_fixture{"exceptional_return_caller", caller_entry};
    caller_fixture.call(relay_entry);
    caller_fixture.emit(operation(PcodeOpcode::copy, observed, {rax}));
    caller_fixture.return_from_function();
    auto caller = caller_fixture.finish();
    caller.calling_convention_profile = return_profile;

    GlobalDataFlowService service;
    const auto leaf_graph = service.build_function(leaf);
    ASSERT_TRUE(leaf_graph);
    const auto relay_graph = service.build_function(relay);
    ASSERT_TRUE(relay_graph);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    ASSERT_EQ((*relay_graph)->operations.size(), 2U);
    const auto exceptional_edge = std::ranges::find_if((*relay_graph)->cfg_edges, [](const auto& edge) {
        return edge.transfer_kind == GlobalDfgControlTransferKind::exceptional;
    });
    ASSERT_NE(exceptional_edge, (*relay_graph)->cfg_edges.end());
    const auto* outer_call = find_direct_call(**caller_graph, relay_entry);
    ASSERT_NE(outer_call, nullptr);
    const auto caller_call_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == outer_call->id &&
               value.storage == rax;
    });
    ASSERT_NE(caller_call_effect, (*caller_graph)->values.end());
    const auto leaf_output = std::ranges::find_if((*leaf_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax;
    });
    ASSERT_NE(leaf_output, (*leaf_graph)->values.end());

    telemetry::SpanCaptureScope span_capture;
    const auto result = service.resolve_call_output(outer_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(result);
    EXPECT_TRUE(result->has_unresolved_remainder) << result->incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(result->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{leaf.function.key} &&
               alternative.value.graph_version == (*leaf_graph)->graph_version &&
               alternative.value.value_id == leaf_output->id;
    })) << result->incomplete_reason;
    GlobalDfgQueryPolicy recursive_reference_policy;
    recursive_reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    const auto reference = service.resolve_call_output(
        outer_call->id, GlobalDfgLocation{rax, false, {}}, recursive_reference_policy);
    ASSERT_TRUE(reference);
    EXPECT_EQ(result->has_unresolved_remainder, reference->has_unresolved_remainder);
    EXPECT_EQ(result->incomplete_reason, reference->incomplete_reason);
    EXPECT_EQ(result->target_snapshot_version, reference->target_snapshot_version);
    ASSERT_EQ(result->alternatives.size(), reference->alternatives.size());
    for (std::size_t index = 0U; index < result->alternatives.size(); ++index) {
        const auto& actual = result->alternatives[index];
        const auto& expected = reference->alternatives[index];
        EXPECT_EQ(actual.value.kind, expected.value.kind);
        EXPECT_EQ(actual.value.function, expected.value.function);
        EXPECT_EQ(actual.value.graph_version, expected.value.graph_version);
        EXPECT_EQ(actual.value.value_id, expected.value.value_id);
        EXPECT_EQ(actual.guard, expected.guard);
        EXPECT_EQ(actual.certainty, expected.certainty);
        EXPECT_EQ(actual.provenance, expected.provenance);
    }
    EXPECT_FALSE(std::ranges::any_of(span_capture.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_return_relay_chain";
    })) << "An exceptional edge must keep the relay on the control-flow-aware general resolver.";

    report::verify_function_report(
        service, "ExceptionalEdgeDisqualifiesReturnRelaySummary",
        "A direct caller invokes a CALL/RETURN transit body whose CALL instruction has both normal and explicitly "
        "exceptional successors to the same continuation. The value resolver must retain the exception-aware graph.",
        {{caller, *caller_graph, {{"register:0x0:8", "RAX"}}, R"c(uint64_t exceptional_return_caller(void) {
    return exceptional_return_relay();
})c"},
         {relay, *relay_graph, {{"register:0x0:8", "RAX"}}, R"c(uint64_t exceptional_return_relay(void) {
    // The provider also models an unknown exceptional edge from the call to this continuation.
    return exceptional_return_leaf();
})c"},
         {leaf, *leaf_graph, {{"register:0x0:8", "RAX"}}, R"c(uint64_t exceptional_return_leaf(void) {
    return 0x8e21;
})c"}},
        {"The relay's local graph contains an explicit exceptional edge in addition to its ordinary return path.",
         "The known callee value remains visible while the fast-path summary is declined."},
        false, {}, {},
        {GlobalDfgSliceOrigin{caller.function.key, caller_call_effect->id, false,
                              (*caller_graph)->graph_version}});
}

/// Verifies two adjacent calls implicitly transfer the first callee's RAX return into the second callee's entry state.
/// The second callee increments that incoming value, returns it through RAX, and the caller observes the result.
TEST(GlobalDfgLowPcodeReports, SequentialCalleeCallsImplicitlyForwardRax) {
    constexpr std::uint64_t x_entry = 0x12300U;
    constexpr std::uint64_t y_entry = 0x12400U;
    constexpr std::uint64_t caller_entry = 0x12500U;
    constexpr std::uint64_t x_return_constant = 0x41U;
    const auto rax = storage("register", 0U, 8U);
    const auto caller_observation = storage("unique", 0x20U, 8U);

    // X's only effect on the tested value is its concrete return-register definition.
    LowPcodeFixture x{"constant_X", x_entry};
    const auto x_return_write_address = x.emit(operation(PcodeOpcode::copy, rax,
                                                         {storage("const", x_return_constant, 8U)}));
    x.return_from_function();
    auto function_x = x.finish();

    // Y reads the incoming architectural RAX directly and writes the incremented result back to the same register.
    LowPcodeFixture y{"increment_Y", y_entry};
    const auto y_increment_address = y.emit(operation(PcodeOpcode::int_add, rax,
                                                      {rax, storage("const", 1U, 8U)}));
    y.return_from_function();
    auto function_y = y.finish();

    // The two CALL instructions are adjacent: no local COPY or synthetic forwarding operation bridges them.
    LowPcodeFixture caller{"sequence_caller", caller_entry};
    const auto call_x_address = caller.call(x_entry);
    const auto call_y_address = caller.call(y_entry);
    const auto observation_address = caller.emit(operation(PcodeOpcode::copy, caller_observation, {rax}));
    caller.return_from_function();
    auto function_caller = caller.finish();

    GlobalDataFlowService service;
    // Install both callees before the caller so each direct target has an immutable graph for query-time resolution.
    const auto graph_x = service.build_function(function_x);
    ASSERT_TRUE(graph_x);
    const auto graph_y = service.build_function(function_y);
    ASSERT_TRUE(graph_y);
    const auto graph_caller = service.build_function(function_caller);
    ASSERT_TRUE(graph_caller);

    const auto call_x = std::ranges::find_if((*graph_caller)->call_boundaries, [&](const auto& boundary) {
        return boundary.direct_target == x_entry;
    });
    const auto call_y = std::ranges::find_if((*graph_caller)->call_boundaries, [&](const auto& boundary) {
        return boundary.direct_target == y_entry;
    });
    const auto x_write = std::ranges::find_if((*graph_x)->operations, [&](const auto& item) {
        return item.instruction_address.offset == x_return_write_address;
    });
    const auto y_add = std::ranges::find_if((*graph_y)->operations, [&](const auto& item) {
        return item.instruction_address.offset == y_increment_address;
    });
    const auto caller_call_x = std::ranges::find_if((*graph_caller)->operations, [&](const auto& item) {
        return item.instruction_address.offset == call_x_address;
    });
    const auto caller_call_y = std::ranges::find_if((*graph_caller)->operations, [&](const auto& item) {
        return item.instruction_address.offset == call_y_address;
    });
    const auto caller_observer = std::ranges::find_if((*graph_caller)->operations, [&](const auto& item) {
        return item.instruction_address.offset == observation_address;
    });
    ASSERT_NE(call_x, (*graph_caller)->call_boundaries.end());
    ASSERT_NE(call_y, (*graph_caller)->call_boundaries.end());
    ASSERT_NE(x_write, (*graph_x)->operations.end());
    ASSERT_NE(y_add, (*graph_y)->operations.end());
    ASSERT_NE(caller_call_x, (*graph_caller)->operations.end());
    ASSERT_NE(caller_call_y, (*graph_caller)->operations.end());
    ASSERT_NE(caller_observer, (*graph_caller)->operations.end());
    ASSERT_EQ(caller_call_x->low_pcode.opcode, PcodeOpcode::call);
    ASSERT_EQ(caller_call_y->low_pcode.opcode, PcodeOpcode::call);
    EXPECT_EQ(call_y_address, call_x_address + 1U);
    EXPECT_EQ(std::next(caller_call_x), caller_call_y)
        << "The caller must contain CALL X immediately followed by CALL Y, with no explicit RAX transfer operation.";

    const auto x_rax_result = std::ranges::find_if((*graph_x)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax &&
               value.defining_operation == x_write->id;
    });
    const auto y_rax_entry = std::ranges::find_if((*graph_y)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rax;
    });
    const auto y_rax_result = std::ranges::find_if((*graph_y)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax &&
               value.defining_operation == y_add->id;
    });
    const auto caller_y_effect = std::ranges::find_if((*graph_caller)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == call_y->id;
    });
    ASSERT_NE(x_rax_result, (*graph_x)->values.end());
    ASSERT_NE(y_rax_entry, (*graph_y)->values.end());
    ASSERT_NE(y_rax_result, (*graph_y)->values.end());
    ASSERT_NE(caller_y_effect, (*graph_caller)->values.end());
    ASSERT_EQ(x_write->low_pcode.inputs.size(), 1U);
    EXPECT_EQ(x_write->low_pcode.inputs.front(), storage("const", x_return_constant, 8U));
    ASSERT_EQ(y_add->inputs.size(), 2U);
    EXPECT_EQ(y_add->inputs.front(), y_rax_entry->id)
        << "Y's arithmetic must consume its actual local RAX entry read, not a fabricated constant or caller temporary.";
    EXPECT_FALSE(std::ranges::any_of((*graph_caller)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax && value.call_site == call_x->id;
    })) << "The sparse caller graph should not invent an explicit X result value when only the next call consumes it.";
    ASSERT_EQ(caller_observer->inputs.size(), 1U);
    EXPECT_EQ(caller_observer->inputs.front(), caller_y_effect->id)
        << "The caller's post-Y read must consume Y's call effect for the return register.";

    // The second call's demanded RAX entry must resolve through the first call's exit to X's exact SSA producer.
    const auto y_incoming_rax = service.resolve_call_input(call_y->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(y_incoming_rax);
    EXPECT_FALSE(y_incoming_rax->has_unresolved_remainder) << y_incoming_rax->incomplete_reason;
    ASSERT_EQ(y_incoming_rax->alternatives.size(), 1U);
    const auto& y_incoming_source = y_incoming_rax->alternatives.front().value;
    EXPECT_EQ(y_incoming_source.kind, GlobalDfgValueKind::operation_output);
    EXPECT_EQ(y_incoming_source.function, std::optional<FunctionKey>{function_x.function.key});
    EXPECT_EQ(y_incoming_source.graph_version, (*graph_x)->graph_version);
    EXPECT_EQ(y_incoming_source.value_id, std::optional<GlobalDfgId>{x_rax_result->id});
    EXPECT_EQ(y_incoming_source.storage, std::optional<StorageLocation>{rax});

    // Query each call boundary independently to verify the exact producer and the arithmetic result, respectively.
    const auto x_call_output = service.resolve_call_output(call_x->id, GlobalDfgLocation{rax, false, {}});
    const auto y_call_output = service.resolve_call_output(call_y->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(x_call_output);
    ASSERT_TRUE(y_call_output);
    EXPECT_FALSE(x_call_output->has_unresolved_remainder) << x_call_output->incomplete_reason;
    EXPECT_FALSE(y_call_output->has_unresolved_remainder) << y_call_output->incomplete_reason;
    ASSERT_EQ(x_call_output->alternatives.size(), 1U);
    ASSERT_EQ(y_call_output->alternatives.size(), 1U);
    EXPECT_EQ(x_call_output->alternatives.front().value.value_id, std::optional<GlobalDfgId>{x_rax_result->id});
    EXPECT_EQ(y_call_output->alternatives.front().value.function,
              std::optional<FunctionKey>{function_y.function.key});
    EXPECT_EQ(y_call_output->alternatives.front().value.value_id, std::optional<GlobalDfgId>{y_rax_result->id});
    EXPECT_EQ(y_add->low_pcode.opcode, PcodeOpcode::int_add);
    EXPECT_EQ(y_add->low_pcode.inputs[1], storage("const", 1U, 8U));

    const GlobalDfgNodeRef x_result_ref{function_x.function.key, (*graph_x)->graph_version,
                                        x_rax_result->id, false};
    const GlobalDfgNodeRef y_entry_ref{function_y.function.key, (*graph_y)->graph_version,
                                       y_rax_entry->id, false};
    const GlobalDfgNodeRef y_add_ref{function_y.function.key, (*graph_y)->graph_version, y_add->id, true};
    const GlobalDfgNodeRef y_result_ref{function_y.function.key, (*graph_y)->graph_version,
                                        y_rax_result->id, false};
    const GlobalDfgNodeRef caller_y_effect_ref{function_caller.function.key, (*graph_caller)->graph_version,
                                               caller_y_effect->id, false};
    const GlobalDfgNodeRef observer_ref{function_caller.function.key, (*graph_caller)->graph_version,
                                        caller_observer->id, true};

    // Starting at Y's implicit RAX entry makes the reverse graph expose X's constant and the forward graph expose
    // Y's increment, its returned call effect, and the caller's final read.
    const GlobalDfgSliceOrigin y_entry_origin{function_y.function.key, y_rax_entry->id, false,
                                              (*graph_y)->graph_version};
    const auto backward = service.backward_slice(y_entry_origin);
    const auto forward = service.forward_slice(y_entry_origin);
    EXPECT_FALSE(backward.incomplete) << backward.incomplete_reason;
    EXPECT_FALSE(forward.incomplete) << forward.incomplete_reason;
    EXPECT_TRUE(std::ranges::find(backward.nodes, x_result_ref) != backward.nodes.end())
        << "Backward traversal from Y's entry RAX must reach X's returned constant producer.";
    EXPECT_TRUE(std::ranges::find(forward.nodes, y_add_ref) != forward.nodes.end());
    EXPECT_TRUE(std::ranges::find(forward.nodes, y_result_ref) != forward.nodes.end());
    EXPECT_TRUE(std::ranges::find(forward.nodes, caller_y_effect_ref) != forward.nodes.end());
    EXPECT_TRUE(std::ranges::find(forward.nodes, observer_ref) != forward.nodes.end())
        << "Forward traversal must continue through Y's return boundary to the caller's post-call RAX read.";
    EXPECT_TRUE(std::ranges::any_of(backward.edges, [&](const auto& edge) {
        return edge.dependency == x_result_ref && edge.dependent == y_entry_ref &&
               edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    })) << "Query-time call-input resolution must bind X's output directly to Y's implicit entry value.";

    std::vector<GlobalDfgSliceOrigin> traversal_origins{y_entry_origin};
    std::vector<report::GlobalDfgCallInputReportObservation> call_input_observations{
        report::GlobalDfgCallInputReportObservation{
            call_y->id, "increment_Y", GlobalDfgLocation{rax, false, {}}, *y_incoming_rax, std::nullopt}};
    report::verify_function_report(
        service,
        "SequentialCalleeCallsImplicitlyForwardRax",
        "sequence_caller calls constant_X and then increment_Y with adjacent CALL instructions. constant_X returns 0x41 in RAX; increment_Y receives that value through its implicit RAX entry, adds one, returns 0x42 in RAX, and the caller reads the result.",
        {{function_x, *graph_x, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t constant_X(void) {
    // Return one concrete value through the architectural return register.
    return UINT64_C(0x41);
})c"},
         {function_y, *graph_y, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t increment_Y(void) {
    // This fixture's Low P-code reads the incoming RAX state directly and increments it in place.
    // The caller does not emit a register copy or argument setup between the two calls.
    return RAX + UINT64_C(1);
})c"},
         {function_caller, *graph_caller, {{"register:0x0:8", "RAX"}},
          R"c(uint64_t constant_X(void);
uint64_t increment_Y(void);

void sequence_caller(void) {
    // These calls are adjacent in Low P-code; X's return register is Y's implicit incoming machine state.
    constant_X();
    increment_Y();

    // Read the result returned by Y after it increments the inherited RAX value.
    volatile uint64_t observed = RAX;
    (void)observed;
})c"}},
        {"The caller's CALL X and CALL Y operations are adjacent; there is no explicit RAX COPY between them.",
         "resolve_call_input for Y's eight-byte RAX entry resolves to constant_X's exact RAX operation output and constant 0x41.",
         "constant_X returns 0x41 through RAX; increment_Y consumes that local entry, adds one, and returns its RAX operation output.",
         "The caller's post-Y observation consumes the CALL Y RAX call-effect value, while no sparse caller-side CALL X effect is fabricated.",
         "Traversal starts at increment_Y's RAX local entry: backward reaches the first callee's constant producer, and forward reaches Y's arithmetic return and the caller's RAX read."},
        false, {}, std::move(call_input_observations), std::move(traversal_origins));
}

/// Verifies two different return-register slices survive consecutive calls and a third empty callee.
/// X returns a float lane in XMM0_Da, Y returns an integer in EAX, and the caller converts and adds both after Z.
TEST(GlobalDfgLowPcodeReports, SequentialMixedReturnRegistersSurviveEmptyCallee) {
    constexpr std::uint64_t x_entry = 0x12600U;
    constexpr std::uint64_t y_entry = 0x12700U;
    constexpr std::uint64_t z_entry = 0x12800U;
    constexpr std::uint64_t caller_entry = 0x12900U;
    constexpr std::uint64_t x_float_two_bits = 0x40000000U;
    constexpr std::uint64_t y_integer_value = 3U;
    const auto xmm0_da = storage("register", 0x100U, 4U);
    const auto eax = storage("register", 0x00U, 4U);
    const auto eax_as_float = storage("unique", 0x20U, 4U);
    const auto sum = storage("unique", 0x28U, 4U);

    // X defines only the low four-byte XMM0 float lane, leaving unrelated vector lanes outside this contract.
    LowPcodeFixture x{"return_xmm_X", x_entry};
    const auto x_write_address =
        x.emit(operation(PcodeOpcode::copy, xmm0_da, {storage("const", x_float_two_bits, 4U)}));
    x.return_from_function();
    auto function_x = x.finish();

    // Y independently defines the 32-bit integer return slice; it does not touch X's XMM0_Da result.
    LowPcodeFixture y{"return_eax_Y", y_entry};
    const auto y_write_address =
        y.emit(operation(PcodeOpcode::copy, eax, {storage("const", y_integer_value, 4U)}));
    y.return_from_function();
    auto function_y = y.finish();

    // Z is a modeled empty body: its sole RETURN carries no output and performs no modeled register write.
    LowPcodeFixture z{"empty_Z", z_entry};
    z.return_from_function();
    auto function_z = z.finish();

    // Keep all three calls adjacent; the caller reads both ABI slices only after Z returns.
    LowPcodeFixture caller{"mixed_return_caller", caller_entry};
    const auto call_x_address = caller.call(x_entry);
    const auto call_y_address = caller.call(y_entry);
    const auto call_z_address = caller.call(z_entry);
    const auto convert_eax_address =
        caller.emit(operation(PcodeOpcode::float_int_to_float, eax_as_float, {eax}));
    const auto add_address = caller.emit(operation(PcodeOpcode::float_add, sum, {xmm0_da, eax_as_float}));
    caller.return_from_function();
    auto function_caller = caller.finish();

    GlobalDataFlowService service;
    // Register every known target before the caller so query-time preservation follows concrete graph revisions.
    const auto graph_x = service.build_function(function_x);
    ASSERT_TRUE(graph_x);
    const auto graph_y = service.build_function(function_y);
    ASSERT_TRUE(graph_y);
    const auto graph_z = service.build_function(function_z);
    ASSERT_TRUE(graph_z);
    const auto graph_caller = service.build_function(function_caller);
    ASSERT_TRUE(graph_caller);

    // Match calls by their explicit entry address so function-local ordinals cannot confuse adjacent call sites.
    const auto find_direct_call = [](const GlobalDfgLocalGraph& graph, std::uint64_t target) {
        return std::ranges::find_if(graph.call_boundaries, [&](const auto& boundary) {
            return boundary.direct_target == target;
        });
    };
    const auto call_x = find_direct_call(**graph_caller, x_entry);
    const auto call_y = find_direct_call(**graph_caller, y_entry);
    const auto call_z = find_direct_call(**graph_caller, z_entry);
    const auto x_write = std::ranges::find_if((*graph_x)->operations, [&](const auto& item) {
        return item.instruction_address.offset == x_write_address;
    });
    const auto y_write = std::ranges::find_if((*graph_y)->operations, [&](const auto& item) {
        return item.instruction_address.offset == y_write_address;
    });
    const auto caller_call_x = std::ranges::find_if((*graph_caller)->operations, [&](const auto& item) {
        return item.instruction_address.offset == call_x_address;
    });
    const auto caller_call_y = std::ranges::find_if((*graph_caller)->operations, [&](const auto& item) {
        return item.instruction_address.offset == call_y_address;
    });
    const auto caller_call_z = std::ranges::find_if((*graph_caller)->operations, [&](const auto& item) {
        return item.instruction_address.offset == call_z_address;
    });
    const auto caller_convert = std::ranges::find_if((*graph_caller)->operations, [&](const auto& item) {
        return item.instruction_address.offset == convert_eax_address;
    });
    const auto caller_add = std::ranges::find_if((*graph_caller)->operations, [&](const auto& item) {
        return item.instruction_address.offset == add_address;
    });
    ASSERT_NE(call_x, (*graph_caller)->call_boundaries.end());
    ASSERT_NE(call_y, (*graph_caller)->call_boundaries.end());
    ASSERT_NE(call_z, (*graph_caller)->call_boundaries.end());
    ASSERT_NE(x_write, (*graph_x)->operations.end());
    ASSERT_NE(y_write, (*graph_y)->operations.end());
    ASSERT_NE(caller_call_x, (*graph_caller)->operations.end());
    ASSERT_NE(caller_call_y, (*graph_caller)->operations.end());
    ASSERT_NE(caller_call_z, (*graph_caller)->operations.end());
    ASSERT_NE(caller_convert, (*graph_caller)->operations.end());
    ASSERT_NE(caller_add, (*graph_caller)->operations.end());
    ASSERT_EQ(caller_call_x->low_pcode.opcode, PcodeOpcode::call);
    ASSERT_EQ(caller_call_y->low_pcode.opcode, PcodeOpcode::call);
    ASSERT_EQ(caller_call_z->low_pcode.opcode, PcodeOpcode::call);
    EXPECT_EQ(call_y_address, call_x_address + 1U);
    EXPECT_EQ(call_z_address, call_y_address + 1U);
    EXPECT_EQ(std::next(caller_call_x), caller_call_y);
    EXPECT_EQ(std::next(caller_call_y), caller_call_z)
        << "No local COPY or other instruction may materialize either return register between the calls.";

    // Pin the exact producer values and the final Z effects so equal numeric IDs in different functions cannot alias.
    const auto x_xmm_result = std::ranges::find_if((*graph_x)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == xmm0_da &&
               value.defining_operation == x_write->id;
    });
    const auto y_eax_result = std::ranges::find_if((*graph_y)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == eax &&
               value.defining_operation == y_write->id;
    });
    const auto caller_eax_effect = std::ranges::find_if((*graph_caller)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == eax &&
               value.call_site == call_z->id;
    });
    const auto caller_xmm_effect = std::ranges::find_if((*graph_caller)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == xmm0_da &&
               value.call_site == call_z->id;
    });
    const auto converted_eax = std::ranges::find_if((*graph_caller)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == eax_as_float &&
               value.defining_operation == caller_convert->id;
    });
    const auto sum_value = std::ranges::find_if((*graph_caller)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == sum &&
               value.defining_operation == caller_add->id;
    });
    ASSERT_NE(x_xmm_result, (*graph_x)->values.end());
    ASSERT_NE(y_eax_result, (*graph_y)->values.end());
    ASSERT_NE(caller_eax_effect, (*graph_caller)->values.end());
    ASSERT_NE(caller_xmm_effect, (*graph_caller)->values.end());
    ASSERT_NE(converted_eax, (*graph_caller)->values.end());
    ASSERT_NE(sum_value, (*graph_caller)->values.end());
    ASSERT_EQ(x_write->low_pcode.inputs.size(), 1U);
    EXPECT_EQ(x_write->low_pcode.inputs.front(), storage("const", x_float_two_bits, 4U));
    ASSERT_EQ(y_write->low_pcode.inputs.size(), 1U);
    EXPECT_EQ(y_write->low_pcode.inputs.front(), storage("const", y_integer_value, 4U));
    ASSERT_EQ((*graph_z)->operations.size(), 1U);
    EXPECT_EQ((*graph_z)->operations.front().low_pcode.opcode, PcodeOpcode::return_op);
    EXPECT_FALSE(std::ranges::any_of((*graph_z)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output &&
               (value.storage == eax || value.storage == xmm0_da);
    })) << "The empty Z function has no register return definition of its own.";
    EXPECT_FALSE(std::ranges::any_of((*graph_caller)->values, [&](const auto& value) {
        return (value.kind == GlobalDfgValueKind::call_effect && value.storage == xmm0_da &&
                value.call_site == call_x->id) ||
               (value.kind == GlobalDfgValueKind::call_effect && value.storage == eax &&
                value.call_site == call_y->id);
    })) << "The sparse local graph must not invent intermediate caller-side return-register copies.";
    ASSERT_EQ(caller_convert->inputs.size(), 1U);
    EXPECT_EQ(caller_convert->inputs.front(), caller_eax_effect->id);
    ASSERT_EQ(caller_add->inputs.size(), 2U);
    EXPECT_EQ(caller_add->low_pcode.opcode, PcodeOpcode::float_add);
    EXPECT_EQ(caller_add->inputs[0], caller_xmm_effect->id);
    EXPECT_EQ(caller_add->inputs[1], converted_eax->id);

    // Query the concrete call outputs to prove Y preserves X's float lane and empty Z preserves both results.
    const auto x_call_xmm_output = service.resolve_call_output(call_x->id, GlobalDfgLocation{xmm0_da, false, {}});
    const auto y_call_eax_output = service.resolve_call_output(call_y->id, GlobalDfgLocation{eax, false, {}});
    const auto y_call_xmm_output = service.resolve_call_output(call_y->id, GlobalDfgLocation{xmm0_da, false, {}});
    const auto z_call_eax_output = service.resolve_call_output(call_z->id, GlobalDfgLocation{eax, false, {}});
    const auto z_call_xmm_output = service.resolve_call_output(call_z->id, GlobalDfgLocation{xmm0_da, false, {}});
    for (const auto* result : {&x_call_xmm_output, &y_call_eax_output, &y_call_xmm_output,
                               &z_call_eax_output, &z_call_xmm_output}) {
        ASSERT_TRUE(*result);
        EXPECT_FALSE((*result)->has_unresolved_remainder) << (*result)->incomplete_reason;
        ASSERT_EQ((*result)->alternatives.size(), 1U);
    }
    const auto& x_resolved_xmm = x_call_xmm_output->alternatives.front().value;
    const auto& y_resolved_eax = y_call_eax_output->alternatives.front().value;
    const auto& y_preserved_xmm = y_call_xmm_output->alternatives.front().value;
    const auto& z_preserved_eax = z_call_eax_output->alternatives.front().value;
    const auto& z_preserved_xmm = z_call_xmm_output->alternatives.front().value;
    EXPECT_EQ(x_resolved_xmm.function, std::optional<FunctionKey>{function_x.function.key});
    EXPECT_EQ(x_resolved_xmm.value_id, std::optional<GlobalDfgId>{x_xmm_result->id});
    EXPECT_EQ(y_resolved_eax.function, std::optional<FunctionKey>{function_y.function.key});
    EXPECT_EQ(y_resolved_eax.value_id, std::optional<GlobalDfgId>{y_eax_result->id});
    EXPECT_EQ(y_preserved_xmm.function, std::optional<FunctionKey>{function_x.function.key});
    EXPECT_EQ(y_preserved_xmm.value_id, std::optional<GlobalDfgId>{x_xmm_result->id});
    EXPECT_EQ(z_preserved_eax.function, std::optional<FunctionKey>{function_y.function.key});
    EXPECT_EQ(z_preserved_eax.value_id, std::optional<GlobalDfgId>{y_eax_result->id});
    EXPECT_EQ(z_preserved_xmm.function, std::optional<FunctionKey>{function_x.function.key});
    EXPECT_EQ(z_preserved_xmm.value_id, std::optional<GlobalDfgId>{x_xmm_result->id});

    const GlobalDfgNodeRef x_xmm_result_ref{function_x.function.key, (*graph_x)->graph_version,
                                            x_xmm_result->id, false};
    const GlobalDfgNodeRef y_eax_result_ref{function_y.function.key, (*graph_y)->graph_version,
                                            y_eax_result->id, false};
    const GlobalDfgNodeRef caller_eax_effect_ref{function_caller.function.key, (*graph_caller)->graph_version,
                                                 caller_eax_effect->id, false};
    const GlobalDfgNodeRef caller_xmm_effect_ref{function_caller.function.key, (*graph_caller)->graph_version,
                                                 caller_xmm_effect->id, false};
    const GlobalDfgNodeRef caller_call_z_ref{function_caller.function.key, (*graph_caller)->graph_version,
                                             caller_call_z->id, true};
    const GlobalDfgNodeRef caller_convert_ref{function_caller.function.key, (*graph_caller)->graph_version,
                                               caller_convert->id, true};
    const GlobalDfgNodeRef caller_add_ref{function_caller.function.key, (*graph_caller)->graph_version,
                                          caller_add->id, true};

    // Start one traversal at each post-Z call effect to show the independent return paths meeting at FLOAT_ADD.
    const GlobalDfgSliceOrigin eax_origin{function_caller.function.key, caller_eax_effect->id, false,
                                          (*graph_caller)->graph_version};
    const GlobalDfgSliceOrigin xmm_origin{function_caller.function.key, caller_xmm_effect->id, false,
                                          (*graph_caller)->graph_version};
    const auto eax_backward = service.backward_slice(eax_origin);
    const auto eax_forward = service.forward_slice(eax_origin);
    const auto xmm_backward = service.backward_slice(xmm_origin);
    const auto xmm_forward = service.forward_slice(xmm_origin);
    EXPECT_FALSE(eax_backward.incomplete) << eax_backward.incomplete_reason;
    EXPECT_FALSE(eax_forward.incomplete) << eax_forward.incomplete_reason;
    EXPECT_FALSE(xmm_backward.incomplete) << xmm_backward.incomplete_reason;
    EXPECT_FALSE(xmm_forward.incomplete) << xmm_forward.incomplete_reason;
    EXPECT_TRUE(std::ranges::find(eax_backward.nodes, y_eax_result_ref) != eax_backward.nodes.end())
        << "Backward traversal from the post-Z EAX effect must reach Y's concrete return value.";
    EXPECT_TRUE(std::ranges::find(xmm_backward.nodes, x_xmm_result_ref) != xmm_backward.nodes.end())
        << "Backward traversal from the post-Z XMM0_Da effect must pass through preserving Y and Z to X.";
    // Walk the returned graph in query direction so endpoint membership alone cannot hide a disconnected result.
    // @param slice Edges and nodes returned by the bounded Global DFG query.
    // @param start Function-qualified traversal origin.
    // @param goal Function-qualified endpoint that the query must reach.
    // @param forward True follows dependency-to-consumer edges; false follows them in reverse.
    // @return True only when the returned edge set connects start to goal in the requested direction.
    const auto traversal_reaches = [](const GlobalDfgSliceResult& slice, GlobalDfgNodeRef start,
                                      const GlobalDfgNodeRef& goal, bool forward) {
        std::vector<GlobalDfgNodeRef> pending{std::move(start)};
        std::vector<GlobalDfgNodeRef> visited;
        while (!pending.empty()) {
            auto current = std::move(pending.back());
            pending.pop_back();
            if (std::ranges::find(visited, current) != visited.end())
                continue;
            visited.push_back(current);
            for (const auto& edge : slice.edges) {
                // Forward consumers use semantic edge order; backward dependencies walk the same relation backward.
                if (forward && edge.dependency == current)
                    pending.push_back(edge.dependent);
                else if (!forward && edge.dependent == current)
                    pending.push_back(edge.dependency);
            }
        }
        return std::ranges::find(visited, goal) != visited.end();
    };
    EXPECT_TRUE(traversal_reaches(eax_backward, caller_eax_effect_ref, y_eax_result_ref, false))
        << "The post-Z EAX effect must be connected by traversal edges to Y's return definition.";
    EXPECT_TRUE(traversal_reaches(xmm_backward, caller_xmm_effect_ref, x_xmm_result_ref, false))
        << "The post-Z XMM0_Da effect must be connected by traversal edges through empty Z and preserving Y to X.";
    EXPECT_TRUE(traversal_reaches(eax_forward, caller_eax_effect_ref, caller_add_ref, true))
        << "Forward EAX flow must reach FLOAT_ADD through INT2FLOAT.";
    EXPECT_TRUE(traversal_reaches(xmm_forward, caller_xmm_effect_ref, caller_add_ref, true))
        << "Forward XMM0_Da flow must reach the same FLOAT_ADD directly.";
    EXPECT_TRUE(std::ranges::find(eax_forward.nodes, caller_convert_ref) != eax_forward.nodes.end());

    std::vector<GlobalDfgSliceOrigin> traversal_origins{eax_origin, xmm_origin};
    report::verify_function_report(
        service,
        "SequentialMixedReturnRegistersSurviveEmptyCallee",
        "Three adjacent calls return two independent machine-state values before caller consumption: return_xmm_X defines XMM0_Da as the IEEE-754 bits for 2.0f, return_eax_Y defines EAX as 3, and empty_Z has only RETURN. The caller then converts EAX to float and adds it to XMM0_Da. Query-time call resolution proves Y preserves X's lane and Z preserves both values.",
        {{function_x, *graph_x, {{"register:0x100:4", "XMM0_Da"}},
          R"c(float return_xmm_X(void) {
    // The four-byte XMM0_Da lane carries the scalar float return value 2.0f.
    return 2.0f;
})c"},
         {function_y, *graph_y, {{"register:0x0:4", "EAX"}},
          R"c(int32_t return_eax_Y(void) {
    // Return the integer value in the low 32-bit EAX slice.
    return 3U;
})c"},
         {function_z, *graph_z, {{"register:0x0:4", "EAX"}, {"register:0x100:4", "XMM0_Da"}},
          R"c(void empty_Z(void) {
    // Z has no body effect beyond returning; it defines neither EAX nor XMM0_Da.
    return;
})c"},
         {function_caller, *graph_caller,
          {{"register:0x0:4", "EAX"}, {"register:0x100:4", "XMM0_Da"},
           {"unique:0x20:4", "EAX converted to float"}, {"unique:0x28:4", "sum"}},
          R"c(float return_xmm_X(void);
int32_t return_eax_Y(void);
void empty_Z(void);
extern int32_t EAX;
extern float XMM0_Da;

void mixed_return_caller(void) {
    // These calls are adjacent in Low P-code; no caller-side register copy bridges them.
    return_xmm_X();
    return_eax_Y();
    empty_Z();

    // Read the post-Z EAX and XMM0_Da states, convert the integer, and combine both values.
    volatile float total = XMM0_Da + (float)EAX;
    (void)total;
})c"}},
        {"The caller performs CALL X, CALL Y, and CALL Z consecutively before the first register read.",
         "X returns the exact four-byte XMM0_Da COPY output containing 0x40000000, the binary32 encoding of 2.0f.",
         "Y returns the exact four-byte EAX COPY output containing integer 3 and does not write XMM0_Da.",
         "Z contains only RETURN. resolve_call_output for Z resolves EAX to Y's output and XMM0_Da through Y to X's output, with no unresolved remainder.",
         "The caller's INT2FLOAT consumes the post-Z EAX effect, and FLOAT_ADD consumes both the converted EAX and the post-Z XMM0_Da effect.",
         "The EAX traversal reaches Y and flows through conversion into FLOAT_ADD; the XMM0_Da traversal passes backward through the preserving callees to X and forward into the same FLOAT_ADD.",
         "Dashed interprocedural links retain the query's may proof state, while each queried return slice still has one complete resolved alternative."},
        false, {}, {}, std::move(traversal_origins));
}

/// Verifies one RCX parameter recurses through A -> B -> C -> A and the base case returns through RAX.
/// The test checks exact argument relays, an exact terminating return, bounded recursive uncertainty, and both
/// directions of a traversal rooted at A's decremented recursive argument.
TEST(GlobalDfgLowPcodeReports, ImplicitRecursionAcrossThreeFunctionsWithParameterAndReturn) {
    constexpr std::uint64_t a_entry = 0x13000U;
    constexpr std::uint64_t b_entry = 0x13100U;
    constexpr std::uint64_t c_entry = 0x13200U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto condition = storage("unique", 0x30U, 1U);
    const auto decremented = storage("unique", 0x38U, 8U);
    const auto returned_observation = storage("unique", 0x40U, 8U);

    // A owns the sole parameter test and decrement; the zero case returns a concrete base value in RAX.
    LowPcodeFixture a{"recursive_A", a_entry};
    a.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
    a.cbranch("base_case", condition);
    a.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
    a.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
    a.call(b_entry);
    a.emit(operation(PcodeOpcode::copy, returned_observation, {rax}));
    a.branch("exit");
    a.label("base_case");
    a.emit(operation(PcodeOpcode::copy, rax, {storage("const", 0x42U, 8U)}));
    a.label("exit");
    a.return_from_function();
    auto function_a = a.finish();

    // B forwards the sole ABI parameter and the child RAX return without materializing either locally.
    LowPcodeFixture b{"recursive_B", b_entry};
    b.call(c_entry);
    b.return_from_function();
    auto function_b = b.finish();

    // C closes the interprocedural cycle by forwarding RCX into A and returning A's RAX state.
    LowPcodeFixture c{"recursive_C", c_entry};
    c.call(a_entry);
    c.return_from_function();
    auto function_c = c.finish();

    GlobalDataFlowService service;
    // Installing the complete cycle before querying lets each direct target resolve against a concrete graph.
    const auto graph_c = service.build_function(function_c);
    ASSERT_TRUE(graph_c);
    const auto graph_b = service.build_function(function_b);
    ASSERT_TRUE(graph_b);
    const auto graph_a = service.build_function(function_a);
    ASSERT_TRUE(graph_a);

    // Match by the decoded direct target so assertions do not depend on instruction ordering or operation IDs.
    const auto find_direct_call = [](const GlobalDfgLocalGraph& graph, std::uint64_t target) {
        return std::ranges::find_if(graph.call_boundaries, [&](const auto& call) {
            return call.direct_target == target;
        });
    };
    const auto call_a_b = find_direct_call(**graph_a, b_entry);
    const auto call_b_c = find_direct_call(**graph_b, c_entry);
    const auto call_c_a = find_direct_call(**graph_c, a_entry);
    ASSERT_NE(call_a_b, (*graph_a)->call_boundaries.end());
    ASSERT_NE(call_b_c, (*graph_b)->call_boundaries.end());
    ASSERT_NE(call_c_a, (*graph_c)->call_boundaries.end());

    // Pin the data identities used below so the checks distinguish the recursive argument from nearby SSA values.
    const auto a_parameter = std::ranges::find_if((*graph_a)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rcx;
    });
    const auto a_recursive_parameter = std::ranges::find_if((*graph_a)->values, [&](const auto& value) {
        // Only an operation-defined full-width RCX copy is the decremented value passed into B.
        if (value.kind != GlobalDfgValueKind::operation_output || value.storage != rcx || !value.defining_operation)
            return false;
        const auto definition = std::ranges::find((*graph_a)->operations, *value.defining_operation,
                                                  &GlobalDfgOperation::id);
        return definition != (*graph_a)->operations.end() &&
               definition->low_pcode.opcode == PcodeOpcode::copy;
    });
    const auto a_base_return = std::ranges::find_if((*graph_a)->values, [&](const auto& value) {
        // Identify the explicit zero-case constant so another RAX definition cannot satisfy the return assertion.
        if (value.kind != GlobalDfgValueKind::operation_output || value.storage != rax || !value.defining_operation)
            return false;
        const auto definition = std::ranges::find((*graph_a)->operations, *value.defining_operation,
                                                  &GlobalDfgOperation::id);
        return definition != (*graph_a)->operations.end() &&
               definition->low_pcode.opcode == PcodeOpcode::copy &&
               !definition->low_pcode.inputs.empty() &&
               definition->low_pcode.inputs.front().space.name() == "const" &&
               definition->low_pcode.inputs.front().offset == 0x42U;
    });
    const auto a_recursive_return_effect = std::ranges::find_if((*graph_a)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == call_a_b->id;
    });
    const auto a_return_observed_value = std::ranges::find_if((*graph_a)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == returned_observation;
    });
    ASSERT_NE(a_parameter, (*graph_a)->values.end());
    ASSERT_NE(a_recursive_parameter, (*graph_a)->values.end());
    ASSERT_NE(a_base_return, (*graph_a)->values.end());
    ASSERT_NE(a_recursive_return_effect, (*graph_a)->values.end());
    ASSERT_NE(a_return_observed_value, (*graph_a)->values.end());
    ASSERT_TRUE(a_return_observed_value->defining_operation);
    const auto a_return_observer = std::ranges::find((*graph_a)->operations,
                                                     *a_return_observed_value->defining_operation,
                                                     &GlobalDfgOperation::id);
    ASSERT_NE(a_return_observer, (*graph_a)->operations.end());
    ASSERT_EQ(a_return_observer->inputs.size(), 1U);
    EXPECT_EQ(a_return_observer->inputs.front(), a_recursive_return_effect->id)
        << "A's local observation must consume the RAX call effect returned through the recursive call chain.";
    ASSERT_TRUE(a_recursive_parameter->defining_operation);
    const auto a_rcx_copy = std::ranges::find((*graph_a)->operations,
                                              *a_recursive_parameter->defining_operation,
                                              &GlobalDfgOperation::id);
    ASSERT_NE(a_rcx_copy, (*graph_a)->operations.end());
    ASSERT_EQ(a_rcx_copy->low_pcode.inputs.size(), 1U);
    EXPECT_EQ(a_rcx_copy->low_pcode.inputs.front(), decremented)
        << "The sole RCX value entering B must be the result of A's one-step decrement.";

    // A changes only the one eight-byte RCX parameter before the recursive edge; B and C remain transit-only.
    const auto a_input = service.resolve_call_input(call_a_b->id, GlobalDfgLocation{rcx, false, {}});
    const auto b_input = service.resolve_call_input(call_b_c->id, GlobalDfgLocation{rcx, false, {}});
    const auto c_input = service.resolve_call_input(call_c_a->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(a_input);
    ASSERT_TRUE(b_input);
    ASSERT_TRUE(c_input);
    ASSERT_EQ(a_input->alternatives.size(), 1U);
    EXPECT_FALSE(a_input->has_unresolved_remainder) << a_input->incomplete_reason;
    EXPECT_EQ(a_input->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    EXPECT_EQ(a_input->alternatives.front().value.value_id, a_recursive_parameter->id);
    for (const auto* relayed_input : {&*b_input, &*c_input}) {
        ASSERT_EQ(relayed_input->alternatives.size(), 1U);
        EXPECT_FALSE(relayed_input->has_unresolved_remainder) << relayed_input->incomplete_reason;
        EXPECT_EQ(relayed_input->alternatives.front().value.kind, GlobalDfgValueKind::local_entry);
        EXPECT_FALSE(relayed_input->alternatives.front().value.value_id);
    }
    EXPECT_EQ(b_input->alternatives.front().value.function,
              std::optional<FunctionKey>{function_b.function.key});
    EXPECT_EQ(c_input->alternatives.front().value.function,
              std::optional<FunctionKey>{function_c.function.key});
    EXPECT_EQ((*graph_b)->operations.size(), 2U)
        << "B must remain a transit-only CALL/RETURN body without a synthetic RAX or RCX copy.";
    EXPECT_EQ((*graph_c)->operations.size(), 2U)
        << "C must remain a transit-only CALL/RETURN body to close the recursive boundary.";
    for (const auto* graph : {graph_b->get(), graph_c->get()}) {
        EXPECT_FALSE(std::ranges::any_of(graph->values, [&](const auto& value) {
            return value.storage == rax &&
                   (value.kind == GlobalDfgValueKind::operation_output ||
                    value.kind == GlobalDfgValueKind::call_effect);
        })) << "Transit functions return their child's RAX state without a local register definition.";
    }

    // A's recursive RAX query must retain the exact zero-case result while widening only the re-entered cycle.
    telemetry::SpanCaptureScope return_summary_spans;
    const auto recursive_return = service.resolve_call_output(call_a_b->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(recursive_return);
    EXPECT_TRUE(recursive_return->has_unresolved_remainder)
        << "The resolver must report a bounded cycle instead of claiming to compute arbitrary recursion depths.";
    EXPECT_FALSE(recursive_return->incomplete_reason.empty());
    const auto base_return_alternative = std::ranges::find_if(
        recursive_return->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function == std::optional<FunctionKey>{function_a.function.key} &&
               alternative.value.graph_version == (*graph_a)->graph_version &&
               alternative.value.value_id == a_base_return->id;
    });
    ASSERT_NE(base_return_alternative, recursive_return->alternatives.end())
        << "The terminating RCX == 0 path must remain an exact RAX alternative beside recursive Unknown.";
    const bool return_guard_has_zero_test =
        base_return_alternative->guard.find("register:8:8 == 0x0:8") != std::string::npos ||
        base_return_alternative->guard.find("register:8:8 == const:0:8") != std::string::npos;
    EXPECT_TRUE(return_guard_has_zero_test)
        << "The concrete base result must carry the actual equality edge from the recursive callee: "
        << base_return_alternative->guard;
    EXPECT_EQ(base_return_alternative->guard.find("register:8:8 !="), std::string::npos)
        << "A recursive nonzero caller path cannot be conjoined with the same activation's zero return edge: "
        << base_return_alternative->guard;
    EXPECT_TRUE(std::ranges::any_of(base_return_alternative->call_context_guards, [&](const auto& context) {
        return context.call_site == call_a_b->id && context.expression.find("register:8:8 !=") != std::string::npos;
    })) << "The outer nonzero caller predicate remains available in its separate typed invocation context.";
    EXPECT_TRUE(std::ranges::any_of(recursive_return->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    })) << "The recursive arm must not be mistaken for the terminating base case.";

    // Compare the summarized transit prefix with the raw recursive resolver for semantic alternatives; the summary's
    // complete ordered call route is checked separately because recursive-reference cycle unwinding omits that route.
    GlobalDfgQueryPolicy recursive_reference_policy;
    recursive_reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    const auto recursive_reference_return = service.resolve_call_output(
        call_a_b->id, GlobalDfgLocation{rax, false, {}}, recursive_reference_policy);
    ASSERT_TRUE(recursive_reference_return);
    EXPECT_EQ(recursive_return->has_unresolved_remainder,
              recursive_reference_return->has_unresolved_remainder);
    EXPECT_EQ(recursive_return->alternatives.size(), recursive_reference_return->alternatives.size());
    // The two paths parenthesize conjunctions differently; this fixture has only target predicates and one equality,
    // so removing grouping punctuation and the identity term compares their actual ordered predicate sequence.
    const auto flatten_recursive_guard = [](std::string_view guard) {
        std::string flattened;
        for (const auto character : guard)
            if (character != '(' && character != ')' && character != ' ')
                flattened.push_back(character);
        std::size_t identity_term = flattened.find("true&&");
        while (identity_term != std::string::npos) {
            flattened.erase(identity_term, 6U);
            identity_term = flattened.find("true&&");
        }
        return flattened;
    };
    for (const auto& actual : recursive_return->alternatives) {
        const auto expected = std::ranges::find_if(
            recursive_reference_return->alternatives, [&](const auto& candidate) {
                if (actual.value.kind == GlobalDfgValueKind::unknown)
                    return candidate.value.kind == GlobalDfgValueKind::unknown &&
                           candidate.value.storage == actual.value.storage &&
                           flatten_recursive_guard(candidate.guard) == flatten_recursive_guard(actual.guard);
                return candidate.value.kind == actual.value.kind &&
                       candidate.value.function == actual.value.function &&
                       candidate.value.graph_version == actual.value.graph_version &&
                       candidate.value.value_id == actual.value.value_id &&
                       candidate.value.storage == actual.value.storage &&
                       candidate.value.constant_value == actual.value.constant_value;
            });
        ASSERT_NE(expected, recursive_reference_return->alternatives.end())
            << "Every base or Unknown alternative must match a raw recursive result by value identity.";
        EXPECT_EQ(flatten_recursive_guard(actual.guard), flatten_recursive_guard(expected->guard))
            << "Differential return paths must retain the same guard for the matched value.";
        EXPECT_EQ(actual.certainty, expected->certainty)
            << "Differential return paths must retain the same certainty for the matched value.";
    }
    for (const auto& expected : recursive_reference_return->alternatives) {
        EXPECT_TRUE(std::ranges::any_of(recursive_return->alternatives, [&](const auto& actual) {
            const bool same_value = expected.value.kind == GlobalDfgValueKind::unknown
                ? actual.value.kind == GlobalDfgValueKind::unknown &&
                      actual.value.storage == expected.value.storage
                : actual.value.kind == expected.value.kind && actual.value.function == expected.value.function &&
                      actual.value.graph_version == expected.value.graph_version &&
                      actual.value.value_id == expected.value.value_id &&
                      actual.value.storage == expected.value.storage &&
                      actual.value.constant_value == expected.value.constant_value;
            return same_value && flatten_recursive_guard(actual.guard) == flatten_recursive_guard(expected.guard) &&
                   actual.certainty == expected.certainty;
        })) << "Every raw recursive alternative must have a semantic match in the iterative result.";
    }
    ASSERT_TRUE(a_base_return->defining_operation);
    const std::vector<GlobalDfgNodeRef> expected_base_return_route{
        GlobalDfgNodeRef{function_a.function.key, (*graph_a)->graph_version, *a_base_return->defining_operation,
                         true},
        GlobalDfgNodeRef{function_c.function.key, (*graph_c)->graph_version, call_c_a->operation, true},
        GlobalDfgNodeRef{function_b.function.key, (*graph_b)->graph_version, call_b_c->operation, true},
        GlobalDfgNodeRef{function_a.function.key, (*graph_a)->graph_version, call_a_b->operation, true}};
    EXPECT_EQ(base_return_alternative->provenance, expected_base_return_route)
        << "The exact base return must retain the C -> A leaf edge followed by both summarized relay calls.";
    EXPECT_TRUE(std::ranges::any_of(return_summary_spans.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_return_relay_chain" &&
               std::ranges::any_of(captured.attributes, [](const auto& attribute) {
                   return attribute.key == "recode.global_dfg.return_relay.frame_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 2;
               });
    })) << "The linear B/C prefix should be summarized before the recursive A body uses the reference resolver.";

    const auto b_call_operation = std::ranges::find((*graph_b)->operations, call_b_c->operation,
                                                    &GlobalDfgOperation::id);
    const auto c_call_operation = std::ranges::find((*graph_c)->operations, call_c_a->operation,
                                                    &GlobalDfgOperation::id);
    ASSERT_NE(b_call_operation, (*graph_b)->operations.end());
    ASSERT_NE(c_call_operation, (*graph_c)->operations.end());
    const GlobalDfgNodeRef recursive_parameter_ref{function_a.function.key, (*graph_a)->graph_version,
                                                   a_recursive_parameter->id, false};
    const GlobalDfgNodeRef b_call_ref{function_b.function.key, (*graph_b)->graph_version,
                                      b_call_operation->id, true};
    const GlobalDfgNodeRef c_call_ref{function_c.function.key, (*graph_c)->graph_version,
                                      c_call_operation->id, true};
    const GlobalDfgNodeRef base_return_ref{function_a.function.key, (*graph_a)->graph_version,
                                           a_base_return->id, false};
    const GlobalDfgNodeRef recursive_return_ref{function_a.function.key, (*graph_a)->graph_version,
                                                a_recursive_return_effect->id, false};
    const GlobalDfgNodeRef return_observer_ref{function_a.function.key, (*graph_a)->graph_version,
                                               a_return_observer->id, true};
    // Transit-only parameters are rendered through typed input edges and concrete B/C relay calls; recursion is bounded.
    const GlobalDfgSliceOrigin recursive_parameter_origin{
        function_a.function.key, a_recursive_parameter->id, false, (*graph_a)->graph_version};
    const auto forward = service.forward_slice(recursive_parameter_origin);
    const auto backward = service.backward_slice(recursive_parameter_origin);
    const GlobalDfgNodeRef a_parameter_ref{function_a.function.key, (*graph_a)->graph_version,
                                           a_parameter->id, false};
    for (const auto* slice : {&forward, &backward}) {
        EXPECT_TRUE(std::ranges::find(slice->nodes, b_call_ref) != slice->nodes.end());
        EXPECT_TRUE(std::ranges::find(slice->nodes, c_call_ref) != slice->nodes.end());
        EXPECT_TRUE(std::ranges::find(slice->nodes, a_parameter_ref) != slice->nodes.end());
        EXPECT_TRUE(slice->incomplete) << "A traversal over the recursive SCC must expose its bounded frontier.";
        EXPECT_FALSE(slice->incomplete_reason.empty());
    }
    EXPECT_TRUE(std::ranges::any_of(forward.edges, [&](const auto& edge) {
        return edge.dependency == recursive_parameter_ref && edge.dependent == b_call_ref &&
               edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    })) << "A's updated RCX must enter B's transit path through the A -> B input binding.";
    EXPECT_TRUE(std::ranges::any_of(forward.edges, [&](const auto& edge) {
        return edge.dependency == b_call_ref && edge.dependent == c_call_ref &&
               edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    })) << "B's transit-only call must relay the same argument toward C.";
    EXPECT_TRUE(std::ranges::any_of(forward.edges, [&](const auto& edge) {
        return edge.dependency == c_call_ref && edge.dependent == a_parameter_ref &&
               edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    })) << "C's transit-only call must bind the argument back to A's local entry.";
    EXPECT_TRUE(std::ranges::any_of(backward.edges, [&](const auto& edge) {
        return edge.dependency == recursive_parameter_ref && edge.dependent == b_call_ref &&
               edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    }));
    EXPECT_TRUE(std::ranges::any_of(backward.edges, [&](const auto& edge) {
        return edge.dependency == b_call_ref && edge.dependent == c_call_ref &&
               edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    }));
    EXPECT_TRUE(std::ranges::any_of(backward.edges, [&](const auto& edge) {
        return edge.dependency == c_call_ref && edge.dependent == a_parameter_ref &&
               edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    }));

    // A second origin visualizes the return side: its reverse path reaches the base result and its users retain RAX.
    const GlobalDfgSliceOrigin return_effect_origin{
        function_a.function.key, a_recursive_return_effect->id, false, (*graph_a)->graph_version};
    const auto return_backward = service.backward_slice(return_effect_origin);
    const auto return_forward = service.forward_slice(return_effect_origin);
    EXPECT_TRUE(return_backward.incomplete) << return_backward.incomplete_reason;
    EXPECT_TRUE(return_forward.incomplete) << return_forward.incomplete_reason;
    EXPECT_FALSE(return_backward.incomplete_reason.empty());
    EXPECT_FALSE(return_forward.incomplete_reason.empty());
    EXPECT_TRUE(std::ranges::find(return_backward.nodes, base_return_ref) != return_backward.nodes.end())
        << "The return traversal must reach the exact RAX base-case producer through B and C.";
    EXPECT_TRUE(std::ranges::find(return_backward.nodes, b_call_ref) != return_backward.nodes.end());
    EXPECT_TRUE(std::ranges::find(return_backward.nodes, c_call_ref) != return_backward.nodes.end());
    EXPECT_TRUE(std::ranges::find(return_forward.nodes, return_observer_ref) != return_forward.nodes.end())
        << "The returned RAX call effect must continue to A's explicit local consumer.";
    EXPECT_TRUE(std::ranges::any_of(return_forward.edges, [&](const auto& edge) {
        return edge.dependency == recursive_return_ref && edge.dependent == return_observer_ref &&
               edge.kind == GlobalDfgEdgeKind::value_def_use;
    }));

    // The report starts at mid-cycle RCX and RAX values to visualize both sides of the bounded recursive flow.
    std::vector<GlobalDfgSliceOrigin> traversal_origins{recursive_parameter_origin, return_effect_origin};
    report::verify_function_report(
        service,
        "ImplicitRecursionAcrossThreeFunctionsWithParameterAndReturn",
        "recursive_A stops when its sole RCX parameter is zero, otherwise decrements RCX and calls recursive_B; recursive_B forwards to recursive_C, which calls recursive_A and returns its RAX result.",
        {{function_a, *graph_a, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t recursive_B(uint64_t value);

uint64_t recursive_A(uint64_t value) {
    if (value == 0U) {
        return UINT64_C(0x42);
    }
    --value;
    // The sole parameter re-enters recursive_A after passing through B and C.
    uint64_t result = recursive_B(value);
    return result;
})c"},
         {function_b, *graph_b, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t recursive_C(uint64_t value);

uint64_t recursive_B(uint64_t value) {
    // B has no local parameter copy; its call boundary forwards RCX and relays the child's RAX return.
    return recursive_C(value);
})c"},
         {function_c, *graph_c, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t recursive_A(uint64_t value);

uint64_t recursive_C(uint64_t value) {
    // C closes the cycle with one forwarded argument and returns the recursive call's RAX state.
    return recursive_A(value);
})c"}},
        {"The fixture has one eight-byte argument in RCX; recursive_A compares it with zero and decrements it only on the recursive arm.",
         "A -> B receives recursive_A's updated RCX definition, while B -> C and C -> A resolve to each transit function's implicit RCX entry.",
         "The RAX exit query retains recursive_A's exact 0x42 base-case definition and an Unknown alternative for the re-entered call cycle.",
         "RCX traversal starts at recursive_A's post-decrement value and renders the A -> B -> C -> A parameter cycle as typed call-input edges through B and C; both directions stop at a reported recursion frontier. RAX traversal starts at the recursive call effect, traces backward to the exact base result and forward to its local consumer; each direction retains its resolver-reported incomplete reason."},
        false, {}, {}, std::move(traversal_origins));
}

/// Verifies query-time indirect self-recursion preserves its guarded base return, argument update, and cycle frontier.
/// The CALLIND target is supplied by an exact closed overlay, so the fixture exercises a real recursive target edge.
TEST(GlobalDfgLowPcodeReports, IndirectSelfRecursionKeepsGroundedReturnAndUpdatedParameter) {
    constexpr std::uint64_t function_entry = 0x13400U;
    constexpr std::uint64_t return_constant = 0x42U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto condition = storage("unique", 0x30U, 1U);
    const auto decremented = storage("unique", 0x38U, 8U);
    const auto observed = storage("unique", 0x40U, 8U);

    LowPcodeFixture fixture{"indirect_recursive_function", function_entry};
    fixture.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
    fixture.cbranch("base_case", condition);
    fixture.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
    fixture.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
    fixture.indirect_call(storage("const", function_entry));
    fixture.emit(operation(PcodeOpcode::copy, observed, {rax}));
    fixture.branch("exit");
    fixture.label("base_case");
    fixture.emit(operation(PcodeOpcode::copy, rax, {storage("const", return_constant, 8U)}));
    fixture.label("exit");
    fixture.return_from_function();
    const auto function = fixture.finish();

    GlobalDataFlowService service;
    const auto graph = service.build_function(function);
    ASSERT_TRUE(graph);
    const auto recursive_call = std::ranges::find((*graph)->call_boundaries, GlobalDfgCallKind::indirect,
                                                  &GlobalDfgCallBoundary::kind);
    ASSERT_NE(recursive_call, (*graph)->call_boundaries.end());
    // The fixed function-entry candidate belongs to this analysis view, not to a fabricated direct CALL fact.
    ASSERT_TRUE(service.update_call_targets(recursive_call->id, {function.function.key}, false));
    const auto targets = service.get_call_targets(recursive_call->id);
    ASSERT_TRUE(targets);
    ASSERT_FALSE(targets->residual_unknown);
    ASSERT_EQ(targets->functions, (std::vector<FunctionKey>{function.function.key}));

    const auto recursive_parameter = std::ranges::find_if((*graph)->values, [&](const auto& value) {
        if (value.kind != GlobalDfgValueKind::operation_output || value.storage != rcx || !value.defining_operation)
            return false;
        const auto definition = std::ranges::find((*graph)->operations, *value.defining_operation,
                                                  &GlobalDfgOperation::id);
        return definition != (*graph)->operations.end() && definition->low_pcode.opcode == PcodeOpcode::copy &&
               !definition->low_pcode.inputs.empty() && definition->low_pcode.inputs.front().space.name() == "unique" &&
               definition->low_pcode.inputs.front().offset == decremented.offset;
    });
    ASSERT_NE(recursive_parameter, (*graph)->values.end());
    const auto call_input = service.resolve_call_input(recursive_call->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(call_input);
    ASSERT_FALSE(call_input->has_unresolved_remainder) << call_input->incomplete_reason;
    ASSERT_EQ(call_input->alternatives.size(), 1U);
    EXPECT_EQ(call_input->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    EXPECT_EQ(call_input->alternatives.front().value.function, std::optional<FunctionKey>{function.function.key});
    EXPECT_EQ(call_input->alternatives.front().value.value_id, recursive_parameter->id);

    const auto return_value = std::ranges::find_if((*graph)->values, [&](const auto& value) {
        if (value.kind != GlobalDfgValueKind::operation_output || value.storage != rax || !value.defining_operation)
            return false;
        const auto definition = std::ranges::find((*graph)->operations, *value.defining_operation,
                                                  &GlobalDfgOperation::id);
        return definition != (*graph)->operations.end() && definition->low_pcode.opcode == PcodeOpcode::copy &&
               !definition->low_pcode.inputs.empty() && definition->low_pcode.inputs.front().space.name() == "const" &&
               definition->low_pcode.inputs.front().offset == return_constant;
    });
    const auto observed_value = std::ranges::find_if((*graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == observed;
    });
    const auto call_effect = std::ranges::find_if((*graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == recursive_call->id;
    });
    ASSERT_NE(return_value, (*graph)->values.end());
    ASSERT_NE(observed_value, (*graph)->values.end());
    ASSERT_NE(call_effect, (*graph)->values.end());
    ASSERT_TRUE(observed_value->defining_operation);
    const auto observer = std::ranges::find((*graph)->operations, *observed_value->defining_operation,
                                            &GlobalDfgOperation::id);
    ASSERT_NE(observer, (*graph)->operations.end());
    ASSERT_EQ(observer->inputs.size(), 1U);
    EXPECT_EQ(observer->inputs.front(), call_effect->id);

    telemetry::SpanCaptureScope resolver_spans;
    const auto accelerated = service.resolve_call_output(recursive_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(accelerated);
    EXPECT_TRUE(accelerated->has_unresolved_remainder)
        << "The recursive arm must keep a bounded uncertainty frontier beside the terminating base value.";
    EXPECT_FALSE(accelerated->incomplete_reason.empty());
    const auto base_alternative = std::ranges::find_if(accelerated->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function == std::optional<FunctionKey>{function.function.key} &&
               alternative.value.graph_version == (*graph)->graph_version && alternative.value.value_id == return_value->id;
    });
    ASSERT_NE(base_alternative, accelerated->alternatives.end());
    EXPECT_TRUE(base_alternative->guard.find("register:8:8 == 0x0:8") != std::string::npos ||
                base_alternative->guard.find("register:8:8 == const:0:8") != std::string::npos)
        << "The grounded RAX value must retain the new activation's zero-parameter guard.";
    EXPECT_EQ(base_alternative->guard.find("register:8:8 !="), std::string::npos)
        << "The recursive caller's nonzero guard must not be conflated with the callee activation's base case.";
    EXPECT_TRUE(std::ranges::any_of(base_alternative->call_context_guards, [&](const auto& context) {
        return context.call_site == recursive_call->id && context.expression.find("register:8:8 !=") != std::string::npos;
    })) << "The caller activation predicate remains available as a separate invocation guard.";
    EXPECT_TRUE(std::ranges::any_of(accelerated->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));

    // Differential mode remains the raw reference for this branchy SCC; it must agree on values and uncertainty.
    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    const auto reference = service.resolve_call_output(
        recursive_call->id, GlobalDfgLocation{rax, false, {}}, reference_policy);
    ASSERT_TRUE(reference);
    EXPECT_EQ(accelerated->has_unresolved_remainder, reference->has_unresolved_remainder);
    EXPECT_EQ(accelerated->alternatives.size(), reference->alternatives.size());
    for (const auto& actual : accelerated->alternatives) {
        EXPECT_TRUE(std::ranges::any_of(reference->alternatives, [&](const auto& expected) {
            return actual.value.kind == expected.value.kind && actual.value.function == expected.value.function &&
                   actual.value.graph_version == expected.value.graph_version &&
                   actual.value.value_id == expected.value.value_id && actual.value.storage == expected.value.storage &&
                   actual.value.constant_value == expected.value.constant_value;
        })) << "An indirect recursive value alternative must also exist in recursive-reference mode.";
    }
    EXPECT_FALSE(std::ranges::any_of(resolver_spans.spans(), [](const auto& captured) {
        return captured.name == "global_dfg.solve_return_relay_chain";
    })) << "A guarded body is not an exact single-call relay and must stay on the general resolver.";

    const GlobalDfgNodeRef base_ref{function.function.key, (*graph)->graph_version, return_value->id, false};
    const GlobalDfgNodeRef call_effect_ref{function.function.key, (*graph)->graph_version, call_effect->id, false};
    const GlobalDfgNodeRef observer_ref{function.function.key, (*graph)->graph_version, observer->id, true};
    const GlobalDfgSliceOrigin traversal_origin{
        function.function.key, call_effect->id, false, (*graph)->graph_version};
    const auto backward = service.backward_slice(traversal_origin);
    const auto forward = service.forward_slice(traversal_origin);
    EXPECT_TRUE(backward.incomplete) << backward.incomplete_reason;
    EXPECT_TRUE(forward.incomplete) << forward.incomplete_reason;
    EXPECT_TRUE(std::ranges::find(backward.nodes, base_ref) != backward.nodes.end())
        << "Backward traversal through the indirect self-target must still expose the exact base-return producer.";
    EXPECT_TRUE(std::ranges::find(forward.nodes, observer_ref) != forward.nodes.end())
        << "Forward traversal from the recursive call effect must reach its local RAX consumer.";
    EXPECT_TRUE(std::ranges::any_of(forward.edges, [&](const auto& edge) {
        return edge.dependency == call_effect_ref && edge.dependent == observer_ref &&
               edge.kind == GlobalDfgEdgeKind::value_def_use;
    }));

    report::verify_function_report(
        service, "IndirectSelfRecursionKeepsGroundedReturnAndUpdatedParameter",
        "The function compares its one RCX parameter with zero, returns 0x42 on the base path, and otherwise decrements "
        "RCX before an indirect call. The test's closed query-time target overlay points that CALLIND back to the same "
        "function; the recursive return must retain both the grounded base value and an explicit cycle frontier.",
        {{function, *graph, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t indirect_recursive(uint64_t value) {
    if (value == 0U) {
        return UINT64_C(0x42);
    }
    --value;
    // A closed analysis-owned indirect target resolves this call back to indirect_recursive.
    return indirect_recursive(value);
})c"}},
        {"The recursive CALLIND has exactly one closed target supplied by the query-time overlay.",
         "The recursive call's RCX entry resolves to the exact COPY of the decremented parameter.",
         "Call-output resolution preserves the exact 0x42 RAX base return alongside a bounded Unknown cycle alternative.",
         "The base return guard belongs to the callee activation and is not conjoined with the caller's nonzero arm.",
         "Backward traversal reaches the base-return producer and forward traversal reaches the post-call RAX observation; both report the recursive frontier."},
        false, {}, {}, {traversal_origin}, true);
}

/// Verifies recursive indirect target fan-out keeps grounded and residual return routes distinct.
/// The fixture starts with a closed A/B cycle, then adds an independent C leaf and an open residual target.
TEST(GlobalDfgLowPcodeReports, IndirectMutualRecursionPreservesGroundedReturnAndUpdatedParameter) {
    constexpr std::uint64_t a_entry = 0x13500U;
    constexpr std::uint64_t b_entry = 0x13600U;
    constexpr std::uint64_t c_entry = 0x13700U;
    constexpr std::uint64_t base_constant = 0x55U;
    constexpr std::uint64_t leaf_constant = 0x66U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto condition = storage("unique", 0x30U, 1U);
    const auto decremented = storage("unique", 0x38U, 8U);
    const auto observed = storage("unique", 0x40U, 8U);

    // A owns the guarded base case and decrements its sole parameter before entering B indirectly.
    LowPcodeFixture a{"mutual_indirect_A", a_entry};
    a.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
    a.cbranch("base_case", condition);
    a.emit(operation(PcodeOpcode::int_sub, decremented, {rcx, storage("const", 1U, 8U)}));
    a.emit(operation(PcodeOpcode::copy, rcx, {decremented}));
    a.indirect_call(storage("const", b_entry));
    a.emit(operation(PcodeOpcode::copy, observed, {rax}));
    a.branch("exit");
    a.label("base_case");
    a.emit(operation(PcodeOpcode::copy, rax, {storage("const", base_constant, 8U)}));
    a.label("exit");
    a.return_from_function();
    const auto function_a = a.finish();

    // B is a transit-only function; its indirect call returns to A without a synthetic register copy.
    LowPcodeFixture b{"mutual_indirect_B", b_entry};
    b.indirect_call(storage("const", a_entry));
    b.return_from_function();
    const auto function_b = b.finish();

    // C is an independent known target whose concrete leaf value must survive the recursive B candidate.
    LowPcodeFixture c{"mutual_indirect_C", c_entry};
    c.emit(operation(PcodeOpcode::copy, rax, {storage("const", leaf_constant, 8U)}));
    c.return_from_function();
    const auto function_c = c.finish();

    GlobalDataFlowService service;
    const std::array inputs{function_a, function_b, function_c};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto graph_a = service.get_local_graph(function_a.function.key);
    const auto graph_b = service.get_local_graph(function_b.function.key);
    const auto graph_c = service.get_local_graph(function_c.function.key);
    ASSERT_TRUE(graph_a);
    ASSERT_TRUE(graph_b);
    ASSERT_TRUE(graph_c);

    const auto indirect_call_in = [](const GlobalDfgLocalGraph& graph) {
        return std::ranges::find(graph.call_boundaries, GlobalDfgCallKind::indirect,
                                 &GlobalDfgCallBoundary::kind);
    };
    const auto call_a_b = indirect_call_in(**graph_a);
    const auto call_b_a = indirect_call_in(**graph_b);
    ASSERT_NE(call_a_b, (*graph_a)->call_boundaries.end());
    ASSERT_NE(call_b_a, (*graph_b)->call_boundaries.end());
    ASSERT_TRUE(service.update_call_targets(call_a_b->id, {function_b.function.key}, false));
    ASSERT_TRUE(service.update_call_targets(call_b_a->id, {function_a.function.key}, false));
    const auto targets_a_b = service.get_call_targets(call_a_b->id);
    const auto targets_b_a = service.get_call_targets(call_b_a->id);
    ASSERT_TRUE(targets_a_b);
    ASSERT_TRUE(targets_b_a);
    EXPECT_FALSE(targets_a_b->residual_unknown);
    EXPECT_FALSE(targets_b_a->residual_unknown);
    EXPECT_EQ(targets_a_b->functions, (std::vector<FunctionKey>{function_b.function.key}));
    EXPECT_EQ(targets_b_a->functions, (std::vector<FunctionKey>{function_a.function.key}));

    const auto recursive_parameter = std::ranges::find_if((*graph_a)->values, [&](const auto& value) {
        if (value.kind != GlobalDfgValueKind::operation_output || value.storage != rcx || !value.defining_operation)
            return false;
        const auto definition = std::ranges::find((*graph_a)->operations, *value.defining_operation,
                                                  &GlobalDfgOperation::id);
        return definition != (*graph_a)->operations.end() && definition->low_pcode.opcode == PcodeOpcode::copy &&
               !definition->low_pcode.inputs.empty() && definition->low_pcode.inputs.front().space.name() == "unique" &&
               definition->low_pcode.inputs.front().offset == decremented.offset;
    });
    const auto base_return = std::ranges::find_if((*graph_a)->values, [&](const auto& value) {
        if (value.kind != GlobalDfgValueKind::operation_output || value.storage != rax || !value.defining_operation)
            return false;
        const auto definition = std::ranges::find((*graph_a)->operations, *value.defining_operation,
                                                  &GlobalDfgOperation::id);
        return definition != (*graph_a)->operations.end() && definition->low_pcode.opcode == PcodeOpcode::copy &&
               !definition->low_pcode.inputs.empty() && definition->low_pcode.inputs.front().space.name() == "const" &&
               definition->low_pcode.inputs.front().offset == base_constant;
    });
    const auto leaf_return = std::ranges::find_if((*graph_c)->values, [&](const auto& value) {
        if (value.kind != GlobalDfgValueKind::operation_output || value.storage != rax || !value.defining_operation)
            return false;
        const auto definition = std::ranges::find((*graph_c)->operations, *value.defining_operation,
                                                  &GlobalDfgOperation::id);
        return definition != (*graph_c)->operations.end() && definition->low_pcode.opcode == PcodeOpcode::copy &&
               !definition->low_pcode.inputs.empty() && definition->low_pcode.inputs.front().space.name() == "const" &&
               definition->low_pcode.inputs.front().offset == leaf_constant;
    });
    const auto call_effect = std::ranges::find_if((*graph_a)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == call_a_b->id;
    });
    const auto observer_value = std::ranges::find_if((*graph_a)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == observed;
    });
    ASSERT_NE(recursive_parameter, (*graph_a)->values.end());
    ASSERT_NE(base_return, (*graph_a)->values.end());
    ASSERT_NE(leaf_return, (*graph_c)->values.end());
    ASSERT_NE(call_effect, (*graph_a)->values.end());
    ASSERT_NE(observer_value, (*graph_a)->values.end());

    // Entry queries must bind A's decrement exactly and keep B's incoming parameter as a separate function value.
    const auto input_a_b = service.resolve_call_input(call_a_b->id, GlobalDfgLocation{rcx, false, {}});
    const auto input_b_a = service.resolve_call_input(call_b_a->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(input_a_b);
    ASSERT_TRUE(input_b_a);
    ASSERT_FALSE(input_a_b->has_unresolved_remainder) << input_a_b->incomplete_reason;
    ASSERT_EQ(input_a_b->alternatives.size(), 1U);
    EXPECT_EQ(input_a_b->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    EXPECT_EQ(input_a_b->alternatives.front().value.value_id, recursive_parameter->id);
    EXPECT_FALSE(input_b_a->has_unresolved_remainder) << input_b_a->incomplete_reason;
    ASSERT_EQ(input_b_a->alternatives.size(), 1U);
    EXPECT_EQ(input_b_a->alternatives.front().value.kind, GlobalDfgValueKind::local_entry);
    EXPECT_EQ(input_b_a->alternatives.front().value.function, std::optional<FunctionKey>{function_b.function.key});
    EXPECT_FALSE(input_b_a->alternatives.front().value.value_id)
        << "B's incoming machine state is an implicit entry value, not a synthetic instruction output.";

    // Query the return through B's exact relay and retain A's concrete base case beside the recursive frontier.
    telemetry::SpanCaptureScope summary_spans;
    const auto returned = service.resolve_call_output(call_a_b->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(returned);
    EXPECT_TRUE(returned->has_unresolved_remainder) << returned->incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(returned->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function == std::optional<FunctionKey>{function_a.function.key} &&
               alternative.value.graph_version == (*graph_a)->graph_version &&
               alternative.value.value_id == base_return->id &&
               (alternative.guard.find("register:8:8 == 0x0:8") != std::string::npos ||
                alternative.guard.find("register:8:8 == const:0:8") != std::string::npos);
    })) << "The grounded base value must survive the A -> B -> A target-overlay cycle.";
    EXPECT_TRUE(std::ranges::any_of(returned->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    })) << "The recursive continuation must remain conservative instead of self-supporting.";

    GlobalDfgQueryPolicy reference_policy;
    reference_policy.return_resolution_mode = GlobalDfgReturnResolutionMode::recursive_reference;
    const auto reference = service.resolve_call_output(
        call_a_b->id, GlobalDfgLocation{rax, false, {}}, reference_policy);
    ASSERT_TRUE(reference);
    EXPECT_EQ(returned->has_unresolved_remainder, reference->has_unresolved_remainder);
    EXPECT_EQ(returned->alternatives.size(), reference->alternatives.size());
    for (const auto& actual : returned->alternatives) {
        EXPECT_TRUE(std::ranges::any_of(reference->alternatives, [&](const auto& expected) {
            // Raw recursion and iterative unwinding may cut the same cycle at different callsites; Unknown identity
            // is therefore compared by requested storage, while every grounded value keeps exact graph identity.
            if (actual.value.kind == GlobalDfgValueKind::unknown)
                return expected.value.kind == GlobalDfgValueKind::unknown &&
                       expected.value.storage == actual.value.storage;
            return actual.value.kind == expected.value.kind && actual.value.function == expected.value.function &&
                   actual.value.graph_version == expected.value.graph_version &&
                   actual.value.value_id == expected.value.value_id && actual.value.storage == expected.value.storage &&
                   actual.value.constant_value == expected.value.constant_value;
        })) << "Every interprocedural recursive return alternative must match the raw reference mode.";
    }
    EXPECT_TRUE(std::ranges::any_of(summary_spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.solve_return_relay_chain" && span.outcome == "partial" &&
               std::ranges::any_of(span.attributes, [](const auto& attribute) {
                    return attribute.key == "recode.global_dfg.return_relay.outcome" &&
                           std::get<std::string>(attribute.value) == "resolved_leaf";
               });
    })) << "B's exact relay may be summarized, but A's guarded recursive body must remain the general leaf query.";

    ASSERT_TRUE(observer_value->defining_operation);
    const auto observer = std::ranges::find((*graph_a)->operations, *observer_value->defining_operation,
                                            &GlobalDfgOperation::id);
    ASSERT_NE(observer, (*graph_a)->operations.end());
    const GlobalDfgNodeRef base_ref{function_a.function.key, (*graph_a)->graph_version, base_return->id, false};
    const GlobalDfgNodeRef call_effect_ref{function_a.function.key, (*graph_a)->graph_version, call_effect->id, false};
    const GlobalDfgNodeRef observer_ref{function_a.function.key, (*graph_a)->graph_version, observer->id, true};
    const GlobalDfgSliceOrigin parameter_origin{
        function_a.function.key, recursive_parameter->id, false, (*graph_a)->graph_version};
    const GlobalDfgSliceOrigin return_origin{
        function_a.function.key, call_effect->id, false, (*graph_a)->graph_version};
    const auto return_backward = service.backward_slice(return_origin);
    const auto return_forward = service.forward_slice(return_origin);
    EXPECT_TRUE(return_backward.incomplete) << return_backward.incomplete_reason;
    EXPECT_TRUE(return_forward.incomplete) << return_forward.incomplete_reason;
    EXPECT_TRUE(std::ranges::find(return_backward.nodes, base_ref) != return_backward.nodes.end());
    EXPECT_TRUE(std::ranges::find(return_forward.nodes, observer_ref) != return_forward.nodes.end());
    EXPECT_TRUE(std::ranges::any_of(return_backward.frontiers, [&](const auto& frontier) {
        if (frontier.reason != "return_relay_cycle" || !frontier.node || !frontier.node->is_operation)
            return false;
        if (frontier.node->function == function_a.function.key &&
            frontier.node->graph_version == (*graph_a)->graph_version)
            return std::ranges::any_of((*graph_a)->call_boundaries, [&](const auto& boundary) {
                return boundary.operation == frontier.node->id;
            });
        if (frontier.node->function == function_b.function.key &&
            frontier.node->graph_version == (*graph_b)->graph_version)
            return std::ranges::any_of((*graph_b)->call_boundaries, [&](const auto& boundary) {
                return boundary.operation == frontier.node->id;
            });
        return false;
    })) << "The bounded return query should anchor its recursive frontier to a CALLIND site even though A's base return remains visible.";
    // The forward view must retain the call-boundary stop site too, so a partial cycle is not reduced to a result-wide marker.
    EXPECT_TRUE(std::ranges::any_of(return_forward.frontiers, [&](const auto& frontier) {
        if (frontier.reason != "call_depth_or_cycle" || !frontier.node || !frontier.node->is_operation)
            return false;
        if (frontier.node->function == function_a.function.key &&
            frontier.node->graph_version == (*graph_a)->graph_version)
            return std::ranges::any_of((*graph_a)->call_boundaries, [&](const auto& boundary) {
                return boundary.operation == frontier.node->id;
            });
        if (frontier.node->function == function_b.function.key &&
            frontier.node->graph_version == (*graph_b)->graph_version)
            return std::ranges::any_of((*graph_b)->call_boundaries, [&](const auto& boundary) {
                return boundary.operation == frontier.node->id;
            });
        return false;
    })) << "The forward recursive result should identify a real stopping CALLIND boundary when exit provenance provides one.";
    EXPECT_TRUE(std::ranges::any_of(return_forward.edges, [&](const auto& edge) {
        return edge.dependency == call_effect_ref && edge.dependent == observer_ref &&
               edge.kind == GlobalDfgEdgeKind::value_def_use;
    }));
    const auto parameter_forward = service.forward_slice(parameter_origin);
    EXPECT_TRUE(std::ranges::any_of(parameter_forward.nodes, [&](const auto& node) {
        return node.function == function_b.function.key;
    })) << "The parameter route must cross A's argument binding and enter B's function context.";
    EXPECT_TRUE(std::ranges::any_of(parameter_forward.edges, [](const auto& edge) {
        return edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    })) << "Forward traversal must expose the interprocedural parameter-binding relation.";

    // Expanding the recursive target set adds C's leaf result and a separate residual Unknown beside B's cycle.
    ASSERT_TRUE(service.update_call_targets(call_a_b->id,
                                            {function_b.function.key, function_c.function.key}, true));
    const auto open_targets_a_b = service.get_call_targets(call_a_b->id);
    ASSERT_TRUE(open_targets_a_b);
    EXPECT_TRUE(open_targets_a_b->residual_unknown);
    EXPECT_EQ(open_targets_a_b->functions,
              (std::vector<FunctionKey>{function_b.function.key, function_c.function.key}));
    const auto open_return = service.resolve_call_output(call_a_b->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(open_return);
    EXPECT_GT(open_return->target_snapshot_version, returned->target_snapshot_version);
    EXPECT_TRUE(open_return->has_unresolved_remainder) << open_return->incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(open_return->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function == std::optional<FunctionKey>{function_a.function.key} &&
               alternative.value.graph_version == (*graph_a)->graph_version &&
               alternative.value.value_id == base_return->id;
    })) << "Adding a residual target must not retract the independently grounded base return.";
    EXPECT_TRUE(std::ranges::any_of(open_return->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function == std::optional<FunctionKey>{function_c.function.key} &&
               alternative.value.graph_version == (*graph_c)->graph_version &&
               alternative.value.value_id == leaf_return->id;
    })) << "The independent C candidate's concrete return must remain visible beside B's recursive route.";
    EXPECT_TRUE(std::ranges::any_of(open_return->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    })) << "An open recursive CALLIND target set must retain its unresolved candidate beside known values.";
    const auto open_reference = service.resolve_call_output(
        call_a_b->id, GlobalDfgLocation{rax, false, {}}, reference_policy);
    ASSERT_TRUE(open_reference);
    EXPECT_EQ(open_return->has_unresolved_remainder, open_reference->has_unresolved_remainder);
    EXPECT_EQ(open_return->alternatives.size(), open_reference->alternatives.size());
    EXPECT_TRUE(std::ranges::any_of(open_reference->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function == std::optional<FunctionKey>{function_a.function.key} &&
               alternative.value.graph_version == (*graph_a)->graph_version &&
               alternative.value.value_id == base_return->id;
    })) << "The recursive-reference mode must retain the same grounded base case under the expanded target overlay.";
    EXPECT_TRUE(std::ranges::any_of(open_reference->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function == std::optional<FunctionKey>{function_c.function.key} &&
               alternative.value.graph_version == (*graph_c)->graph_version &&
               alternative.value.value_id == leaf_return->id;
    })) << "The reference query must retain C's independent leaf return as well.";
    for (const auto& actual : open_return->alternatives) {
        // The open target's Unknown may be cut at a different recursive boundary, but all grounded values stay exact.
        EXPECT_TRUE(std::ranges::any_of(open_reference->alternatives, [&](const auto& expected) {
            if (actual.value.kind == GlobalDfgValueKind::unknown)
                return expected.value.kind == GlobalDfgValueKind::unknown &&
                       expected.value.storage == actual.value.storage;
            return actual.value.kind == expected.value.kind && actual.value.function == expected.value.function &&
                   actual.value.graph_version == expected.value.graph_version &&
                   actual.value.value_id == expected.value.value_id && actual.value.storage == expected.value.storage &&
                   actual.value.constant_value == expected.value.constant_value;
        })) << "Every open-overlay alternative must agree with the recursive-reference result.";
    }
    const auto open_backward = service.backward_slice(return_origin);
    const GlobalDfgNodeRef leaf_return_ref{
        function_c.function.key, (*graph_c)->graph_version, leaf_return->id, false};
    EXPECT_TRUE(std::ranges::find(open_backward.nodes, leaf_return_ref) != open_backward.nodes.end())
        << "Backward traversal must enter the independent C candidate while preserving the recursive B context.";
    EXPECT_TRUE(std::ranges::any_of(open_backward.frontiers, [&](const auto& frontier) {
        return frontier.reason == "residual_call_target" && frontier.node && frontier.node->is_operation &&
               frontier.node->function == function_a.function.key &&
               frontier.node->graph_version == (*graph_a)->graph_version &&
               frontier.node->id == call_a_b->operation;
    })) << "The open target must remain a frontier at its exact CALLIND even while known recursive paths are shown.";
    const auto open_forward = service.forward_slice(return_origin);
    EXPECT_TRUE(std::ranges::any_of(open_forward.frontiers, [&](const auto& frontier) {
        return frontier.reason == "residual_unknown_call_target" && frontier.node && frontier.node->is_operation &&
               frontier.node->function == function_a.function.key &&
               frontier.node->graph_version == (*graph_a)->graph_version &&
               frontier.node->id == call_a_b->operation;
    })) << "Forward traversal should anchor the omitted call result to the CALLIND that created its call-effect value.";

    const std::vector<report::GlobalDfgReportFunction> report_functions{
        {function_a, *graph_a,
         {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
         R"c(uint64_t mutual_indirect_A(uint64_t value);
uint64_t mutual_indirect_B(uint64_t value);
uint64_t mutual_indirect_C(void);

uint64_t mutual_indirect_A(uint64_t value) {
    if (value == 0U) {
        return UINT64_C(0x55);
    }
    --value;
    return mutual_indirect_B(value); // known candidate beside a residual target
})c"},
        {function_b, *graph_b,
         {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
         R"c(uint64_t mutual_indirect_B(uint64_t value) {
    return mutual_indirect_A(value); // closes the dynamic CALLIND cycle
})c"},
        {function_c, *graph_c,
         {{"register:0x0:8", "RAX"}},
         R"c(uint64_t mutual_indirect_C(void) {
    return UINT64_C(0x66); // independent known indirect candidate
})c"}};
    report::verify_function_report(
        service, "IndirectMutualRecursionPreservesGroundedReturnAndUpdatedParameter",
        "A and B form a recursive query-time CALLIND cycle; A also targets independent leaf C and an open residual "
        "candidate. A decrements RCX and has a guarded 0x55 base return, while C returns 0x66. The report separates "
        "the recursive B route, C's grounded leaf, A's base case, and the unknown residual target.",
        report_functions,
        {"The initial closed overlay routes A to B and B back to A; the expanded overlay lists B and C plus a residual target.",
         "A passes the exact decrement COPY to B; B's recursive call reads B's own RCX local-entry value.",
         "The expanded overlay preserves both grounded returns, 0x55 from A and 0x66 from C, beside Unknown alternatives.",
         "The recursive-reference query retains both grounded values and the unresolved status after target expansion.",
         "B's exact transit body may use the relay summary, while A's guarded branch remains on the general resolver.",
         "Backward traversal reaches A and C's return producers and anchors the residual frontier to A's CALLIND."},
        false, {}, {}, {parameter_origin, return_origin}, true);
}

/// Verifies a grounded exact-memory SCC fixed point retains the entry route, a post-call overwrite, and its cycle
/// frontier without recursively expanding the unchanged self-call beyond the query's shallow call-depth limit.
TEST(GlobalDfgLowPcodeReports, RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle) {
    constexpr std::uint64_t recursive_entry = 0x13800U;
    constexpr std::uint64_t caller_entry = 0x13900U;
    constexpr std::uint64_t shared_slot = 0x7800U;
    constexpr std::uint64_t initial_value = 0x77U;
    constexpr std::uint64_t recursive_value = 0x99U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto condition = storage("unique", 0x20U, 1U);
    const auto loaded = storage("unique", 0x28U, 4U);
    const auto memory_location = GlobalDfgLocation{storage("const", shared_slot, 4U), true,
                                                   AddressSpaceId{"ram"}};

    LowPcodeFixture recursive{"recursive_memory_update", recursive_entry};
    recursive.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
    recursive.cbranch("base_case", condition);
    // The unchanged RCX intentionally leaves a real recursive cycle; a return from that cycle remains uncertain.
    recursive.call(recursive_entry);
    recursive.emit(operation(PcodeOpcode::store, std::nullopt,
                             {storage("const", 1U, 8U), storage("const", shared_slot, 8U),
                              storage("const", recursive_value, 4U)}, memory_space("ram")));
    recursive.return_from_function();
    recursive.label("base_case");
    recursive.return_from_function();
    const auto recursive_input = recursive.finish();

    LowPcodeFixture caller{"recursive_memory_caller", caller_entry};
    caller.emit(operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U, 8U), storage("const", shared_slot, 8U),
                           storage("const", initial_value, 4U)}, memory_space("ram")));
    const auto call_address = caller.call(recursive_entry);
    caller.emit(operation(PcodeOpcode::load, loaded,
                          {storage("const", 1U, 8U), storage("const", shared_slot, 8U)}, memory_space("ram")));
    caller.return_from_function();
    const auto caller_input = caller.finish();

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const std::array inputs{recursive_input, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto recursive_graph = service.get_local_graph(recursive_input.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(recursive_graph);
    ASSERT_TRUE(caller_graph);
    const auto* call = find_direct_call(**caller_graph, recursive_entry);
    ASSERT_NE(call, nullptr);
    const auto call_operation = std::ranges::find((*caller_graph)->operations, call->operation,
                                                 &GlobalDfgOperation::id);
    ASSERT_NE(call_operation, (*caller_graph)->operations.end());
    EXPECT_EQ(call_operation->instruction_address.offset, call_address);

    // The grounded equation must answer before ordinary recursive expansion reaches this deliberately shallow limit.
    GlobalDfgQueryPolicy shallow_policy;
    shallow_policy.maximum_call_depth = 1U;
    const auto resolved = service.resolve_call_output(call->id, memory_location, shallow_policy);
    ASSERT_TRUE(resolved);
    EXPECT_TRUE(resolved->has_unresolved_remainder)
        << "The recursive path has no ranking argument, so an arbitrary-depth return cannot be proven complete.";
    EXPECT_EQ(resolved->incomplete_reason, "recursive_memory_cycle_frontier");
    const auto has_constant = [&](std::uint64_t expected) {
        return std::ranges::any_of(resolved->alternatives, [&](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::constant &&
                   alternative.value.constant_value == expected;
        });
    };
    EXPECT_TRUE(has_constant(initial_value))
        << "The terminating RCX == 0 path must retain the pre-call memory byte sequence.";
    EXPECT_TRUE(has_constant(recursive_value))
        << "A returning recursive route executes the exact STORE after its nested call.";
    const auto initial_alternative = std::ranges::find_if(resolved->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == initial_value;
    });
    const auto recursive_alternative = std::ranges::find_if(resolved->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == recursive_value;
    });
    ASSERT_NE(initial_alternative, resolved->alternatives.end());
    ASSERT_NE(recursive_alternative, resolved->alternatives.end());
    EXPECT_NE(initial_alternative->guard, recursive_alternative->guard)
        << "Base and recursive writes must remain separate path alternatives.";
    EXPECT_NE(recursive_alternative->guard.find("register:8:8 != const:0:8"), std::string::npos)
        << "The 0x99 write is reachable only on the nonzero RCX recursion branch.";
    const auto* recursive_self_call = find_direct_call(**recursive_graph, recursive_entry);
    ASSERT_NE(recursive_self_call, nullptr);
    const auto reference_for = [&](GlobalDfgId operation_id) {
        return GlobalDfgNodeRef{recursive_input.function.key, (*recursive_graph)->graph_version,
                                operation_id, true};
    };
    EXPECT_NE(std::ranges::find(recursive_alternative->provenance,
                                reference_for(recursive_self_call->operation)),
              recursive_alternative->provenance.end());
    const auto recursive_store = std::ranges::find_if((*recursive_graph)->memory_accesses, [](const auto& access) {
        return access.is_write && access.size_bytes == 4U && access.normalized_offset == 0;
    });
    ASSERT_NE(recursive_store, (*recursive_graph)->memory_accesses.end());
    EXPECT_NE(std::ranges::find(recursive_alternative->provenance,
                                reference_for(recursive_store->operation)),
              recursive_alternative->provenance.end());
    EXPECT_TRUE(std::ranges::any_of(recursive_alternative->call_context_guards, [&](const auto& context) {
        return context.call_site == recursive_self_call->id;
    })) << "The summarized overwrite must retain its recursive activation site.";

    const auto caller_store = std::ranges::find_if((*caller_graph)->memory_accesses, [](const auto& access) {
        return access.is_write && access.size_bytes == 4U && access.normalized_offset == 0;
    });
    const auto caller_load = std::ranges::find_if((*caller_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.size_bytes == 4U && access.normalized_offset == 0;
    });
    ASSERT_NE(recursive_store, (*recursive_graph)->memory_accesses.end());
    ASSERT_NE(caller_store, (*caller_graph)->memory_accesses.end());
    ASSERT_NE(caller_load, (*caller_graph)->memory_accesses.end());
    const auto caller_reference_for = [&](GlobalDfgId operation_id) {
        return GlobalDfgNodeRef{caller_input.function.key, (*caller_graph)->graph_version,
                                operation_id, true};
    };
    EXPECT_NE(std::ranges::find(initial_alternative->provenance,
                                caller_reference_for(caller_store->operation)),
              initial_alternative->provenance.end())
        << "The entry-memory alternative must retain the caller's seed STORE provenance.";
    EXPECT_NE(std::ranges::find(initial_alternative->provenance,
                                caller_reference_for(call->operation)),
              initial_alternative->provenance.end())
        << "The entry-memory alternative must show where caller state crossed the call boundary.";
    const auto cycle_frontier = std::ranges::find_if(resolved->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown &&
               alternative.value.detail.find("unbounded activation frontier") != std::string::npos;
    });
    ASSERT_NE(cycle_frontier, resolved->alternatives.end());
    EXPECT_NE(cycle_frontier->guard.find("register:8:8 != const:0:8"), std::string::npos);
    EXPECT_TRUE(std::ranges::any_of(cycle_frontier->call_context_guards, [&](const auto& context) {
        return context.call_site == recursive_self_call->id;
    })) << "The conservative frontier must remain anchored to the recursive activation.";

    GlobalDfgSliceOrigin memory_origin{};
    memory_origin.global_memory_location = GlobalDfgGlobalMemoryLocation{"ram", shared_slot, 4U};
    const auto backward = service.backward_slice(memory_origin);
    const auto forward = service.forward_slice(memory_origin);
    EXPECT_TRUE(std::ranges::any_of(backward.nodes, [&](const auto& node) {
        return node.function == recursive_input.function.key;
    })) << "The shared-memory backward route must expose the recursive writer function.";
    EXPECT_TRUE(std::ranges::any_of(backward.nodes, [&](const auto& node) {
        return node.function == caller_input.function.key;
    })) << "The shared-memory backward route must also expose the caller's initial seed store.";
    EXPECT_TRUE(std::ranges::any_of(forward.nodes, [&](const auto& node) {
        return node.function == caller_input.function.key && node.is_operation && node.id == caller_load->operation;
    })) << "The shared-memory forward route must reach the caller's post-call LOAD.";

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_call_output";
    })) << "The recursive memory query must remain observable at the service boundary.";
    const auto captured_spans = spans.snapshot_spans();
    const auto equation_span = std::ranges::find_if(captured_spans, [](const auto& span) {
        return span.name == "global_dfg.solve_grounded_recursive_memory_component";
    });
    ASSERT_NE(equation_span, captured_spans.end())
        << "The exact recursive overwrite should use the bounded SCC equation solver.";
    const auto iterations = std::ranges::find(equation_span->attributes,
                                               "recode.global_dfg.recursive_memory.fixed_point_iteration_count",
                                               &telemetry::Field::key);
    ASSERT_NE(iterations, equation_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(iterations->value));
    EXPECT_EQ(std::get<std::int64_t>(iterations->value), 2);

    std::string rendered_alternatives;
    for (const auto& alternative : resolved->alternatives) {
        if (!rendered_alternatives.empty())
            rendered_alternatives += "; ";
        if (alternative.value.kind == GlobalDfgValueKind::constant && alternative.value.constant_value)
            rendered_alternatives += "constant 0x" + std::format("{:x}", *alternative.value.constant_value);
        else if (alternative.value.kind == GlobalDfgValueKind::unknown)
            rendered_alternatives += "Unknown";
        else
            rendered_alternatives += "other symbolic value";
        rendered_alternatives += " / " + alternative.guard;
    }
    if (rendered_alternatives.empty())
        rendered_alternatives = "no concrete alternatives";
    const auto result_status = resolved->has_unresolved_remainder
                                   ? "partial (`" + resolved->incomplete_reason + "`)"
                                   : std::string{"complete"};

    report::verify_function_report(
        service, "RecursiveMemoryWriteRetainsGroundedBaseAndConservativeCycle",
        "The caller seeds one shared RAM slot with 0x77, then calls a function that returns unchanged when RCX is zero. "
        "On the other branch the function recursively calls itself with unchanged RCX, writes 0x99 after that call, "
        "and returns. The bounded SCC equation starts from the independent entry-memory base, derives the constant "
        "overwrite to a fixed point, and keeps an explicit Unknown frontier for the unbounded recursive activation.",
        {{recursive_input, *recursive_graph,
          {{"register:0x8:8", "RCX"}, {"unique:0x20:1", "zero comparison"}},
          R"c(void recursive_memory_update(void) {
    extern uint32_t shared_slot;
    if (RCX == 0U) {
        return;
    }
    // This recursion deliberately has no decrement, so the analyzer cannot prove that every call returns.
    recursive_memory_update();
    shared_slot = 0x99U;
})c"},
         {caller_input, *caller_graph,
          {{"unique:0x28:4", "post-call memory read"}},
          R"c(void recursive_memory_update(void);
extern uint32_t shared_slot;

void recursive_memory_caller(void) {
    shared_slot = 0x77U;
    recursive_memory_update();
    volatile uint32_t observed = shared_slot;
    (void)observed;
})c"}},
        {"The recursive function has a real RCX == 0 exit and a self-call path with no ranking/decrement evidence.",
         "The independent base grounds the memory equation with the caller's 0x77 bytes.",
         "The exact post-call four-byte STORE maps every grounded recursive child state to 0x99; the fixed point stabilizes in two iterations.",
         "The cycle frontier remains Unknown, so the concrete values are not claimed to exhaust every recursive execution.",
         "resolve_call_output returns " + rendered_alternatives + "; its completeness is " + result_status +
             ", so the concrete alternatives are not claimed exhaustive.",
         "The shared-memory backward traversal reaches both the caller seed and recursive writer; the forward traversal reaches the caller's post-call LOAD."},
        false, {}, {}, {memory_origin});
}

/// Verifies pointer-relative recursive field summaries require one exact, unchanged ABI pointer input.
/// The positive fixture ABI places the object in callee-preserved RDI, so the recursive call preserves its identity.
/// The negative function reassigns RDI from another formal, so its post-call register spelling proves no such link.
TEST(GlobalDfgLowPcodeReports, RecursiveSymbolicFieldSummaryRequiresStablePointerArgument) {
    constexpr std::uint64_t stable_entry = 0x13b00U;
    constexpr std::uint64_t changed_entry = 0x13b80U;
    constexpr std::uint64_t stable_value = 0x99U;
    constexpr std::uint64_t changed_value = 0xe1U;
    const auto rdi = storage("register", 0x38U, 8U);
    const auto rdx = storage("register", 0x10U, 8U);

    LowPcodeFixture stable{"recursive_symbolic_field_stable_pointer", stable_entry};
    const auto stable_condition = storage("unique", stable_entry + 0x20U, 1U);
    const auto stable_field_address = storage("unique", stable_entry + 0x28U, 8U);
    stable.emit(operation(PcodeOpcode::int_equal, stable_condition, {rdi, storage("const", 0U, 8U)}));
    stable.cbranch("base_case", stable_condition);
    stable.call(stable_entry);
    stable.emit(operation(PcodeOpcode::int_add, stable_field_address, {rdi, storage("const", 8U, 8U)}));
    stable.emit(operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U, 8U), stable_field_address,
                           storage("const", stable_value, 4U)}, memory_space("ram")));
    stable.return_from_function();
    stable.label("base_case");
    stable.return_from_function();
    auto stable_input = stable.finish();

    LowPcodeFixture changed{"recursive_symbolic_field_changed_pointer", changed_entry};
    const auto changed_condition = storage("unique", changed_entry + 0x20U, 1U);
    const auto changed_field_address = storage("unique", changed_entry + 0x30U, 8U);
    changed.emit(operation(PcodeOpcode::int_equal, changed_condition, {rdx, storage("const", 0U, 8U)}));
    changed.cbranch("base_case", changed_condition);
    // The same RDI storage name now denotes an RDX-derived pointer, so entry-object identity is no longer proven.
    changed.emit(operation(PcodeOpcode::copy, rdi, {rdx}));
    changed.call(changed_entry);
    changed.emit(operation(PcodeOpcode::int_add, changed_field_address, {rdi, storage("const", 8U, 8U)}));
    changed.emit(operation(PcodeOpcode::store, std::nullopt,
                           {storage("const", 1U, 8U), changed_field_address,
                            storage("const", changed_value, 4U)}, memory_space("ram")));
    changed.return_from_function();
    changed.label("base_case");
    changed.return_from_function();
    auto changed_input = changed.finish();

    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    auto test_profile = **profile_result;
    const auto first_integer_argument = std::ranges::find_if(
        test_profile.argument_register_slots, [](const auto& slot) {
            return slot.ordinal == 0U && slot.value_class == AbiValueClass::integer_or_pointer;
        });
    ASSERT_NE(first_integer_argument, test_profile.argument_register_slots.end());
    // Use a fixture-specific ABI whose first object pointer lives in callee-preserved RDI. This makes the post-call
    // field STORE provably refer to the same object without relying on volatile RCX surviving recursion.
    first_integer_argument->storage = rdi;
    test_profile.id = "test-x64-rdi-preserved-object.v1";
    test_profile.compiler_spec_id = "test-x64-rdi-preserved-object";
    const auto valid_test_profile = validate_abi_calling_convention_profile(test_profile);
    ASSERT_TRUE(valid_test_profile) << valid_test_profile.error().message;
    stable_input.calling_convention_profile = test_profile;
    changed_input.calling_convention_profile = test_profile;

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const std::array inputs{stable_input, changed_input};
    const auto graph_batch = service.build_functions(inputs);
    ASSERT_TRUE(graph_batch) << graph_batch.error().message;
    ASSERT_EQ(graph_batch->size(), 2U);
    const auto stable_graph = service.get_local_graph(stable_input.function.key);
    const auto changed_graph = service.get_local_graph(changed_input.function.key);
    ASSERT_TRUE(stable_graph);
    ASSERT_TRUE(changed_graph);

    const auto find_self_call = [](const GlobalDfgLocalGraph& graph, const std::uint64_t entry) {
        return std::ranges::find_if(graph.call_boundaries, [&](const auto& call) {
            return call.kind == GlobalDfgCallKind::direct && call.direct_target == entry;
        });
    };
    const auto stable_call = find_self_call(**stable_graph, stable_entry);
    const auto changed_call = find_self_call(**changed_graph, changed_entry);
    ASSERT_NE(stable_call, (*stable_graph)->call_boundaries.end());
    ASSERT_NE(changed_call, (*changed_graph)->call_boundaries.end());
    const auto stable_store = std::ranges::find_if((*stable_graph)->memory_accesses, [&](const auto& access) {
        return access.is_write && access.normalized_base == rdi && access.normalized_offset == 8;
    });
    ASSERT_NE(stable_store, (*stable_graph)->memory_accesses.end())
        << "The positive fixture must normalize RDI+8 as one exact symbolic memory range.";

    GlobalDfgLocation stable_field{storage("unique", stable_entry + 0x100U, 4U), true, memory_space("ram")};
    stable_field.memory_base = rdi;
    stable_field.memory_offset = 8;
    GlobalDfgQueryPolicy shallow_policy;
    shallow_policy.maximum_call_depth = 1U;
    const auto stable_result = service.resolve_call_output(stable_call->id, stable_field, shallow_policy);
    ASSERT_TRUE(stable_result) << stable_result.error().message;
    EXPECT_TRUE(stable_result->has_unresolved_remainder)
        << "The solver must preserve an Unknown frontier for recursion without a termination proof.";
    const auto stable_constant = std::ranges::find_if(stable_result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == stable_value;
    });
    ASSERT_NE(stable_constant, stable_result->alternatives.end())
        << "The exact pointer-relative STORE is a grounded concrete recursive alternative.";
    EXPECT_EQ(stable_constant->certainty, GlobalDfgProofState::may);
    EXPECT_TRUE(std::ranges::any_of(stable_constant->provenance, [&](const auto& reference) {
        return reference.function == stable_input.function.key && reference.is_operation &&
               reference.id == stable_call->operation;
    }));
    EXPECT_TRUE(std::ranges::any_of(stable_constant->provenance, [&](const auto& reference) {
        return reference.function == stable_input.function.key && reference.is_operation &&
               reference.id == stable_store->operation;
    })) << "The summary must retain the exact pointer-relative STORE provenance.";

    GlobalDfgLocation changed_field{storage("unique", changed_entry + 0x100U, 4U), true, memory_space("ram")};
    changed_field.memory_base = rdi;
    changed_field.memory_offset = 8;
    const auto changed_result = service.resolve_call_output(changed_call->id, changed_field, shallow_policy);
    ASSERT_TRUE(changed_result) << changed_result.error().message;
    EXPECT_TRUE(changed_result->has_unresolved_remainder)
        << "A reassigned pointer must keep the recursive memory path incomplete.";
    const auto changed_constant = std::ranges::find_if(changed_result->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == changed_value;
    });
    ASSERT_NE(changed_constant, changed_result->alternatives.end());
    EXPECT_EQ(changed_constant->certainty, GlobalDfgProofState::must)
        << "The write is exact only on its explicit nonzero-RDX branch; it does not close the result's Unknown route.";
    EXPECT_NE(changed_constant->guard.find("register:16:8 != const:0:8"), std::string::npos)
        << "The concrete write remains confined to the branch where the alternate pointer is nonzero.";

    const auto captured_spans = spans.snapshot_spans();
    const auto symbolic_summary = std::ranges::find_if(captured_spans, [](const auto& span) {
        if (span.name != "global_dfg.solve_grounded_recursive_memory_component" || span.outcome != "partial")
            return false;
        const auto has_string_attribute = [&](std::string_view key, std::string_view expected) {
            return std::ranges::any_of(span.attributes, [&](const auto& attribute) {
                return attribute.key == key && std::holds_alternative<std::string>(attribute.value) &&
                       std::get<std::string>(attribute.value) == expected;
            });
        };
        return has_string_attribute("recode.global_dfg.recursive_memory.query_address_kind",
                                    "symbolic_argument_base_range") &&
               has_string_attribute("recode.global_dfg.recursive_memory.outcome", "partial_frontier");
    });
    ASSERT_NE(symbolic_summary, captured_spans.end())
        << "The stable pointer-relative query should use the symbolic recursive-memory summary.";
    const auto rejected_changed_base = std::ranges::find_if(captured_spans, [](const auto& span) {
        if (span.name != "global_dfg.recursive_memory_summary_preflight" || span.outcome != "rejected")
            return false;
        return std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.global_dfg.recursive_memory.preflight_rejection" &&
                   std::holds_alternative<std::string>(attribute.value) &&
                   std::get<std::string>(attribute.value) == "base_is_not_unchanged_entry_value";
        });
    });
    ASSERT_NE(rejected_changed_base, captured_spans.end())
        << "The reassigned RDI must be rejected as a stable recursive entry base.";
    const auto span_attribute = [&](std::string_view key) {
        return std::ranges::find(symbolic_summary->attributes, key, &telemetry::Field::key);
    };
    const auto fixed_point_iterations = span_attribute(
        "recode.global_dfg.recursive_memory.fixed_point_iteration_count");
    ASSERT_NE(fixed_point_iterations, symbolic_summary->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(fixed_point_iterations->value));
    EXPECT_EQ(std::get<std::int64_t>(fixed_point_iterations->value), 2);
    const auto cycle_reason = span_attribute("recode.global_dfg.recursive_memory.incomplete_reason");
    ASSERT_NE(cycle_reason, symbolic_summary->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(cycle_reason->value));
    EXPECT_EQ(std::get<std::string>(cycle_reason->value), "recursive_memory_cycle_frontier");
    EXPECT_EQ(std::ranges::count_if(captured_spans, [](const auto& span) {
        return span.name == "global_dfg.solve_grounded_recursive_memory_component" &&
               span.outcome == "partial" &&
               std::ranges::any_of(span.attributes, [](const auto& attribute) {
                   return attribute.key == "recode.global_dfg.recursive_memory.query_address_kind" &&
                          std::holds_alternative<std::string>(attribute.value) &&
                          std::get<std::string>(attribute.value) == "symbolic_argument_base_range";
               });
    }), 1U) << "The reassigned-pointer query must not qualify for the stable-base summary.";
    const auto constant_value = std::ranges::find_if((*stable_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::constant && value.constant_value == stable_value;
    });
    ASSERT_NE(constant_value, (*stable_graph)->values.end());
    const auto field_address_value = std::ranges::find_if((*stable_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output &&
               value.storage == std::optional<StorageLocation>{stable_field_address};
    });
    ASSERT_NE(field_address_value, (*stable_graph)->values.end());
    ASSERT_TRUE(field_address_value->defining_operation);
    const GlobalDfgSliceOrigin field_address_origin{
        stable_input.function.key, field_address_value->id, false, (*stable_graph)->graph_version};
    const auto field_address_inputs = service.backward_slice(field_address_origin);
    EXPECT_TRUE(std::ranges::any_of(field_address_inputs.nodes, [&](const auto& node) {
        return node.function == stable_input.function.key && node.is_operation &&
               node.id == *field_address_value->defining_operation;
    })) << "The backward address traversal must expose RDI+8 computation.";
    const auto stable_pointer_entry = std::ranges::find_if((*stable_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rdi;
    });
    ASSERT_NE(stable_pointer_entry, (*stable_graph)->values.end());
    EXPECT_TRUE(std::ranges::any_of(field_address_inputs.nodes, [&](const auto& node) {
        return node.function == stable_input.function.key && !node.is_operation &&
               node.id == stable_pointer_entry->id;
    })) << "The preserved RDI call effect must reconnect to the materialized function-entry value.";
    const auto stable_pointer_call_effect = std::ranges::find_if((*stable_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.call_site == stable_call->id &&
               value.storage == rdi;
    });
    ASSERT_NE(stable_pointer_call_effect, (*stable_graph)->values.end());
    EXPECT_TRUE(std::ranges::any_of(field_address_inputs.edges, [&](const auto& edge) {
        return edge.dependency == GlobalDfgNodeRef{stable_input.function.key, (*stable_graph)->graph_version,
                                                   stable_pointer_entry->id, false} &&
               edge.dependent == GlobalDfgNodeRef{stable_input.function.key, (*stable_graph)->graph_version,
                                                   stable_pointer_call_effect->id, false} &&
               edge.kind == GlobalDfgEdgeKind::call_effect && edge.certainty == GlobalDfgProofState::may;
    })) << "The traversal must retain the guarded preserved-register relation with its MAY route certainty.";
    EXPECT_FALSE(std::ranges::any_of(field_address_inputs.frontiers, [](const auto& frontier) {
        return frontier.reason == "preserved_input_lookup_incomplete";
    })) << "A materialized local entry must not be reported as an unresolved preserved-input lookup.";
    EXPECT_TRUE(field_address_inputs.incomplete);
    EXPECT_EQ(field_address_inputs.incomplete_reason, "call_depth_budget")
        << "The recursive caller route must stop at the configured depth instead of appearing fully closed.";
    const auto field_address_consumers = service.forward_slice(field_address_origin);
    const auto stable_store_operation = std::ranges::find_if((*stable_graph)->memory_accesses, [&](const auto& access) {
        return access.operation == stable_store->operation;
    });
    ASSERT_NE(stable_store_operation, (*stable_graph)->memory_accesses.end());
    EXPECT_TRUE(std::ranges::any_of(field_address_consumers.nodes, [&](const auto& node) {
        return node.function == stable_input.function.key && node.is_operation &&
               node.id == stable_store_operation->operation;
    })) << "The forward address traversal must reach the exact field STORE.";
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        GlobalDfgSliceOrigin{stable_input.function.key, constant_value->id, false, (*stable_graph)->graph_version},
        field_address_origin};
    report::verify_function_report(
        service, "RecursiveSymbolicFieldSummaryRequiresStablePointerArgument",
        "Two self-recursive helpers write a four-byte field through an object pointer. The first uses a fixture ABI "
        "with its object in callee-preserved RDI, so the exact entry pointer remains valid across recursion and "
        "Global DFG derives a grounded pointer-relative write alternative while retaining the unbounded frontier. "
        "The second rewrites RDI from RDX before its recursive call; "
        "its same-register field spelling must not qualify for that summary.",
        {{stable_input, *stable_graph,
          {{"register:0x38:8", "stable object pointer"}, {"unique:0x20:1", "base-case predicate"}},
          R"c(uint32_t recursive_field_stable(uint32_t *object) {
    if (object == nullptr) return 0;
    // No pointer arithmetic changes the recursive ABI input.
    recursive_field_stable(object);
    *(uint32_t *)((char *)object + 8) = 0x99;
    return 0;
})c"},
         {changed_input, *changed_graph,
          {{"register:0x38:8", "reassigned object pointer"}, {"register:0x10:8", "alternate pointer"}},
          R"c(uint32_t recursive_field_changed(uint32_t *object, uint32_t *other) {
    if (other == nullptr) return 0;
    object = other;
    recursive_field_changed(object);
    *(uint32_t *)((char *)object + 8) = 0xe1;
    return 0;
})c"}},
        {"The stable function's memory summary is keyed by the exact argument base and +8 byte displacement.",
         "The stable recursive write remains MAY because the activation cycle is unbounded.",
         "The changed-base helper fails the unchanged-entry proof. Its 0xe1 write remains guarded by nonzero RDX, while an Unknown remainder keeps the whole query incomplete.",
         "The report shows both Low P-code graphs, follows the stored constant to its STORE, and traces the computed RDI+8 address backward to its inputs and forward to the STORE."},
        false, {}, {}, traversal_origins);
}

/// Verifies one exact object pointer can be carried through a multi-function recursive memory cycle only when every
/// member's ABI and preserved-register route proves the same entry pointer; an in-cycle pointer reassignment must
/// keep the field summary conservative.
TEST(GlobalDfgLowPcodeReports, MutualRecursiveSymbolicFieldSummaryRequiresStableArgumentAcrossEveryMember) {
    constexpr std::uint64_t stable_a_entry = 0x13ba0U;
    constexpr std::uint64_t stable_b_entry = 0x13c20U;
    constexpr std::uint64_t changed_a_entry = 0x13ca0U;
    constexpr std::uint64_t changed_b_entry = 0x13d20U;
    constexpr std::uint64_t stable_caller_entry = 0x13da0U;
    constexpr std::uint64_t changed_caller_entry = 0x13e20U;
    constexpr std::uint64_t stable_a_value = 0xa1U;
    constexpr std::uint64_t stable_b_value = 0xb2U;
    constexpr std::uint64_t changed_b_value = 0xe1U;
    const auto object_pointer = storage("register", 0x38U, 8U);
    const auto alternate_pointer = storage("register", 0x10U, 8U);

    const auto profile_result = microsoft_x64_test_profile();
    ASSERT_TRUE(profile_result) << profile_result.error().message;
    ASSERT_TRUE(profile_result->has_value());
    auto test_profile = **profile_result;
    const auto first_integer_argument = std::ranges::find_if(
        test_profile.argument_register_slots, [](const auto& slot) {
            return slot.ordinal == 0U && slot.value_class == AbiValueClass::integer_or_pointer;
        });
    ASSERT_NE(first_integer_argument, test_profile.argument_register_slots.end());
    first_integer_argument->storage = object_pointer;
    test_profile.id = "test-x64-rdi-preserved-recursive-object.v1";
    test_profile.compiler_spec_id = "test-x64-rdi-preserved-recursive-object";
    const auto valid_test_profile = validate_abi_calling_convention_profile(test_profile);
    ASSERT_TRUE(valid_test_profile) << valid_test_profile.error().message;

    const auto make_member = [&](std::string name, std::uint64_t entry, std::uint64_t target,
                                 std::uint64_t store_value, bool replace_pointer) {
        LowPcodeFixture member{std::move(name), entry};
        const auto condition = storage("unique", entry + 0x20U, 1U);
        const auto adjacent_field_address = storage("unique", entry + 0x24U, 8U);
        const auto field_address = storage("unique", entry + 0x28U, 8U);
        const auto split_low_address = storage("unique", entry + 0x30U, 8U);
        const auto split_high_address = storage("unique", entry + 0x38U, 8U);
        const auto split_high_input = storage("unique", entry + 0x18U, 4U);
        const auto split_high_source = storage("unique", entry + 0x1cU, 4U);
        member.emit(operation(PcodeOpcode::subpiece, split_high_input,
                             {alternate_pointer, storage("const", 0U, 4U)}));
        member.emit(operation(PcodeOpcode::int_add, split_high_source,
                              {split_high_input, storage("const", 1U, 4U)}));
        member.emit(operation(PcodeOpcode::int_equal, condition,
                             {alternate_pointer, storage("const", 0U, 8U)}));
        member.cbranch("base_case", condition);
        if (replace_pointer)
            member.emit(operation(PcodeOpcode::copy, object_pointer, {alternate_pointer}));
        member.call(target);
        member.emit(operation(PcodeOpcode::int_add, adjacent_field_address,
                             {object_pointer, storage("const", 0U, 8U)}));
        member.emit(operation(PcodeOpcode::store, std::nullopt,
                             {storage("const", 1U, 8U), adjacent_field_address,
                              storage("const", 0x5cU, 4U)}, memory_space("ram")));
        member.emit(operation(PcodeOpcode::int_add, field_address,
                             {object_pointer, storage("const", 8U, 8U)}));
        member.emit(operation(PcodeOpcode::store, std::nullopt,
                             {storage("const", 1U, 8U), field_address,
                              storage("const", store_value, 4U)}, memory_space("ram")));
        member.emit(operation(PcodeOpcode::int_add, split_low_address,
                             {object_pointer, storage("const", 0x10U, 8U)}));
        member.emit(operation(PcodeOpcode::store, std::nullopt,
                             {storage("const", 1U, 8U), split_low_address,
                              storage("const", 0x11223344U, 4U)}, memory_space("ram")));
        member.emit(operation(PcodeOpcode::int_add, split_high_address,
                             {object_pointer, storage("const", 0x14U, 8U)}));
        member.emit(operation(PcodeOpcode::store, std::nullopt,
                             {storage("const", 1U, 8U), split_high_address,
                              split_high_source}, memory_space("ram")));
        member.return_from_function();
        member.label("base_case");
        member.return_from_function();
        auto input = member.finish();
        input.calling_convention_profile = test_profile;
        return input;
    };
    const auto make_caller = [&](std::string name, std::uint64_t entry, std::uint64_t target) {
        LowPcodeFixture caller{std::move(name), entry};
        const auto field_address = storage("unique", entry + 0x20U, 8U);
        caller.emit(operation(PcodeOpcode::int_add, field_address,
                             {object_pointer, storage("const", 8U, 8U)}));
        caller.emit(operation(PcodeOpcode::store, std::nullopt,
                             {storage("const", 1U, 8U), field_address,
                              storage("const", 0x77U, 4U)}, memory_space("ram")));
        caller.call(target);
        caller.return_from_function();
        auto input = caller.finish();
        input.calling_convention_profile = test_profile;
        return input;
    };

    const auto stable_a_input =
        make_member("mutual_symbolic_memory_A", stable_a_entry, stable_b_entry, stable_a_value, false);
    const auto stable_b_input =
        make_member("mutual_symbolic_memory_B", stable_b_entry, stable_a_entry, stable_b_value, false);
    const auto changed_a_input =
        make_member("mutual_symbolic_memory_changed_A", changed_a_entry, changed_b_entry, stable_a_value, false);
    const auto changed_b_input = make_member("mutual_symbolic_memory_changed_B", changed_b_entry, changed_a_entry,
                                             changed_b_value, true);
    const auto stable_caller_input = make_caller("mutual_symbolic_memory_caller", stable_caller_entry,
                                                 stable_b_entry);
    const auto changed_caller_input = make_caller("mutual_symbolic_memory_changed_caller", changed_caller_entry,
                                                  changed_b_entry);

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const std::array inputs{stable_a_input, stable_b_input, changed_a_input, changed_b_input,
                            stable_caller_input, changed_caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published) << published.error().message;
    ASSERT_EQ(published->size(), inputs.size());
    const auto stable_a_graph = service.get_local_graph(stable_a_input.function.key);
    const auto stable_b_graph = service.get_local_graph(stable_b_input.function.key);
    const auto changed_a_graph = service.get_local_graph(changed_a_input.function.key);
    const auto changed_b_graph = service.get_local_graph(changed_b_input.function.key);
    const auto stable_caller_graph = service.get_local_graph(stable_caller_input.function.key);
    const auto changed_caller_graph = service.get_local_graph(changed_caller_input.function.key);
    ASSERT_TRUE(stable_a_graph);
    ASSERT_TRUE(stable_b_graph);
    ASSERT_TRUE(changed_a_graph);
    ASSERT_TRUE(changed_b_graph);
    ASSERT_TRUE(stable_caller_graph);
    ASSERT_TRUE(changed_caller_graph);
    const auto* stable_a_call = find_direct_call(**stable_a_graph, stable_b_entry);
    const auto* stable_b_call = find_direct_call(**stable_b_graph, stable_a_entry);
    const auto* changed_a_call = find_direct_call(**changed_a_graph, changed_b_entry);
    const auto* changed_b_call = find_direct_call(**changed_b_graph, changed_a_entry);
    const auto* stable_caller_call = find_direct_call(**stable_caller_graph, stable_b_entry);
    const auto* changed_caller_call = find_direct_call(**changed_caller_graph, changed_b_entry);
    ASSERT_NE(stable_a_call, nullptr);
    ASSERT_NE(stable_b_call, nullptr);
    ASSERT_NE(changed_a_call, nullptr);
    ASSERT_NE(changed_b_call, nullptr);
    ASSERT_NE(stable_caller_call, nullptr);
    ASSERT_NE(changed_caller_call, nullptr);
    GlobalDfgLocation field{storage("unique", 0x13f00U, 4U), true, memory_space("ram")};
    field.memory_base = object_pointer;
    field.memory_offset = 8;
    GlobalDfgQueryPolicy shallow_policy;
    shallow_policy.maximum_call_depth = 1U;
    const auto stable_result = service.resolve_call_output(stable_caller_call->id, field, shallow_policy);
    ASSERT_TRUE(stable_result) << stable_result.error().message;
    EXPECT_TRUE(stable_result->has_unresolved_remainder)
        << "Even a grounded finite write does not prove termination of the recursive activation chain.";
    EXPECT_EQ(stable_result->incomplete_reason, "recursive_memory_cycle_frontier");
    const auto stable_root_write = std::ranges::find_if(stable_result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == stable_b_value;
    });
    ASSERT_NE(stable_root_write, stable_result->alternatives.end())
        << "The queried root is B, so its final post-call field STORE is the concrete recursive alternative.";
    EXPECT_EQ(stable_root_write->certainty, GlobalDfgProofState::may);
    EXPECT_TRUE(std::ranges::any_of(stable_result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == 0x77U;
    })) << "The SCC's grounded entry-memory route must resolve to the caller's exact field STORE.";
    EXPECT_FALSE(std::ranges::any_of(stable_result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == stable_a_value;
    })) << "A's nested write is overwritten by B's exact root continuation.";
    EXPECT_TRUE(std::ranges::any_of(stable_root_write->provenance, [&](const auto& reference) {
        return reference.function == stable_b_input.function.key && reference.id == stable_b_call->operation;
    }));
    const auto stable_store = std::ranges::find_if((*stable_b_graph)->memory_accesses, [&](const auto& access) {
        return access.is_write && access.normalized_base == object_pointer && access.normalized_offset == 8;
    });
    ASSERT_NE(stable_store, (*stable_b_graph)->memory_accesses.end());
    EXPECT_TRUE(std::ranges::any_of(stable_root_write->provenance, [&](const auto& reference) {
        return reference.function == stable_b_input.function.key && reference.id == stable_store->operation;
    }));
    GlobalDfgLocation wider_partial_query{storage("unique", 0x13f08U, 8U), true, memory_space("ram")};
    wider_partial_query.memory_base = object_pointer;
    wider_partial_query.memory_offset = 4;
    const auto wider_partial_result = service.resolve_call_output(
        stable_caller_call->id, wider_partial_query, shallow_policy);
    ASSERT_TRUE(wider_partial_result) << wider_partial_result.error().message;
    EXPECT_TRUE(wider_partial_result->has_unresolved_remainder)
        << "A four-byte store that overlaps only half of an eight-byte query cannot become a whole-value fact.";
    EXPECT_TRUE(std::ranges::any_of(wider_partial_result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    })) << "The uncovered bytes in the wider query must retain an Unknown entry-memory alternative.";
    EXPECT_FALSE(std::ranges::any_of(wider_partial_result->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.storage == std::optional<StorageLocation>{wider_partial_query.storage} &&
               alternative.certainty == GlobalDfgProofState::must;
    })) << "A partial overlap must not be represented as an exact eight-byte constant copy.";
    const auto stable_frontier = std::ranges::find_if(stable_result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown &&
               alternative.value.detail.find("recursive memory SCC") != std::string::npos;
    });
    ASSERT_NE(stable_frontier, stable_result->alternatives.end());
    EXPECT_TRUE(std::ranges::any_of(stable_frontier->provenance, [&](const auto& reference) {
        return reference.function == stable_a_input.function.key && reference.id == stable_a_call->operation;
    }));
    EXPECT_TRUE(std::ranges::any_of(stable_frontier->provenance, [&](const auto& reference) {
        return reference.function == stable_b_input.function.key && reference.id == stable_b_call->operation;
    }));

    const auto changed_result = service.resolve_call_output(changed_caller_call->id, field, shallow_policy);
    ASSERT_TRUE(changed_result) << changed_result.error().message;
    EXPECT_TRUE(changed_result->has_unresolved_remainder)
        << "Changing RDI to a different formal in one SCC member must not prove object identity around the cycle.";
    EXPECT_TRUE(std::ranges::any_of(changed_result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    })) << "The changed pointer route must retain an explicit Unknown for possible aliasing.";
    const auto changed_write = std::ranges::find_if(changed_result->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == changed_b_value;
    });
    if (changed_write != changed_result->alternatives.end())
        EXPECT_EQ(changed_write->certainty, GlobalDfgProofState::may)
            << "The alternate pointer can alias the queried object but is not proven identical to it.";
    const auto changed_store = std::ranges::find_if((*changed_b_graph)->memory_accesses, [](const auto& access) {
        return access.is_write && access.normalized_offset == 8;
    });
    ASSERT_NE(changed_store, (*changed_b_graph)->memory_accesses.end());
    const GlobalDfgProgramPoint after_changed_store{
        changed_store->operation, GlobalDfgPointPosition::after, (*changed_b_graph)->graph_version};
    GlobalDfgLocation current_pointer_field{field.storage, true, memory_space("ram")};
    current_pointer_field.memory_base = object_pointer;
    current_pointer_field.memory_offset = 8;
    const auto current_pointer_value = service.resolve_value_at(
        changed_b_input.function.key, after_changed_store, current_pointer_field);
    ASSERT_TRUE(current_pointer_value);
    EXPECT_TRUE(std::ranges::any_of(current_pointer_value->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == changed_b_value &&
               alternative.certainty == GlobalDfgProofState::must;
    })) << "At this point RDI denotes its reassigned current value, so its own field write is exact.";
    auto original_entry_pointer_field = current_pointer_field;
    original_entry_pointer_field.memory_base_is_entry_value = true;
    const auto original_entry_value = service.resolve_value_at(
        changed_b_input.function.key, after_changed_store, original_entry_pointer_field);
    ASSERT_TRUE(original_entry_value);
    EXPECT_TRUE(original_entry_value->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(original_entry_value->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    })) << "The original entry object remains distinct from the reassigned RDI value.";
    EXPECT_FALSE(std::ranges::any_of(original_entry_value->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == changed_b_value &&
               alternative.certainty == GlobalDfgProofState::must;
    })) << "An entry-relative query cannot reuse the exact current-RDI result from the query cache.";
    auto captured_spans = spans.snapshot_spans();
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const auto& span) {
        if (span.name != "global_dfg.memory_entry_base_proof")
            return false;
        return std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.global_dfg.memory_entry_base.proof_status" &&
                   std::holds_alternative<std::string>(attribute.value) &&
                   std::get<std::string>(attribute.value) == "entry_pointer_root_mismatch";
        });
    })) << "The reassigned store must expose the different entry-pointer root that blocked an exact alias.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const auto& span) {
        if (span.name != "global_dfg.memory_entry_base_call_effect_proof")
            return false;
        const bool accepted_preserved_call = std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.global_dfg.memory_entry_base.call_effect_rejection" &&
                   std::holds_alternative<std::string>(attribute.value) &&
                   std::get<std::string>(attribute.value) == "none";
        });
        const bool resolved_alternate_root = std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.global_dfg.memory_entry_base.call_effect_root" &&
                   std::holds_alternative<std::string>(attribute.value) &&
                   std::get<std::string>(attribute.value) == "register:16:8";
        });
        return accepted_preserved_call && resolved_alternate_root;
    })) << "The call-effect proof must follow the preserved RDI result back to the RDX copy source.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const auto& span) {
        if (span.name != "global_dfg.solve_grounded_recursive_memory_component")
            return false;
        const bool symbolic_range = std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.global_dfg.recursive_memory.query_address_kind" &&
                   std::holds_alternative<std::string>(attribute.value) &&
                   std::get<std::string>(attribute.value) == "symbolic_argument_base_range";
        });
        const bool both_members_proven = std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.global_dfg.recursive_memory.stable_symbolic_base_member_count" &&
                   std::holds_alternative<std::int64_t>(attribute.value) &&
                   std::get<std::int64_t>(attribute.value) == 2;
        });
        return symbolic_range && both_members_proven;
    })) << "The stable two-member cycle should use the symbolic summary after proving both member bases.";
    const auto stable_symbolic_summary = std::ranges::find_if(captured_spans, [](const auto& span) {
        if (span.name != "global_dfg.solve_grounded_recursive_memory_component")
            return false;
        const bool symbolic_range = std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.global_dfg.recursive_memory.query_address_kind" &&
                   std::holds_alternative<std::string>(attribute.value) &&
                   std::get<std::string>(attribute.value) == "symbolic_argument_base_range";
        });
        const bool two_member_component = std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.global_dfg.recursive_memory.component_member_count" &&
                   std::holds_alternative<std::int64_t>(attribute.value) &&
                   std::get<std::int64_t>(attribute.value) == 2;
        });
        return symbolic_range && two_member_component;
    });
    ASSERT_NE(stable_symbolic_summary, captured_spans.end());
    const auto disjoint_stores = std::ranges::find(
        stable_symbolic_summary->attributes, "recode.global_dfg.recursive_memory.disjoint_store_count",
        &telemetry::Field::key);
    ASSERT_NE(disjoint_stores, stable_symbolic_summary->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(disjoint_stores->value));
    EXPECT_EQ(std::get<std::int64_t>(disjoint_stores->value), 6)
        << "Each SCC member's writes to object+0, object+0x10, and object+0x14 must be proven disjoint from the queried object+8 field.";
    EXPECT_GE(std::ranges::count_if(captured_spans, [](const auto& span) {
        if (span.name != "global_dfg.recursive_memory_symbolic_base_proof")
            return false;
        const bool proven_reason = std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.global_dfg.recursive_memory.pointer_proof_rejection" &&
                   std::holds_alternative<std::string>(attribute.value) &&
                   std::get<std::string>(attribute.value) == "none";
        });
        const bool entry_match = std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.global_dfg.recursive_memory.pointer_proof_local_entry_matches" &&
                   std::holds_alternative<bool>(attribute.value) && std::get<bool>(attribute.value);
        });
        return proven_reason && entry_match;
    }), 2) << "Both member-level symbolic-base proofs must be visible and successful.";
    GlobalDfgLocation split_field_query{storage("unique", 0x13f10U, 8U), true, memory_space("ram")};
    split_field_query.memory_base = object_pointer;
    split_field_query.memory_offset = 0x10;
    const auto split_field_result = service.resolve_call_output(
        stable_caller_call->id, split_field_query, shallow_policy);
    ASSERT_TRUE(split_field_result) << split_field_result.error().message;
    captured_spans = spans.snapshot_spans();
    EXPECT_TRUE(split_field_result->has_unresolved_remainder)
        << "The recursive activation frontier remains open even when the finite write fully covers these bytes.";
    const auto split_field = std::ranges::find_if(
        split_field_result->alternatives, [](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::memory_result &&
                   alternative.value.memory_components.size() == 2U;
        });
    ASSERT_NE(split_field, split_field_result->alternatives.end())
        << "Two adjacent four-byte stores must expose one complete ordered eight-byte source mapping.";
    EXPECT_EQ(split_field->certainty, GlobalDfgProofState::may);
    EXPECT_EQ(split_field->value.storage, std::optional<StorageLocation>{split_field_query.storage});
    EXPECT_EQ(split_field->value.memory_components[0].destination_byte_offset, 0U);
    EXPECT_EQ(split_field->value.memory_components[0].source_byte_offset, 0U);
    EXPECT_EQ(split_field->value.memory_components[0].size_bytes, 4U);
    EXPECT_EQ(split_field->value.memory_components[1].destination_byte_offset, 4U);
    EXPECT_EQ(split_field->value.memory_components[1].source_byte_offset, 0U);
    EXPECT_EQ(split_field->value.memory_components[1].size_bytes, 4U);
    const auto split_low_value = std::ranges::find_if((*stable_b_graph)->values, [&](const auto& value) {
        return value.id == split_field->value.memory_components[0].source_value.id;
    });
    const auto split_high_value = std::ranges::find_if((*stable_b_graph)->values, [&](const auto& value) {
        return value.id == split_field->value.memory_components[1].source_value.id;
    });
    ASSERT_NE(split_low_value, (*stable_b_graph)->values.end());
    ASSERT_NE(split_high_value, (*stable_b_graph)->values.end());
    EXPECT_EQ(split_low_value->constant_value, 0x11223344U);
    EXPECT_EQ(split_high_value->kind, GlobalDfgValueKind::operation_output);
    ASSERT_TRUE(split_high_value->defining_operation);
    const auto split_high_operation = std::ranges::find_if((*stable_b_graph)->operations, [&](const auto& operation) {
        return operation.id == *split_high_value->defining_operation;
    });
    ASSERT_NE(split_high_operation, (*stable_b_graph)->operations.end());
    EXPECT_EQ(split_high_operation->low_pcode.opcode, PcodeOpcode::int_add);
    ASSERT_EQ(split_high_operation->low_pcode.inputs.size(), 2U);
    EXPECT_EQ(split_high_operation->low_pcode.inputs[0], storage("unique", stable_b_entry + 0x18U, 4U));
    EXPECT_EQ(split_high_operation->low_pcode.inputs[1], storage("const", 1U, 4U));
    ASSERT_EQ(split_high_operation->inputs.size(), 2U);
    const auto split_high_input_value = std::ranges::find_if(
        (*stable_b_graph)->values, [&](const auto& value) {
            return value.id == split_high_operation->inputs[0];
        });
    ASSERT_NE(split_high_input_value, (*stable_b_graph)->values.end());
    ASSERT_TRUE(split_high_input_value->defining_operation);
    const auto split_high_input_operation = std::ranges::find_if(
        (*stable_b_graph)->operations, [&](const auto& operation) {
            return operation.id == *split_high_input_value->defining_operation;
        });
    ASSERT_NE(split_high_input_operation, (*stable_b_graph)->operations.end());
    EXPECT_EQ(split_high_input_operation->low_pcode.opcode, PcodeOpcode::subpiece);
    ASSERT_EQ(split_high_input_operation->low_pcode.inputs.size(), 2U);
    EXPECT_EQ(split_high_input_operation->low_pcode.inputs[0], storage("register", 0x10U, 8U));
    EXPECT_EQ(split_high_input_operation->low_pcode.inputs[1], storage("const", 0U, 4U));
    EXPECT_TRUE(std::ranges::all_of(split_field->value.memory_components, [&](const auto& component) {
        return component.source_value.function == stable_b_input.function.key &&
               component.source_store && component.source_store->function == stable_b_input.function.key;
    })) << "The composed sources and STORE provenance must stay rooted in the queried member's activation route.";
    EXPECT_FALSE(std::ranges::any_of(split_field_result->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.storage == std::optional<StorageLocation>{split_field_query.storage} &&
               alternative.certainty == GlobalDfgProofState::must;
    })) << "A composed byte map must not be reinterpreted as an exact scalar constant.";
    const auto split_summary = std::ranges::find_if(captured_spans, [](const auto& span) {
        if (span.name != "global_dfg.solve_grounded_recursive_memory_component")
            return false;
        const auto offset = std::ranges::find(
            span.attributes, "recode.global_dfg.recursive_memory.query_byte_offset", &telemetry::Field::key);
        const auto width = std::ranges::find(
            span.attributes, "recode.global_dfg.recursive_memory.range_size_bytes", &telemetry::Field::key);
        return offset != span.attributes.end() && width != span.attributes.end() &&
               std::holds_alternative<std::int64_t>(offset->value) &&
               std::holds_alternative<std::int64_t>(width->value) &&
               std::get<std::int64_t>(offset->value) == 0x10 &&
               std::get<std::int64_t>(width->value) == 8;
    });
    ASSERT_NE(split_summary, captured_spans.end());
    const auto accepted_fragments = std::ranges::find(
        split_summary->attributes, "recode.global_dfg.recursive_memory.fragment_store_accepted_count",
        &telemetry::Field::key);
    ASSERT_NE(accepted_fragments, split_summary->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(accepted_fragments->value));
    EXPECT_EQ(std::get<std::int64_t>(accepted_fragments->value), 4)
        << "Both four-byte fragments in each recursive member should be retained in the composed byte map.";
    EXPECT_EQ(std::ranges::count_if(captured_spans, [](const auto& span) {
        if (span.name != "global_dfg.recursive_memory_store_source_proof")
            return false;
        const bool proven = std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.result" && std::holds_alternative<std::string>(attribute.value) &&
                   std::get<std::string>(attribute.value) == "proven";
        });
        const bool no_rejection = std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.global_dfg.recursive_memory.source_rejection" &&
                   std::holds_alternative<std::string>(attribute.value) && std::get<std::string>(attribute.value) == "none";
        });
        return proven && no_rejection;
    }), 2) << "Each recursive member must expose an accepted pure pre-call source proof for its computed fragment.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const auto& span) {
        if (span.name != "global_dfg.recursive_memory_symbolic_base_proof")
            return false;
        return std::ranges::any_of(span.attributes, [](const auto& attribute) {
            return attribute.key == "recode.global_dfg.recursive_memory.pointer_proof_rejection" &&
                   std::holds_alternative<std::string>(attribute.value) &&
                   std::get<std::string>(attribute.value) == "base_is_not_unchanged_member_entry";
        });
    })) << "The altered member must emit an explicit reason for rejecting the symbolic field proof.";

    const auto address_value = std::ranges::find_if((*stable_b_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output &&
               value.storage == std::optional<StorageLocation>{storage("unique", stable_b_entry + 0x28U, 8U)};
    });
    ASSERT_NE(address_value, (*stable_b_graph)->values.end());
    ASSERT_TRUE(address_value->defining_operation);
    const GlobalDfgSliceOrigin address_origin{stable_b_input.function.key, address_value->id, false,
                                              (*stable_b_graph)->graph_version};
    const auto address_inputs = service.backward_slice(address_origin);
    EXPECT_TRUE(std::ranges::any_of(address_inputs.nodes, [&](const auto& node) {
        return node.function == stable_caller_input.function.key && !node.is_operation &&
               std::ranges::any_of((*stable_caller_graph)->values, [&](const auto& value) {
                   return value.id == node.id && value.kind == GlobalDfgValueKind::local_entry &&
                          value.storage == object_pointer;
               });
    })) << "Backward traversal must reach the caller's exact object-pointer entry through the SCC route.";
    EXPECT_TRUE(std::ranges::all_of(
        std::array{std::pair{stable_a_input.function.key, stable_a_call->operation},
                   std::pair{stable_b_input.function.key, stable_b_call->operation}},
        [&](const auto& expected) {
            return std::ranges::any_of(address_inputs.nodes, [&](const auto& node) {
                return node.function == expected.first && node.is_operation && node.id == expected.second;
            });
        })) << "Backward traversal must retain both call edges of the mutual recursion cycle.";
    EXPECT_TRUE(address_inputs.incomplete);
    EXPECT_EQ(address_inputs.incomplete_reason, "call_depth_budget")
        << "The report must expose the traversal bound at the recursive cycle instead of suggesting complete flow.";
    const auto address_consumers = service.forward_slice(address_origin);
    EXPECT_TRUE(std::ranges::any_of(address_consumers.nodes, [&](const auto& node) {
        return node.function == stable_b_input.function.key && node.is_operation &&
               node.id == stable_store->operation;
    })) << "The field address must traverse forward to B's exact STORE.";
    EXPECT_TRUE(address_consumers.incomplete);
    EXPECT_EQ(address_consumers.incomplete_reason, "unknown_store_aliases")
        << "A field address is not a complete alias proof for every possible store in the program.";
    const auto changed_address_value = std::ranges::find_if((*changed_b_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output &&
               value.storage == std::optional<StorageLocation>{storage("unique", changed_b_entry + 0x28U, 8U)};
    });
    ASSERT_NE(changed_address_value, (*changed_b_graph)->values.end());
    const GlobalDfgSliceOrigin changed_address_origin{changed_b_input.function.key, changed_address_value->id, false,
                                                      (*changed_b_graph)->graph_version};
    const auto changed_address_inputs = service.backward_slice(changed_address_origin);
    EXPECT_TRUE(std::ranges::any_of(changed_address_inputs.nodes, [&](const auto& node) {
        return node.function == changed_b_input.function.key && !node.is_operation &&
               std::ranges::any_of((*changed_b_graph)->values, [&](const auto& value) {
                   return value.id == node.id && value.kind == GlobalDfgValueKind::local_entry &&
                          value.storage == alternate_pointer;
               });
    })) << "Backward traversal of the reassigned field address must reveal the alternate-pointer entry.";
    const auto changed_address_consumers = service.forward_slice(changed_address_origin);
    EXPECT_TRUE(std::ranges::any_of(changed_address_consumers.nodes, [&](const auto& node) {
        return node.function == changed_b_input.function.key && node.is_operation &&
               node.id == changed_store->operation;
    })) << "Forward traversal of the reassigned field address must reach its STORE.";
    const std::vector<GlobalDfgSliceOrigin> traversal_origins{
        address_origin, changed_address_origin,
        GlobalDfgSliceOrigin{stable_b_input.function.key, split_low_value->id, false,
                             (*stable_b_graph)->graph_version},
        GlobalDfgSliceOrigin{stable_b_input.function.key, split_high_value->id, false,
                             (*stable_b_graph)->graph_version}};

    report::verify_function_report(
        service, "MutualRecursiveSymbolicFieldSummaryRequiresStableArgumentAcrossEveryMember",
        "Two disjoint two-function recursive cycles update a four-byte field at object+8 and write an eight-byte "
        "region at object+0x10 as two adjacent four-byte STOREs. The solver must prove unrelated ranges disjoint "
        "without confusing their shared pointer base, and must compose the two exact source fragments for an "
         "eight-byte query without inventing a scalar copy. The low fragment is constant and the high fragment is a "
         "pre-call computed SSA value, which is grounded only if its pure dependency chain is proven. Each caller seeds "
        "that exact field with 0x77. An additional eight-byte query at object+4 overlaps only half of the field "
        "write and must remain partial. In the positive cycle, "
        "both members use the exact same ABI profile: RDI is an integer/pointer argument and is preserved across "
         "the recursive CALL. Each function computes the high fragment as low32(RDX)+1 before branching, has an "
         "RDX == 0 base exit, and writes a distinct constant after its "
        "recursive call. The negative cycle rewrites RDI from RDX in one member. The analyzer may summarize the "
        "positive symbolic field route, but must reject object-identity propagation through the changed member and "
        "retain an explicit Unknown frontier for unbounded recursion.",
        {{stable_a_input, *stable_a_graph,
          {{"register:0x38:8", "stable object pointer"}, {"register:0x10:8", "base-case selector"}},
          R"c(void mutual_symbolic_A(Node *object, unsigned depth) {
    uint32_t computed_fragment = (uint32_t)depth + 1U;
    if (depth == 0) return;
    mutual_symbolic_B(object, depth);
    object->field_0x0 = 0x5c;
    object->field_0x8 = 0xA1;
    *(uint32_t *)((char *)object + 0x10) = 0x11223344;
    *(uint32_t *)((char *)object + 0x14) = computed_fragment;
})c"},
         {stable_b_input, *stable_b_graph,
          {{"register:0x38:8", "stable object pointer"}, {"register:0x10:8", "base-case selector"}},
          R"c(void mutual_symbolic_B(Node *object, unsigned depth) {
    uint32_t computed_fragment = (uint32_t)depth + 1U;
    if (depth == 0) return;
    mutual_symbolic_A(object, depth);
    object->field_0x0 = 0x5c;
    object->field_0x8 = 0xB2;
    *(uint32_t *)((char *)object + 0x10) = 0x11223344;
    *(uint32_t *)((char *)object + 0x14) = computed_fragment;
})c"},
         {changed_a_input, *changed_a_graph,
          {{"register:0x38:8", "object pointer"}, {"register:0x10:8", "alternate pointer"}},
          R"c(void mutual_symbolic_changed_A(Node *object, Node *other) {
    uint32_t computed_fragment = (uint32_t)(uintptr_t)other + 1U;
    if (other == 0) return;
    mutual_symbolic_changed_B(object, other);
    object->field_0x0 = 0x5c;
    object->field_0x8 = 0xA1;
    *(uint32_t *)((char *)object + 0x10) = 0x11223344;
    *(uint32_t *)((char *)object + 0x14) = computed_fragment;
})c"},
         {changed_b_input, *changed_b_graph,
          {{"register:0x38:8", "reassigned object pointer"}, {"register:0x10:8", "alternate pointer"}},
          R"c(void mutual_symbolic_changed_B(Node *object, Node *other) {
    uint32_t computed_fragment = (uint32_t)(uintptr_t)other + 1U;
    if (other == 0) return;
    object = other;
    mutual_symbolic_changed_A(object, other);
    object->field_0x0 = 0x5c;
    object->field_0x8 = 0xE1;
    *(uint32_t *)((char *)object + 0x10) = 0x11223344;
    *(uint32_t *)((char *)object + 0x14) = computed_fragment;
})c"},
         {stable_caller_input, *stable_caller_graph,
          {{"register:0x38:8", "caller object pointer"}, {"register:0x10:8", "forwarded selector"}},
          R"c(void mutual_symbolic_memory_caller(Node *object, unsigned selector) {
    object->field_0x8 = 0x77;
    mutual_symbolic_B(object, selector);
})c"},
         {changed_caller_input, *changed_caller_graph,
          {{"register:0x38:8", "caller object pointer"}, {"register:0x10:8", "alternate pointer"}},
          R"c(void mutual_symbolic_memory_changed_caller(Node *object, Node *other) {
    object->field_0x8 = 0x77;
    mutual_symbolic_changed_B(object, other);
})c"}},
        {"The positive cycle proves one identical argument profile and unchanged entry pointer in both members. Two object+0 stores are proven disjoint from the queried object+8 range.",
         "An eight-byte query at object+0x10 returns one MAY memory_result with two ordered source fragments: [0,4) from 0x11223344 and [4,8) from the pre-call INT_ADD(SUBPIECE(RDX, 0), 1), each linked to its exact STORE.",
         "A wider query that overlaps only half of the object+8 write remains Unknown and incomplete instead of being presented as a full-width exact value.",
         "The result rooted at B retains the caller seed 0x77 and B's final 0xB2 STORE, while excluding A's overwritten 0xA1 value.",
         "The call-cycle frontier remains Unknown because the fixture provides no ranking proof that recursion returns.",
         "The negative cycle changes RDI from another formal; a symbolic register spelling and matching +8 address do not prove that it is the same object.",
         "Traversal 4 starts at B's computed object+0x14 source. Backward traversal follows INT_ADD then SUBPIECE to the RDX entry value; forward traversal reaches the exact four-byte STORE.",
         std::format("The changed-pointer caller query remains incomplete ({}; {} Unknown alternative(s)); its 0x{:x} STORE is {} evidence, never a must-write to the original object.",
                     changed_result->incomplete_reason,
                     std::ranges::count_if(changed_result->alternatives, [](const auto& alternative) {
                         return alternative.value.kind == GlobalDfgValueKind::unknown;
                     }), changed_b_value,
                     changed_write == changed_result->alternatives.end()
                         ? "not independently enumerated as exact value"
                         : changed_write->certainty == GlobalDfgProofState::may ? "may-alias" : "non-may"),
         "At the local post-store point, a current-RDI query proves 0xE1, while the entry-RDI query remains Unknown; the two queries use distinct cache identities.",
         "Backward traversal reaches the caller's RDI entry through call-input and call-effect edges, then marks the recursive preserved-input frontier. Forward traversal reaches B's exact STORE and keeps an unknown-store-alias frontier."},
        false, {}, {}, traversal_origins);
}

/// Verifies a two-function recursive memory SCC composes exact post-call stores while retaining the caller seed and
/// an explicit frontier for the unbounded activation chain.
TEST(GlobalDfgLowPcodeReports, MutualRecursiveMemoryWritesComposeAtTheRootContinuation) {
    constexpr std::uint64_t first_entry = 0x13c00U;
    constexpr std::uint64_t second_entry = 0x13d00U;
    constexpr std::uint64_t caller_entry = 0x13e00U;
    constexpr std::uint64_t shared_slot = 0x7840U;
    constexpr std::uint64_t initial_value = 0x77U;
    constexpr std::uint64_t first_value = 0xa1U;
    constexpr std::uint64_t second_value = 0xb2U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto first_condition = storage("unique", first_entry + 0x20U, 1U);
    const auto second_condition = storage("unique", second_entry + 0x20U, 1U);
    const auto loaded = storage("unique", caller_entry + 0x28U, 4U);
    const auto memory_location = GlobalDfgLocation{storage("const", shared_slot, 4U), true,
                                                   AddressSpaceId{"ram"}};

    LowPcodeFixture first{"mutual_memory_A", first_entry};
    first.emit(operation(PcodeOpcode::int_equal, first_condition, {rcx, storage("const", 0U, 8U)}));
    first.cbranch("base_case", first_condition);
    const auto first_to_second_address = first.call(second_entry);
    first.emit(operation(PcodeOpcode::store, std::nullopt,
                         {storage("const", 1U, 8U), storage("const", shared_slot, 8U),
                          storage("const", first_value, 4U)}, memory_space("ram")));
    first.return_from_function();
    first.label("base_case");
    first.return_from_function();
    const auto first_input = first.finish();

    LowPcodeFixture second{"mutual_memory_B", second_entry};
    second.emit(operation(PcodeOpcode::int_equal, second_condition, {rcx, storage("const", 0U, 8U)}));
    second.cbranch("base_case", second_condition);
    const auto second_to_first_address = second.call(first_entry);
    second.emit(operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U, 8U), storage("const", shared_slot, 8U),
                           storage("const", second_value, 4U)}, memory_space("ram")));
    second.return_from_function();
    second.label("base_case");
    second.return_from_function();
    const auto second_input = second.finish();

    LowPcodeFixture caller{"mutual_memory_caller", caller_entry};
    caller.emit(operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U, 8U), storage("const", shared_slot, 8U),
                           storage("const", initial_value, 4U)}, memory_space("ram")));
    const auto call_address = caller.call(first_entry);
    caller.emit(operation(PcodeOpcode::load, loaded,
                          {storage("const", 1U, 8U), storage("const", shared_slot, 8U)}, memory_space("ram")));
    caller.return_from_function();
    const auto caller_input = caller.finish();

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const std::array inputs{first_input, second_input, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto first_graph = service.get_local_graph(first_input.function.key);
    const auto second_graph = service.get_local_graph(second_input.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(first_graph);
    ASSERT_TRUE(second_graph);
    ASSERT_TRUE(caller_graph);
    const auto* first_call = find_direct_call(**first_graph, second_entry);
    const auto* second_call = find_direct_call(**second_graph, first_entry);
    const auto* caller_call = find_direct_call(**caller_graph, first_entry);
    ASSERT_NE(first_call, nullptr);
    ASSERT_NE(second_call, nullptr);
    ASSERT_NE(caller_call, nullptr);
    const auto first_call_operation = std::ranges::find((*first_graph)->operations, first_call->operation,
                                                        &GlobalDfgOperation::id);
    const auto second_call_operation = std::ranges::find((*second_graph)->operations, second_call->operation,
                                                         &GlobalDfgOperation::id);
    ASSERT_NE(first_call_operation, (*first_graph)->operations.end());
    ASSERT_NE(second_call_operation, (*second_graph)->operations.end());
    EXPECT_EQ(first_call_operation->instruction_address.offset, first_to_second_address);
    EXPECT_EQ(second_call_operation->instruction_address.offset, second_to_first_address);

    // One expansion step is insufficient to enumerate the mutual cycle; the SCC summary must solve it as one unit.
    GlobalDfgQueryPolicy shallow_policy;
    shallow_policy.maximum_call_depth = 1U;
    const auto resolved = service.resolve_call_output(caller_call->id, memory_location, shallow_policy);
    ASSERT_TRUE(resolved);
    EXPECT_TRUE(resolved->has_unresolved_remainder);
    EXPECT_EQ(resolved->incomplete_reason, "recursive_memory_cycle_frontier");
    const auto has_constant = [&](std::uint64_t expected) {
        return std::ranges::any_of(resolved->alternatives, [&](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::constant &&
                   alternative.value.constant_value == expected;
        });
    };
    EXPECT_TRUE(has_constant(initial_value)) << "The A base exit preserves the caller's entry memory.";
    EXPECT_TRUE(has_constant(first_value)) << "The root A continuation overwrites every returning B result.";
    EXPECT_FALSE(has_constant(second_value))
        << "B's intermediate overwrite must not escape through A's later exact STORE.";
    const auto root_store = std::ranges::find_if((*first_graph)->memory_accesses, [](const auto& access) {
        return access.is_write && access.size_bytes == 4U && access.normalized_offset == 0;
    });
    const auto caller_store = std::ranges::find_if((*caller_graph)->memory_accesses, [](const auto& access) {
        return access.is_write && access.size_bytes == 4U && access.normalized_offset == 0;
    });
    ASSERT_NE(root_store, (*first_graph)->memory_accesses.end());
    ASSERT_NE(caller_store, (*caller_graph)->memory_accesses.end());
    const auto root_reference = [&](GlobalDfgId operation_id) {
        return GlobalDfgNodeRef{first_input.function.key, (*first_graph)->graph_version, operation_id, true};
    };
    const auto caller_reference = [&](GlobalDfgId operation_id) {
        return GlobalDfgNodeRef{caller_input.function.key, (*caller_graph)->graph_version, operation_id, true};
    };
    const auto first_alternative = std::ranges::find_if(resolved->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == first_value;
    });
    ASSERT_NE(first_alternative, resolved->alternatives.end());
    EXPECT_NE(std::ranges::find(first_alternative->provenance, root_reference(first_call->operation)),
              first_alternative->provenance.end());
    EXPECT_NE(std::ranges::find(first_alternative->provenance, root_reference(root_store->operation)),
              first_alternative->provenance.end());
    const auto initial_alternative = std::ranges::find_if(resolved->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == initial_value;
    });
    ASSERT_NE(initial_alternative, resolved->alternatives.end());
    EXPECT_NE(std::ranges::find(initial_alternative->provenance, caller_reference(caller_store->operation)),
              initial_alternative->provenance.end());
    const auto cycle_frontier = std::ranges::find_if(resolved->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown &&
               alternative.value.detail.find("recursive memory SCC") != std::string::npos;
    });
    ASSERT_NE(cycle_frontier, resolved->alternatives.end());
    EXPECT_TRUE(std::ranges::any_of(cycle_frontier->provenance, [&](const auto& reference) {
        return reference.function == first_input.function.key && reference.id == first_call->operation;
    }));
    EXPECT_TRUE(std::ranges::any_of(cycle_frontier->provenance, [&](const auto& reference) {
        return reference.function == second_input.function.key && reference.id == second_call->operation;
    })) << "The Unknown frontier must retain the complete A -> B -> A cycle witness.";

    const auto captured_spans = spans.snapshot_spans();
    const auto equation_span = std::ranges::find_if(captured_spans, [](const auto& span) {
        return span.name == "global_dfg.solve_grounded_recursive_memory_component";
    });
    ASSERT_NE(equation_span, captured_spans.end());
    const auto component_member_count = std::ranges::find(
        equation_span->attributes, "recode.global_dfg.recursive_memory.component_member_count", &telemetry::Field::key);
    ASSERT_NE(component_member_count, equation_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(component_member_count->value));
    EXPECT_EQ(std::get<std::int64_t>(component_member_count->value), 2);

    GlobalDfgSliceOrigin memory_origin{};
    memory_origin.global_memory_location = GlobalDfgGlobalMemoryLocation{"ram", shared_slot, 4U};
    const auto backward = service.backward_slice(memory_origin);
    const auto forward = service.forward_slice(memory_origin);
    EXPECT_TRUE(std::ranges::any_of(backward.nodes, [&](const auto& node) {
        return node.function == first_input.function.key || node.function == second_input.function.key;
    }));
    EXPECT_TRUE(std::ranges::any_of(backward.nodes, [&](const auto& node) {
        return node.function == caller_input.function.key;
    }));
    const auto caller_load = std::ranges::find_if((*caller_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.size_bytes == 4U && access.normalized_offset == 0;
    });
    ASSERT_NE(caller_load, (*caller_graph)->memory_accesses.end());
    EXPECT_TRUE(std::ranges::any_of(forward.nodes, [&](const auto& node) {
        return node.function == caller_input.function.key && node.is_operation && node.id == caller_load->operation;
    }));

    report::verify_function_report(
        service, "MutualRecursiveMemoryWritesComposeAtTheRootContinuation",
        "The caller seeds a shared RAM slot with 0x77 and invokes A. A and B mutually recurse on unchanged RCX, "
        "each with a terminating RCX == 0 branch. B writes 0xB2 after its recursive call, then A writes 0xA1 "
        "after B returns. The exact SCC summary must retain the caller seed and A's final overwrite, exclude B's "
        "overwritten intermediate value, and report an Unknown frontier for unbounded recursion.",
        {{first_input, *first_graph, {{"register:0x8:8", "RCX"}},
          R"c(void mutual_memory_A(void) {
    if (RCX == 0U) return;
    mutual_memory_B();
    shared_slot = 0xA1U;
})c"},
         {second_input, *second_graph, {{"register:0x8:8", "RCX"}},
          R"c(void mutual_memory_B(void) {
    if (RCX == 0U) return;
    mutual_memory_A();
    shared_slot = 0xB2U;
})c"},
         {caller_input, *caller_graph, {{"unique:0x28:4", "post-call memory read"}},
          R"c(void mutual_memory_A(void);
extern uint32_t shared_slot;
void mutual_memory_caller(void) {
    shared_slot = 0x77U;
    mutual_memory_A();
    volatile uint32_t observed = shared_slot;
    (void)observed;
})c"}},
        {"A and B form one exact two-member recursive call SCC with one post-call overwrite per member.",
         "Either function can return its incoming memory through an independent RCX == 0 base route.",
         "A's final 0xA1 STORE overwrites B's intermediate 0xB2 value on every returning root-A recursive route.",
         "The incoming caller value 0x77 and root A value 0xA1 are concrete; 0xB2 is not a root-A result.",
         "An Unknown frontier is retained with both recursive CALL operations as its A -> B -> A witness."},
        false, {}, {}, {memory_origin});
}

/// Ensures the bounded recursive-memory equation follows an arbitrary member count instead of assuming A <-> B.
TEST(GlobalDfgLowPcodeReports, ThreeMemberRecursiveMemoryCycleComposesAtTheRootContinuation) {
    constexpr std::uint64_t first_entry = 0x13f00U;
    constexpr std::uint64_t second_entry = 0x14000U;
    constexpr std::uint64_t third_entry = 0x14100U;
    constexpr std::uint64_t caller_entry = 0x14200U;
    constexpr std::uint64_t shared_slot = 0x7880U;
    constexpr std::uint64_t initial_value = 0x55U;
    constexpr std::uint64_t first_value = 0xa1U;
    constexpr std::uint64_t second_value = 0xb2U;
    constexpr std::uint64_t third_value = 0xc3U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto loaded = storage("unique", caller_entry + 0x28U, 4U);
    const auto memory_location = GlobalDfgLocation{storage("const", shared_slot, 4U), true,
                                                   AddressSpaceId{"ram"}};
    const auto make_member = [&](std::string name, std::uint64_t entry, std::uint64_t next_entry,
                                 std::uint64_t stored_value) {
        LowPcodeFixture member{std::move(name), entry};
        const auto condition = storage("unique", entry + 0x20U, 1U);
        member.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
        member.cbranch("base_case", condition);
        member.call(next_entry);
        member.emit(operation(PcodeOpcode::store, std::nullopt,
                              {storage("const", 1U, 8U), storage("const", shared_slot, 8U),
                               storage("const", stored_value, 4U)}, memory_space("ram")));
        member.return_from_function();
        member.label("base_case");
        member.return_from_function();
        return member.finish();
    };
    const auto first_input = make_member("cycle_memory_A", first_entry, second_entry, first_value);
    const auto second_input = make_member("cycle_memory_B", second_entry, third_entry, second_value);
    const auto third_input = make_member("cycle_memory_C", third_entry, first_entry, third_value);

    LowPcodeFixture caller{"cycle_memory_caller", caller_entry};
    caller.emit(operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U, 8U), storage("const", shared_slot, 8U),
                           storage("const", initial_value, 4U)}, memory_space("ram")));
    caller.call(first_entry);
    caller.emit(operation(PcodeOpcode::load, loaded,
                          {storage("const", 1U, 8U), storage("const", shared_slot, 8U)}, memory_space("ram")));
    caller.return_from_function();
    const auto caller_input = caller.finish();

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const std::array inputs{first_input, second_input, third_input, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto first_graph = service.get_local_graph(first_input.function.key);
    const auto second_graph = service.get_local_graph(second_input.function.key);
    const auto third_graph = service.get_local_graph(third_input.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(first_graph);
    ASSERT_TRUE(second_graph);
    ASSERT_TRUE(third_graph);
    ASSERT_TRUE(caller_graph);
    const auto* first_call = find_direct_call(**first_graph, second_entry);
    const auto* second_call = find_direct_call(**second_graph, third_entry);
    const auto* third_call = find_direct_call(**third_graph, first_entry);
    const auto* caller_call = find_direct_call(**caller_graph, first_entry);
    ASSERT_NE(first_call, nullptr);
    ASSERT_NE(second_call, nullptr);
    ASSERT_NE(third_call, nullptr);
    ASSERT_NE(caller_call, nullptr);

    // The shallow expansion budget forces the bounded solver to recognize the complete three-member cycle.
    GlobalDfgQueryPolicy shallow_policy;
    shallow_policy.maximum_call_depth = 1U;
    const auto resolved = service.resolve_call_output(caller_call->id, memory_location, shallow_policy);
    ASSERT_TRUE(resolved);
    EXPECT_TRUE(resolved->has_unresolved_remainder);
    EXPECT_EQ(resolved->incomplete_reason, "recursive_memory_cycle_frontier");
    const auto has_constant = [&](std::uint64_t expected) {
        return std::ranges::any_of(resolved->alternatives, [&](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::constant &&
                   alternative.value.constant_value == expected;
        });
    };
    EXPECT_TRUE(has_constant(initial_value));
    EXPECT_TRUE(has_constant(first_value));
    EXPECT_FALSE(has_constant(second_value));
    EXPECT_FALSE(has_constant(third_value));
    const auto cycle_frontier = std::ranges::find_if(resolved->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown &&
               alternative.value.detail.find("recursive memory SCC") != std::string::npos;
    });
    ASSERT_NE(cycle_frontier, resolved->alternatives.end());
    for (const auto& [function, boundary] : std::array{
             std::pair{first_input.function.key, first_call},
             std::pair{second_input.function.key, second_call},
             std::pair{third_input.function.key, third_call}}) {
        EXPECT_TRUE(std::ranges::any_of(cycle_frontier->provenance, [&](const auto& reference) {
            return reference.function == function && reference.id == boundary->operation;
        }));
    }

    // A tiny peer-body allowance must decline the SCC proof using body-free member metadata before pinning peers.
    GlobalDfgServiceOptions constrained_options;
    constrained_options.maximum_recursive_memory_component_peer_body_bytes = 1U;
    GlobalDataFlowService constrained_service{std::move(constrained_options)};
    ASSERT_TRUE(constrained_service.build_functions(inputs));
    const auto constrained_caller_graph = constrained_service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(constrained_caller_graph);
    const auto* constrained_call = find_direct_call(**constrained_caller_graph, first_entry);
    ASSERT_NE(constrained_call, nullptr);
    const auto constrained_result = constrained_service.resolve_call_output(
        constrained_call->id, memory_location, shallow_policy);
    ASSERT_TRUE(constrained_result);
    EXPECT_NE(constrained_result->incomplete_reason, "recursive_memory_cycle_frontier")
        << "An over-budget component must use the ordinary conservative fallback.";

    const auto captured_spans = spans.snapshot_spans();
    const auto body_preflight = std::ranges::find_if(captured_spans, [](const auto& span) {
        if (span.name != "global_dfg.recursive_memory_component_peer_body_preflight")
            return false;
        const auto outcome = std::ranges::find(
            span.attributes, "recode.global_dfg.recursive_memory.preflight_outcome", &telemetry::Field::key);
        return outcome != span.attributes.end() && std::holds_alternative<std::string>(outcome->value) &&
               std::get<std::string>(outcome->value) == "body_budget";
    });
    ASSERT_NE(body_preflight, captured_spans.end());
    const auto estimated_peer_bytes = std::ranges::find(
        body_preflight->attributes, "recode.global_dfg.recursive_memory.estimated_peer_body_bytes",
        &telemetry::Field::key);
    ASSERT_NE(estimated_peer_bytes, body_preflight->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(estimated_peer_bytes->value));
    EXPECT_GT(std::get<std::int64_t>(estimated_peer_bytes->value), 1);
    const auto peer_acquisition_count = std::ranges::find(
        body_preflight->attributes, "recode.global_dfg.recursive_memory.peer_body_acquisition_count",
        &telemetry::Field::key);
    ASSERT_NE(peer_acquisition_count, body_preflight->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(peer_acquisition_count->value));
    EXPECT_EQ(std::get<std::int64_t>(peer_acquisition_count->value), 0);

    const auto equation_span = std::ranges::find_if(captured_spans, [](const auto& span) {
        return span.name == "global_dfg.solve_grounded_recursive_memory_component";
    });
    ASSERT_NE(equation_span, captured_spans.end());
    const auto component_member_count = std::ranges::find(
        equation_span->attributes, "recode.global_dfg.recursive_memory.component_member_count", &telemetry::Field::key);
    ASSERT_NE(component_member_count, equation_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(component_member_count->value));
    EXPECT_EQ(std::get<std::int64_t>(component_member_count->value), 3);

    GlobalDfgSliceOrigin memory_origin{};
    memory_origin.global_memory_location = GlobalDfgGlobalMemoryLocation{"ram", shared_slot, 4U};
    const auto caller_load = std::ranges::find_if((*caller_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.size_bytes == 4U && access.normalized_offset == 0;
    });
    ASSERT_NE(caller_load, (*caller_graph)->memory_accesses.end());
    const auto forward = service.forward_slice(memory_origin);
    EXPECT_TRUE(std::ranges::any_of(forward.nodes, [&](const auto& node) {
        return node.function == caller_input.function.key && node.is_operation && node.id == caller_load->operation;
    }));

    report::verify_function_report(
        service, "ThreeMemberRecursiveMemoryCycleComposesAtTheRootContinuation",
        "The caller seeds one RAM slot with 0x55 and calls A. A, B and C form a guarded A -> B -> C -> A cycle; "
        "each recursive continuation writes its own constant after the callee returns. The query must retain the "
        "caller seed and A's final overwrite, exclude B and C's intermediate stores, and expose the full cycle "
        "frontier.",
        {{first_input, *first_graph, {{"register:0x8:8", "RCX"}},
          R"c(extern unsigned long long RCX;
extern unsigned int shared_slot;
void cycle_memory_B(void);
void cycle_memory_A(void) {
    if (RCX == 0U) return;
    cycle_memory_B();
    shared_slot = 0xA1U;
})c"},
         {second_input, *second_graph, {{"register:0x8:8", "RCX"}},
          R"c(extern unsigned long long RCX;
extern unsigned int shared_slot;
void cycle_memory_C(void);
void cycle_memory_B(void) {
    if (RCX == 0U) return;
    cycle_memory_C();
    shared_slot = 0xB2U;
})c"},
         {third_input, *third_graph, {{"register:0x8:8", "RCX"}},
          R"c(extern unsigned long long RCX;
extern unsigned int shared_slot;
void cycle_memory_A(void);
void cycle_memory_C(void) {
    if (RCX == 0U) return;
    cycle_memory_A();
    shared_slot = 0xC3U;
})c"},
         {caller_input, *caller_graph, {{"unique:0x14228:4", "post-call memory read"}},
          R"c(extern unsigned int shared_slot;
void cycle_memory_A(void);
void cycle_memory_caller(void) {
    shared_slot = 0x55U;
    cycle_memory_A();
    volatile unsigned int observed = shared_slot;
    (void)observed;
})c"}},
        {"A -> B -> C -> A is one closed direct-call cycle with three base routes.",
         "Every return from B or C reaches A's exact 0xA1 overwrite before the root query completes.",
         "The exact root result includes caller entry memory 0x55 and A's 0xA1, but excludes 0xB2 and 0xC3.",
         "The unbounded activation chain remains an explicit Unknown with all three CALL operations in provenance."},
        false, {}, {}, {memory_origin});
}

/// Covers one post-call branch whose mutually exclusive leaves store distinct exact values before returning.
/// The recursive summary must retain both guarded root writes and differential parity with bounded raw resolution.
TEST(GlobalDfgLowPcodeReports, BranchingRecursiveMemoryCycleKeepsGuardedOverwriteAlternatives) {
    constexpr std::uint64_t first_entry = 0x14300U;
    constexpr std::uint64_t second_entry = 0x14400U;
    constexpr std::uint64_t caller_entry = 0x14500U;
    constexpr std::uint64_t shared_slot = 0x78c0U;
    constexpr std::uint64_t initial_value = 0x66U;
    constexpr std::uint64_t first_value = 0xa1U;
    constexpr std::uint64_t second_value = 0xa2U;
    constexpr std::uint64_t intermediate_value = 0xb2U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto selector = storage("register", 0x40U, 8U);
    const auto loaded = storage("unique", caller_entry + 0x28U, 4U);
    const GlobalDfgLocation memory_location{storage("const", shared_slot, 4U), true,
                                            AddressSpaceId{"ram"}};

    const auto make_member = [&](std::string name, std::uint64_t entry, std::uint64_t next_entry,
                                 std::span<const std::uint64_t> recursive_values) {
        LowPcodeFixture member{std::move(name), entry};
        const auto base_condition = storage("unique", entry + 0x20U, 1U);
        member.emit(operation(PcodeOpcode::int_equal, base_condition,
                             {rcx, storage("const", 0U, 8U)}));
        member.cbranch("base_case", base_condition);
        member.call(next_entry);
        if (recursive_values.size() == 1U) {
            member.emit(operation(PcodeOpcode::store, std::nullopt,
                                 {storage("const", 1U, 8U), storage("const", shared_slot, 8U),
                                  storage("const", recursive_values.front(), 4U)}, memory_space("ram")));
            member.return_from_function();
        } else {
            const auto branch_condition = storage("unique", entry + 0x28U, 1U);
            member.emit(operation(PcodeOpcode::int_equal, branch_condition,
                                 {selector, storage("const", 0U, 8U)}));
            member.cbranch("alternate_write", branch_condition);
            member.emit(operation(PcodeOpcode::store, std::nullopt,
                                 {storage("const", 1U, 8U), storage("const", shared_slot, 8U),
                                  storage("const", recursive_values[0], 4U)}, memory_space("ram")));
            member.return_from_function();
            member.label("alternate_write");
            member.emit(operation(PcodeOpcode::store, std::nullopt,
                                 {storage("const", 1U, 8U), storage("const", shared_slot, 8U),
                                  storage("const", recursive_values[1], 4U)}, memory_space("ram")));
            member.return_from_function();
        }
        member.label("base_case");
        member.return_from_function();
        return member.finish();
    };
    const std::array root_writes{first_value, second_value};
    const std::array child_writes{intermediate_value};
    const auto first_input = make_member("branch_memory_A", first_entry, second_entry, root_writes);
    const auto second_input = make_member("branch_memory_B", second_entry, first_entry, child_writes);

    LowPcodeFixture caller{"branch_memory_caller", caller_entry};
    caller.emit(operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U, 8U), storage("const", shared_slot, 8U),
                           storage("const", initial_value, 4U)}, memory_space("ram")));
    caller.call(first_entry);
    caller.emit(operation(PcodeOpcode::load, loaded,
                          {storage("const", 1U, 8U), storage("const", shared_slot, 8U)}, memory_space("ram")));
    caller.return_from_function();
    const auto caller_input = caller.finish();

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const std::array inputs{first_input, second_input, caller_input};
    ASSERT_TRUE(service.build_functions(inputs));
    const auto first_graph = service.get_local_graph(first_input.function.key);
    const auto second_graph = service.get_local_graph(second_input.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(first_graph);
    ASSERT_TRUE(second_graph);
    ASSERT_TRUE(caller_graph);
    const auto* recursive_call = find_direct_call(**first_graph, second_entry);
    const auto* caller_call = find_direct_call(**caller_graph, first_entry);
    ASSERT_NE(recursive_call, nullptr);
    ASSERT_NE(caller_call, nullptr);

    GlobalDfgQueryPolicy shallow_policy;
    shallow_policy.maximum_call_depth = 1U;
    const auto summarized = service.resolve_call_output(caller_call->id, memory_location, shallow_policy);
    ASSERT_TRUE(summarized);
    EXPECT_TRUE(summarized->has_unresolved_remainder);
    EXPECT_EQ(summarized->incomplete_reason, "recursive_memory_cycle_frontier");
    const auto contains_constant = [](const auto& result, std::uint64_t expected) {
        return std::ranges::any_of(result.alternatives, [&](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::constant &&
                   alternative.value.constant_value == expected;
        });
    };
    EXPECT_TRUE(contains_constant(*summarized, initial_value));
    EXPECT_TRUE(contains_constant(*summarized, first_value));
    EXPECT_TRUE(contains_constant(*summarized, second_value));
    EXPECT_FALSE(contains_constant(*summarized, intermediate_value))
        << "The root A stores overwrite B's intermediate write on both returning branch routes.";

    const auto value_alternative = [&](std::uint64_t expected) {
        return std::ranges::find_if(summarized->alternatives, [&](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::constant &&
                   alternative.value.constant_value == expected;
        });
    };
    const auto first_alternative = value_alternative(first_value);
    const auto second_alternative = value_alternative(second_value);
    ASSERT_NE(first_alternative, summarized->alternatives.end());
    ASSERT_NE(second_alternative, summarized->alternatives.end());
    EXPECT_EQ(first_alternative->certainty, GlobalDfgProofState::may);
    EXPECT_EQ(second_alternative->certainty, GlobalDfgProofState::may);
    EXPECT_FALSE(first_alternative->guard.empty());
    EXPECT_FALSE(second_alternative->guard.empty());
    EXPECT_NE(first_alternative->guard, second_alternative->guard)
        << "The two values must keep the two exclusive post-call branch predicates separate.";

    const auto first_store = std::ranges::find_if((*first_graph)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::store && candidate.low_pcode.inputs.size() >= 3U &&
               candidate.low_pcode.inputs[2].space.name() == "const" &&
               candidate.low_pcode.inputs[2].offset == first_value;
    });
    const auto second_store = std::ranges::find_if((*first_graph)->operations, [&](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::store && candidate.low_pcode.inputs.size() >= 3U &&
               candidate.low_pcode.inputs[2].space.name() == "const" &&
               candidate.low_pcode.inputs[2].offset == second_value;
    });
    ASSERT_NE(first_store, (*first_graph)->operations.end());
    ASSERT_NE(second_store, (*first_graph)->operations.end());
    const auto call_block = std::ranges::find((*first_graph)->blocks, recursive_call->block,
                                              &GlobalDfgBlock::id);
    ASSERT_NE(call_block, (*first_graph)->blocks.end());
    ASSERT_EQ(call_block->successors.size(), 1U);
    const auto continuation_edge_id = call_block->successors.front();
    ASSERT_GT(continuation_edge_id, 0U);
    ASSERT_LE(continuation_edge_id, (*first_graph)->cfg_edges.size());
    const auto& call_continuation_edge = (*first_graph)->cfg_edges[continuation_edge_id - 1U];
    ASSERT_TRUE(call_continuation_edge.destination);
    const auto branch_block = std::ranges::find((*first_graph)->blocks, *call_continuation_edge.destination,
                                                &GlobalDfgBlock::id);
    ASSERT_NE(branch_block, (*first_graph)->blocks.end());
    ASSERT_FALSE(branch_block->operations.empty());
    const auto branch_operation_id = branch_block->operations.back();
    const auto branch_operation = std::ranges::find((*first_graph)->operations, branch_operation_id,
                                                    &GlobalDfgOperation::id);
    ASSERT_NE(branch_operation, (*first_graph)->operations.end());
    ASSERT_EQ(branch_operation->low_pcode.opcode, PcodeOpcode::cbranch);
    const auto reference_for = [&](GlobalDfgId operation_id) {
        return GlobalDfgNodeRef{first_input.function.key, (*first_graph)->graph_version, operation_id, true};
    };
    for (const auto& [alternative, store] : {std::pair{&*first_alternative, &*first_store},
                                             std::pair{&*second_alternative, &*second_store}}) {
        EXPECT_NE(std::ranges::find(alternative->provenance, reference_for(recursive_call->operation)),
                  alternative->provenance.end());
        EXPECT_NE(std::ranges::find(alternative->provenance, reference_for(branch_operation_id)),
                  alternative->provenance.end());
        EXPECT_NE(std::ranges::find(alternative->provenance, reference_for(store->id)),
                  alternative->provenance.end());
        EXPECT_TRUE(std::ranges::any_of(alternative->call_context_guards, [&](const auto& context) {
            return context.call_site == recursive_call->id;
        }));
    }

    // A tiny peer-body allowance forces the ordinary recursive resolver; finite values and guards must agree.
    GlobalDfgServiceOptions raw_options;
    raw_options.maximum_recursive_memory_component_peer_body_bytes = 1U;
    GlobalDataFlowService raw_service{std::move(raw_options)};
    ASSERT_TRUE(raw_service.build_functions(inputs));
    const auto raw_caller_graph = raw_service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(raw_caller_graph);
    const auto* raw_caller_call = find_direct_call(**raw_caller_graph, first_entry);
    ASSERT_NE(raw_caller_call, nullptr);
    const auto raw = raw_service.resolve_call_output(raw_caller_call->id, memory_location, shallow_policy);
    ASSERT_TRUE(raw);
    for (const auto expected : {initial_value, first_value, second_value})
        EXPECT_TRUE(contains_constant(*raw, expected))
            << "The bounded raw resolver must retain each concrete root alternative.";
    EXPECT_FALSE(contains_constant(*raw, intermediate_value));
    // Ignore only conjunction formatting: the raw resolver adds a redundant `true` route and extra parentheses.
    // This fixture intentionally contains conjunctions only; all branch, call-target, and base-case atoms must match.
    // The raw path proves each exact leaf store as MUST under its full path guard; the recursive summary deliberately
    // weakens each finite alternative to MAY because the whole component still has an unbounded activation frontier.
    const auto canonical_conjuncts = [](std::string_view expression) {
        std::string flattened;
        flattened.reserve(expression.size());
        for (const auto character : expression) {
            if (character != '(' && character != ')' && character != ' ' && character != '\t' &&
                character != '\r' && character != '\n')
                flattened.push_back(character);
        }
        std::vector<std::string> atoms;
        std::size_t start{};
        while (start <= flattened.size()) {
            const auto separator = flattened.find("&&", start);
            const auto end = separator == std::string::npos ? flattened.size() : separator;
            const auto atom = flattened.substr(start, end - start);
            if (!atom.empty() && atom != "true")
                atoms.push_back(atom);
            if (separator == std::string::npos)
                break;
            start = separator + 2U;
        }
        std::ranges::sort(atoms);
        return atoms;
    };
    for (const auto* summarized_alternative : {&*first_alternative, &*second_alternative}) {
        std::string raw_guards;
        bool matching_raw_route{};
        for (const auto& raw_alternative : raw->alternatives) {
            if (raw_alternative.value.kind == GlobalDfgValueKind::constant &&
                raw_alternative.value.constant_value == summarized_alternative->value.constant_value) {
                if (!raw_guards.empty())
                    raw_guards.append(" || ");
                raw_guards.append(raw_alternative.guard)
                    .append(" [certainty=")
                    .append(std::to_string(static_cast<unsigned int>(raw_alternative.certainty)))
                    .append("]");
                matching_raw_route = matching_raw_route ||
                                     canonical_conjuncts(raw_alternative.guard) ==
                                         canonical_conjuncts(summarized_alternative->guard) &&
                                     raw_alternative.certainty == GlobalDfgProofState::must;
            }
        }
        EXPECT_TRUE(matching_raw_route)
            << "Each summarized branch value and its logical path atoms must match the raw resolver. summary='"
             << summarized_alternative->guard << "' [certainty="
             << static_cast<unsigned int>(summarized_alternative->certainty) << "], raw='" << raw_guards << "'.";
    }

    const auto captured_spans = spans.snapshot_spans();
    const auto raw_fallback_span = std::ranges::find_if(captured_spans, [](const auto& span) {
        if (span.name != "global_dfg.recursive_memory_component_peer_body_preflight")
            return false;
        const auto outcome = std::ranges::find(
            span.attributes, "recode.global_dfg.recursive_memory.preflight_outcome", &telemetry::Field::key);
        return outcome != span.attributes.end() && std::get_if<std::string>(&outcome->value) &&
               *std::get_if<std::string>(&outcome->value) == "body_budget";
    });
    ASSERT_NE(raw_fallback_span, captured_spans.end())
        << "The differential result must come from the raw path after the SCC body-budget preflight rejects the solver.";
    const auto equation_span = std::ranges::find_if(captured_spans, [](const auto& span) {
        if (span.name != "global_dfg.solve_grounded_recursive_memory_component")
            return false;
        const auto branch_count = std::ranges::find(
            span.attributes, "recode.global_dfg.recursive_memory.post_call_branch_member_count",
            &telemetry::Field::key);
        return branch_count != span.attributes.end() && std::holds_alternative<std::int64_t>(branch_count->value) &&
               std::get<std::int64_t>(branch_count->value) == 1;
    });
    ASSERT_NE(equation_span, captured_spans.end());
    const auto overwrite_count = std::ranges::find(
        equation_span->attributes, "recode.global_dfg.recursive_memory.recursive_overwrite_count",
        &telemetry::Field::key);
    ASSERT_NE(overwrite_count, equation_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(overwrite_count->value));
    EXPECT_EQ(std::get<std::int64_t>(overwrite_count->value), 3);

    GlobalDfgSliceOrigin memory_origin{};
    memory_origin.global_memory_location = GlobalDfgGlobalMemoryLocation{"ram", shared_slot, 4U};
    report::verify_function_report(
        service, "BranchingRecursiveMemoryCycleKeepsGuardedOverwriteAlternatives",
        "The caller seeds a shared RAM slot and enters A -> B -> A. A's recursive continuation branches after B "
        "returns and writes either 0xA1 or 0xA2; both leaves return immediately. The report shows that both guarded "
        "root alternatives and their branch provenance survive, while B's intermediate 0xB2 write remains hidden "
        "by A's final overwrite and an unbounded recursion frontier remains explicit.",
        {{first_input, *first_graph, {{"register:0x8:8", "RCX"}, {"register:0x40:8", "R8"}},
          R"c(extern unsigned long long RCX;
extern unsigned long long R8;
extern unsigned int shared_slot;
void branch_memory_B(void);
void branch_memory_A(void) {
    if (RCX == 0U) return;
    branch_memory_B();
    if (R8 == 0U) shared_slot = 0xA1U;
    else shared_slot = 0xA2U;
})c"},
         {second_input, *second_graph, {{"register:0x8:8", "RCX"}},
          R"c(extern unsigned long long RCX;
extern unsigned int shared_slot;
void branch_memory_A(void);
void branch_memory_B(void) {
    if (RCX == 0U) return;
    branch_memory_A();
    shared_slot = 0xB2U;
})c"},
         {caller_input, *caller_graph, {{"unique:0x14528:4", "post-call memory read"}},
          R"c(extern unsigned int shared_slot;
void branch_memory_A(void);
void branch_memory_caller(void) {
    shared_slot = 0x66U;
    branch_memory_A();
    volatile unsigned int observed = shared_slot;
    (void)observed;
})c"}},
        {"The exact recursive component is a closed A -> B -> A cycle with independent base returns.",
         "A's post-call selector branches to two distinct exact overwrites; both remain MAY alternatives with separate guards.",
         "B's 0xB2 store is intermediate and is overwritten by either root-A value before the query returns.",
         "The forced raw fallback returns the same finite constants and logical guard atoms, with MUST certainty "
         "for each exact leaf under its guard; the recursive summary conservatively reports MAY and keeps the "
         "unbounded-cycle Unknown frontier."},
        false, {}, {}, {memory_origin});
}

/// Ensures one memory-preserving branch prevents the exact-overwrite SCC summary from dropping child stores.
/// The general resolver must retain that finite route and the unresolved recursive frontier.
TEST(GlobalDfgLowPcodeReports, BranchingRecursiveMemoryCyclePreservesMemoryOnOneLeaf) {
    constexpr std::uint64_t first_entry = 0x14600U;
    constexpr std::uint64_t second_entry = 0x14700U;
    constexpr std::uint64_t caller_entry = 0x14800U;
    constexpr std::uint64_t shared_slot = 0x78e0U;
    constexpr std::uint64_t initial_value = 0x66U;
    constexpr std::uint64_t root_value = 0xa1U;
    constexpr std::uint64_t child_value = 0xb2U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto selector = storage("register", 0x40U, 8U);
    const auto loaded = storage("unique", caller_entry + 0x28U, 4U);
    const GlobalDfgLocation memory_location{storage("const", shared_slot, 4U), true,
                                            AddressSpaceId{"ram"}};

    LowPcodeFixture first{"preserving_branch_memory_A", first_entry};
    const auto first_base_condition = storage("unique", first_entry + 0x20U, 1U);
    first.emit(operation(PcodeOpcode::int_equal, first_base_condition,
                         {rcx, storage("const", 0U, 8U)}));
    first.cbranch("base_case", first_base_condition);
    first.call(second_entry);
    const auto preserve_condition = storage("unique", first_entry + 0x28U, 1U);
    first.emit(operation(PcodeOpcode::int_equal, preserve_condition,
                        {selector, storage("const", 0U, 8U)}));
    first.cbranch("preserve_child_memory", preserve_condition);
    first.emit(operation(PcodeOpcode::store, std::nullopt,
                         {storage("const", 1U, 8U), storage("const", shared_slot, 8U),
                          storage("const", root_value, 4U)}, memory_space("ram")));
    first.return_from_function();
    first.label("preserve_child_memory");
    first.return_from_function();
    first.label("base_case");
    first.return_from_function();
    const auto first_input = first.finish();

    LowPcodeFixture second{"preserving_branch_memory_B", second_entry};
    const auto second_base_condition = storage("unique", second_entry + 0x20U, 1U);
    second.emit(operation(PcodeOpcode::int_equal, second_base_condition,
                         {rcx, storage("const", 0U, 8U)}));
    second.cbranch("base_case", second_base_condition);
    second.call(first_entry);
    second.emit(operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U, 8U), storage("const", shared_slot, 8U),
                           storage("const", child_value, 4U)}, memory_space("ram")));
    second.return_from_function();
    second.label("base_case");
    second.return_from_function();
    const auto second_input = second.finish();

    LowPcodeFixture caller{"preserving_branch_memory_caller", caller_entry};
    caller.emit(operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U, 8U), storage("const", shared_slot, 8U),
                           storage("const", initial_value, 4U)}, memory_space("ram")));
    caller.call(first_entry);
    caller.emit(operation(PcodeOpcode::load, loaded,
                          {storage("const", 1U, 8U), storage("const", shared_slot, 8U)}, memory_space("ram")));
    caller.return_from_function();
    const auto caller_input = caller.finish();

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const std::array inputs{first_input, second_input, caller_input};
    ASSERT_TRUE(service.build_functions(inputs));
    const auto first_graph = service.get_local_graph(first_input.function.key);
    const auto second_graph = service.get_local_graph(second_input.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(first_graph);
    ASSERT_TRUE(second_graph);
    ASSERT_TRUE(caller_graph);
    const auto child_store = std::ranges::find_if((*second_graph)->operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::store && candidate.low_pcode.inputs.size() >= 3U &&
               candidate.low_pcode.inputs[2].space.name() == "const" &&
               candidate.low_pcode.inputs[2].offset == child_value;
    });
    ASSERT_NE(child_store, (*second_graph)->operations.end());
    const auto* caller_call = find_direct_call(**caller_graph, first_entry);
    ASSERT_NE(caller_call, nullptr);

    GlobalDfgQueryPolicy policy;
    policy.maximum_call_depth = 4U;
    const auto resolved = service.resolve_call_output(caller_call->id, memory_location, policy);
    ASSERT_TRUE(resolved);
    EXPECT_TRUE(resolved->has_unresolved_remainder);
    const auto contains_constant = [&](std::uint64_t expected) {
        return std::ranges::any_of(resolved->alternatives, [&](const auto& alternative) {
            return alternative.value.kind == GlobalDfgValueKind::constant &&
                   alternative.value.constant_value == expected;
        });
    };
    EXPECT_TRUE(contains_constant(initial_value)) << "The independent base route preserves the caller seed.";
    EXPECT_TRUE(contains_constant(root_value)) << "The writing A leaf remains a concrete route.";
    EXPECT_TRUE(contains_constant(child_value))
        << "The preserving A leaf must expose B's exact write instead of being summarized as A's overwrite.";
    const auto preserved_child_route = std::ranges::find_if(resolved->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == child_value;
    });
    ASSERT_NE(preserved_child_route, resolved->alternatives.end());
    const GlobalDfgNodeRef child_store_reference{second_input.function.key, (*second_graph)->graph_version,
                                                 child_store->id, true};
    EXPECT_NE(std::ranges::find(preserved_child_route->provenance, child_store_reference),
              preserved_child_route->provenance.end());

    const auto captured_spans = spans.snapshot_spans();
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [](const auto& span) {
        if (span.name != "global_dfg.recursive_memory_component_peer_body_preflight")
            return false;
        const auto outcome = std::ranges::find(
            span.attributes, "recode.global_dfg.recursive_memory.preflight_outcome", &telemetry::Field::key);
        return outcome != span.attributes.end() && std::get_if<std::string>(&outcome->value) &&
               *std::get_if<std::string>(&outcome->value) == "preflight_passed";
    })) << "The exact closed SCC is eligible for proof inspection before the leaf shape rejects acceleration.";
    EXPECT_FALSE(std::ranges::any_of(captured_spans, [](const auto& span) {
        return span.name == "global_dfg.solve_grounded_recursive_memory_component";
    })) << "A memory-preserving branch must leave this unsupported SCC on the ordinary resolver path.";

    GlobalDfgSliceOrigin memory_origin{};
    memory_origin.global_memory_location = GlobalDfgGlobalMemoryLocation{"ram", shared_slot, 4U};
    report::verify_function_report(
        service, "BranchingRecursiveMemoryCyclePreservesMemoryOnOneLeaf",
        "The caller seeds a shared RAM slot and enters A -> B -> A. After B returns, A either stores 0xA1 or returns "
        "without writing the queried range. The summary must decline this shape so B's 0xB2 write can flow through "
        "the preserving branch; the report keeps that route beside A's overwrite and the recursive frontier.",
        {{first_input, *first_graph, {{"register:0x8:8", "RCX"}, {"register:0x40:8", "R8"}},
          R"c(extern unsigned long long RCX;
extern unsigned long long R8;
extern unsigned int shared_slot;
void preserving_branch_memory_B(void);
void preserving_branch_memory_A(void) {
    if (RCX == 0U) return;
    preserving_branch_memory_B();
    if (R8 == 0U) return; // Preserve the value written by B.
    shared_slot = 0xA1U;
})c"},
         {second_input, *second_graph, {{"register:0x8:8", "RCX"}},
          R"c(extern unsigned long long RCX;
extern unsigned int shared_slot;
void preserving_branch_memory_A(void);
void preserving_branch_memory_B(void) {
    if (RCX == 0U) return;
    preserving_branch_memory_A();
    shared_slot = 0xB2U;
})c"},
         {caller_input, *caller_graph, {{"unique:0x14828:4", "post-call memory read"}},
          R"c(extern unsigned int shared_slot;
void preserving_branch_memory_A(void);
void preserving_branch_memory_caller(void) {
    shared_slot = 0x66U;
    preserving_branch_memory_A();
    volatile unsigned int observed = shared_slot;
    (void)observed;
})c"}},
        {"The exact two-member call SCC has independent RCX == 0 base exits, but one post-call branch leaf preserves memory.",
         "The branch-aware exact-overwrite proof is rejected before a component equation is published.",
         "The raw resolver retains caller seed 0x66, root-A write 0xA1, and child-B write 0xB2 through A's no-write leaf.",
         "The finite routes remain partial because the mutual-recursion frontier is not a termination proof."},
        false, {}, {}, {memory_origin});
}

/// Verifies recursive memory summaries distinguish exact adjacent byte ranges from overlapping writes.
/// The disjoint four-byte query must converge through a self-recursive call, while querying the written range must
/// retain the recursive uncertainty instead of reusing the preserved result from a different range.
TEST(GlobalDfgLowPcodeReports, RecursiveMemorySummaryPreservesExactDisjointConstantRange) {
    constexpr std::uint64_t recursive_entry = 0x13a00U;
    constexpr std::uint64_t caller_entry = 0x13b00U;
    constexpr std::uint64_t preserved_slot = 0x7820U;
    constexpr std::uint64_t adjacent_slot = preserved_slot + 4U;
    constexpr std::uint64_t preserved_value = 0x77U;
    constexpr std::uint64_t adjacent_seed = 0x33U;
    constexpr std::uint64_t adjacent_write = 0x99U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto condition = storage("unique", 0x20U, 1U);
    const auto preserved_load = storage("unique", 0x28U, 4U);
    const auto adjacent_load = storage("unique", 0x30U, 4U);
    const GlobalDfgLocation preserved_location{storage("const", preserved_slot, 4U), true,
                                               AddressSpaceId{"ram"}};
    const GlobalDfgLocation adjacent_location{storage("const", adjacent_slot, 4U), true,
                                              AddressSpaceId{"ram"}};

    LowPcodeFixture recursive{"recursive_disjoint_memory_update", recursive_entry};
    recursive.emit(operation(PcodeOpcode::int_equal, condition, {rcx, storage("const", 0U, 8U)}));
    recursive.cbranch("base_case", condition);
    // The recursive call closes the summary SCC; the following exact STORE is adjacent to the queried range.
    recursive.call(recursive_entry);
    recursive.emit(operation(PcodeOpcode::store, std::nullopt,
                             {storage("const", 1U, 8U), storage("const", adjacent_slot, 8U),
                              storage("const", adjacent_write, 4U)}, memory_space("ram")));
    recursive.return_from_function();
    recursive.label("base_case");
    recursive.return_from_function();
    const auto recursive_input = recursive.finish();

    LowPcodeFixture caller{"recursive_disjoint_memory_caller", caller_entry};
    caller.emit(operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U, 8U), storage("const", preserved_slot, 8U),
                           storage("const", preserved_value, 4U)}, memory_space("ram")));
    caller.emit(operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U, 8U), storage("const", adjacent_slot, 8U),
                           storage("const", adjacent_seed, 4U)}, memory_space("ram")));
    const auto call_address = caller.call(recursive_entry);
    caller.emit(operation(PcodeOpcode::load, preserved_load,
                          {storage("const", 1U, 8U), storage("const", preserved_slot, 8U)}, memory_space("ram")));
    caller.emit(operation(PcodeOpcode::load, adjacent_load,
                          {storage("const", 1U, 8U), storage("const", adjacent_slot, 8U)}, memory_space("ram")));
    caller.return_from_function();
    const auto caller_input = caller.finish();

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const std::array inputs{recursive_input, caller_input};
    const auto published = service.build_functions(inputs);
    ASSERT_TRUE(published);
    const auto recursive_graph = service.get_local_graph(recursive_input.function.key);
    const auto caller_graph = service.get_local_graph(caller_input.function.key);
    ASSERT_TRUE(recursive_graph);
    ASSERT_TRUE(caller_graph);
    const auto* call = find_direct_call(**caller_graph, recursive_entry);
    ASSERT_NE(call, nullptr);
    const auto call_operation = std::ranges::find((*caller_graph)->operations, call->operation,
                                                 &GlobalDfgOperation::id);
    ASSERT_NE(call_operation, (*caller_graph)->operations.end());
    EXPECT_EQ(call_operation->instruction_address.offset, call_address);

    // The half-open ranges [slot, slot + 4) and [slot + 4, slot + 8) touch but do not overlap.
    const auto preserved = service.resolve_call_output(call->id, preserved_location);
    ASSERT_TRUE(preserved);
    EXPECT_FALSE(preserved->has_unresolved_remainder) << preserved->incomplete_reason;
    ASSERT_EQ(preserved->alternatives.size(), 1U);
    EXPECT_EQ(preserved->alternatives.front().value.kind, GlobalDfgValueKind::constant);
    EXPECT_EQ(preserved->alternatives.front().value.constant_value,
              std::optional<std::uint64_t>{preserved_value});

    // Repeating the identical query must use its range-specific cache entry, not another address's summary.
    const auto cached_preserved = service.resolve_call_output(call->id, preserved_location);
    ASSERT_TRUE(cached_preserved);
    EXPECT_FALSE(cached_preserved->has_unresolved_remainder);
    ASSERT_EQ(cached_preserved->alternatives.size(), 1U);
    EXPECT_EQ(cached_preserved->alternatives.front().value.constant_value,
              std::optional<std::uint64_t>{preserved_value});

    // Querying the adjacent interval sees the recursive STORE and cannot borrow the preserved-range proof.
    const auto changed = service.resolve_call_output(call->id, adjacent_location);
    ASSERT_TRUE(changed);
    EXPECT_TRUE(changed->has_unresolved_remainder)
        << "The unchanged recursive predicate leaves an unbounded return path for the written interval.";
    EXPECT_TRUE(std::ranges::any_of(changed->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == adjacent_write;
    })) << "The reachable post-recursion STORE must remain visible for its own byte interval.";

    /// Reads an integer span attribute without depending on the order of other captured fields.
    /// @param span Captured operation span that owns the attribute.
    /// @param key Fully qualified telemetry attribute name.
    /// @return Integer value when present with the expected type, otherwise no value.
    const auto integer_attribute = [](const telemetry::CapturedSpanRecord& span,
                                      std::string_view key) -> std::optional<std::int64_t> {
        const auto found = std::ranges::find(span.attributes, key, &telemetry::Field::key);
        if (found == span.attributes.end() || !std::holds_alternative<std::int64_t>(found->value))
            return std::nullopt;
        return std::get<std::int64_t>(found->value);
    };
    /// Reads a boolean span attribute without coercing integer counters into flags.
    /// @param span Captured operation span that owns the attribute.
    /// @param key Fully qualified telemetry attribute name.
    /// @return Boolean value when present with the expected type, otherwise no value.
    const auto boolean_attribute = [](const telemetry::CapturedSpanRecord& span,
                                      std::string_view key) -> std::optional<bool> {
        const auto found = std::ranges::find(span.attributes, key, &telemetry::Field::key);
        if (found == span.attributes.end() || !std::holds_alternative<bool>(found->value))
            return std::nullopt;
        return std::get<bool>(found->value);
    };
    const auto& captured_spans = spans.spans();
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [&](const auto& span) {
        return span.name == "global_dfg.solve_recursive_memory_preservation" &&
               boolean_attribute(span, "recode.global_dfg.memory_summary.exact_constant_range") == true &&
               boolean_attribute(span, "recode.global_dfg.memory_summary.preserves") == true &&
               integer_attribute(span, "recode.global_dfg.memory_summary.range_size_bytes") == 4 &&
               integer_attribute(span, "recode.global_dfg.memory_summary.disjoint_store_count") == 1;
    })) << "The successful proof should expose one exact disjoint store in structured tracing.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [&](const auto& span) {
        return span.name == "global_dfg.solve_recursive_memory_preservation" &&
               boolean_attribute(span, "recode.global_dfg.memory_summary.exact_constant_range") == true &&
               boolean_attribute(span, "recode.global_dfg.memory_summary.preserves") == false &&
               integer_attribute(span, "recode.global_dfg.memory_summary.disjoint_store_count") == 0;
    })) << "The adjacent-slot query must get a separate overlapping-write summary.";
    EXPECT_TRUE(std::ranges::any_of(captured_spans, [&](const auto& span) {
        return span.name == "global_dfg.solve_recursive_memory_preservation" &&
               boolean_attribute(span, "recode.global_dfg.memory_summary.cache_hit") == true &&
               boolean_attribute(span, "recode.global_dfg.memory_summary.preserves") == true &&
               integer_attribute(span, "recode.global_dfg.memory_summary.disjoint_store_count") == 1;
    })) << "An identical exact-range query should be served by its own summary cache key.";

    GlobalDfgSliceOrigin preserved_origin{};
    preserved_origin.global_memory_location = GlobalDfgGlobalMemoryLocation{"ram", preserved_slot, 4U};
    GlobalDfgSliceOrigin adjacent_origin{};
    adjacent_origin.global_memory_location = GlobalDfgGlobalMemoryLocation{"ram", adjacent_slot, 4U};
    const std::vector traversal_origins{preserved_origin, adjacent_origin};
    report::verify_function_report(
        service, "RecursiveMemorySummaryPreservesExactDisjointConstantRange",
        "The caller seeds two adjacent four-byte RAM ranges and invokes a recursive function. Every returning "
        "recursive route writes only the second range. A query for the first range should therefore preserve its "
        "seed exactly; a query for the written second range must retain the recursive uncertainty and concrete "
        "0x99 STORE. The report includes both address-specific global-memory traversals.",
        {{recursive_input, *recursive_graph,
          {{"register:0x8:8", "RCX"}, {"unique:0x20:1", "zero comparison"}},
          R"c(void recursive_disjoint_memory_update(void) {
    extern uint32_t adjacent_slot;
    if (RCX == 0U) {
        return;
    }
    // This recursion intentionally has no ranking argument; its post-call write is exactly four bytes.
    recursive_disjoint_memory_update();
    adjacent_slot = 0x99U;
})c"},
         {caller_input, *caller_graph,
          {{"unique:0x28:4", "preserved range read"}, {"unique:0x30:4", "written range read"}},
          R"c(void recursive_disjoint_memory_update(void);
extern uint32_t preserved_slot;
extern uint32_t adjacent_slot; // exactly four bytes after preserved_slot

void recursive_disjoint_memory_caller(void) {
    preserved_slot = 0x77U;
    adjacent_slot = 0x33U;
    recursive_disjoint_memory_update();
    volatile uint32_t first = preserved_slot;
    volatile uint32_t second = adjacent_slot;
    (void)first;
    (void)second;
})c"}},
        {"The recursive function contains one reachable self-call and has a grounded RCX == 0 return path.",
         "Its only write is [adjacent_slot, adjacent_slot + 4), exactly adjacent to the queried preserved interval.",
         "The exact-range call-output query returns complete constant 0x77 for preserved_slot across the recursive closure.",
         "A second query uses [adjacent_slot, adjacent_slot + 4), has a separate cache entry, and stays partial with the concrete 0x99 STORE.",
         "The recursive function's local memory-index row marks the STORE as having an unknown prior effect because a call precedes it; the summary resolves that complete recursive call closure before accepting the STORE's exact address.",
         "The raw global-memory traversals for both ranges remain partial with global_memory_order_unknown; they visualize observed accesses, while the exact call-output result above comes from the range-aware recursive summary."},
        false, {}, {}, traversal_origins, true);
}

/// Verifies a two-arm diamond joins distinct definitions through a PHI indexed by both incoming CFG edges.
/// The report keeps the edge slots visible so the merge can be checked against the true and false predecessor paths.
TEST(GlobalDfgLowPcodeReports, DiamondJoinUsesExactIncomingEdgePhi) {
    constexpr std::uint64_t entry = 0xc000U;
    const auto selector = storage("register", 0x08U, 8U);
    const auto condition = storage("unique", 0x10U, 1U);
    const auto merged = storage("unique", 0x20U, 8U);
    const auto return_value = storage("register", 0U, 8U);

    LowPcodeFixture fixture{"diamond_phi", entry};
    fixture.emit(operation(PcodeOpcode::int_equal, condition, {selector, storage("const", 0U, 8U)}));
    fixture.cbranch("then_arm", condition);
    fixture.emit(operation(PcodeOpcode::copy, merged, {storage("const", 0x22U, 8U)}));
    fixture.branch("join");
    fixture.label("then_arm");
    fixture.emit(operation(PcodeOpcode::copy, merged, {storage("const", 0x11U, 8U)}));
    fixture.label("join");
    fixture.emit(operation(PcodeOpcode::copy, return_value, {merged}));
    fixture.return_from_function();
    const auto input = fixture.finish();

    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto& graph = **built;
    const auto phi = std::ranges::find_if(graph.values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::phi && value.storage == merged;
    });
    ASSERT_NE(phi, graph.values.end());
    ASSERT_EQ(phi->inputs.size(), 2U);
    ASSERT_EQ(phi->phi_incoming_edges.size(), 2U);

    const auto join_use = std::ranges::find_if(graph.operations, [&](const auto& operation) {
        return std::ranges::find(operation.inputs, phi->id) != operation.inputs.end();
    });
    ASSERT_NE(join_use, graph.operations.end());
    std::set<GlobalDfgId> incoming_predecessors;
    std::set<std::uint64_t> incoming_constants;
    for (std::size_t slot = 0; slot < phi->inputs.size(); ++slot) {
        const auto edge = std::ranges::find(graph.cfg_edges, phi->phi_incoming_edges[slot], &GlobalDfgCfgEdge::id);
        ASSERT_NE(edge, graph.cfg_edges.end());
        ASSERT_EQ(edge->destination, join_use->parent_block);
        incoming_predecessors.insert(edge->source);

        const auto source = std::ranges::find(graph.values, phi->inputs[slot], &GlobalDfgValue::id);
        ASSERT_NE(source, graph.values.end());
        ASSERT_TRUE(source->defining_operation);
        const auto definition = std::ranges::find(graph.operations, *source->defining_operation,
                                                  &GlobalDfgOperation::id);
        ASSERT_NE(definition, graph.operations.end());
        ASSERT_EQ(definition->low_pcode.inputs.size(), 1U);
        incoming_constants.insert(definition->low_pcode.inputs.front().offset);
    }
    EXPECT_EQ(incoming_predecessors.size(), 2U);
    EXPECT_EQ(incoming_constants, (std::set<std::uint64_t>{0x11U, 0x22U}));

    report::verify_function_report(
        service,
        "DiamondJoinUsesExactIncomingEdgePhi",
        "A conditional diamond assigns different values to one temporary and consumes the merged value after the join.",
        {{input, *built,
          {{"register:0x0:8", "return_value"}, {"register:0x8:8", "selector"}},
          R"c(uint64_t diamond_phi(uint64_t selector) {
    uint64_t merged;

    // The two arms intentionally define the same machine temporary with different values.
    if (selector == 0U) {
        merged = 0x11U;
    } else {
        merged = 0x22U;
    }

    // The value read here must be the PHI whose slots correspond to both predecessor edges.
    return merged;
})c"}},
        {"The join PHI retains exactly two inputs and two distinct incoming-edge identities.",
         "Both PHI edges target the block that consumes the merged temporary.",
         "The incoming definitions carry constants 0x11 and 0x22 on separate diamond arms."});
}

/// Verifies a backward-address join is not misclassified as a loop and retains both incoming register states.
/// The fixture deliberately places the adjusting arm after its join in address order, which is common in compiler
/// layouts and must not make exact guards or the edge-indexed PHI appear cyclic.
TEST(GlobalDfgLowPcodeReports, BackwardAddressJoinKeepsAcyclicGuardedPhi) {
    constexpr std::uint64_t entry = 0xc100U;
    const auto selector = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0U, 8U);
    const auto condition = storage("unique", 0x10U, 1U);
    const auto incremented = storage("unique", 0x20U, 8U);
    const auto observed = storage("unique", 0x30U, 8U);

    LowPcodeFixture fixture{"backward_address_join", entry};
    fixture.emit(operation(PcodeOpcode::int_not_equal, condition,
                           {selector, storage("const", 0U, 8U)}));
    fixture.cbranch("adjust_arm", condition);
    fixture.branch("join");
    fixture.label("join");
    fixture.emit(operation(PcodeOpcode::copy, observed, {rax}));
    fixture.return_from_function();
    fixture.label("adjust_arm");
    fixture.emit(operation(PcodeOpcode::int_add, incremented, {rax, storage("const", 1U, 8U)}));
    fixture.emit(operation(PcodeOpcode::copy, rax, {incremented}));
    fixture.branch("join");
    const auto input = fixture.finish();

    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built) << built.error().message;
    const auto& graph = **built;
    EXPECT_TRUE(std::ranges::none_of(graph.cfg_edges, &GlobalDfgCfgEdge::is_back_edge))
        << "A branch from a later address back to an earlier-address join is acyclic when the join has no path back.";
    EXPECT_TRUE(std::ranges::none_of(graph.blocks, &GlobalDfgBlock::is_loop_header));

    const auto join_use = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
        return candidate.low_pcode.output == observed;
    });
    ASSERT_NE(join_use, graph.operations.end());
    ASSERT_EQ(join_use->inputs.size(), 1U);
    const auto phi = std::ranges::find_if(graph.values, [&](const auto& value) {
        return value.id == join_use->inputs.front() && value.kind == GlobalDfgValueKind::phi &&
               value.storage == rax;
    });
    ASSERT_NE(phi, graph.values.end());
    ASSERT_EQ(phi->inputs.size(), 2U);
    ASSERT_EQ(phi->phi_incoming_edges.size(), 2U);
    std::set<GlobalDfgId> incoming_sources;
    for (const auto edge_id : phi->phi_incoming_edges) {
        const auto edge = std::ranges::find(graph.cfg_edges, edge_id, &GlobalDfgCfgEdge::id);
        ASSERT_NE(edge, graph.cfg_edges.end());
        EXPECT_FALSE(edge->is_back_edge);
        EXPECT_EQ(edge->destination, std::optional<GlobalDfgId>{join_use->parent_block});
        incoming_sources.insert(edge->source);
    }
    EXPECT_EQ(incoming_sources.size(), 2U);

    const auto adjustment = std::ranges::find_if(graph.operations, [&](const auto& candidate) {
        return candidate.low_pcode.output == incremented;
    });
    ASSERT_NE(adjustment, graph.operations.end());
    const auto guard = graph.operation_guards.find(adjustment->id);
    ASSERT_NE(guard, graph.operation_guards.end());
    ASSERT_TRUE(guard->second.typed_alternatives);
    ASSERT_TRUE(guard->second.typed_alternatives_complete);
    ASSERT_EQ(guard->second.typed_alternatives->size(), 1U);
    ASSERT_EQ(guard->second.typed_alternatives->front().atoms.size(), 1U);
    EXPECT_EQ(guard->second.typed_alternatives->front().atoms.front().predicate.predicate,
              GlobalDfgPredicateOperator::not_equal);

    report::verify_function_report(
        service, "BackwardAddressJoinKeepsAcyclicGuardedPhi",
        "A non-null-style branch assigns an adjusted RAX value in a later-address block, then joins an unchanged "
        "fallthrough state at an earlier address. The CFG must preserve both edge-indexed states without inventing a loop.",
        {{input, *built,
          {{"register:0x0:8", "RAX"}, {"register:0x8:8", "selector"}},
          R"c(uint64_t backward_address_join(uint64_t selector, uint64_t value) {
    uint64_t joined;
    if (selector != 0U) {
        value += 1U;
    }
    joined = value;
    return joined;
})c"}},
        {"The join reads an edge-indexed RAX PHI with both predecessor edges.",
         "The later-address adjustment block is not labeled a loop header and retains its exact selector guard.",
         "The unchanged and incremented values remain separate inputs to the joined machine state."});
}

/// Verifies six Microsoft x64 fastcall arguments and a floating-point return through raw Low P-code operations.
/// The second argument is a 32-bit float in XMM1; arguments five and six map from callee-entry stack LOADs to
/// caller outgoing STOREs, and the XMM0 return is observed through its call-effect continuation.
TEST(GlobalDfgLowPcodeReports, MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t caller_entry = 0xd000U;
    constexpr std::uint64_t callee_entry = 0xe000U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto xmm1 = storage("register", 0x108U, 4U);
    const auto r8 = storage("register", 0x40U, 8U);
    const auto r9 = storage("register", 0x48U, 8U);
    const auto xmm0 = storage("register", 0x100U, 4U);
    const auto xmm6 = storage("register", 0x130U, 16U);
    const auto rbx = storage("register", 0x18U, 8U);
    const auto rdx = storage("register", 0x10U, 8U);
    const auto callee_rbx_observation = storage("unique", 0xb8U, 8U);
    const auto caller_rdx_observation = storage("unique", 0xc0U, 8U);
    const auto caller_xmm6_observation = storage("unique", 0xc8U, 16U);
    const auto caller_fifth_address = storage("unique", 0x80U, 8U);
    const auto caller_sixth_address = storage("unique", 0x88U, 8U);
    const auto caller_returned_float = storage("unique", 0xb0U, 4U);
    const auto callee_argument_five = storage("stack", 0x28U, 8U);
    const auto callee_argument_six = storage("stack", 0x30U, 8U);
    const auto callee_fifth_address = storage("unique", 0x90U, 8U);
    const auto callee_sixth_address = storage("unique", 0x98U, 8U);
    const auto loaded_fifth = storage("unique", 0xa0U, 8U);
    const auto loaded_sixth = storage("unique", 0xa8U, 8U);
    constexpr std::uint64_t floating_argument_bits = 0x40200000U; // IEEE-754 single-precision float 2.5.

    GlobalDfgMachineEffectProfile profile;
    profile.id = "microsoft-x64-fastcall-argument-map";
    profile.return_address_size = 8U;
    profile.stack_pointer = storage("register", 0x20U, 8U);
    profile.convention_is_established = true;

    LowPcodeFixture caller{"fastcall_A", caller_entry};
    caller.emit(operation(PcodeOpcode::copy, rcx, {storage("const", 0x11U, 8U)}));
    caller.emit(operation(PcodeOpcode::copy, xmm1, {storage("const", floating_argument_bits, 4U)}));
    caller.emit(operation(PcodeOpcode::copy, r8, {storage("const", 0x33U, 8U)}));
    caller.emit(operation(PcodeOpcode::copy, r9, {storage("const", 0x44U, 8U)}));
    // RBX is deliberately populated as a tempting extra argument; the ABI profile must not bind it as one.
    caller.emit(operation(PcodeOpcode::copy, rbx, {storage("const", 0xb0U, 8U)}));
    caller.emit(operation(PcodeOpcode::copy, xmm6, {storage("const", 0x1234U, 16U)}));
    caller.emit(operation(PcodeOpcode::int_add, caller_fifth_address,
                         {profile.stack_pointer.value(), storage("const", 0x20U, 8U)}));
    caller.emit(operation(PcodeOpcode::store, std::nullopt,
                         {storage("const", 1U, 8U), caller_fifth_address, storage("const", 0x55U, 8U)},
                         memory_space("ram")));
    caller.emit(operation(PcodeOpcode::int_add, caller_sixth_address,
                         {profile.stack_pointer.value(), storage("const", 0x28U, 8U)}));
    caller.emit(operation(PcodeOpcode::store, std::nullopt,
                         {storage("const", 1U, 8U), caller_sixth_address, storage("const", 0x66U, 8U)},
                         memory_space("ram")));
    caller.call(callee_entry);
    // Retain the returned XMM0 value so a traversal can demonstrate the callee-exit call-effect edge.
    caller.emit(operation(PcodeOpcode::copy, caller_returned_float, {xmm0}));
    caller.emit(operation(PcodeOpcode::copy, caller_rdx_observation, {rdx}));
    caller.emit(operation(PcodeOpcode::copy, caller_xmm6_observation, {xmm6}));
    caller.return_from_function();
    auto caller_input = caller.finish();
    caller_input.effect_profile = profile;

    const auto fp_first = storage("unique", 0x10U, 4U);
    const auto fp_third = storage("unique", 0x18U, 4U);
    const auto fp_fourth = storage("unique", 0x20U, 4U);
    const auto fp_fifth = storage("unique", 0x28U, 4U);
    const auto fp_sixth = storage("unique", 0x30U, 4U);
    const auto fp_second_plus_zero = storage("unique", 0x38U, 4U);
    const auto fp_sum_one = storage("unique", 0x40U, 4U);
    const auto fp_sum_two = storage("unique", 0x48U, 4U);
    const auto fp_sum_three = storage("unique", 0x50U, 4U);
    const auto fp_sum_four = storage("unique", 0x58U, 4U);
    const auto fp_sum_five = storage("unique", 0x60U, 4U);
    LowPcodeFixture callee{"fastcall_B", callee_entry};
    callee.emit(operation(PcodeOpcode::float_int_to_float, fp_first, {rcx}));
    callee.emit(operation(PcodeOpcode::float_add, fp_second_plus_zero, {xmm1, storage("const", 0U, 4U)}));
    callee.emit(operation(PcodeOpcode::float_int_to_float, fp_third, {r8}));
    callee.emit(operation(PcodeOpcode::float_int_to_float, fp_fourth, {r9}));
    // A malformed body may read an unassigned volatile register, but the ABI profile must not bind it as an argument.
    callee.emit(operation(PcodeOpcode::copy, callee_rbx_observation, {rbx}));
    callee.emit(operation(PcodeOpcode::int_add, callee_fifth_address,
                         {profile.stack_pointer.value(), storage("const", 0x28U, 8U)}));
    callee.emit(operation(PcodeOpcode::load, loaded_fifth,
                         {storage("const", 1U, 8U), callee_fifth_address}, memory_space("ram")));
    callee.emit(operation(PcodeOpcode::float_int_to_float, fp_fifth, {loaded_fifth}));
    callee.emit(operation(PcodeOpcode::int_add, callee_sixth_address,
                         {profile.stack_pointer.value(), storage("const", 0x30U, 8U)}));
    callee.emit(operation(PcodeOpcode::load, loaded_sixth,
                         {storage("const", 1U, 8U), callee_sixth_address}, memory_space("ram")));
    callee.emit(operation(PcodeOpcode::float_int_to_float, fp_sixth, {loaded_sixth}));
    callee.emit(operation(PcodeOpcode::float_add, fp_sum_one, {fp_second_plus_zero, fp_first}));
    callee.emit(operation(PcodeOpcode::float_add, fp_sum_two, {fp_sum_one, fp_third}));
    callee.emit(operation(PcodeOpcode::float_add, fp_sum_three, {fp_sum_two, fp_fourth}));
    callee.emit(operation(PcodeOpcode::float_add, fp_sum_four, {fp_sum_three, fp_fifth}));
    callee.emit(operation(PcodeOpcode::float_add, fp_sum_five, {fp_sum_four, fp_sixth}));
    callee.emit(operation(PcodeOpcode::copy, xmm0, {fp_sum_five}));
    // Deliberately write a non-return register so query-time call effects can prove it is not a result.
    callee.emit(operation(PcodeOpcode::copy, rdx, {storage("const", 0xdeadU, 8U)}));
    // Deliberately violate the XMM6 preservation rule; the caller must still see its pre-call XMM6 state.
    callee.emit(operation(PcodeOpcode::copy, xmm6, {storage("const", 0xdeadbeefU, 16U)}));
    callee.return_from_function();
    const auto callee_input = callee.finish();

    const auto convention_result = microsoft_x64_test_profile();
    ASSERT_TRUE(convention_result) << (convention_result ? "" : convention_result.error().message);
    ASSERT_TRUE(convention_result->has_value());
    GlobalDfgServiceOptions service_options;
    service_options.default_calling_convention_profile = convention_result->value();
    // Applying the profile at service scope exercises the global default; neither function input sets an override.
    GlobalDataFlowService service{std::move(service_options)};
    const auto callee_graph = service.build_function(callee_input);
    ASSERT_TRUE(callee_graph);
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph);
    ASSERT_TRUE((*callee_graph)->calling_convention_profile);
    ASSERT_TRUE((*caller_graph)->calling_convention_profile);
    EXPECT_EQ((*callee_graph)->calling_convention_profile->id, "microsoft-x64.windows.v1");
    EXPECT_EQ((*caller_graph)->calling_convention_profile->id, "microsoft-x64.windows.v1");
    EXPECT_FALSE(caller_input.calling_convention_profile);
    EXPECT_FALSE(callee_input.calling_convention_profile);
    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [&](const auto& boundary) {
        return boundary.direct_target == callee_entry;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());
    const auto callee_rsp_entry = std::ranges::find_if((*callee_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == *profile.stack_pointer;
    });
    ASSERT_NE(callee_rsp_entry, (*callee_graph)->values.end());
    const auto callee_xmm1_entry = std::ranges::find_if((*callee_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == xmm1;
    });
    ASSERT_NE(callee_xmm1_entry, (*callee_graph)->values.end());
    const auto callee_xmm0_result = std::ranges::find_if((*callee_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == xmm0;
    });
    ASSERT_NE(callee_xmm0_result, (*callee_graph)->values.end());
    const auto caller_xmm0_call_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == xmm0 &&
               value.call_site == call->id;
    });
    ASSERT_NE(caller_xmm0_call_effect, (*caller_graph)->values.end());
    const auto caller_return_use = std::ranges::find_if((*caller_graph)->operations, [&](const auto& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{caller_returned_float};
    });
    ASSERT_NE(caller_return_use, (*caller_graph)->operations.end());
    const auto caller_rbx_write = std::ranges::find_if((*caller_graph)->operations, [&](const auto& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{rbx};
    });
    ASSERT_NE(caller_rbx_write, (*caller_graph)->operations.end());
    const auto caller_rbx_definition = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rbx &&
               value.defining_operation == caller_rbx_write->id;
    });
    ASSERT_NE(caller_rbx_definition, (*caller_graph)->values.end());
    const auto callee_rbx_entry = std::ranges::find_if((*callee_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rbx;
    });
    ASSERT_NE(callee_rbx_entry, (*callee_graph)->values.end());
    const auto callee_rbx_read = std::ranges::find_if((*callee_graph)->operations, [&](const auto& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{callee_rbx_observation};
    });
    ASSERT_NE(callee_rbx_read, (*callee_graph)->operations.end());
    const auto callee_rdx_write = std::ranges::find_if((*callee_graph)->operations, [&](const auto& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{rdx};
    });
    ASSERT_NE(callee_rdx_write, (*callee_graph)->operations.end());
    const auto callee_rdx_definition = std::ranges::find_if((*callee_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rdx &&
               value.defining_operation == callee_rdx_write->id;
    });
    ASSERT_NE(callee_rdx_definition, (*callee_graph)->values.end());
    const auto caller_rdx_call_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rdx && value.call_site == call->id;
    });
    ASSERT_NE(caller_rdx_call_effect, (*caller_graph)->values.end());
    const auto caller_rdx_read = std::ranges::find_if((*caller_graph)->operations, [&](const auto& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{caller_rdx_observation};
    });
    ASSERT_NE(caller_rdx_read, (*caller_graph)->operations.end());
    const auto caller_xmm6_write = std::ranges::find_if((*caller_graph)->operations, [&](const auto& operation) {
        return operation.low_pcode.output == std::optional<StorageLocation>{xmm6};
    });
    ASSERT_NE(caller_xmm6_write, (*caller_graph)->operations.end());
    const auto caller_xmm6_definition = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == xmm6 &&
               value.defining_operation == caller_xmm6_write->id;
    });
    ASSERT_NE(caller_xmm6_definition, (*caller_graph)->values.end());
    const GlobalDfgNodeRef callee_xmm0_ref{callee_input.function.key, (*callee_graph)->graph_version,
                                           callee_xmm0_result->id, false};
    const GlobalDfgNodeRef caller_call_effect_ref{caller_input.function.key, (*caller_graph)->graph_version,
                                                  caller_xmm0_call_effect->id, false};
    const auto returned_value_slice = service.forward_slice(
        GlobalDfgSliceOrigin{callee_input.function.key, callee_xmm1_entry->id, false,
                             (*callee_graph)->graph_version});
    // The returned value and its caller use form a complete path; no additional source relay is needed past that use.
    EXPECT_FALSE(returned_value_slice.incomplete) << returned_value_slice.incomplete_reason;
    EXPECT_TRUE(returned_value_slice.incomplete_reason.empty());
    EXPECT_TRUE(std::ranges::any_of(returned_value_slice.edges, [&](const auto& edge) {
        return edge.dependency == callee_xmm0_ref && edge.dependent == caller_call_effect_ref &&
               edge.kind == GlobalDfgEdgeKind::call_effect;
    })) << "The callee's XMM0 definition must reach its caller's matching call-effect value.";
    EXPECT_TRUE(std::ranges::any_of(returned_value_slice.nodes, [&](const auto& node) {
        return node.function == caller_input.function.key && node.is_operation &&
               node.id == caller_return_use->id;
    })) << "The returned call-effect value must continue to its caller-side consumer.";
    const GlobalDfgNodeRef callee_xmm1_ref{callee_input.function.key, (*callee_graph)->graph_version,
                                           callee_xmm1_entry->id, false};
    const GlobalDfgNodeRef caller_return_use_ref{caller_input.function.key, (*caller_graph)->graph_version,
                                                caller_return_use->id, true};
    // Confirm the complete result contains a connected path from the parameter lane through XMM0 to its caller.
    // @param start Function-qualified value where the edge walk begins.
    // @param goal Function-qualified node whose reachability is being checked.
    // @return True if the returned dependency-to-consumer edges connect the two nodes.
    const auto traversal_reaches = [&](const GlobalDfgNodeRef& start, const GlobalDfgNodeRef& goal) {
        std::vector<GlobalDfgNodeRef> pending{start};
        std::vector<GlobalDfgNodeRef> visited;
        while (!pending.empty()) {
            auto current = std::move(pending.back());
            pending.pop_back();
            if (std::ranges::find(visited, current) != visited.end())
                continue;
            visited.push_back(current);
            for (const auto& edge : returned_value_slice.edges) {
                if (edge.dependency == current)
                    pending.push_back(edge.dependent);
            }
        }
        return std::ranges::find(visited, goal) != visited.end();
    };
    EXPECT_TRUE(traversal_reaches(callee_xmm1_ref, callee_xmm0_ref));
    EXPECT_TRUE(traversal_reaches(callee_xmm1_ref, caller_return_use_ref));
    const auto rejected_rbx = service.resolve_call_input(call->id, GlobalDfgLocation{rbx, false, {}});
    ASSERT_TRUE(rejected_rbx);
    EXPECT_TRUE(rejected_rbx->has_unresolved_remainder);
    EXPECT_EQ(rejected_rbx->incomplete_reason, "storage_not_an_argument_for_calling_convention");
    ASSERT_EQ(rejected_rbx->alternatives.size(), 1U);
    EXPECT_EQ(rejected_rbx->alternatives.front().value.kind, GlobalDfgValueKind::unknown);
    EXPECT_FALSE(rejected_rbx->alternatives.front().value.value_id)
        << "A rejected register must not retain the caller's concrete RBX definition as its argument source.";
    const auto rejected_rbx_traversal = service.backward_slice(GlobalDfgSliceOrigin{
        callee_input.function.key, callee_rbx_entry->id, false, (*callee_graph)->graph_version});
    EXPECT_TRUE(rejected_rbx_traversal.incomplete);
    EXPECT_FALSE(std::ranges::any_of(rejected_rbx_traversal.nodes, [&](const auto& node) {
        return node.function == caller_input.function.key &&
               ((!node.is_operation && node.id == caller_rbx_definition->id) ||
                (node.is_operation && node.id == caller_rbx_write->id));
    })) << "A backward slice must not reconnect the unassigned RBX entry to the caller's tempting write.";
    const auto ignored_rdx_return = service.resolve_call_output(call->id, GlobalDfgLocation{rdx, false, {}});
    ASSERT_TRUE(ignored_rdx_return);
    EXPECT_TRUE(ignored_rdx_return->has_unresolved_remainder);
    EXPECT_EQ(ignored_rdx_return->incomplete_reason, "storage_is_not_a_return_register");
    EXPECT_FALSE(std::ranges::any_of(ignored_rdx_return->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::operation_output &&
               alternative.value.function == std::optional<FunctionKey>{callee_input.function.key};
    })) << "RDX's body-local write must not be advertised as a fastcall return value.";
    const auto rejected_rdx_traversal = service.backward_slice(GlobalDfgSliceOrigin{
        caller_input.function.key, caller_rdx_call_effect->id, false, (*caller_graph)->graph_version});
    EXPECT_TRUE(rejected_rdx_traversal.incomplete);
    EXPECT_EQ(rejected_rdx_traversal.incomplete_reason, "storage_is_not_a_return_register");
    EXPECT_FALSE(std::ranges::any_of(rejected_rdx_traversal.nodes, [&](const auto& node) {
        return node.function == callee_input.function.key &&
               ((!node.is_operation && node.id == callee_rdx_definition->id) ||
                (node.is_operation && node.id == callee_rdx_write->id));
    })) << "A backward slice must not follow a non-return RDX write into the caller's call effect.";
    const auto preserved_xmm6 = service.resolve_call_output(call->id, GlobalDfgLocation{xmm6, false, {}});
    ASSERT_TRUE(preserved_xmm6);
    EXPECT_FALSE(preserved_xmm6->has_unresolved_remainder) << preserved_xmm6->incomplete_reason;
    ASSERT_EQ(preserved_xmm6->alternatives.size(), 1U);
    EXPECT_EQ(preserved_xmm6->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    EXPECT_EQ(preserved_xmm6->alternatives.front().value.function,
              std::optional<FunctionKey>{caller_input.function.key});
    EXPECT_EQ(preserved_xmm6->alternatives.front().value.value_id,
              std::optional<GlobalDfgId>{caller_xmm6_definition->id});
    bool saw_global_profile_build_span = false;
    bool saw_rejected_input_span = false;
    bool saw_rejected_output_span = false;
    for (const auto& span : spans.spans()) {
        if (span.name == "global_dfg.service.build_function") {
            const auto profile_attribute = std::ranges::find(
                span.attributes, "recode.global_dfg.calling_convention_profile", &telemetry::Field::key);
            saw_global_profile_build_span = saw_global_profile_build_span ||
                (profile_attribute != span.attributes.end() &&
                 std::holds_alternative<std::string>(profile_attribute->value) &&
                 std::get<std::string>(profile_attribute->value) == "microsoft-x64.windows.v1");
        }
        if (span.name == "global_dfg.query.resolve_call_input") {
            const auto filter_attribute = std::ranges::find(
                span.attributes, "recode.global_dfg.calling_convention.filter_applied", &telemetry::Field::key);
            saw_rejected_input_span = saw_rejected_input_span ||
                (filter_attribute != span.attributes.end() && std::holds_alternative<bool>(filter_attribute->value) &&
                 std::get<bool>(filter_attribute->value));
        }
        if (span.name == "global_dfg.query.resolve_call_output") {
            const auto filter_attribute = std::ranges::find(
                span.attributes, "recode.global_dfg.calling_convention.filter_applied", &telemetry::Field::key);
            saw_rejected_output_span = saw_rejected_output_span ||
                (filter_attribute != span.attributes.end() && std::holds_alternative<bool>(filter_attribute->value) &&
                 std::get<bool>(filter_attribute->value));
        }
    }
    EXPECT_TRUE(saw_global_profile_build_span);
    EXPECT_TRUE(saw_rejected_input_span);
    EXPECT_TRUE(saw_rejected_output_span);
    ASSERT_EQ(callee_rbx_read->low_pcode.inputs.size(), 1U);
    EXPECT_EQ(callee_rbx_read->low_pcode.inputs.front(), rbx);
    ASSERT_EQ(caller_rdx_read->low_pcode.inputs.size(), 1U);
    EXPECT_EQ(caller_rdx_read->low_pcode.inputs.front(), rdx);
    // RSP makes the stack argument address paths visible; XMM1 follows a callee input through the returned XMM0.
    std::vector<GlobalDfgSliceOrigin> traversal_origins{
        GlobalDfgSliceOrigin{callee_input.function.key, callee_rsp_entry->id, false,
                             (*callee_graph)->graph_version},
        GlobalDfgSliceOrigin{callee_input.function.key, callee_xmm1_entry->id, false,
                             (*callee_graph)->graph_version},
        GlobalDfgSliceOrigin{callee_input.function.key, callee_rbx_entry->id, false,
                             (*callee_graph)->graph_version},
        GlobalDfgSliceOrigin{caller_input.function.key, caller_rdx_call_effect->id, false,
                             (*caller_graph)->graph_version}};

    // These pairs spell out the positional Microsoft x64 map: the first four logical arguments use their
    // position-specific registers, and callee stack offsets include the call-pushed return address.
    const std::array expected_arguments{
        std::tuple{rcx, rcx, std::uint64_t{0x11U}},
        std::tuple{xmm1, xmm1, floating_argument_bits},
        std::tuple{r8, r8, std::uint64_t{0x33U}},
        std::tuple{r9, r9, std::uint64_t{0x44U}},
        std::tuple{callee_argument_five, caller_fifth_address, std::uint64_t{0x55U}},
        std::tuple{callee_argument_six, caller_sixth_address, std::uint64_t{0x66U}},
    };
    // Keep caller-state query envelopes for the report because stack contents live in memory and RBX is explicitly
    // outside the declared fastcall argument map.
    std::vector<report::GlobalDfgCallInputReportObservation> call_input_observations;
    for (const auto& [callee_storage, caller_storage, expected_constant] : expected_arguments) {
        const auto resolved = service.resolve_call_input(call->id, GlobalDfgLocation{callee_storage, false, {}});
        ASSERT_TRUE(resolved);
        EXPECT_FALSE(resolved->has_unresolved_remainder);
        ASSERT_EQ(resolved->alternatives.size(), 1U);
        const auto& source = resolved->alternatives.front().value;
        if (callee_storage.space.name() == "stack") {
            // Real stack STORE queries resolve directly to the stored value operand, not a synthetic stack varnode.
            ASSERT_EQ(source.kind, GlobalDfgValueKind::constant);
            EXPECT_EQ(source.constant_value, expected_constant);
            // The fixture uses one raw LOAD for each declared stack slot; retain that operation beside the query.
            ASSERT_TRUE(callee_storage.offset == callee_argument_five.offset ||
                        callee_storage.offset == callee_argument_six.offset);
            const auto loaded_storage = callee_storage.offset == callee_argument_five.offset
                                            ? loaded_fifth
                                            : loaded_sixth;
            const auto callee_load = std::ranges::find_if((*callee_graph)->operations, [&](const auto& operation) {
                return operation.low_pcode.opcode == PcodeOpcode::load &&
                       operation.low_pcode.output == std::optional<StorageLocation>{loaded_storage};
            });
            ASSERT_NE(callee_load, (*callee_graph)->operations.end());
            call_input_observations.push_back(
                report::GlobalDfgCallInputReportObservation{
                    call->id, "fastcall_B", GlobalDfgLocation{callee_storage, false, {}}, *resolved,
                    GlobalDfgNodeRef{callee_input.function.key, (*callee_graph)->graph_version, callee_load->id, true}});
            continue;
        }
        ASSERT_EQ(source.kind, GlobalDfgValueKind::operation_output);
        ASSERT_EQ(source.function, std::optional<FunctionKey>{caller_input.function.key});
        ASSERT_TRUE(source.value_id);
        const auto definition = std::ranges::find((*caller_graph)->values, *source.value_id, &GlobalDfgValue::id);
        ASSERT_NE(definition, (*caller_graph)->values.end());
        ASSERT_TRUE(definition->defining_operation);
        const auto write = std::ranges::find((*caller_graph)->operations, *definition->defining_operation,
                                             &GlobalDfgOperation::id);
        ASSERT_NE(write, (*caller_graph)->operations.end());
        EXPECT_EQ(write->low_pcode.output, std::optional<StorageLocation>{caller_storage});
        ASSERT_EQ(write->low_pcode.inputs.size(), 1U);
        EXPECT_EQ(write->low_pcode.inputs.front().space.name(), "const");
        EXPECT_EQ(write->low_pcode.inputs.front().offset, expected_constant);
    }

    call_input_observations.push_back(report::GlobalDfgCallInputReportObservation{
        call->id, "fastcall_B", GlobalDfgLocation{rbx, false, {}}, *rejected_rbx,
        std::nullopt});

    // This fixture explicitly selects register:0x20:8 as its stack pointer, so the report can safely name it RSP.
    report::verify_function_report(
        service,
        "MicrosoftX64FastcallSixArgumentsWithFloatSecondArgument",
        "A calls B with six Microsoft x64 fastcall arguments: positions zero through three use registers, argument two is a 32-bit float, and positions four and five use raw SP-relative STORE/LOAD operations.",
        {{caller_input, *caller_graph, microsoft_x64_report_register_names(),
          R"c(float __fastcall fastcall_B(uint64_t first, float second, uint64_t third,
                                uint64_t fourth, uint64_t fifth, uint64_t sixth);

extern uint64_t RCX;
extern uint64_t RBX;
extern uint64_t RDX;
extern float XMM1;
extern __m128 XMM6_vector;
extern uint64_t R8;
extern uint64_t R9;

void __fastcall fastcall_A(void) {
    // Low P-code places logical positions zero through three into RCX, XMM1, R8, and R9.
    RCX = 0x11U;
    XMM1 = 2.5f;
    R8 = 0x33U;
    R9 = 0x44U;
    RBX = 0xb0U; // The callee's body reads this, but the selected ABI does not assign it as an argument.
    XMM6_vector = (__m128){0x1234U};

    // Positions four and five are written by stores whose addresses are derived from the pre-call stack pointer.
    uint64_t fifth = 0x55U;
    uint64_t sixth = 0x66U;
    // Keep the callee's XMM0 return observable in the caller continuation.
    volatile float observed_result = fastcall_B(RCX, XMM1, R8, R9, fifth, sixth);
    (void)observed_result;
    volatile uint64_t ignored_nonreturn_register = RDX;
    (void)ignored_nonreturn_register;
    return;
})c"},
         {callee_input, *callee_graph, microsoft_x64_report_register_names(),
          R"c(float __fastcall fastcall_B(uint64_t first, float second, uint64_t third,
                                uint64_t fourth, uint64_t fifth, uint64_t sixth) {
    extern uint64_t RBX;
    extern uint64_t RDX;
    extern __m128 XMM6_vector;
    // The second position arrives as a 32-bit float in XMM1; integer positions are converted only to show their flow.
    // At callee entry, the pushed return address places fifth and sixth at [RSP + 0x28] and [RSP + 0x30].
    (void)RBX; // Reading an unassigned register remains an unresolved machine-state observation.
    RDX = 0xdeadU; // RDX is volatile, but this calling convention has no RDX return slot.
    XMM6_vector = (__m128){0xdeadbeefU}; // XMM6 is preserved, so the caller retains its pre-call state.
    return (float)first + second + (float)third + (float)fourth + (float)fifth + (float)sixth;
})c"}},
        {"The four register argument positions resolve from RCX, XMM1, R8, and R9; the callee's RBX read is not bound as a formal argument.",
         "Callee stack:0x28 resolves to the caller's outgoing stack:0x20 write after subtracting the 8-byte return address.",
         "Callee stack:0x30 resolves to the caller's outgoing stack:0x28 write after subtracting the 8-byte return address.",
         "Argument two retains the raw 32-bit IEEE-754 representation of the float value 2.5.",
         "The returned XMM0 value crosses the call-effect boundary and reaches a caller-side observation.",
         "The callee writes RDX and the caller reads it after the call, but the configured convention returns no RDX value.",
         "XMM6 is preserved by Windows x64: even though the fixture callee writes it, the caller's post-call value resolves to its own pre-call definition."},
        false, {}, std::move(call_input_observations),
        std::move(traversal_origins));
}

/// Verifies an input-level profile overrides the service default and controls that callee's entry binding.
/// The caller retains the global profile while the target explicitly declares RBX as its parameter register.
TEST(GlobalDfgCallingConvention, FunctionProfileOverridesServiceDefault) {
    constexpr std::uint64_t caller_entry = 0x1e000U;
    constexpr std::uint64_t callee_entry = 0x1f000U;
    const auto rbx = storage("register", 0x18U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto observed = storage("unique", 0x20U, 8U);

    AbiCallingConventionProfile service_default;
    service_default.id = "fixture.global.rcx.v1";
    service_default.compiler_spec_id = "fixture";
    service_default.stack_argument_alignment = 8U;
    service_default.argument_register_slots = {
        AbiRegisterSlot{0U, AbiValueClass::integer_or_pointer, rcx},
    };
    service_default.return_register_slots = {
        AbiRegisterSlot{0U, AbiValueClass::integer_or_pointer, storage("register", 0x00U, 8U)},
    };

    auto function_override = service_default;
    function_override.id = "fixture.function.rbx.v1";
    function_override.argument_register_slots = {
        AbiRegisterSlot{0U, AbiValueClass::integer_or_pointer, rbx},
    };
    function_override.return_register_slots = {
        AbiRegisterSlot{0U, AbiValueClass::integer_or_pointer, storage("register", 0x10U, 8U)},
    };

    LowPcodeFixture caller{"profile_override_caller", caller_entry};
    caller.emit(operation(PcodeOpcode::copy, rbx, {storage("const", 0x77U, 8U)}));
    caller.call(callee_entry);
    caller.return_from_function();
    auto caller_input = caller.finish();

    LowPcodeFixture callee{"profile_override_callee", callee_entry};
    callee.emit(operation(PcodeOpcode::copy, observed, {rbx}));
    callee.return_from_function();
    auto callee_input = callee.finish();
    callee_input.calling_convention_profile = function_override;

    GlobalDfgServiceOptions options;
    options.default_calling_convention_profile = service_default;
    GlobalDataFlowService service{std::move(options)};
    const auto callee_graph = service.build_function(callee_input);
    ASSERT_TRUE(callee_graph);
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph);
    ASSERT_TRUE((*caller_graph)->calling_convention_profile);
    ASSERT_TRUE((*callee_graph)->calling_convention_profile);
    EXPECT_EQ((*caller_graph)->calling_convention_profile->id, "fixture.global.rcx.v1");
    EXPECT_EQ((*callee_graph)->calling_convention_profile->id, "fixture.function.rbx.v1");

    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [&](const auto& boundary) {
        return boundary.direct_target == callee_entry;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());
    const auto incoming = service.resolve_call_input(call->id, GlobalDfgLocation{rbx, false, {}});
    ASSERT_TRUE(incoming);
    EXPECT_FALSE(incoming->has_unresolved_remainder) << incoming->incomplete_reason;
    ASSERT_EQ(incoming->alternatives.size(), 1U);
    EXPECT_EQ(incoming->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    EXPECT_EQ(incoming->alternatives.front().value.function,
              std::optional<FunctionKey>{caller_input.function.key});

    // The portable snapshot must retain both the service default and the function's explicit override.
    const auto snapshot = service.save_portable_snapshot();
    ASSERT_TRUE(snapshot) << (snapshot ? "" : snapshot.error().message);
    GlobalDataFlowService restored_service;
    ASSERT_TRUE(restored_service.load_portable_snapshot(*snapshot));
    const auto restored_caller = restored_service.get_local_graph(caller_input.function.key);
    const auto restored_callee = restored_service.get_local_graph(callee_input.function.key);
    ASSERT_TRUE(restored_caller);
    ASSERT_TRUE(restored_callee);
    ASSERT_TRUE((*restored_caller)->calling_convention_profile);
    ASSERT_TRUE((*restored_callee)->calling_convention_profile);
    EXPECT_EQ((*restored_caller)->calling_convention_profile->id, "fixture.global.rcx.v1");
    EXPECT_EQ((*restored_callee)->calling_convention_profile->id, "fixture.function.rbx.v1");
}

/// Verifies functions with no convention retain the historical broad register boundary behavior.
/// RBX reads and RDX writes remain queryable when neither a global nor function-specific profile is supplied.
TEST(GlobalDfgCallingConvention, MissingProfileKeepsBroadRegisterResolution) {
    constexpr std::uint64_t caller_entry = 0x20000U;
    constexpr std::uint64_t callee_entry = 0x21000U;
    const auto rbx = storage("register", 0x18U, 8U);
    const auto rdx = storage("register", 0x10U, 8U);
    const auto observed = storage("unique", 0x20U, 8U);

    LowPcodeFixture caller{"broad_policy_caller", caller_entry};
    caller.emit(operation(PcodeOpcode::copy, rbx, {storage("const", 0x55U, 8U)}));
    caller.call(callee_entry);
    caller.emit(operation(PcodeOpcode::copy, observed, {rdx}));
    caller.return_from_function();
    const auto caller_input = caller.finish();

    LowPcodeFixture callee{"broad_policy_callee", callee_entry};
    callee.emit(operation(PcodeOpcode::copy, observed, {rbx}));
    callee.emit(operation(PcodeOpcode::copy, rdx, {storage("const", 0x99U, 8U)}));
    callee.return_from_function();
    const auto callee_input = callee.finish();

    GlobalDataFlowService service;
    const auto callee_graph = service.build_function(callee_input);
    ASSERT_TRUE(callee_graph);
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph);
    EXPECT_FALSE((*callee_graph)->calling_convention_profile);
    EXPECT_FALSE((*caller_graph)->calling_convention_profile);
    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [&](const auto& boundary) {
        return boundary.direct_target == callee_entry;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());

    const auto incoming = service.resolve_call_input(call->id, GlobalDfgLocation{rbx, false, {}});
    ASSERT_TRUE(incoming);
    EXPECT_FALSE(incoming->has_unresolved_remainder) << incoming->incomplete_reason;
    ASSERT_EQ(incoming->alternatives.size(), 1U);
    EXPECT_EQ(incoming->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    EXPECT_EQ(incoming->alternatives.front().value.function,
              std::optional<FunctionKey>{caller_input.function.key});

    const auto outgoing = service.resolve_call_output(call->id, GlobalDfgLocation{rdx, false, {}});
    ASSERT_TRUE(outgoing);
    EXPECT_FALSE(outgoing->has_unresolved_remainder) << outgoing->incomplete_reason;
    ASSERT_EQ(outgoing->alternatives.size(), 1U);
    EXPECT_EQ(outgoing->alternatives.front().value.kind, GlobalDfgValueKind::operation_output);
    EXPECT_EQ(outgoing->alternatives.front().value.function,
              std::optional<FunctionKey>{callee_input.function.key});
}

/// Verifies that local control flow keeps vehicle-only and ped-only field reads under their own type guards.
/// The fixture loads the shared entity prefix first, branches on the discriminator, and reports every field path.
TEST(GlobalDfgLowPcodeReports, DiscriminatorSelectsVehicleAndPedFields) {
    constexpr std::uint64_t entry = 0xf000U;
    const auto entity = storage("register", 0x08U, 8U);
    const auto id_address = storage("unique", 0x20U, 8U);
    const auto id = storage("unique", 0x28U, 4U);
    const auto id_snapshot = storage("unique", 0x30U, 4U);
    const auto type_address = storage("unique", 0x38U, 8U);
    const auto type = storage("unique", 0x40U, 4U);
    const auto vehicle_condition = storage("register", 0x90U, 1U);
    const auto ped_condition = storage("register", 0x91U, 1U);
    const auto vehicle_speed_address = storage("unique", 0x48U, 8U);
    const auto vehicle_speed = storage("unique", 0x50U, 4U);
    const auto vehicle_fuel_address = storage("unique", 0x58U, 8U);
    const auto vehicle_fuel = storage("unique", 0x60U, 4U);
    const auto ped_health_address = storage("unique", 0x68U, 8U);
    const auto ped_health = storage("unique", 0x70U, 4U);
    const auto ped_stamina_address = storage("unique", 0x78U, 8U);
    const auto ped_stamina = storage("unique", 0x80U, 4U);
    const auto return_value = storage("register", 0x100U, 4U);
    const auto ram_space = storage("const", 1U);

    LowPcodeFixture fixture{"inspect_entity", entry};
    fixture.emit(operation(PcodeOpcode::int_add, id_address, {entity, storage("const", 0U, 8U)}));
    fixture.emit(operation(PcodeOpcode::load, id, {ram_space, id_address}, memory_space("ram")));
    fixture.emit(operation(PcodeOpcode::copy, id_snapshot, {id}));
    fixture.emit(operation(PcodeOpcode::int_add, type_address, {entity, storage("const", 4U, 8U)}));
    fixture.emit(operation(PcodeOpcode::load, type, {ram_space, type_address}, memory_space("ram")));
    fixture.emit(operation(PcodeOpcode::int_equal, vehicle_condition, {type, storage("const", 1U, 4U)}));
    fixture.cbranch("vehicle", vehicle_condition);
    fixture.emit(operation(PcodeOpcode::int_equal, ped_condition, {type, storage("const", 2U, 4U)}));
    fixture.cbranch("ped", ped_condition);
    fixture.emit(operation(PcodeOpcode::copy, return_value, {storage("const", 0U, 4U)}));
    fixture.return_from_function();

    // Each variant branch reads only its own layout offsets and returns a value computed from those fields.
    fixture.label("vehicle");
    fixture.emit(operation(PcodeOpcode::int_add, vehicle_speed_address, {entity, storage("const", 8U, 8U)}));
    fixture.emit(operation(PcodeOpcode::load, vehicle_speed, {ram_space, vehicle_speed_address}, memory_space("ram")));
    fixture.emit(operation(PcodeOpcode::int_add, vehicle_fuel_address, {entity, storage("const", 12U, 8U)}));
    fixture.emit(operation(PcodeOpcode::load, vehicle_fuel, {ram_space, vehicle_fuel_address}, memory_space("ram")));
    fixture.emit(operation(PcodeOpcode::float_add, return_value, {vehicle_speed, vehicle_fuel}));
    fixture.return_from_function();

    fixture.label("ped");
    fixture.emit(operation(PcodeOpcode::int_add, ped_health_address, {entity, storage("const", 16U, 8U)}));
    fixture.emit(operation(PcodeOpcode::load, ped_health, {ram_space, ped_health_address}, memory_space("ram")));
    fixture.emit(operation(PcodeOpcode::int_add, ped_stamina_address, {entity, storage("const", 20U, 8U)}));
    fixture.emit(operation(PcodeOpcode::load, ped_stamina, {ram_space, ped_stamina_address}, memory_space("ram")));
    fixture.emit(operation(PcodeOpcode::float_add, return_value, {ped_health, ped_stamina}));
    fixture.return_from_function();
    const auto input = fixture.finish();

    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto& graph = **built;
    EXPECT_EQ(count_opcode(graph, PcodeOpcode::load), 6U);
    EXPECT_EQ(count_opcode(graph, PcodeOpcode::cbranch), 2U);
    EXPECT_EQ(count_opcode(graph, PcodeOpcode::float_add), 2U);

    // The normalized field offsets are the object-layout contract: two shared fields and two fields per subtype.
    std::set<std::int64_t> loaded_offsets;
    for (const auto& access : graph.memory_accesses) {
        if (!access.is_write && access.normalized_offset)
            loaded_offsets.insert(*access.normalized_offset);
    }
    EXPECT_EQ(loaded_offsets, (std::set<std::int64_t>{0, 4, 8, 12, 16, 20}));

    // The report's field offsets are meaningful only if the CFG guard table keeps each subtype read on its own arm.
    for (const auto& access : graph.memory_accesses) {
        if (access.is_write || !access.normalized_offset || *access.normalized_offset < 8)
            continue;
        const auto guard = graph.operation_guards.find(access.operation);
        ASSERT_NE(guard, graph.operation_guards.end());
        ASSERT_TRUE(guard->second.complete);
        if (*access.normalized_offset == 8 || *access.normalized_offset == 12) {
            EXPECT_NE(guard->second.expression.find("const:1:4"), std::string::npos)
                << "Vehicle field at byte offset " << *access.normalized_offset << " lost its type == 1 guard: "
                << guard->second.expression;
            EXPECT_EQ(guard->second.expression.find("const:2:4"), std::string::npos)
                << "Vehicle field inherited the ped-only predicate";
        } else {
            EXPECT_NE(guard->second.expression.find("const:2:4"), std::string::npos)
                << "Ped field at byte offset " << *access.normalized_offset << " lost its type == 2 guard: "
                << guard->second.expression;
            // The guard renderer may encode the false vehicle arm as either a negated equality or normalized !=.
            const bool rejects_vehicle_tag = guard->second.expression.find("!= const:1:4") != std::string::npos ||
                                             guard->second.expression.find("!(") != std::string::npos;
            EXPECT_TRUE(rejects_vehicle_tag)
                << "Ped field must retain the false edge of the prior vehicle comparison";
        }
    }

    report::verify_function_report(
        service,
        "DiscriminatorSelectsVehicleAndPedFields",
        "One entity function reads common id/type fields, then follows separate vehicle and ped discriminator guards to subtype-only data.",
        {{input, *built,
          {{"register:0x8:8", "entity"}, {"register:0x90:1", "is_vehicle"},
           {"register:0x91:1", "is_ped"}, {"register:0x100:4", "return_value"}},
          R"c(typedef unsigned int uint32_t;

typedef struct Entity {
    uint32_t id;   // Shared identity field at byte offset 0.
    uint32_t type; // Shared discriminator at byte offset 4: 1 means vehicle, 2 means ped.
} Entity;

typedef struct Vehicle {
    Entity common;
    float speed; // Vehicle-only field at byte offset 8.
    float fuel;  // Vehicle-only field at byte offset 12.
} Vehicle;

typedef struct Ped {
    Entity common;
    uint32_t reserved[2]; // Explicit padding keeps the following fields at byte offsets 16 and 20.
    float health;  // Ped-only field at byte offset 16.
    float stamina; // Ped-only field at byte offset 20.
} Ped;

float inspect_entity(Entity *entity) {
    // Keep the shared identifier read visible alongside the discriminator load.
    volatile uint32_t observed_id = entity->id;
    uint32_t type = entity->type;
    (void)observed_id;

    if (type == 1U) {
        Vehicle *vehicle = (Vehicle *)entity;
        return vehicle->speed + vehicle->fuel;
    }
    if (type == 2U) {
        Ped *ped = (Ped *)entity;
        return ped->health + ped->stamina;
    }
    return 0.0f;
})c"}},
        {"The common prefix loads id at offset 0 and type at offset 4 before either subtype branch.",
         "Vehicle reads at offsets 8 and 12 occur only on the type == 1 control-flow arm.",
         "Ped reads at offsets 16 and 20 occur only on the type == 2 control-flow arm."});
}

/// Verifies a shared callee graph keeps its local access unguarded while preserving Y/Z caller predicates.
/// The context remains predicate-Unknown because X does not locally constrain the discriminator before its id LOAD.
TEST(GlobalDfgLowPcodeReports, GuardedVehicleAndPedCallersRemainSeparate) {
    constexpr std::uint64_t entity_inspect_entry = 0x11000U;
    constexpr std::uint64_t handle_vehicle_entry = 0x12000U;
    constexpr std::uint64_t handle_ped_entry = 0x13000U;
    const auto entity = storage("register", 0x08U, 8U);
    const auto ram_space = storage("const", 1U);

    // X is built as a standalone local graph. The context query below keeps Y/Z guards attached to their own call
    // sites instead of writing those caller predicates into X's immutable local access guard.
    const auto id_address = storage("unique", 0x10U, 8U);
    const auto id = storage("unique", 0x18U, 4U);
    const auto type_address = storage("unique", 0x20U, 8U);
    const auto type = storage("unique", 0x28U, 4U);
    const auto id_observation = storage("unique", 0x30U, 4U);
    const auto type_observation = storage("unique", 0x38U, 4U);
    LowPcodeFixture entity_inspect{"entity_inspect", entity_inspect_entry};
    entity_inspect.emit(operation(PcodeOpcode::int_add, id_address, {entity, storage("const", 0U, 8U)}));
    entity_inspect.emit(operation(PcodeOpcode::load, id, {ram_space, id_address}, memory_space("ram")));
    entity_inspect.emit(operation(PcodeOpcode::copy, id_observation, {id}));
    entity_inspect.emit(operation(PcodeOpcode::int_add, type_address, {entity, storage("const", 4U, 8U)}));
    entity_inspect.emit(operation(PcodeOpcode::load, type, {ram_space, type_address}, memory_space("ram")));
    entity_inspect.emit(operation(PcodeOpcode::copy, type_observation, {type}));
    entity_inspect.return_from_function();
    const auto entity_inspect_input = entity_inspect.finish();

    /// Builds either guarded caller using the same shape so only its discriminator value and call label vary.
    /// @param name Stable function name assigned to the caller fixture.
    /// @param entry Caller entry address used to keep all three functions disjoint.
    /// @param discriminator Type value that must dominate the direct call to X.
    /// @param call_label Label assigned to the matching branch's call block.
    /// @return Standalone input snapshot for the caller's local CFG and DFG.
    const auto build_guarded_caller = [&](std::string name, std::uint64_t entry, std::uint64_t discriminator,
                                          std::string call_label) {
        const auto tag_address = storage("unique", entry + 0x10U, 8U);
        const auto tag = storage("unique", entry + 0x18U, 4U);
        const auto condition = storage("register", 0x90U, 1U);
        LowPcodeFixture caller{std::move(name), entry};
        caller.emit(operation(PcodeOpcode::int_add, tag_address, {entity, storage("const", 4U, 8U)}));
        caller.emit(operation(PcodeOpcode::load, tag, {ram_space, tag_address}, memory_space("ram")));
        caller.emit(operation(PcodeOpcode::int_equal, condition, {tag, storage("const", discriminator, 4U)}));
        caller.cbranch(call_label, condition);
        caller.return_from_function();
        caller.label(call_label);
        caller.call(entity_inspect_entry);
        caller.return_from_function();
        return caller.finish();
    };
    const auto handle_vehicle_input = build_guarded_caller("handle_vehicle", handle_vehicle_entry, 1U, "vehicle");
    const auto handle_ped_input = build_guarded_caller("handle_ped", handle_ped_entry, 2U, "ped");

    GlobalDataFlowService service;
    const auto entity_inspect_graph = service.build_function(entity_inspect_input);
    ASSERT_TRUE(entity_inspect_graph);
    const auto handle_vehicle_graph = service.build_function(handle_vehicle_input);
    ASSERT_TRUE(handle_vehicle_graph);
    const auto handle_ped_graph = service.build_function(handle_ped_input);
    ASSERT_TRUE(handle_ped_graph);
    EXPECT_TRUE((*entity_inspect_graph)->call_boundaries.empty());

    /// Checks the caller-local guard, direct target, and branching structure independently for Y or Z.
    /// @param graph Function-local graph for one guarded caller.
    /// @param expected_discriminator Constant compared with Entity.type in that caller.
    /// @return No value; GoogleTest records each structural mismatch against the owning function graph.
    const auto expect_guarded_call = [&](const GlobalDfgLocalGraph& graph, std::uint64_t expected_discriminator) {
        const auto compare = std::ranges::find_if(graph.operations, [](const auto& item) {
            return item.low_pcode.opcode == PcodeOpcode::int_equal;
        });
        ASSERT_NE(compare, graph.operations.end());
        ASSERT_EQ(compare->low_pcode.inputs.size(), 2U);
        EXPECT_EQ(compare->low_pcode.inputs.back().space.name(), "const");
        EXPECT_EQ(compare->low_pcode.inputs.back().offset, expected_discriminator);

        const auto call = std::ranges::find_if(graph.call_boundaries, [](const auto& boundary) {
            return boundary.kind == GlobalDfgCallKind::direct;
        });
        ASSERT_NE(call, graph.call_boundaries.end());
        EXPECT_EQ(call->direct_target, entity_inspect_entry);
        EXPECT_EQ(count_opcode(graph, PcodeOpcode::cbranch), 1U);
        EXPECT_FALSE(graph.cfg_edges.empty());
    };
    expect_guarded_call(**handle_vehicle_graph, 1U);
    expect_guarded_call(**handle_ped_graph, 2U);

    const auto id_access = std::ranges::find_if((*entity_inspect_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 0;
    });
    ASSERT_NE(id_access, (*entity_inspect_graph)->memory_accesses.end());
    const auto contexts = service.find_contexts_of_access(entity_inspect_input.function.key, id_access->id);
    ASSERT_TRUE(contexts);
    ASSERT_EQ(contexts->contexts.size(), 2U);
    EXPECT_FALSE(contexts->incomplete) << contexts->incomplete_reason;
    EXPECT_TRUE(std::ranges::all_of(contexts->contexts, [](const auto& context) {
        return context.object_binding_proven && !context.unresolved_context &&
               context.local_guard.expression == "true" && context.call_chain.size() == 1U &&
               context.compatibility == GlobalDfgContextCompatibility::unknown;
    }));
    EXPECT_EQ(contexts->filtered_incompatible_contexts, 0U);
    EXPECT_TRUE(std::ranges::any_of(contexts->contexts, [](const auto& context) {
        return context.call_chain.front().find("handle_vehicle") != std::string::npos &&
               context.caller_guard.find("const:1:4") != std::string::npos;
    }));
    EXPECT_TRUE(std::ranges::any_of(contexts->contexts, [](const auto& context) {
        return context.call_chain.front().find("handle_ped") != std::string::npos &&
               context.caller_guard.find("const:2:4") != std::string::npos;
    }));

    report::verify_function_report(
        service,
        "GuardedVehicleAndPedCallersRemainSeparate",
        "Two callers check different Entity.type values before invoking one common function; the report keeps the callee's local guard separate from both caller-specific contexts and marks predicate compatibility unknown because X has no local tag guard.",
        {{entity_inspect_input, *entity_inspect_graph,
          {{"register:0x8:8", "entity"}},
          R"c(typedef unsigned int uint32_t;

typedef struct Entity {
    uint32_t id;
    uint32_t type;
} Entity;

void entity_inspect(Entity *entity) {
    // X observes only fields in the shared Entity prefix; its graph has no caller-derived type guard.
    volatile uint32_t observed_id = entity->id;
    volatile uint32_t observed_type = entity->type;
    (void)observed_id;
    (void)observed_type;
})c"},
         {handle_vehicle_input, *handle_vehicle_graph,
          {{"register:0x8:8", "entity"}, {"register:0x90:1", "is_vehicle"}},
          R"c(typedef unsigned int uint32_t;

typedef struct Entity {
    uint32_t id;
    uint32_t type;
} Entity;

void entity_inspect(Entity *entity); // Global prototype for the shared callee.

void handle_vehicle(Entity *entity) {
    // Only the vehicle discriminator reaches the call to X.
    if (entity->type != 1U) {
        return;
    }
    entity_inspect(entity);
})c"},
         {handle_ped_input, *handle_ped_graph,
          {{"register:0x8:8", "entity"}, {"register:0x90:1", "is_ped"}},
          R"c(typedef unsigned int uint32_t;

typedef struct Entity {
    uint32_t id;
    uint32_t type;
} Entity;

void entity_inspect(Entity *entity); // Global prototype for the shared callee.

void handle_ped(Entity *entity) {
    // Only the ped discriminator reaches the call to X.
    if (entity->type != 2U) {
        return;
    }
    entity_inspect(entity);
})c"}},
        {"entity_inspect is built and rendered as its own local graph, without an incoming caller context.",
         "handle_vehicle has a local type == 1 guard on its direct call to entity_inspect.",
         "handle_ped has a local type == 2 guard on its direct call to entity_inspect.",
         "The id LOAD has no callee-local discriminator guard, so predicate compatibility remains unknown even though both caller guards and object bindings are retained.",
         "Context completeness, object binding, call-site provenance, and local-versus-caller guards come from the service result below."},
        false,
        {{"Incoming contexts for entity_inspect's id LOAD", *contexts}});
}

/// Reports how two tag-constrained callers select distinct field groups inside one shared nested discriminator graph.
/// Each local graph stays immutable; typed context results show both compatible guards and the filtered alternative.
TEST(GlobalDfgLowPcodeReports, NestedTagContextsSelectDistinctFieldGroups) {
    constexpr std::uint64_t target_entry = 0x15000U;
    constexpr std::uint64_t first_caller_entry = 0x16000U;
    constexpr std::uint64_t second_caller_entry = 0x17000U;
    const auto entity = storage("register", 0x08U, 8U);
    const auto ram_space = storage("const", 1U);

    // X first separates the object type, then reads flags and a field only under that type's nested branch.
    const auto type_address = storage("unique", target_entry + 0x10U, 8U);
    const auto type_value = storage("unique", target_entry + 0x18U, 4U);
    const auto type_condition = storage("register", 0x90U, 1U);
    const auto flags_address = storage("unique", target_entry + 0x20U, 8U);
    const auto flags_value = storage("unique", target_entry + 0x28U, 4U);
    const auto flags_condition = storage("register", 0x91U, 1U);
    const auto first_field_address = storage("unique", target_entry + 0x30U, 8U);
    const auto first_field_value = storage("unique", target_entry + 0x38U, 4U);
    const auto second_field_address = storage("unique", target_entry + 0x40U, 8U);
    const auto second_field_value = storage("unique", target_entry + 0x48U, 4U);
    LowPcodeFixture target{"nested_entity_access", target_entry};
    target.emit(operation(PcodeOpcode::int_add, type_address, {entity, storage("const", 4U, 8U)}));
    target.emit(operation(PcodeOpcode::load, type_value, {ram_space, type_address}, memory_space("ram")));
    target.emit(operation(PcodeOpcode::int_equal, type_condition, {type_value, storage("const", 1U, 4U)}));
    target.cbranch("type_one", type_condition);
    target.emit(operation(PcodeOpcode::int_equal, type_condition, {type_value, storage("const", 2U, 4U)}));
    target.cbranch("type_two", type_condition);
    target.return_from_function();
    target.label("type_one");
    target.emit(operation(PcodeOpcode::int_add, flags_address, {entity, storage("const", 8U, 8U)}));
    target.emit(operation(PcodeOpcode::load, flags_value, {ram_space, flags_address}, memory_space("ram")));
    target.emit(operation(PcodeOpcode::int_equal, flags_condition, {flags_value, storage("const", 3U, 4U)}));
    target.cbranch("first_field", flags_condition);
    target.return_from_function();
    target.label("first_field");
    target.emit(operation(PcodeOpcode::int_add, first_field_address,
                          {entity, storage("const", 0x50U, 8U)}));
    target.emit(operation(PcodeOpcode::load, first_field_value, {ram_space, first_field_address}, memory_space("ram")));
    target.return_from_function();
    target.label("type_two");
    target.emit(operation(PcodeOpcode::int_add, flags_address, {entity, storage("const", 8U, 8U)}));
    target.emit(operation(PcodeOpcode::load, flags_value, {ram_space, flags_address}, memory_space("ram")));
    target.emit(operation(PcodeOpcode::int_equal, flags_condition, {flags_value, storage("const", 4U, 4U)}));
    target.cbranch("second_field", flags_condition);
    target.return_from_function();
    target.label("second_field");
    target.emit(operation(PcodeOpcode::int_add, second_field_address,
                          {entity, storage("const", 0x60U, 8U)}));
    target.emit(operation(PcodeOpcode::load, second_field_value,
                         {ram_space, second_field_address}, memory_space("ram")));
    target.return_from_function();
    const auto target_input = target.finish();

    /// Creates one caller that checks the same two object fields before calling the shared target.
    /// @param name Stable function identity used for graph and report row provenance.
    /// @param entry Disjoint code entry assigned to this caller graph.
    /// @param type Required object type value.
    /// @param flags Required object flags value.
    /// @return Portable caller snapshot with a two-level guarded direct call.
    const auto build_caller = [&](std::string name, std::uint64_t entry, std::uint64_t type,
                                  std::uint64_t flags) {
        const auto caller_type_address = storage("unique", entry + 0x10U, 8U);
        const auto caller_type_value = storage("unique", entry + 0x18U, 4U);
        const auto caller_type_condition = storage("register", 0x90U, 1U);
        const auto caller_flags_address = storage("unique", entry + 0x20U, 8U);
        const auto caller_flags_value = storage("unique", entry + 0x28U, 4U);
        const auto caller_flags_condition = storage("register", 0x91U, 1U);
        LowPcodeFixture caller{name, entry};
        caller.emit(operation(PcodeOpcode::int_add, caller_type_address,
                              {entity, storage("const", 4U, 8U)}));
        caller.emit(operation(PcodeOpcode::load, caller_type_value,
                              {ram_space, caller_type_address}, memory_space("ram")));
        caller.emit(operation(PcodeOpcode::int_equal, caller_type_condition,
                              {caller_type_value, storage("const", type, 4U)}));
        caller.cbranch("check_flags", caller_type_condition);
        caller.return_from_function();
        caller.label("check_flags");
        caller.emit(operation(PcodeOpcode::int_add, caller_flags_address,
                              {entity, storage("const", 8U, 8U)}));
        caller.emit(operation(PcodeOpcode::load, caller_flags_value,
                              {ram_space, caller_flags_address}, memory_space("ram")));
        caller.emit(operation(PcodeOpcode::int_equal, caller_flags_condition,
                              {caller_flags_value, storage("const", flags, 4U)}));
        caller.cbranch("invoke", caller_flags_condition);
        caller.return_from_function();
        caller.label("invoke");
        caller.call(target_entry);
        caller.return_from_function();
        return caller.finish();
    };
    const auto first_caller_input = build_caller("nested_vehicle_handler", first_caller_entry, 1U, 3U);
    const auto second_caller_input = build_caller("nested_ped_handler", second_caller_entry, 2U, 4U);

    GlobalDataFlowService service;
    const auto target_graph = service.build_function(target_input);
    ASSERT_TRUE(target_graph);
    const auto first_caller_graph = service.build_function(first_caller_input);
    ASSERT_TRUE(first_caller_graph);
    const auto second_caller_graph = service.build_function(second_caller_input);
    ASSERT_TRUE(second_caller_graph);
    const auto first_access = std::ranges::find_if((*target_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 0x50;
    });
    const auto second_access = std::ranges::find_if((*target_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 0x60;
    });
    ASSERT_NE(first_access, (*target_graph)->memory_accesses.end());
    ASSERT_NE(second_access, (*target_graph)->memory_accesses.end());
    const auto first_contexts = service.find_contexts_of_access(target_input.function.key, first_access->id);
    const auto second_contexts = service.find_contexts_of_access(target_input.function.key, second_access->id);
    ASSERT_TRUE(first_contexts);
    ASSERT_TRUE(second_contexts);
    ASSERT_EQ(first_contexts->contexts.size(), 1U);
    ASSERT_EQ(second_contexts->contexts.size(), 1U);
    EXPECT_FALSE(first_contexts->incomplete) << first_contexts->incomplete_reason;
    EXPECT_FALSE(second_contexts->incomplete) << second_contexts->incomplete_reason;
    EXPECT_EQ(first_contexts->filtered_incompatible_contexts, 1U);
    EXPECT_EQ(second_contexts->filtered_incompatible_contexts, 1U);
    EXPECT_EQ(first_contexts->contexts.front().compatibility, GlobalDfgContextCompatibility::compatible);
    EXPECT_EQ(second_contexts->contexts.front().compatibility, GlobalDfgContextCompatibility::compatible);
    EXPECT_EQ(first_contexts->contexts.front().call_chain.size(), 1U);
    EXPECT_EQ(second_contexts->contexts.front().call_chain.size(), 1U);
    EXPECT_NE((*target_graph)->operation_guards.at(first_access->operation).expression.find("const:1:4"),
              std::string::npos);
    EXPECT_NE((*target_graph)->operation_guards.at(second_access->operation).expression.find("const:2:4"),
              std::string::npos);

    report::verify_function_report(
        service,
        "NestedTagContextsSelectDistinctFieldGroups",
        "One shared function branches on Entity.type and then Entity.flags; callers constrained to (1, 3) and (2, 4) retain only their compatible field group.",
        {{target_input, *target_graph, {{"register:0x8:8", "entity"}},
          R"c(typedef unsigned int uint32_t;
typedef unsigned char uint8_t;

typedef struct Entity {
    uint32_t id;
    uint32_t type;
    uint32_t flags;
    uint8_t reserved_0c[0x44];
    uint32_t vehicle_payload;
    uint8_t reserved_54[0x0c];
    uint32_t ped_payload;
} Entity;

void nested_entity_access(Entity *entity) {
    if (entity->type == 1U && entity->flags == 3U) {
        volatile uint32_t observed = entity->vehicle_payload; // Offset 0x50.
        (void)observed;
    }
    if (entity->type == 2U && entity->flags == 4U) {
        volatile uint32_t observed = entity->ped_payload; // Offset 0x60.
        (void)observed;
    }
})c"},
         {first_caller_input, *first_caller_graph, {{"register:0x8:8", "entity"}},
          R"c(typedef unsigned int uint32_t;
typedef struct Entity Entity;
void nested_entity_access(Entity *entity);

void nested_vehicle_handler(Entity *entity) {
    if (entity->type == 1U && entity->flags == 3U) {
        nested_entity_access(entity);
    }
})c"},
         {second_caller_input, *second_caller_graph, {{"register:0x8:8", "entity"}},
          R"c(typedef unsigned int uint32_t;
typedef struct Entity Entity;
void nested_entity_access(Entity *entity);

void nested_ped_handler(Entity *entity) {
    if (entity->type == 2U && entity->flags == 4U) {
        nested_entity_access(entity);
    }
})c"}},
        {"The callee's local graph retains both field groups and their own nested tag guards.",
         "The (type=1, flags=3) caller is compatible with offset 0x50 and filtered from offset 0x60.",
         "The (type=2, flags=4) caller is compatible with offset 0x60 and filtered from offset 0x50.",
         "No local graph is cloned or rewritten when caller contexts are queried."},
        false,
        {{"Incoming contexts for the Entity.vehicle_payload LOAD", *first_contexts},
         {"Incoming contexts for the Entity.ped_payload LOAD", *second_contexts}});
}

/// Verifies a full-width XMM memory load, a four-byte Db lane multiply, and a distinct full-width memory store.
/// The traversal origins expose the loaded vector, transformed lane, and composed XMM0 value so every stage can be
/// followed backward to its inputs and forward through the preserving register write into the destination STORE.
TEST(GlobalDfgLowPcodeReports, XmmSecondFloatLaneMemoryRoundTrip) {
    auto input = xmm_second_lane_memory_fixture();
    const auto xmm0 = storage("register", 0x100U, 16U);
    const auto xmm0_db = storage("register", 0x104U, 4U);
    const auto source_address = storage("const", 0x2000U, 8U);
    const auto destination_address = storage("const", 0x3000U, 8U);
    const auto loaded_vector = storage("unique", 0x140U, 16U);
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built);
    const auto& graph = **built;

    // Identify each operation by its machine effect so the test proves the intended ordered vector transformation.
    ASSERT_EQ(count_opcode(graph, PcodeOpcode::load), 1U);
    ASSERT_EQ(count_opcode(graph, PcodeOpcode::subpiece), 1U);
    ASSERT_EQ(count_opcode(graph, PcodeOpcode::float_mult), 1U);
    ASSERT_EQ(count_opcode(graph, PcodeOpcode::store), 1U);
    const auto load = std::ranges::find_if(graph.operations, [&](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::load &&
               operation.low_pcode.output == std::optional<StorageLocation>{loaded_vector};
    });
    ASSERT_NE(load, graph.operations.end());
    ASSERT_EQ(load->low_pcode.inputs.size(), 2U);
    EXPECT_EQ(load->low_pcode.inputs[1], source_address);
    const auto xmm_copy = std::ranges::find_if(graph.operations, [&](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::copy &&
               operation.low_pcode.output == std::optional<StorageLocation>{xmm0};
    });
    ASSERT_NE(xmm_copy, graph.operations.end());
    ASSERT_EQ(xmm_copy->low_pcode.inputs.size(), 1U);
    EXPECT_EQ(xmm_copy->low_pcode.inputs.front(), loaded_vector);

    const auto lane_extract = std::ranges::find_if(graph.operations, [&](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::subpiece &&
               operation.low_pcode.output == std::optional<StorageLocation>{xmm0_db};
    });
    ASSERT_NE(lane_extract, graph.operations.end());
    ASSERT_EQ(lane_extract->low_pcode.inputs.size(), 2U);
    EXPECT_EQ(lane_extract->low_pcode.inputs.front(), xmm0);
    EXPECT_EQ(lane_extract->low_pcode.inputs[1], storage("const", 0x4U, 4U));
    const auto multiply = std::ranges::find_if(graph.operations, [&](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::float_mult &&
               operation.low_pcode.output == std::optional<StorageLocation>{xmm0_db};
    });
    ASSERT_NE(multiply, graph.operations.end());
    ASSERT_EQ(multiply->low_pcode.inputs.size(), 2U);
    EXPECT_EQ(multiply->low_pcode.inputs.front(), xmm0_db);
    EXPECT_EQ(multiply->low_pcode.inputs[1], storage("const", 0x40000000U, 4U));

    const auto store = std::ranges::find_if(graph.operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::store;
    });
    ASSERT_NE(store, graph.operations.end());
    ASSERT_EQ(store->low_pcode.inputs.size(), 3U);
    EXPECT_EQ(store->low_pcode.inputs[2], xmm0);
    const auto source_access = std::ranges::find_if(graph.memory_accesses, [&](const auto& access) {
        return !access.is_write && access.operation == load->id;
    });
    ASSERT_NE(source_access, graph.memory_accesses.end());
    EXPECT_EQ(source_access->size_bytes, 16U);
    EXPECT_EQ(source_access->normalized_base, std::optional<StorageLocation>{source_address});
    EXPECT_EQ(source_access->normalized_offset, 0);
    const auto destination_access = std::ranges::find_if(graph.memory_accesses, [&](const auto& access) {
        return access.is_write && access.operation == store->id;
    });
    ASSERT_NE(destination_access, graph.memory_accesses.end());
    EXPECT_EQ(destination_access->size_bytes, 16U);
    EXPECT_EQ(destination_access->normalized_base, std::optional<StorageLocation>{destination_address});
    EXPECT_EQ(destination_access->normalized_offset, 0);

    // Resolve the actual SSA values so each report traversal begins at a meaningful point in the vector flow.
    const auto loaded_value = std::ranges::find_if(graph.values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == loaded_vector &&
               value.defining_operation == load->id;
    });
    ASSERT_NE(loaded_value, graph.values.end());
    const auto multiplied_lane = std::ranges::find_if(graph.values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == xmm0_db &&
               value.defining_operation == multiply->id;
    });
    ASSERT_NE(multiplied_lane, graph.values.end());
    const auto composed_vector = std::ranges::find_if(graph.values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::register_composition && value.storage == xmm0 &&
               value.defining_operation == multiply->id;
    });
    ASSERT_NE(composed_vector, graph.values.end());

    const GlobalDfgNodeRef store_ref{input.function.key, graph.graph_version, store->id, true};
    const auto lane_origin = GlobalDfgSliceOrigin{input.function.key, multiplied_lane->id, false, graph.graph_version};
    const auto lane_backward = service.backward_slice(lane_origin);
    const auto lane_forward = service.forward_slice(lane_origin);
    // External RAM is intentionally an unknown source: the backward graph must show the LOAD frontier explicitly.
    EXPECT_TRUE(lane_backward.incomplete);
    EXPECT_EQ(lane_backward.incomplete_reason, "unmodeled_dependency_relation");
    // With fixed, disjoint addresses and a known lane-preservation rule, every local consumer reaches the STORE.
    EXPECT_FALSE(lane_forward.incomplete) << lane_forward.incomplete_reason;
    EXPECT_TRUE(std::ranges::find(lane_backward.nodes, store_ref) == lane_backward.nodes.end())
        << "The backward direction must stop at the lane's definition chain, before its later store consumer.";
    EXPECT_TRUE(std::ranges::find(lane_forward.nodes, store_ref) != lane_forward.nodes.end())
        << "The changed lane must reach the full-vector STORE through register composition.";

    // These labels explain why the test uses one full-width read and write while naming the selected lane precisely.
    std::vector<GlobalDfgSliceOrigin> traversal_origins{
        GlobalDfgSliceOrigin{input.function.key, loaded_value->id, false, graph.graph_version},
        lane_origin,
        GlobalDfgSliceOrigin{input.function.key, composed_vector->id, false, graph.graph_version}};
    report::verify_function_report(
        service,
        "XmmSecondFloatLaneMemoryRoundTrip",
        "Read one 16-byte vector from RAM address 0x2000 into XMM0, multiply only XMM0_Db (XMM0-relative byte offset 0x4, width 4) by 2.0f, preserve the other twelve bytes, and store all 16 bytes at the distinct RAM address 0x3000.",
        {{input, *built,
          {{"register:0x100:16", "XMM0"}, {"register:0x104:4", "XMM0_Db"},
           {"unique:0x140:16", "loaded 16-byte XMM vector"}},
          R"c(#include <string.h>

void scale_second_float_lane(void) {
    float lanes[4];

    // One 16-byte LOAD supplies all four 32-bit lanes from the exact source RAM address.
    memcpy(lanes, (const void *)0x2000, 16);

    // XMM0_Db is lane one: four bytes at XMM0-relative offset 0x4.
    lanes[1] *= 2.0f;

    // The updated vector is written as one 16-byte value to a distinct RAM address.
    memcpy((void *)0x3000, lanes, 16);
})c"}},
        {"The memory-access facts are one 16-byte RAM LOAD at address 0x2000 and one separate 16-byte RAM STORE at address 0x3000.",
         "The memory table retains its compact ordered predecessor M1 on M2; exact constant intervals 0x2000..0x200f and 0x3000..0x300f are disjoint, so the predecessor does not represent a data dependency here.",
         "XMM0 is the full 16-byte register at provider offset 0x100; XMM0_Db is its four-byte slice at provider offset 0x104, therefore byte offset 0x4 within XMM0.",
         "FLOAT_MULT consumes only XMM0_Db and the binary32 constant 0x40000000, whose IEEE-754 value is 2.0f.",
         "The explicit preserve-unwritten-bits profile rule composes the changed Db lane with the original XMM0 bytes before the destination STORE.",
         "Backward traversal stops at the external 16-byte RAM LOAD because this fixture does not invent a preceding STORE; forward traversal from the changed lane is complete through the XMM0 composition to the destination STORE."},
        false, {}, {}, std::move(traversal_origins));
}

/// Verifies one joined CALL preserves both source definitions and its complete disjunctive path guard.
/// Forward traversal from either definition must reach the callee without reporting the sibling as its consumer.
TEST(GlobalDfgBoundaryIntegration, OneCallsiteRetainsTwoGuardedInputAlternatives) {
    constexpr std::uint64_t caller_entry = 0x15000U;
    constexpr std::uint64_t callee_entry = 0x15100U;
    const auto condition = storage("register", 0x80U, 1U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);

    LowPcodeFixture caller{"guarded_shared_callsite", caller_entry};
    caller.cbranch("alternate", condition);
    caller.emit(operation(PcodeOpcode::copy, rcx, {storage("const", 0x111100U, 8U)}));
    caller.branch("join");
    caller.label("alternate");
    caller.emit(operation(PcodeOpcode::copy, rcx, {storage("const", 0x222200U, 8U)}));
    caller.label("join");
    caller.call(callee_entry);
    caller.return_from_function();
    const auto caller_input = caller.finish();

    LowPcodeFixture callee{"guarded_shared_callee", callee_entry};
    callee.emit(operation(PcodeOpcode::copy, rax, {rcx}));
    callee.return_from_function();
    const auto callee_input = callee.finish();

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const auto callee_graph = service.build_function(callee_input);
    ASSERT_TRUE(callee_graph);
    const auto caller_graph = service.build_function(caller_input);
    ASSERT_TRUE(caller_graph);
    const auto* call = find_direct_call(**caller_graph, callee_entry);
    ASSERT_NE(call, nullptr);
    const auto incoming = service.resolve_call_input(call->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(incoming);
    EXPECT_FALSE(incoming->has_unresolved_remainder) << incoming->incomplete_reason;
    ASSERT_EQ(incoming->alternatives.size(), 2U);

    std::map<std::uint64_t, GlobalDfgNodeRef> sources_by_constant;
    std::set<std::string> source_definition_guards;
    for (const auto& alternative : incoming->alternatives) {
        ASSERT_NE(alternative.certainty, GlobalDfgProofState::unknown);
        ASSERT_NE(alternative.guard, "true") << "The join must retain the branch condition for each source.";
        ASSERT_TRUE(alternative.value.value_id);
        const auto source = std::ranges::find((*caller_graph)->values, *alternative.value.value_id,
                                              &GlobalDfgValue::id);
        ASSERT_NE(source, (*caller_graph)->values.end());
        ASSERT_TRUE(source->defining_operation);
        const auto definition = std::ranges::find((*caller_graph)->operations, *source->defining_operation,
                                                  &GlobalDfgOperation::id);
        ASSERT_NE(definition, (*caller_graph)->operations.end());
        ASSERT_EQ(definition->low_pcode.opcode, PcodeOpcode::copy);
        ASSERT_EQ(definition->low_pcode.inputs.size(), 1U);
        const auto definition_guard = (*caller_graph)->operation_guards.find(definition->id);
        ASSERT_NE(definition_guard, (*caller_graph)->operation_guards.end());
        ASSERT_TRUE(definition_guard->second.complete);
        source_definition_guards.insert(definition_guard->second.expression);
        sources_by_constant.emplace(
            definition->low_pcode.inputs.front().offset,
            GlobalDfgNodeRef{caller_input.function.key, (*caller_graph)->graph_version, source->id, false});
    }
    ASSERT_EQ(sources_by_constant.size(), 2U);
    EXPECT_TRUE(sources_by_constant.contains(0x111100U));
    EXPECT_TRUE(sources_by_constant.contains(0x222200U));
    ASSERT_EQ(source_definition_guards.size(), 2U)
        << "The concrete definitions must each retain their own exact local CFG guard.";
    const auto& joined_guard = incoming->alternatives.front().guard;
    EXPECT_TRUE(std::ranges::all_of(incoming->alternatives, [&](const auto& alternative) {
        return alternative.guard == joined_guard;
    })) << "Call-input alternatives share the exact disjunction of paths reaching this call.";
    EXPECT_NE(joined_guard.find("||"), std::string::npos);
    for (const auto& source_guard : source_definition_guards)
        EXPECT_NE(joined_guard.find(source_guard), std::string::npos)
            << "The call-site disjunction must retain source path " << source_guard;

    const auto callee_entry_value = std::ranges::find_if((*callee_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rcx;
    });
    ASSERT_NE(callee_entry_value, (*callee_graph)->values.end());
    const GlobalDfgNodeRef callee_entry_ref{callee_input.function.key, (*callee_graph)->graph_version,
                                            callee_entry_value->id, false};
    for (const auto& [constant, source] : sources_by_constant) {
        const auto slice = service.forward_slice(GlobalDfgSliceOrigin{
            caller_input.function.key, source.id, false, (*caller_graph)->graph_version});
        EXPECT_TRUE(std::ranges::find(slice.nodes, callee_entry_ref) != slice.nodes.end());
        const auto sibling = std::ranges::find_if(sources_by_constant, [&](const auto& candidate) {
            return candidate.first != constant;
        });
        ASSERT_NE(sibling, sources_by_constant.end());
        EXPECT_TRUE(std::ranges::find(slice.nodes, sibling->second) == slice.nodes.end())
            << "Forward traversal from 0x" << std::hex << constant
            << " must not report the mutually exclusive sibling definition as a consumer.";
    }

    const auto query_span = std::ranges::find(spans.spans(), "global_dfg.query.resolve_call_input",
                                              &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(query_span, spans.spans().end());
    EXPECT_EQ(query_span->outcome, "ok");
    const auto alternative_count = std::ranges::find(query_span->attributes,
        "recode.global_dfg.alternative_count", &telemetry::Field::key);
    ASSERT_NE(alternative_count, query_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(alternative_count->value));
    EXPECT_EQ(std::get<std::int64_t>(alternative_count->value), 2);

    // Preserve the two branch definitions and their shared call join as a reviewable local/interprocedural report.
    const auto first_source = sources_by_constant.at(0x111100U);
    const std::vector<report::GlobalDfgCallInputReportObservation> call_input_observations{
        {"guarded_shared_callsite -> guarded_shared_callee", "guarded_shared_callee",
         GlobalDfgLocation{rcx, false, {}}, *incoming, std::nullopt}};
    report::verify_function_report(
        service, "OneCallsiteRetainsTwoGuardedInputAlternatives",
        "Two mutually exclusive RCX definitions reach one callsite. The call-input result preserves both values and "
        "the disjunction of their path guards, while forward slices keep each source separate.",
        {{caller_input, *caller_graph,
          {{"register:0x8:8", "RCX_input"}, {"register:0x80:1", "alternate_condition"}},
          R"c(uint64_t guarded_shared_callsite(bool alternate) {
    const uint64_t input = alternate ? 0x222200 : 0x111100;
    return guarded_shared_callee(input);
})c"},
         {callee_input, *callee_graph,
          {{"register:0x0:8", "RAX_return"}, {"register:0x8:8", "RCX_input"}},
          R"c(uint64_t guarded_shared_callee(uint64_t input) {
    return input;
})c"}},
        {"resolve_call_input returns both guarded RCX sources at the single callsite.",
         "The joined call guard contains both exact branch predicates, and traversal from either definition excludes "
         "the sibling definition."},
        false, {}, call_input_observations,
        {GlobalDfgSliceOrigin{caller_input.function.key, first_source.id, false, (*caller_graph)->graph_version}});
}

/// Verifies call-output resolution composes an EAX zero-extension rule and widens an unsupported partial result.
/// A recognizable pre-call RAX value proves missing processor metadata cannot leak stale high bytes as exact output.
TEST(GlobalDfgBoundaryIntegration, PartialEaxCallOutputNeedsExplicitWriteRule) {
    constexpr std::uint64_t zero_extend_entry = 0x16000U;
    constexpr std::uint64_t unspecified_entry = 0x16100U;
    constexpr std::uint64_t caller_entry = 0x16200U;
    const auto rax = storage("register", 0x00U, 8U);
    const auto eax = storage("register", 0x00U, 4U);
    constexpr std::uint64_t old_caller_value = 0x1122334455667788ULL;
    constexpr std::uint64_t callee_low_value = 0xa1b2c3d4U;

    GlobalDfgMachineEffectProfile zero_extend_profile;
    zero_extend_profile.id = "x64_explicit_eax_zero_extension";
    zero_extend_profile.register_write_rules.push_back(GlobalDfgRegisterWriteRule{
        eax, rax, GlobalDfgRegisterWriteMode::zero_extend_high_bits});
    const auto zero_extend_callee = function_input(
        "eax_zero_extend_callee", "ram", zero_extend_entry,
        {one_operation_instruction("eax_zero_extend_callee", "ram", zero_extend_entry,
                                   operation(PcodeOpcode::copy, eax, {storage("const", callee_low_value, 4U)})),
         one_operation_instruction("eax_zero_extend_callee", "ram", zero_extend_entry + 1U,
                                   operation(PcodeOpcode::copy, storage("unique", 0x40U, 8U), {rax})),
         one_operation_instruction("eax_zero_extend_callee", "ram", zero_extend_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())}, zero_extend_profile);
    const auto unspecified_callee = function_input(
        "eax_unspecified_callee", "ram", unspecified_entry,
        {one_operation_instruction("eax_unspecified_callee", "ram", unspecified_entry,
                                   operation(PcodeOpcode::copy, eax, {storage("const", callee_low_value, 4U)})),
         one_operation_instruction("eax_unspecified_callee", "ram", unspecified_entry + 1U,
                                   operation(PcodeOpcode::copy, storage("unique", 0x48U, 8U), {rax})),
         one_operation_instruction("eax_unspecified_callee", "ram", unspecified_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto caller = function_input(
        "partial_eax_call_output", "ram", caller_entry,
        {one_operation_instruction("partial_eax_call_output", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rax,
                                             {storage("const", old_caller_value, 8U)})),
         one_operation_instruction("partial_eax_call_output", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", zero_extend_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, zero_extend_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("partial_eax_call_output", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::copy, rax,
                                             {storage("const", old_caller_value, 8U)})),
         one_operation_instruction("partial_eax_call_output", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", unspecified_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, unspecified_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("partial_eax_call_output", "ram", caller_entry + 4U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    GlobalDataFlowService service;
    const auto zero_graph = service.build_function(zero_extend_callee);
    ASSERT_TRUE(zero_graph);
    const auto unspecified_graph = service.build_function(unspecified_callee);
    ASSERT_TRUE(unspecified_graph);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto* zero_call = find_direct_call(**caller_graph, zero_extend_entry);
    const auto* unspecified_call = find_direct_call(**caller_graph, unspecified_entry);
    ASSERT_NE(zero_call, nullptr);
    ASSERT_NE(unspecified_call, nullptr);

    const auto explicit_result = service.resolve_call_output(zero_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(explicit_result);
    EXPECT_FALSE(explicit_result->has_unresolved_remainder) << explicit_result->incomplete_reason;
    ASSERT_EQ(explicit_result->alternatives.size(), 1U);
    ASSERT_TRUE(explicit_result->alternatives.front().value.value_id);
    EXPECT_EQ(explicit_result->alternatives.front().value.function,
              std::optional<FunctionKey>{zero_extend_callee.function.key});
    const auto composition = std::ranges::find((*zero_graph)->values,
        *explicit_result->alternatives.front().value.value_id, &GlobalDfgValue::id);
    ASSERT_NE(composition, (*zero_graph)->values.end());
    EXPECT_EQ(composition->kind, GlobalDfgValueKind::register_composition);
    ASSERT_TRUE(composition->register_composition);
    EXPECT_EQ(composition->register_composition->written_storage, eax);
    EXPECT_EQ(composition->register_composition->mode, GlobalDfgRegisterWriteMode::zero_extend_high_bits);
    ASSERT_EQ(composition->inputs.size(), 1U);
    const auto low_write = std::ranges::find((*zero_graph)->values, composition->inputs.front(),
                                             &GlobalDfgValue::id);
    ASSERT_NE(low_write, (*zero_graph)->values.end());
    ASSERT_TRUE(low_write->defining_operation);
    const auto low_write_operation = std::ranges::find((*zero_graph)->operations, *low_write->defining_operation,
                                                       &GlobalDfgOperation::id);
    ASSERT_NE(low_write_operation, (*zero_graph)->operations.end());
    ASSERT_EQ(low_write_operation->low_pcode.inputs.size(), 1U);
    EXPECT_EQ(low_write_operation->low_pcode.inputs.front().offset, callee_low_value);

    const auto unspecified_result = service.resolve_call_output(
        unspecified_call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(unspecified_result);
    EXPECT_TRUE(unspecified_result->has_unresolved_remainder)
        << "Without an EAX-to-RAX rule, the upper four bytes have no proven producer.";
    EXPECT_TRUE(std::ranges::any_of(unspecified_result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    })) << "The unsupported partial output must retain an explicit unknown alternative.";
    const auto stale_seed_operation = std::ranges::find_if((*caller_graph)->operations, [&](const auto& item) {
        return item.instruction_address.offset == caller_entry + 2U &&
               item.low_pcode.output == std::optional<StorageLocation>{rax};
    });
    ASSERT_NE(stale_seed_operation, (*caller_graph)->operations.end());
    ASSERT_TRUE(stale_seed_operation->output);
    EXPECT_FALSE(std::ranges::any_of(unspecified_result->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{caller.function.key} &&
               alternative.value.value_id == stale_seed_operation->output;
    })) << "The caller's stale 64-bit seed is not a valid exact post-call value.";

    // Show the explicit EAX-to-RAX rule beside the unsupported partial write and the stale caller seed.
    report::verify_function_report(
        service, "PartialEaxCallOutputNeedsExplicitWriteRule",
        "A modeled x64 zero-extension rule composes a four-byte EAX write into a complete RAX call result. The "
        "otherwise identical callee without that rule retains an unknown upper-half alternative and cannot reuse "
        "the caller's stale RAX value.",
        {{zero_extend_callee, *zero_graph,
          {{"register:0x0:4", "EAX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t eax_zero_extend_callee(void) {
    const uint32_t low_result = 0xa1b2c3d4;
    return (uint64_t)low_result;
})c"},
         {unspecified_callee, *unspecified_graph,
          {{"register:0x0:4", "EAX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t eax_unspecified_callee(void) {
    const uint32_t low_result = 0xa1b2c3d4;
    return observe_full_RAX_after_partial_write(low_result);
})c"},
         {caller, *caller_graph,
          {{"register:0x0:4", "EAX"}, {"register:0x0:8", "RAX"}},
          R"c(void partial_eax_call_output(void) {
    RAX = 0x1122334455667788;
    eax_zero_extend_callee();
    RAX = 0x1122334455667788;
    eax_unspecified_callee();
})c"}},
        {"The explicit callee profile maps EAX writes to a zero-extended full RAX value.",
         "Without an EAX write rule, the upper RAX bytes remain unknown and the caller's pre-call seed is not "
         "reported as an exact result."},
        false, {}, {},
        {GlobalDfgSliceOrigin{zero_extend_callee.function.key, composition->id, false,
                              (*zero_graph)->graph_version}});
}

/// Verifies pointer-chase resolution stops at the configured dereference limit and succeeds when the budget grows.
/// The captured query span must expose the same stable limit reason as the typed result.
TEST(GlobalDfgBoundaryIntegration, PointerChaseReportsDereferenceBudgetExhaustion) {
    constexpr std::uint64_t entry = 0x17000U;
    constexpr std::uint64_t object_base = 0x4000U;
    constexpr std::uint64_t pointee_base = 0x5000U;
    const auto base = storage("register", 0x08U, 8U);
    const auto pointer_field_address = storage("unique", 0x20U, 8U);
    const auto loaded_pointer = storage("unique", 0x28U, 8U);
    const auto pointee_field_address = storage("unique", 0x30U, 8U);
    const auto loaded_field = storage("unique", 0x38U, 4U);
    LowPcodeFixture fixture{"pointer_chase_budget", entry};
    fixture.emit(operation(PcodeOpcode::copy, base, {storage("const", object_base, 8U)}));
    fixture.emit(operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U), storage("const", object_base + 0x20U, 8U),
                           storage("const", pointee_base, 8U)}, memory_space("ram")));
    fixture.emit(operation(PcodeOpcode::store, std::nullopt,
                          {storage("const", 1U), storage("const", pointee_base + 8U, 8U),
                           storage("const", 0x66U, 4U)}, memory_space("ram")));
    fixture.emit(operation(PcodeOpcode::int_add, pointer_field_address,
                          {base, storage("const", 0x20U, 8U)}));
    fixture.emit(operation(PcodeOpcode::load, loaded_pointer,
                          {storage("const", 1U, 8U), pointer_field_address}, memory_space("ram")));
    fixture.emit(operation(PcodeOpcode::int_add, pointee_field_address,
                          {loaded_pointer, storage("const", 8U, 8U)}));
    fixture.emit(operation(PcodeOpcode::load, loaded_field,
                          {storage("const", 1U, 8U), pointee_field_address}, memory_space("ram")));
    fixture.return_from_function();
    const auto input = fixture.finish();

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const auto graph = service.build_function(input);
    ASSERT_TRUE(graph);
    const auto first_load = std::ranges::find_if((*graph)->operations, [&](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::load && item.low_pcode.output == loaded_pointer;
    });
    ASSERT_NE(first_load, (*graph)->operations.end());
    const auto second_load = std::ranges::find_if((*graph)->operations, [&](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::load && item.low_pcode.output == loaded_field;
    });
    ASSERT_NE(second_load, (*graph)->operations.end());
    GlobalDfgLocation field_contents{storage("unique", 0x40U, 4U), true, AddressSpaceId{"ram"}};
    field_contents.memory_base = loaded_pointer;
    field_contents.memory_offset = 8;
    const auto point = GlobalDfgProgramPoint{second_load->id, GlobalDfgPointPosition::before,
                                             (*graph)->graph_version};
    const auto exhausted = service.resolve_value_at(
        input.function.key, point, field_contents,
        GlobalDfgQueryPolicy{.maximum_pointer_dereference_depth = 0U});
    ASSERT_TRUE(exhausted);
    EXPECT_TRUE(exhausted->has_unresolved_remainder);
    EXPECT_EQ(exhausted->incomplete_reason, "pointer_dereference_depth_budget");
    EXPECT_TRUE(std::ranges::any_of(exhausted->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));

    const auto resolved = service.resolve_value_at(
        input.function.key, point, field_contents,
        GlobalDfgQueryPolicy{.maximum_pointer_dereference_depth = 4U});
    ASSERT_TRUE(resolved);
    EXPECT_FALSE(resolved->has_unresolved_remainder) << resolved->incomplete_reason;
    ASSERT_EQ(resolved->alternatives.size(), 1U);
    EXPECT_EQ(resolved->alternatives.front().value.constant_value, std::optional<std::uint64_t>{0x66U});
    EXPECT_TRUE(std::ranges::any_of(resolved->alternatives.front().provenance, [&](const auto& node) {
        return node.function == input.function.key && node.id == first_load->id;
    })) << "The first pointer-producing LOAD must remain visible in successful provenance.";
    const auto budget_span = std::ranges::find_if(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_value_at" && span.outcome == "partial" &&
               std::ranges::any_of(span.attributes, [](const auto& attribute) {
                   return attribute.key == "recode.global_dfg.incomplete_reason" &&
                          std::holds_alternative<std::string>(attribute.value) &&
                          std::get<std::string>(attribute.value) == "pointer_dereference_depth_budget";
               });
    });
    ASSERT_NE(budget_span, spans.spans().end());

    // Report both query policies together so the bounded unknown frontier can be compared with the resolved LOAD chain.
    report::verify_function_report(
        service, "PointerChaseReportsDereferenceBudgetExhaustion",
        "A nested pointer read is queried with a zero-dereference budget and again with a sufficient budget. The "
        "first query preserves an explicit incomplete frontier; the second reaches the stored field constant through "
        "both pointer LOADs.",
        {{input, *graph, {{"register:0x8:8", "object_pointer"}},
          R"c(uint32_t pointer_chase_budget(void) {
    struct Root *object = (struct Root *)0x4000;
    struct Child *child = object->field_0x20;
    return child->field_0x8;
})c"}},
        {"With maximum_pointer_dereference_depth = 0, resolution reports pointer_dereference_depth_budget and an "
         "Unknown alternative.",
         "With maximum_pointer_dereference_depth = 4, the same memory-content query resolves to constant 0x66 and "
         "retains the pointer-producing LOAD in provenance."},
        false, {}, {},
        {GlobalDfgSliceOrigin{input.function.key, *first_load->output, false, (*graph)->graph_version}});
}

/// Verifies an explicit fifth stack argument is loaded in B, stored into B's outgoing area, and consumed in C.
/// Raw RSP-relative LOAD/STORE instructions exercise both return-address adjustments instead of abstract arguments.
TEST(GlobalDfgBoundaryIntegration, FifthStackPointerTransitsAcrossThreeFunctions) {
    constexpr std::uint64_t a_entry = 0x18000U;
    constexpr std::uint64_t b_entry = 0x18100U;
    constexpr std::uint64_t c_entry = 0x18200U;
    constexpr std::uint64_t object_address = 0x6000U;
    const auto rsp = storage("register", 0x18U, 8U);
    const auto a_outgoing_address = storage("unique", 0x100U, 8U);
    const auto b_incoming_address = storage("unique", 0x108U, 8U);
    const auto b_pointer = storage("unique", 0x110U, 8U);
    const auto b_outgoing_address = storage("unique", 0x118U, 8U);
    const auto c_incoming_address = storage("unique", 0x120U, 8U);
    const auto c_pointer = storage("unique", 0x128U, 8U);
    const auto c_field_address = storage("unique", 0x130U, 8U);
    const auto c_field = storage("unique", 0x138U, 4U);

    // Each function receives the same explicit ABI facts; CALL contributes the eight-byte return-address delta.
    GlobalDfgMachineEffectProfile a_profile;
    a_profile.id = "stack_transit_win64_a";
    a_profile.return_address_size = 8U;
    a_profile.stack_pointer = rsp;
    a_profile.convention_is_established = true;
    GlobalDfgMachineEffectProfile b_profile = a_profile;
    b_profile.id = "stack_transit_win64_b";
    GlobalDfgMachineEffectProfile c_profile = a_profile;
    c_profile.id = "stack_transit_win64_c";

    const auto function_a = function_input(
        "stack_transit_A", "ram", a_entry,
        {one_operation_instruction("stack_transit_A", "ram", a_entry,
                                   operation(PcodeOpcode::int_add, a_outgoing_address,
                                             {rsp, storage("const", 0x20U, 8U)})),
         one_operation_instruction("stack_transit_A", "ram", a_entry + 1U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U, 8U), a_outgoing_address,
                                              storage("const", object_address, 8U)}, memory_space("ram"))),
         one_operation_instruction("stack_transit_A", "ram", a_entry + 2U,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", b_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, b_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("stack_transit_A", "ram", a_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())}, a_profile);
    const auto function_b = function_input(
        "stack_transit_B", "ram", b_entry,
        {one_operation_instruction("stack_transit_B", "ram", b_entry,
                                   operation(PcodeOpcode::int_add, b_incoming_address,
                                             {rsp, storage("const", 0x28U, 8U)})),
         one_operation_instruction("stack_transit_B", "ram", b_entry + 1U,
                                   operation(PcodeOpcode::load, b_pointer,
                                             {storage("const", 1U, 8U), b_incoming_address}, memory_space("ram"))),
         one_operation_instruction("stack_transit_B", "ram", b_entry + 2U,
                                   operation(PcodeOpcode::int_add, b_outgoing_address,
                                             {rsp, storage("const", 0x20U, 8U)})),
         one_operation_instruction("stack_transit_B", "ram", b_entry + 3U,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U, 8U), b_outgoing_address, b_pointer},
                                             memory_space("ram"))),
         one_operation_instruction("stack_transit_B", "ram", b_entry + 4U,
                                   operation(PcodeOpcode::call, std::nullopt, {storage("const", c_entry)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, c_entry},
                                            std::nullopt, true, false}),
         one_operation_instruction("stack_transit_B", "ram", b_entry + 5U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())}, b_profile);
    const auto function_c = function_input(
        "stack_transit_C", "ram", c_entry,
        {one_operation_instruction("stack_transit_C", "ram", c_entry,
                                   operation(PcodeOpcode::int_add, c_incoming_address,
                                             {rsp, storage("const", 0x28U, 8U)})),
         one_operation_instruction("stack_transit_C", "ram", c_entry + 1U,
                                   operation(PcodeOpcode::load, c_pointer,
                                             {storage("const", 1U, 8U), c_incoming_address}, memory_space("ram"))),
         one_operation_instruction("stack_transit_C", "ram", c_entry + 2U,
                                   operation(PcodeOpcode::int_add, c_field_address,
                                             {c_pointer, storage("const", 0x30U, 8U)})),
         one_operation_instruction("stack_transit_C", "ram", c_entry + 3U,
                                   operation(PcodeOpcode::load, c_field,
                                             {storage("const", 1U, 4U), c_field_address}, memory_space("ram"))),
         one_operation_instruction("stack_transit_C", "ram", c_entry + 4U,
                                   operation(PcodeOpcode::copy, storage("register", 0U, 4U), {c_field})),
         one_operation_instruction("stack_transit_C", "ram", c_entry + 5U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())}, c_profile);

    GlobalDataFlowService service;
    const auto graph_c = service.build_function(function_c);
    ASSERT_TRUE(graph_c);
    const auto graph_b = service.build_function(function_b);
    ASSERT_TRUE(graph_b);
    const auto graph_a = service.build_function(function_a);
    ASSERT_TRUE(graph_a);
    const auto* call_a_b = find_direct_call(**graph_a, b_entry);
    const auto* call_b_c = find_direct_call(**graph_b, c_entry);
    ASSERT_NE(call_a_b, nullptr);
    ASSERT_NE(call_b_c, nullptr);

    const auto a_to_b = service.resolve_call_input(
        call_a_b->id, GlobalDfgLocation{storage("stack", 0x28U, 8U), false, {}});
    ASSERT_TRUE(a_to_b);
    EXPECT_FALSE(a_to_b->has_unresolved_remainder) << a_to_b->incomplete_reason;
    ASSERT_EQ(a_to_b->alternatives.size(), 1U);
    EXPECT_EQ(a_to_b->alternatives.front().value.constant_value,
              std::optional<std::uint64_t>{object_address});

    const auto b_to_c = service.resolve_call_input(
        call_b_c->id, GlobalDfgLocation{storage("stack", 0x28U, 8U), false, {}});
    ASSERT_TRUE(b_to_c);
    EXPECT_FALSE(b_to_c->has_unresolved_remainder) << b_to_c->incomplete_reason;
    ASSERT_EQ(b_to_c->alternatives.size(), 1U);
    ASSERT_TRUE(b_to_c->alternatives.front().value.value_id);
    EXPECT_EQ(b_to_c->alternatives.front().value.function,
              std::optional<FunctionKey>{function_b.function.key});
    const auto b_loaded_pointer = std::ranges::find_if((*graph_b)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == b_pointer;
    });
    ASSERT_NE(b_loaded_pointer, (*graph_b)->values.end());
    EXPECT_EQ(b_to_c->alternatives.front().value.value_id, std::optional<GlobalDfgId>{b_loaded_pointer->id});

    const auto c_loaded_pointer = std::ranges::find_if((*graph_c)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == c_pointer;
    });
    ASSERT_NE(c_loaded_pointer, (*graph_c)->values.end());
    const auto field_access = std::ranges::find_if((*graph_c)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 0x30;
    });
    ASSERT_NE(field_access, (*graph_c)->memory_accesses.end());
    EXPECT_EQ(field_access->normalized_base, std::optional<StorageLocation>{c_pointer});
    EXPECT_EQ(field_access->size_bytes, 4U);
    const auto backwards = service.backward_slice(GlobalDfgSliceOrigin{
        function_c.function.key, c_loaded_pointer->id, false, (*graph_c)->graph_version});
    const auto crosses_function_boundary = [&](const FunctionKey& source, const FunctionKey& destination) {
        return std::ranges::any_of(backwards.edges, [&](const auto& edge) {
            return edge.kind == GlobalDfgEdgeKind::call_argument_binding &&
                   edge.dependency.function == source && edge.dependent.function == destination;
        });
    };
    EXPECT_TRUE(crosses_function_boundary(function_a.function.key, function_b.function.key))
        << "The backward dependency route must map A's fifth argument into B.";
    EXPECT_TRUE(crosses_function_boundary(function_b.function.key, function_c.function.key))
        << "The backward dependency route must map B's explicitly stored transit value into C.";
    EXPECT_TRUE(std::ranges::any_of(backwards.nodes, [&](const auto& node) {
        return node.function == function_a.function.key;
    })) << "The full transit path must reach A's original fifth-argument STORE.";

    ASSERT_TRUE(b_loaded_pointer->defining_operation);
    ASSERT_TRUE(c_loaded_pointer->defining_operation);
    const GlobalDfgNodeRef b_fifth_load{function_b.function.key, (*graph_b)->graph_version,
                                        *b_loaded_pointer->defining_operation, true};
    const GlobalDfgNodeRef c_fifth_load{function_c.function.key, (*graph_c)->graph_version,
                                        *c_loaded_pointer->defining_operation, true};
    // Compact contexts are the durable invocation identity, so each legacy route vector must reconstruct from the
    // same context ID even when multiple stack-only calls connect the local graphs.
    for (const auto& edge : backwards.edges) {
        if (edge.kind != GlobalDfgEdgeKind::call_argument_binding)
            continue;
        const auto route = materialize_slice_call_context(backwards, edge.call_context_id);
        ASSERT_TRUE(route) << "Every stack argument route must reference a valid interned context.";
        if (edge.call_chain_truncated)
            EXPECT_TRUE(edge.call_chain.empty());
        else
            EXPECT_EQ(edge.call_chain, *route);
    }
    // Selects only the call-to-entry edge, so the assertion checks the actual cross-function stack transition.
    // @param slice Traversal result whose typed edges are checked.
    // @param caller_key Function that owns the call boundary.
    // @param call_operation Operation ID of the selected call instruction.
    // @param callee_key Function that owns the entry LOAD.
    // @param load_operation Operation ID of that LOAD.
    // @return Matching edge, or null when the cross-function binding is missing.
    const auto find_stack_boundary_edge = [&](const GlobalDfgSliceResult& slice, const FunctionKey& caller_key,
                                              GlobalDfgId call_operation, const FunctionKey& callee_key,
                                              GlobalDfgId load_operation)
        -> const GlobalDfgSliceEdge* {
        const auto edge = std::ranges::find_if(slice.edges, [&](const auto& candidate) {
            return candidate.kind == GlobalDfgEdgeKind::call_argument_binding &&
                   candidate.dependency.function == caller_key && candidate.dependency.is_operation &&
                   candidate.dependency.id == call_operation && candidate.dependent.function == callee_key &&
                   candidate.dependent.is_operation && candidate.dependent.id == load_operation;
        });
        return edge == slice.edges.end() ? nullptr : &*edge;
    };
    const auto a_to_b_route_edge = find_stack_boundary_edge(backwards, function_a.function.key,
                                                            call_a_b->operation, function_b.function.key,
                                                            b_fifth_load.id);
    ASSERT_NE(a_to_b_route_edge, nullptr);
    const auto a_to_b_route = materialize_slice_call_context(backwards, a_to_b_route_edge->call_context_id);
    ASSERT_TRUE(a_to_b_route);
    EXPECT_EQ(*a_to_b_route, (std::vector<GlobalDfgCallSiteId>{call_a_b->id}));
    const auto b_to_c_route_edge = find_stack_boundary_edge(backwards, function_b.function.key,
                                                            call_b_c->operation, function_c.function.key,
                                                            c_fifth_load.id);
    ASSERT_NE(b_to_c_route_edge, nullptr);
    const auto b_to_c_route = materialize_slice_call_context(backwards, b_to_c_route_edge->call_context_id);
    ASSERT_TRUE(b_to_c_route);
    EXPECT_EQ(*b_to_c_route, (std::vector<GlobalDfgCallSiteId>{call_b_c->id}));
    GlobalDfgQueryPolicy truncated_route_policy;
    truncated_route_policy.maximum_materialized_call_chain_depth = 0U;
    const auto truncated_backwards = service.backward_slice(
        GlobalDfgSliceOrigin{function_c.function.key, c_loaded_pointer->id, false, (*graph_c)->graph_version},
        truncated_route_policy);
    for (const auto& edge : truncated_backwards.edges) {
        if (edge.kind != GlobalDfgEdgeKind::call_argument_binding)
            continue;
        const auto route = materialize_slice_call_context(truncated_backwards, edge.call_context_id);
        ASSERT_TRUE(route);
        if (edge.call_context_id == 0U) {
            EXPECT_TRUE(edge.call_chain.empty());
            EXPECT_FALSE(edge.call_chain_truncated);
            continue;
        }
        EXPECT_TRUE(edge.call_chain_truncated);
        EXPECT_TRUE(edge.call_chain.empty());
        ASSERT_EQ(route->size(), 1U);
    }
    const auto truncated_a_to_b_edge = find_stack_boundary_edge(
        truncated_backwards, function_a.function.key, call_a_b->operation, function_b.function.key,
        b_fifth_load.id);
    ASSERT_NE(truncated_a_to_b_edge, nullptr);
    EXPECT_TRUE(truncated_a_to_b_edge->call_chain_truncated);
    EXPECT_TRUE(truncated_a_to_b_edge->call_chain.empty());
    const auto truncated_a_to_b_route = materialize_slice_call_context(
        truncated_backwards, truncated_a_to_b_edge->call_context_id);
    ASSERT_TRUE(truncated_a_to_b_route);
    EXPECT_EQ(*truncated_a_to_b_route, (std::vector<GlobalDfgCallSiteId>{call_a_b->id}));
    const auto truncated_b_to_c_edge = find_stack_boundary_edge(
        truncated_backwards, function_b.function.key, call_b_c->operation, function_c.function.key,
        c_fifth_load.id);
    ASSERT_NE(truncated_b_to_c_edge, nullptr);
    EXPECT_TRUE(truncated_b_to_c_edge->call_chain_truncated);
    EXPECT_TRUE(truncated_b_to_c_edge->call_chain.empty());
    const auto truncated_b_to_c_route = materialize_slice_call_context(
        truncated_backwards, truncated_b_to_c_edge->call_context_id);
    ASSERT_TRUE(truncated_b_to_c_route);
    EXPECT_EQ(*truncated_b_to_c_route, (std::vector<GlobalDfgCallSiteId>{call_b_c->id}));
    const GlobalDfgLocation fifth_stack_slot{storage("stack", 0x28U, 8U), false, {}};
    const std::vector<report::GlobalDfgCallInputReportObservation> stack_input_observations{
        {"stack_transit_A -> stack_transit_B", "stack_transit_B", fifth_stack_slot, *a_to_b, b_fifth_load},
        {"stack_transit_B -> stack_transit_C", "stack_transit_C", fifth_stack_slot, *b_to_c, c_fifth_load}};
    // Include the complete A/B/C path so the report exposes both stack loads, the intermediate STORE, and field read.
    report::verify_function_report(
        service, "FifthStackPointerTransitsAcrossThreeFunctions",
        "A fifth pointer argument is stored in A's outgoing stack area, loaded and re-stored by B, then loaded by C "
        "before C reads a field at offset 0x30. Each edge uses explicit return-address and stack-pointer facts.",
        {{function_a, *graph_a, {{"register:0x18:8", "RSP"}},
          R"c(void stack_transit_A(uint64_t a, uint64_t b, uint64_t c, uint64_t d, Payload *p) {
    stack_transit_B(a, b, c, d, p);
})c"},
         {function_b, *graph_b, {{"register:0x18:8", "RSP"}},
          R"c(void stack_transit_B(uint64_t a, uint64_t b, uint64_t c, uint64_t d, Payload *p) {
    stack_transit_C(a, b, c, d, p);
})c"},
         {function_c, *graph_c, {{"register:0x18:8", "RSP"}, {"register:0x0:4", "EAX"}},
          R"c(uint32_t stack_transit_C(uint64_t a, uint64_t b, uint64_t c, uint64_t d, Payload *p) {
    return p->field_0x30;
})c"}},
        {"A's caller STORE resolves as stack slot RSP+0x20 and reaches B's entry slot RSP+0x28.",
         "B's entry LOAD is explicitly stored at B's outgoing RSP+0x20 and resolves to C's incoming RSP+0x28.",
         "C reads a four-byte field at offset 0x30 through the pointer received as its fifth stack argument."},
        false, {}, stack_input_observations,
        {GlobalDfgSliceOrigin{function_c.function.key, c_loaded_pointer->id, false,
                              (*graph_c)->graph_version}});
}

/// Verifies contextual field search keeps a known indirect caller when its target set still has a residual target.
/// The known access context remains useful evidence, but the result and that context must both remain incomplete.
TEST(GlobalDfgBoundaryIntegration, ContextSearchRetainsKnownAccessBesideResidualTarget) {
    constexpr std::uint64_t target_entry = 0x19000U;
    constexpr std::uint64_t caller_entry = 0x19100U;
    constexpr std::uint64_t object_address = 0x7000U;
    const auto rcx = storage("register", 0x08U, 8U);
    const auto indirect_target = storage("unique", 0x20U, 8U);
    const auto field_address = storage("unique", 0x28U, 8U);
    const auto field_value = storage("unique", 0x30U, 4U);
    const auto target = function_input(
        "residual_context_target", "ram", target_entry,
        {one_operation_instruction("residual_context_target", "ram", target_entry,
                                   operation(PcodeOpcode::int_add, field_address,
                                             {rcx, storage("const", 0x30U, 8U)})),
         one_operation_instruction("residual_context_target", "ram", target_entry + 1U,
                                   operation(PcodeOpcode::load, field_value,
                                             {storage("const", 1U, 4U), field_address}, memory_space("ram"))),
         one_operation_instruction("residual_context_target", "ram", target_entry + 2U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    const auto caller = function_input(
        "residual_context_caller", "ram", caller_entry,
        {one_operation_instruction("residual_context_caller", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", object_address, 8U)})),
         one_operation_instruction("residual_context_caller", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::copy, indirect_target,
                                             {storage("const", target_entry, 8U)})),
         one_operation_instruction("residual_context_caller", "ram", caller_entry + 2U,
                                   operation(PcodeOpcode::call_ind, std::nullopt, {indirect_target}),
                                   FlowInfo{FlowKind::indirect_call, std::nullopt, indirect_target, true, false}),
         one_operation_instruction("residual_context_caller", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const auto target_graph = service.build_function(target);
    ASSERT_TRUE(target_graph);
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph);
    const auto call = std::ranges::find_if((*caller_graph)->call_boundaries, [](const auto& boundary) {
        return boundary.kind == GlobalDfgCallKind::indirect;
    });
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());
    ASSERT_TRUE(service.update_call_targets(call->id, {target.function.key}, true));
    const auto field_access = std::ranges::find_if((*target_graph)->memory_accesses, [](const auto& access) {
        return !access.is_write && access.normalized_offset == 0x30;
    });
    ASSERT_NE(field_access, (*target_graph)->memory_accesses.end());

    const auto contexts = service.find_contexts_of_access(target.function.key, field_access->id);
    ASSERT_TRUE(contexts);
    EXPECT_TRUE(contexts->incomplete);
    EXPECT_EQ(contexts->incomplete_reason, "context_residual_target");
    ASSERT_EQ(contexts->contexts.size(), 1U)
        << "The unresolved alternative must not erase the installed, known caller edge.";
    EXPECT_EQ(contexts->contexts.front().call_chain, (std::vector<GlobalDfgCallSiteId>{call->id}));
    EXPECT_TRUE(contexts->contexts.front().unresolved_context);

    const auto context_span = std::ranges::find(spans.spans(), "global_dfg.query.contextual_access",
                                                &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(context_span, spans.spans().end());
    EXPECT_EQ(context_span->outcome, "partial");
    EXPECT_TRUE(std::ranges::any_of(context_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.incomplete_reason" &&
               std::holds_alternative<std::string>(attribute.value) &&
               std::get<std::string>(attribute.value) == "context_residual_target";
    }));

    const auto indirect_target_value = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.storage == indirect_target && value.kind == GlobalDfgValueKind::operation_output;
    });
    ASSERT_NE(indirect_target_value, (*caller_graph)->values.end());
    // Keep the known field-access context visible alongside the residual-target uncertainty in the report.
    report::verify_function_report(
        service, "ContextSearchRetainsKnownAccessBesideResidualTarget",
        "An indirect caller has one installed known target and an unresolved residual target. Context search retains "
        "the known field access while returning an incomplete result and marking that context unresolved.",
        {{target, *target_graph, {{"register:0x8:8", "object_pointer"}},
          R"c(uint32_t residual_context_target(Object *object) {
    return object->field_0x30;
})c"},
         {caller, *caller_graph, {{"register:0x8:8", "object_pointer"}},
          R"c(void residual_context_caller(void) {
    Object *object = (Object *)0x7000;
    Function target = residual_context_target;
    target(object);
})c"}},
        {"The known indirect target contributes one caller context for the target's field LOAD.",
         "The unresolved residual target remains present, so both the overall context search and retained context "
         "report context_residual_target as incomplete."},
        false, {{"Known field access beside the residual target", *contexts}}, {},
        {GlobalDfgSliceOrigin{caller.function.key, indirect_target_value->id, false,
                              (*caller_graph)->graph_version}});
}

/// Verifies an externally supplied instruction-address mapping fans one indirect CALL into two exact callees.
/// The caller publishes target entry addresses before either callee graph exists, then argument and return
/// traversals must reach both independently implemented candidates without retaining a residual unknown target.
TEST(GlobalDfgLowPcodeReports, IndirectCallAddressTargetsTwoFunctionsAndTraversesBoth) {
    constexpr std::uint64_t caller_entry = 0x13400U;
    constexpr std::uint64_t multiply_entry = 0x13500U;
    constexpr std::uint64_t increment_entry = 0x13600U;
    constexpr std::uint64_t argument_value = 0x27U;
    const Address multiply_address{AddressSpaceId{"ram"}, multiply_entry};
    const Address increment_address{AddressSpaceId{"ram"}, increment_entry};
    const AddressSpaceId code_space{"ram"};
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto indirect_target = storage("unique", 0x50U, 8U);
    const auto observed_result = storage("unique", 0x58U, 8U);

    // The caller's Low P-code contains no static function address for CALLIND; external analysis will supply the
    // candidate entries using the exact machine address of the instruction.
    auto function_caller = function_input(
        "external_dispatch", "ram", caller_entry,
        {one_operation_instruction("external_dispatch", "ram", caller_entry,
                                   operation(PcodeOpcode::copy, rcx, {storage("const", argument_value, 8U)})),
         one_operation_instruction("external_dispatch", "ram", caller_entry + 1U,
                                   operation(PcodeOpcode::copy, indirect_target,
                                             {storage("const", 0x7000U, 8U)})),
         one_operation_instruction(
             "external_dispatch", "ram", caller_entry + 2U,
             operation(PcodeOpcode::call_ind, std::nullopt, {indirect_target}),
             FlowInfo{FlowKind::indirect_call, std::nullopt, indirect_target, true, false}),
         one_operation_instruction("external_dispatch", "ram", caller_entry + 3U,
                                   operation(PcodeOpcode::copy, observed_result, {rax})),
         one_operation_instruction("external_dispatch", "ram", caller_entry + 4U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    // External candidate entries are retained before the callee bodies are published; their effects stay unknown
    // until exact graph identities become available at those entry addresses.
    auto function_multiply = function_input(
        "multiply_by_two", "ram", multiply_entry,
        {one_operation_instruction("multiply_by_two", "ram", multiply_entry,
                                   operation(PcodeOpcode::int_mult, rax,
                                             {rcx, storage("const", 2U, 8U)})),
         one_operation_instruction("multiply_by_two", "ram", multiply_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});
    auto function_increment = function_input(
        "increment_by_one", "ram", increment_entry,
        {one_operation_instruction("increment_by_one", "ram", increment_entry,
                                   operation(PcodeOpcode::int_add, rax,
                                             {rcx, storage("const", 1U, 8U)})),
         one_operation_instruction("increment_by_one", "ram", increment_entry + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}),
                                   return_flow())});

    telemetry::SpanCaptureScope spans;
    GlobalDataFlowService service;
    const auto caller_graph = service.build_function(function_caller);
    ASSERT_TRUE(caller_graph);
    const auto call = std::ranges::find((*caller_graph)->call_boundaries, GlobalDfgCallKind::indirect,
                                        &GlobalDfgCallBoundary::kind);
    ASSERT_NE(call, (*caller_graph)->call_boundaries.end());
    const Address call_address{code_space, caller_entry + 2U};
    // The repeated first target confirms address candidates are deduplicated without collapsing distinct callees.
    const auto update_revision = service.update_call_targets_at(
        function_caller.function.key, call_address,
        {multiply_address, increment_address, multiply_address}, false);
    ASSERT_TRUE(update_revision);

    const auto unresolved_targets = service.get_call_targets(call->id);
    ASSERT_TRUE(unresolved_targets);
    EXPECT_TRUE(unresolved_targets->explicit_overlay);
    EXPECT_EQ(unresolved_targets->entries, (std::vector<Address>{multiply_address, increment_address}));
    EXPECT_TRUE(unresolved_targets->functions.empty());
    EXPECT_TRUE(unresolved_targets->residual_unknown)
        << "An asserted exact entry list cannot suppress uncertainty before its target bodies are installed.";

    // Publishing the bodies resolves the retained addresses and rebuilds the reverse call index without another
    // external update, proving that target identity is address-based rather than tied to an early FunctionKey.
    const auto multiply_graph = service.build_function(function_multiply);
    ASSERT_TRUE(multiply_graph);
    const auto increment_graph = service.build_function(function_increment);
    ASSERT_TRUE(increment_graph);
    const auto targets = service.get_call_targets(call->id);
    ASSERT_TRUE(targets);
    ASSERT_EQ(targets->functions.size(), 2U);
    EXPECT_NE(std::ranges::find(targets->functions, function_multiply.function.key), targets->functions.end());
    EXPECT_NE(std::ranges::find(targets->functions, function_increment.function.key), targets->functions.end());
    EXPECT_EQ(targets->entries, (std::vector<Address>{multiply_address, increment_address}));
    EXPECT_FALSE(targets->residual_unknown);

    const auto caller_input = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rcx;
    });
    const auto multiply_entry_value = std::ranges::find_if((*multiply_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rcx;
    });
    const auto increment_entry_value = std::ranges::find_if((*increment_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::local_entry && value.storage == rcx;
    });
    const auto multiply_result = std::ranges::find_if((*multiply_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax;
    });
    const auto increment_result = std::ranges::find_if((*increment_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax;
    });
    const auto caller_effect = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax && value.call_site == call->id;
    });
    const auto caller_observation = std::ranges::find_if((*caller_graph)->values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == observed_result;
    });
    ASSERT_NE(caller_input, (*caller_graph)->values.end());
    ASSERT_NE(multiply_entry_value, (*multiply_graph)->values.end());
    ASSERT_NE(increment_entry_value, (*increment_graph)->values.end());
    ASSERT_NE(multiply_result, (*multiply_graph)->values.end());
    ASSERT_NE(increment_result, (*increment_graph)->values.end());
    ASSERT_NE(caller_effect, (*caller_graph)->values.end());
    ASSERT_NE(caller_observation, (*caller_graph)->values.end());

    const auto incoming_argument = service.resolve_call_input(call->id, GlobalDfgLocation{rcx, false, {}});
    ASSERT_TRUE(incoming_argument);
    EXPECT_FALSE(incoming_argument->has_unresolved_remainder);
    EXPECT_TRUE(std::ranges::any_of(incoming_argument->alternatives, [&](const auto& alternative) {
        return alternative.value.function == function_caller.function.key &&
               alternative.value.value_id == std::optional<GlobalDfgId>{caller_input->id};
    })) << "Both candidate callees must receive the same pre-call RCX definition.";

    const auto returned_value = service.resolve_call_output(call->id, GlobalDfgLocation{rax, false, {}});
    ASSERT_TRUE(returned_value);
    EXPECT_FALSE(returned_value->has_unresolved_remainder);
    ASSERT_EQ(returned_value->alternatives.size(), 2U);
    EXPECT_TRUE(std::ranges::any_of(returned_value->alternatives, [&](const auto& alternative) {
        return alternative.value.function == function_multiply.function.key &&
               alternative.value.value_id == std::optional<GlobalDfgId>{multiply_result->id};
    }));
    EXPECT_TRUE(std::ranges::any_of(returned_value->alternatives, [&](const auto& alternative) {
        return alternative.value.function == function_increment.function.key &&
               alternative.value.value_id == std::optional<GlobalDfgId>{increment_result->id};
    }));

    const GlobalDfgNodeRef caller_input_ref{function_caller.function.key, (*caller_graph)->graph_version,
                                            caller_input->id, false};
    const GlobalDfgNodeRef multiply_entry_ref{function_multiply.function.key, (*multiply_graph)->graph_version,
                                              multiply_entry_value->id, false};
    const GlobalDfgNodeRef increment_entry_ref{function_increment.function.key, (*increment_graph)->graph_version,
                                               increment_entry_value->id, false};
    const GlobalDfgNodeRef multiply_result_ref{function_multiply.function.key, (*multiply_graph)->graph_version,
                                               multiply_result->id, false};
    const GlobalDfgNodeRef increment_result_ref{function_increment.function.key, (*increment_graph)->graph_version,
                                                increment_result->id, false};
    const GlobalDfgNodeRef caller_effect_ref{function_caller.function.key, (*caller_graph)->graph_version,
                                              caller_effect->id, false};
    const GlobalDfgNodeRef caller_observation_ref{function_caller.function.key, (*caller_graph)->graph_version,
                                                  caller_observation->id, false};

    // The parameter-rooted forward slice must fork at CALLIND, while the return-rooted backward slice must join
    // both candidate results at the caller's single post-call RAX effect.
    const auto forward = service.forward_slice(
        GlobalDfgSliceOrigin{function_caller.function.key, caller_input->id, false, (*caller_graph)->graph_version});
    const auto backward = service.backward_slice(
        GlobalDfgSliceOrigin{function_caller.function.key, caller_effect->id, false, (*caller_graph)->graph_version});
    EXPECT_FALSE(forward.incomplete) << forward.incomplete_reason;
    EXPECT_FALSE(backward.incomplete) << backward.incomplete_reason;
    EXPECT_TRUE(std::ranges::find(forward.nodes, multiply_entry_ref) != forward.nodes.end());
    EXPECT_TRUE(std::ranges::find(forward.nodes, increment_entry_ref) != forward.nodes.end());
    EXPECT_TRUE(std::ranges::find(forward.nodes, multiply_result_ref) != forward.nodes.end());
    EXPECT_TRUE(std::ranges::find(forward.nodes, increment_result_ref) != forward.nodes.end());
    EXPECT_TRUE(std::ranges::find(forward.nodes, caller_effect_ref) != forward.nodes.end());
    EXPECT_TRUE(std::ranges::find(forward.nodes, caller_observation_ref) != forward.nodes.end());
    EXPECT_TRUE(std::ranges::any_of(forward.edges, [&](const auto& edge) {
        return edge.dependency == caller_input_ref && edge.dependent == multiply_entry_ref &&
               edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    }));
    EXPECT_TRUE(std::ranges::any_of(forward.edges, [&](const auto& edge) {
        return edge.dependency == caller_input_ref && edge.dependent == increment_entry_ref &&
               edge.kind == GlobalDfgEdgeKind::call_argument_binding;
    }));
    EXPECT_TRUE(std::ranges::find(backward.nodes, multiply_result_ref) != backward.nodes.end());
    EXPECT_TRUE(std::ranges::find(backward.nodes, increment_result_ref) != backward.nodes.end());
    EXPECT_TRUE(std::ranges::any_of(backward.edges, [&](const auto& edge) {
        return edge.dependency == multiply_result_ref && edge.dependent == caller_effect_ref &&
               edge.kind == GlobalDfgEdgeKind::call_effect;
    }));
    EXPECT_TRUE(std::ranges::any_of(backward.edges, [&](const auto& edge) {
        return edge.dependency == increment_result_ref && edge.dependent == caller_effect_ref &&
               edge.kind == GlobalDfgEdgeKind::call_effect;
    }));

    // The address overlay must survive portable reconstruction with both exact candidates and no residual target.
    const auto encoded_snapshot = service.save_portable_snapshot();
    ASSERT_TRUE(encoded_snapshot);
    GlobalDataFlowService restored_service;
    ASSERT_TRUE(restored_service.load_portable_snapshot(*encoded_snapshot));
    const auto restored_caller = restored_service.get_local_graph(function_caller.function.key);
    ASSERT_TRUE(restored_caller);
    const auto restored_call = std::ranges::find((*restored_caller)->call_boundaries, GlobalDfgCallKind::indirect,
                                                 &GlobalDfgCallBoundary::kind);
    ASSERT_NE(restored_call, (*restored_caller)->call_boundaries.end());
    const auto restored_targets = restored_service.get_call_targets(restored_call->id);
    ASSERT_TRUE(restored_targets);
    EXPECT_FALSE(restored_targets->residual_unknown);
    EXPECT_EQ(restored_targets->functions, targets->functions);

    const auto update_span = std::ranges::find(spans.spans(), "global_dfg.service.update_call_targets_at",
                                               &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(update_span, spans.spans().end());
    const auto candidate_count = std::ranges::find(update_span->attributes,
                                                   "recode.global_dfg.candidate_entry_count",
                                                   &telemetry::Field::key);
    ASSERT_NE(candidate_count, update_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(candidate_count->value));
    EXPECT_EQ(std::get<std::int64_t>(candidate_count->value), 2);
    const auto query_span = std::ranges::find(spans.spans(), "global_dfg.service.get_call_targets",
                                              &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(query_span, spans.spans().end());
    EXPECT_TRUE(std::ranges::any_of(query_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.explicit_target_overlay" &&
               std::holds_alternative<bool>(attribute.value) && std::get<bool>(attribute.value);
    })) << "The target snapshot query span must identify that the external overlay supplied these candidates.";

    const GlobalDfgSliceOrigin argument_origin{function_caller.function.key, caller_input->id, false,
                                               (*caller_graph)->graph_version};
    const GlobalDfgSliceOrigin return_origin{function_caller.function.key, caller_effect->id, false,
                                             (*caller_graph)->graph_version};
    report::verify_function_report(
        service, "IndirectCallAddressTargetsTwoFunctionsAndTraversesBoth",
        "external_dispatch passes one RCX argument to a CALLIND at ram:0x13402. External analysis maps that exact "
        "instruction to multiply_by_two at ram:0x13500 and increment_by_one at ram:0x13600. Their RAX results are "
        "joined at the caller: one multiplies the argument by two and the other adds one.",
        {{function_multiply, *multiply_graph, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t multiply_by_two(uint64_t value) {
    // This indirect-call candidate returns the incoming argument multiplied by two through RAX.
    return value * UINT64_C(2);
})c"},
         {function_increment, *increment_graph, {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}},
          R"c(uint64_t increment_by_one(uint64_t value) {
    // This distinct indirect-call candidate returns the same incoming argument plus one through RAX.
    return value + UINT64_C(1);
})c"},
         {function_caller, *caller_graph,
          {{"register:0x8:8", "RCX"}, {"register:0x0:8", "RAX"}, {"unique:0x58:8", "observed result"}},
          R"c(uint64_t external_dispatch(uint64_t value, uintptr_t unknown_target) {
    // External target analysis associates the CALLIND instruction with both possible function entries.
    RCX = value;
    RAX = ((uint64_t (*)(uint64_t))unknown_target)(value);
    volatile uint64_t observed = RAX;
    return observed;
})c"}},
        {"The CALLIND target expression is dynamic in Low P-code; the service receives only its instruction address and two candidate function entry addresses.",
         "The target addresses are recorded before either callee graph is installed, then resolve to exactly two function identities when both bodies are published.",
         "The exact target set is exhaustive after both graph builds, so the call output has no residual unknown alternative.",
         "CALLIND resolves the same eight-byte RCX definition as the entry argument for both candidate functions.",
         "resolve_call_output returns multiply_by_two's RAX operation output and increment_by_one's RAX operation output as separate alternatives.",
         "The parameter-rooted forward traversal branches to both callee RCX entries and both arithmetic outputs before reaching the caller's RAX observation.",
         "The return-rooted backward traversal shows both callee RAX definitions flowing into the single caller-side CALLIND effect.",
         "Portable snapshot reconstruction retains both address-based targets and their exhaustive status."},
        false, {},
        {{call->id, "multiply_by_two", GlobalDfgLocation{rcx, false, {}}, *incoming_argument, std::nullopt},
         {call->id, "increment_by_one", GlobalDfgLocation{rcx, false, {}}, *incoming_argument, std::nullopt}},
        {argument_origin, return_origin});
}

/// Verifies two calls to one writer rebase distinct caller stack objects to the same callee pointer offset.
/// The report renders both local DFG/CFGs, both ABI argument resolutions, and a traversal from each object address.
TEST(GlobalDfgLowPcodeReports, CallsiteStackAddressTranslationKeepsCallsiteOffsetsSeparate) {
    constexpr std::uint64_t caller_entry = 0x4a80U;
    constexpr std::uint64_t callee_entry = 0x4a90U;
    constexpr std::uint64_t first_call_address = caller_entry + 2U;
    constexpr std::uint64_t second_call_address = caller_entry + 7U;
    const auto rsp = storage("register", 0x20U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto first_object = storage("unique", 0x780U, 8U);
    const auto first_read_address = storage("unique", 0x788U, 8U);
    const auto first_read = storage("unique", 0x790U, 4U);
    const auto second_object = storage("unique", 0x798U, 8U);
    const auto second_read_address = storage("unique", 0x7a0U, 8U);
    const auto second_read = storage("unique", 0x7a8U, 4U);
    const auto field_address = storage("unique", 0x7b0U, 8U);

    const std::string callee_name{"stack_address_writer"};
    const auto callee = function_input(callee_name, "ram", callee_entry, {
        one_operation_instruction(callee_name, "ram", callee_entry,
            operation(PcodeOpcode::int_add, field_address, {rcx, storage("const", 4U, 8U)})),
        one_operation_instruction(callee_name, "ram", callee_entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), field_address, storage("const", 0x42U, 4U)},
                      memory_space("ram"))),
        one_operation_instruction(callee_name, "ram", callee_entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });

    const std::string caller_name{"stack_address_caller"};
    const auto caller = function_input(caller_name, "ram", caller_entry, {
        one_operation_instruction(caller_name, "ram", caller_entry,
            operation(PcodeOpcode::int_add, first_object, {rsp, storage("const", 0x100U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 1U,
            operation(PcodeOpcode::copy, rcx, {first_object})),
        one_operation_instruction(caller_name, "ram", first_call_address,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U), rcx}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry}, std::nullopt, true, false}),
        one_operation_instruction(caller_name, "ram", caller_entry + 3U,
            operation(PcodeOpcode::int_add, first_read_address, {rsp, storage("const", 0x104U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 4U,
            operation(PcodeOpcode::load, first_read,
                      {storage("const", 1U, 8U), first_read_address}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 5U,
            operation(PcodeOpcode::int_add, second_object, {rsp, storage("const", 0x200U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 6U,
            operation(PcodeOpcode::copy, rcx, {second_object})),
        one_operation_instruction(caller_name, "ram", second_call_address,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", callee_entry, 8U), rcx}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, callee_entry}, std::nullopt, true, false}),
        one_operation_instruction(caller_name, "ram", caller_entry + 8U,
            operation(PcodeOpcode::int_add, second_read_address, {rsp, storage("const", 0x204U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 9U,
            operation(PcodeOpcode::load, second_read,
                      {storage("const", 1U, 8U), second_read_address}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 10U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });

    const auto abi_profile = microsoft_x64_test_profile();
    ASSERT_TRUE(abi_profile) << abi_profile.error().message;
    ASSERT_TRUE(*abi_profile);
    GlobalDfgServiceOptions options;
    options.default_calling_convention_profile = **abi_profile;
    GlobalDataFlowService service{std::move(options)};
    const auto callee_graph = service.build_function(callee);
    ASSERT_TRUE(callee_graph) << callee_graph.error().message;
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;

    /// Finds the call boundary at one of the two machine addresses without relying on vector ordering.
    /// @param instruction_address Machine address of the expected Low P-code CALL instruction.
    /// @return Matching call boundary or the caller graph's end iterator.
    const auto find_call_at = [&](std::uint64_t instruction_address) {
        return std::ranges::find_if((*caller_graph)->call_boundaries, [&](const auto& boundary) {
            const auto operation = std::ranges::find((*caller_graph)->operations, boundary.operation,
                                                      &GlobalDfgOperation::id);
            return operation != (*caller_graph)->operations.end() &&
                   operation->instruction_address.offset == instruction_address;
        });
    };

    std::vector<report::GlobalDfgCallInputReportObservation> call_input_observations;
    for (const auto& [call_address, caller_offset, callee_offset] : {
             std::tuple{first_call_address, std::int64_t{0x104}, std::int64_t{4}},
             std::tuple{second_call_address, std::int64_t{0x204}, std::int64_t{4}}}) {
        const auto call = find_call_at(call_address);
        ASSERT_NE(call, (*caller_graph)->call_boundaries.end());
        // Directly query the caller-relative field range so the callee output is bound at the translated offset.
        GlobalDfgLocation field_range{storage("unique", 0U, 4U), true, memory_space("ram")};
        field_range.memory_base = rsp;
        field_range.memory_offset = caller_offset;
        const auto rebased_output = service.resolve_call_output(call->id, field_range);
        ASSERT_TRUE(rebased_output) << (rebased_output ? std::string{} : rebased_output.error().message);
        ASSERT_FALSE(rebased_output->has_unresolved_remainder) << rebased_output->incomplete_reason;
        ASSERT_EQ(rebased_output->alternatives.size(), 1U);
        const auto& alternative = rebased_output->alternatives.front();
        ASSERT_TRUE(alternative.value.storage);
        EXPECT_EQ(*alternative.value.storage, storage("const", 0x42U, 4U));
        ASSERT_EQ(alternative.call_context_guards.size(), 1U);
        const auto& route = alternative.call_context_guards.front();
        EXPECT_EQ(route.caller_memory_base, std::optional<StorageLocation>{rsp});
        EXPECT_EQ(route.caller_memory_offset, caller_offset);
        EXPECT_EQ(route.callee_memory_base, std::optional<StorageLocation>{rcx});
        EXPECT_EQ(route.callee_memory_offset, callee_offset);

        const auto call_input = service.resolve_call_input(call->id, GlobalDfgLocation{rcx, false, {}});
        ASSERT_TRUE(call_input) << (call_input ? std::string{} : call_input.error().message);
        ASSERT_FALSE(call_input->has_unresolved_remainder) << call_input->incomplete_reason;
        EXPECT_EQ(call_input->alternatives.size(), 1U);
        call_input_observations.push_back(report::GlobalDfgCallInputReportObservation{
            call->id, callee_name, GlobalDfgLocation{rcx, false, {}}, *call_input, std::nullopt});
    }

    /// Finds the persistent SSA value written by one exact RSP-relative pointer construction.
    /// @param storage_location Unique-space output assigned by the fixture's INT_ADD operation.
    /// @return The persistent output value or the graph value collection's end iterator.
    const auto find_pointer_value = [&](const StorageLocation& storage_location) {
        return std::ranges::find_if((*caller_graph)->values, [&](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::operation_output && value.storage == storage_location;
        });
    };
    const auto first_pointer = find_pointer_value(first_object);
    const auto second_pointer = find_pointer_value(second_object);
    ASSERT_NE(first_pointer, (*caller_graph)->values.end());
    ASSERT_NE(second_pointer, (*caller_graph)->values.end());
    const std::vector<GlobalDfgSliceOrigin> traversals{
        {caller.function.key, first_pointer->id, false, (*caller_graph)->graph_version},
        {caller.function.key, second_pointer->id, false, (*caller_graph)->graph_version},
    };
    report::verify_function_report(
        service, "CallsiteStackAddressTranslationKeepsCallsiteOffsetsSeparate",
        "Two callsites pass different RSP-relative objects to one writer. The callee stores at RCX+4; exact query-time "
        "address rebasing maps RSP+0x104 and RSP+0x204 to that same callee range while preserving each call identity.",
        {{caller, *caller_graph,
          {{"register:0x20:8", "RSP"}, {"register:0x8:8", "RCX"},
           {"unique:0x780:8", "first object"}, {"unique:0x798:8", "second object"},
           {"unique:0x790:4", "first field read"}, {"unique:0x7a8:4", "second field read"}},
          R"c(void stack_address_caller(void) {
    void stack_address_writer(uint8_t *object);
    uint8_t frame[0x300];
    uint8_t *first_object = &frame[0x100];
    stack_address_writer(first_object);
    uint32_t first = *(uint32_t *)&frame[0x104];
    uint8_t *second_object = &frame[0x200];
    stack_address_writer(second_object);
    uint32_t second = *(uint32_t *)&frame[0x204];
})c"},
         {callee, *callee_graph, {{"register:0x8:8", "RCX"}},
          R"c(void stack_address_writer(uint8_t *object) {
    *(uint32_t *)(object + 4) = 0x42;
})c"}},
        {"First invocation resolves caller RSP+0x104 to callee RCX+0x4 and returns the writer's exact 0x42 value.",
         "Second invocation keeps caller RSP+0x204 separate while mapping the same callee RCX+0x4 STORE.",
         "Both call-input observations preserve the distinct argument-producing SSA chains and their callsite identities.",
         "Backward and forward DFG traversals start from each caller object pointer and show its own CALL boundary."},
        false, {}, call_input_observations, traversals);
}

/// Verifies exact stack-address rebasing composes through a transit-only relay that adjusts the passed pointer.
/// The outer hop maps caller RSP+0x104 to relay RCX+4; the inner hop maps that range to writer RDX-0xc, where the
/// writer's STORE lands on the original caller byte range. This catches offset loss or incorrect hop ordering.
TEST(GlobalDfgLowPcodeReports, CallsiteNestedStackAddressTranslationComposesRelayAdjustments) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t caller_entry = 0x4b00U;
    constexpr std::uint64_t relay_entry = 0x4b20U;
    constexpr std::uint64_t writer_entry = 0x4b40U;
    const auto rsp = storage("register", 0x20U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rdx = storage("register", 0x10U, 8U);
    const auto caller_object = storage("unique", 0x7c0U, 8U);
    const auto caller_read_address = storage("unique", 0x7c8U, 8U);
    const auto caller_read = storage("unique", 0x7d0U, 4U);
    const auto relay_adjusted_pointer = storage("unique", 0x7d8U, 8U);
    const auto writer_store_address = storage("unique", 0x7e0U, 8U);

    const std::string writer_name{"nested_stack_writer"};
    const auto writer = function_input(writer_name, "ram", writer_entry, {
        one_operation_instruction(writer_name, "ram", writer_entry,
            operation(PcodeOpcode::int_sub, writer_store_address,
                      {rdx, storage("const", 0x0cU, 8U)})),
        one_operation_instruction(writer_name, "ram", writer_entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), writer_store_address, storage("const", 0x42U, 4U)},
                      memory_space("ram"))),
        one_operation_instruction(writer_name, "ram", writer_entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });

    const std::string relay_name{"nested_stack_relay"};
    const auto relay_call_address = relay_entry + 2U;
    const auto relay = function_input(relay_name, "ram", relay_entry, {
        one_operation_instruction(relay_name, "ram", relay_entry,
            operation(PcodeOpcode::int_add, relay_adjusted_pointer,
                      {rcx, storage("const", 0x10U, 8U)})),
        one_operation_instruction(relay_name, "ram", relay_entry + 1U,
            operation(PcodeOpcode::copy, rdx, {relay_adjusted_pointer})),
        one_operation_instruction(relay_name, "ram", relay_call_address,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", writer_entry, 8U), rdx}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, writer_entry}, std::nullopt, true, false}),
        one_operation_instruction(relay_name, "ram", relay_entry + 3U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });

    const std::string caller_name{"nested_stack_caller"};
    const auto caller_call_address = caller_entry + 2U;
    const auto caller = function_input(caller_name, "ram", caller_entry, {
        one_operation_instruction(caller_name, "ram", caller_entry,
            operation(PcodeOpcode::int_add, caller_object, {rsp, storage("const", 0x100U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 1U,
            operation(PcodeOpcode::copy, rcx, {caller_object})),
        one_operation_instruction(caller_name, "ram", caller_call_address,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", relay_entry, 8U), rcx}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, relay_entry}, std::nullopt, true, false}),
        one_operation_instruction(caller_name, "ram", caller_entry + 3U,
            operation(PcodeOpcode::int_add, caller_read_address, {rsp, storage("const", 0x104U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 4U,
            operation(PcodeOpcode::load, caller_read,
                      {storage("const", 1U, 8U), caller_read_address}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 5U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });

    const auto abi_profile = microsoft_x64_test_profile();
    ASSERT_TRUE(abi_profile) << abi_profile.error().message;
    ASSERT_TRUE(*abi_profile);
    GlobalDfgServiceOptions options;
    options.default_calling_convention_profile = **abi_profile;
    GlobalDataFlowService service{std::move(options)};
    const auto writer_graph = service.build_function(writer);
    ASSERT_TRUE(writer_graph) << writer_graph.error().message;
    const auto relay_graph = service.build_function(relay);
    ASSERT_TRUE(relay_graph) << relay_graph.error().message;
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;

    ASSERT_EQ((*caller_graph)->call_boundaries.size(), 1U);
    const auto caller_call = (*caller_graph)->call_boundaries.front();
    ASSERT_TRUE(service.update_call_targets(caller_call.id, {relay.function.key}, false));
    ASSERT_EQ((*relay_graph)->call_boundaries.size(), 1U);
    const auto relay_call = (*relay_graph)->call_boundaries.front();
    ASSERT_TRUE(service.update_call_targets(relay_call.id, {writer.function.key}, false));

    const auto caller_access = std::ranges::find_if((*caller_graph)->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) {
            return !access.is_write && access.normalized_offset == 0x104;
        });
    ASSERT_NE(caller_access, (*caller_graph)->memory_accesses.end());
    const auto writer_store_access = std::ranges::find_if((*writer_graph)->memory_accesses,
        [](const GlobalDfgMemoryAccess& access) { return access.is_write; });
    ASSERT_NE(writer_store_access, (*writer_graph)->memory_accesses.end());
    EXPECT_EQ(writer_store_access->normalized_base, std::optional<StorageLocation>{rdx});
    EXPECT_EQ(writer_store_access->normalized_offset, std::optional<std::int64_t>{-0x0c});

    // Isolate the inner mapping first: relay RCX+4 must reach writer RDX-0x0c before the outer stack mapping is tested.
    GlobalDfgLocation relay_query{caller_read, true, memory_space("ram")};
    relay_query.memory_base = rcx;
    relay_query.memory_offset = 4;
    GlobalDfgQueryPolicy relay_policy;
    relay_policy.expected_graph_version = (*relay_graph)->graph_version;
    const auto relay_output = service.resolve_call_output(relay_call.id, relay_query, relay_policy);
    ASSERT_TRUE(relay_output) << (relay_output ? std::string{} : relay_output.error().message);
    std::string relay_diagnostic;
    for (const auto& candidate : relay_output->alternatives) {
        relay_diagnostic += std::format(" kind={} detail={} guard={} routes={}",
            static_cast<int>(candidate.value.kind), candidate.value.detail, candidate.guard,
            candidate.call_context_guards.size());
        for (const auto& route : candidate.call_context_guards)
            relay_diagnostic += std::format(" [call={} caller={}+{} callee={}+{}]", route.call_site,
                route.caller_memory_base ? route.caller_memory_base->space.name() : "none",
                route.caller_memory_offset.value_or(0),
                route.callee_memory_base ? route.callee_memory_base->space.name() : "none",
                route.callee_memory_offset.value_or(0));
    }
    ASSERT_FALSE(relay_output->has_unresolved_remainder)
        << relay_output->incomplete_reason << relay_diagnostic;
    ASSERT_EQ(relay_output->alternatives.size(), 1U);
    EXPECT_EQ(relay_output->alternatives.front().value.storage,
              std::optional<StorageLocation>{storage("const", 0x42U, 4U)});

    GlobalDfgLocation query{caller_read, true, memory_space("ram")};
    query.memory_base = caller_access->normalized_base;
    query.memory_offset = caller_access->normalized_offset;
    GlobalDfgQueryPolicy policy;
    policy.expected_graph_version = (*caller_graph)->graph_version;
    const auto output = service.resolve_call_output(caller_call.id, query, policy);
    ASSERT_TRUE(output) << (output ? std::string{} : output.error().message);
    ASSERT_FALSE(output->has_unresolved_remainder) << output->incomplete_reason;
    ASSERT_EQ(output->alternatives.size(), 1U);
    const auto& alternative = output->alternatives.front();
    EXPECT_EQ(alternative.value.storage, std::optional<StorageLocation>{storage("const", 0x42U, 4U)});
    ASSERT_EQ(alternative.call_context_guards.size(), 2U);

    // The resolver unwinds nested calls from the STORE outward; inspect each exact address substitution explicitly.
    const auto& inner_route = alternative.call_context_guards[0];
    EXPECT_EQ(inner_route.call_site, relay_call.id);
    EXPECT_EQ(inner_route.caller_memory_base, std::optional<StorageLocation>{rcx});
    EXPECT_EQ(inner_route.caller_memory_offset, std::optional<std::int64_t>{4});
    EXPECT_EQ(inner_route.callee_memory_base, std::optional<StorageLocation>{rdx});
    EXPECT_EQ(inner_route.callee_memory_offset, std::optional<std::int64_t>{-0x0c});
    const auto& outer_route = alternative.call_context_guards[1];
    EXPECT_EQ(outer_route.call_site, caller_call.id);
    EXPECT_EQ(outer_route.caller_memory_base, std::optional<StorageLocation>{rsp});
    EXPECT_EQ(outer_route.caller_memory_offset, std::optional<std::int64_t>{0x104});
    EXPECT_EQ(outer_route.callee_memory_base, std::optional<StorageLocation>{rcx});
    EXPECT_EQ(outer_route.callee_memory_offset, std::optional<std::int64_t>{4});
    const auto exact_rebase_span_count = std::ranges::count_if(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_call_output" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "recode.global_dfg.memory_rebase.exact_route_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) > 0;
               });
    });
    EXPECT_GE(exact_rebase_span_count, 2)
        << "The independent inner and outer call-output queries must each record an exact rebase span.";

    /// Finds the stable SSA value generated for one pointer-construction operation.
    /// @param owner Immutable function graph containing the pointer definition.
    /// @param output_storage Exact unique-space storage assigned by the defining operation.
    /// @return Matching graph value or the graph's end iterator when the fixture did not emit it.
    const auto pointer_value = [](const auto& owner, const StorageLocation& output_storage) {
        return std::ranges::find_if(owner->values, [&](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::operation_output && value.storage == output_storage;
        });
    };
    const auto origin = pointer_value(*caller_graph, caller_object);
    ASSERT_NE(origin, (*caller_graph)->values.end());
    const std::vector<GlobalDfgSliceOrigin> traversals{
        {caller.function.key, origin->id, false, (*caller_graph)->graph_version}};
    std::vector<report::GlobalDfgCallInputReportObservation> call_inputs;
    for (const auto& [call, target_name, argument_storage] : {
             std::tuple{caller_call, relay_name, rcx}, std::tuple{relay_call, writer_name, rdx}}) {
        const auto resolved = service.resolve_call_input(call.id, GlobalDfgLocation{argument_storage, false, {}});
        ASSERT_TRUE(resolved) << (resolved ? std::string{} : resolved.error().message);
        ASSERT_FALSE(resolved->has_unresolved_remainder) << resolved->incomplete_reason;
        ASSERT_EQ(resolved->alternatives.size(), 1U);
        call_inputs.push_back(report::GlobalDfgCallInputReportObservation{
            call.id, target_name, GlobalDfgLocation{argument_storage, false, {}}, *resolved, std::nullopt});
    }

    report::verify_function_report(
        service, "CallsiteNestedStackAddressTranslationComposesRelayAdjustments",
        "A caller passes RSP+0x100 through a relay that adds 0x10 before calling a writer. The writer subtracts 0x0c "
        "and stores at the original RSP+0x104 field; the query must compose both exact rebases and retain both hops.",
        {{caller, *caller_graph,
          {{"register:0x20:8", "RSP"}, {"register:0x8:8", "RCX"},
           {"unique:0x7c0:8", "caller object"}, {"unique:0x7d0:4", "caller field read"}},
          R"c(void nested_stack_caller(void) {
    uint8_t frame[0x200];
    uint8_t *object = &frame[0x100];
    nested_stack_relay(object);
    uint32_t value = *(uint32_t *)&frame[0x104];
})c"},
         {relay, *relay_graph, {{"register:0x8:8", "RCX"}, {"register:0x10:8", "RDX"}},
          R"c(void nested_stack_relay(uint8_t *object) {
    nested_stack_writer(NULL, object + 0x10);
})c"},
         {writer, *writer_graph, {{"register:0x10:8", "RDX"}},
          R"c(void nested_stack_writer(void *unused, uint8_t *adjusted) {
    *(uint32_t *)(adjusted - 0x0c) = 0x42;
})c"}},
        {"The outer invocation maps RSP+0x104 to relay RCX+4.",
         "The inner invocation maps relay RCX+4 to writer RDX-0x0c after the relay adds 0x10.",
         "The writer's exact STORE value resolves with a complete two-hop call route.",
         "Backward and forward traversal from the caller object pointer passes through the relay and writer."},
        false, {}, call_inputs, traversals, true);
}

/// Verifies a nested exact pointer route composes a partial callee STORE with caller-owned byte fragments.
/// The relay adjusts its pointer by +0x10, and the leaf STORE at RDX-0xb replaces bytes 1-2 of the caller's
/// four-byte RSP-relative seed. A wider follow-up query must keep its fifth, uncovered byte explicitly unresolved.
TEST(GlobalDfgLowPcodeReports, CallsiteNestedStackAddressTranslationComposesPartialByteFragments) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t caller_entry = 0x4b80U;
    constexpr std::uint64_t relay_entry = 0x4ba0U;
    constexpr std::uint64_t writer_entry = 0x4bc0U;
    const auto rsp = storage("register", 0x20U, 8U);
    const auto rcx = storage("register", 0x08U, 8U);
    const auto rdx = storage("register", 0x10U, 8U);
    const auto caller_object = storage("unique", 0x820U, 8U);
    const auto caller_seed_address = storage("unique", 0x828U, 8U);
    const auto caller_read_address = storage("unique", 0x830U, 8U);
    const auto caller_read = storage("unique", 0x838U, 4U);
    const auto relay_adjusted_pointer = storage("unique", 0x840U, 8U);
    const auto writer_store_address = storage("unique", 0x848U, 8U);

    const std::string writer_name{"fragment_stack_writer"};
    const auto writer = function_input(writer_name, "ram", writer_entry, {
        one_operation_instruction(writer_name, "ram", writer_entry,
            operation(PcodeOpcode::int_sub, writer_store_address,
                      {rdx, storage("const", 0x0bU, 8U)})),
        one_operation_instruction(writer_name, "ram", writer_entry + 1U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), writer_store_address, storage("const", 0xaabbU, 2U)},
                      memory_space("ram"))),
        one_operation_instruction(writer_name, "ram", writer_entry + 2U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });

    const std::string relay_name{"fragment_stack_relay"};
    const auto relay_call_address = relay_entry + 2U;
    const auto relay = function_input(relay_name, "ram", relay_entry, {
        one_operation_instruction(relay_name, "ram", relay_entry,
            operation(PcodeOpcode::int_add, relay_adjusted_pointer,
                      {rcx, storage("const", 0x10U, 8U)})),
        one_operation_instruction(relay_name, "ram", relay_entry + 1U,
            operation(PcodeOpcode::copy, rdx, {relay_adjusted_pointer})),
        one_operation_instruction(relay_name, "ram", relay_call_address,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", writer_entry, 8U), rdx}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, writer_entry}, std::nullopt, true, false}),
        one_operation_instruction(relay_name, "ram", relay_entry + 3U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });

    const std::string caller_name{"fragment_stack_caller"};
    const auto pointer_copy_address = caller_entry + 3U;
    const auto caller = function_input(caller_name, "ram", caller_entry, {
        one_operation_instruction(caller_name, "ram", caller_entry,
            operation(PcodeOpcode::int_add, caller_object, {rsp, storage("const", 0x100U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 1U,
            operation(PcodeOpcode::int_add, caller_seed_address,
                      {rsp, storage("const", 0x104U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 2U,
            operation(PcodeOpcode::store, std::nullopt,
                      {storage("const", 1U, 8U), caller_seed_address, storage("const", 0x11223344U, 4U)},
                      memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", pointer_copy_address,
            operation(PcodeOpcode::copy, rcx, {caller_object})),
        one_operation_instruction(caller_name, "ram", caller_entry + 4U,
            operation(PcodeOpcode::call, std::nullopt, {storage("const", relay_entry, 8U), rcx}),
            FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, relay_entry}, std::nullopt, true, false}),
        one_operation_instruction(caller_name, "ram", caller_entry + 5U,
            operation(PcodeOpcode::int_add, caller_read_address,
                      {rsp, storage("const", 0x104U, 8U)})),
        one_operation_instruction(caller_name, "ram", caller_entry + 6U,
            operation(PcodeOpcode::load, caller_read,
                      {storage("const", 1U, 8U), caller_read_address}, memory_space("ram"))),
        one_operation_instruction(caller_name, "ram", caller_entry + 7U,
            operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U, 8U)}), return_flow()),
    });

    const auto abi_profile = microsoft_x64_test_profile();
    ASSERT_TRUE(abi_profile) << abi_profile.error().message;
    ASSERT_TRUE(*abi_profile);
    GlobalDfgServiceOptions service_options;
    service_options.default_calling_convention_profile = **abi_profile;
    GlobalDataFlowService service{std::move(service_options)};
    const auto writer_graph = service.build_function(writer);
    ASSERT_TRUE(writer_graph) << writer_graph.error().message;
    const auto relay_graph = service.build_function(relay);
    ASSERT_TRUE(relay_graph) << relay_graph.error().message;
    const auto caller_graph = service.build_function(caller);
    ASSERT_TRUE(caller_graph) << caller_graph.error().message;

    ASSERT_EQ((*caller_graph)->call_boundaries.size(), 1U);
    ASSERT_TRUE(service.update_call_targets((*caller_graph)->call_boundaries.front().id,
                                            {relay.function.key}, false));
    ASSERT_EQ((*relay_graph)->call_boundaries.size(), 1U);
    ASSERT_TRUE(service.update_call_targets((*relay_graph)->call_boundaries.front().id,
                                            {writer.function.key}, false));

    const auto caller_load = std::ranges::find_if((*caller_graph)->operations, [](const auto& candidate) {
        return candidate.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(caller_load, (*caller_graph)->operations.end());
    const auto caller_access = std::ranges::find_if((*caller_graph)->memory_accesses, [&](const auto& access) {
        return access.operation == caller_load->id;
    });
    ASSERT_NE(caller_access, (*caller_graph)->memory_accesses.end());
    ASSERT_EQ(caller_access->normalized_base, std::optional<StorageLocation>{rsp});
    ASSERT_EQ(caller_access->normalized_offset, std::optional<std::int64_t>{0x104});
    const auto caller_call = (*caller_graph)->call_boundaries.front();
    const auto relay_call = (*relay_graph)->call_boundaries.front();
    const auto caller_seed_store = std::ranges::find_if(
        (*caller_graph)->operations, [](const auto& candidate) {
            return candidate.low_pcode.opcode == PcodeOpcode::store;
        });
    ASSERT_NE(caller_seed_store, (*caller_graph)->operations.end());

    GlobalDfgLocation query{caller_read, true, memory_space("ram")};
    query.memory_base = rsp;
    query.memory_offset = 0x104;
    GlobalDfgQueryPolicy policy;
    policy.expected_graph_version = (*caller_graph)->graph_version;
    policy.expected_target_snapshot_version = service.get_function_inventory_snapshot().target_snapshot_version;

    // The main query must merge byte 0 and byte 3 from the caller seed with bytes 1-2 from the leaf STORE.
    const auto rebased_output = service.resolve_call_output(caller_call.id, query, policy);
    ASSERT_TRUE(rebased_output) << (rebased_output ? std::string{} : rebased_output.error().message);
    ASSERT_FALSE(rebased_output->has_unresolved_remainder) << rebased_output->incomplete_reason;
    ASSERT_EQ(rebased_output->alternatives.size(), 1U);
    const auto& composed = rebased_output->alternatives.front();
    ASSERT_EQ(composed.value.kind, GlobalDfgValueKind::memory_result);
    ASSERT_FALSE(composed.value.memory_reaches_entry);
    ASSERT_EQ(composed.value.memory_components.size(), 3U);
    const auto& low_byte = composed.value.memory_components[0];
    EXPECT_EQ(low_byte.destination_byte_offset, 0U);
    EXPECT_EQ(low_byte.size_bytes, 1U);
    EXPECT_EQ(low_byte.source_value.function, caller.function.key);
    ASSERT_TRUE(low_byte.source_store);
    EXPECT_EQ(low_byte.source_store->id, caller_seed_store->id);
    const auto& written_middle = composed.value.memory_components[1];
    EXPECT_EQ(written_middle.destination_byte_offset, 1U);
    EXPECT_EQ(written_middle.source_byte_offset, 0U);
    EXPECT_EQ(written_middle.size_bytes, 2U);
    EXPECT_EQ(written_middle.source_value.function, writer.function.key);
    ASSERT_TRUE(written_middle.source_store);
    const auto writer_store = std::ranges::find_if(
        (*writer_graph)->operations, [](const auto& candidate) {
            return candidate.low_pcode.opcode == PcodeOpcode::store;
        });
    ASSERT_NE(writer_store, (*writer_graph)->operations.end());
    EXPECT_EQ(written_middle.source_store->id, writer_store->id);
    const auto& high_byte = composed.value.memory_components[2];
    EXPECT_EQ(high_byte.destination_byte_offset, 3U);
    EXPECT_EQ(high_byte.source_byte_offset, 3U);
    EXPECT_EQ(high_byte.size_bytes, 1U);
    EXPECT_EQ(high_byte.source_value.function, caller.function.key);
    ASSERT_TRUE(high_byte.source_store);
    EXPECT_EQ(high_byte.source_store->id, caller_seed_store->id);

    // The call route is recorded from the writer outward, preserving each exact translated address pair.
    ASSERT_EQ(composed.call_context_guards.size(), 2U);
    EXPECT_EQ(composed.call_context_guards[0].call_site, relay_call.id);
    EXPECT_EQ(composed.call_context_guards[0].caller_memory_base, std::optional<StorageLocation>{rcx});
    EXPECT_EQ(composed.call_context_guards[0].caller_memory_offset, std::optional<std::int64_t>{4});
    EXPECT_EQ(composed.call_context_guards[0].callee_memory_base, std::optional<StorageLocation>{rdx});
    EXPECT_EQ(composed.call_context_guards[0].callee_memory_offset, std::optional<std::int64_t>{-0x0c});
    EXPECT_EQ(composed.call_context_guards[1].call_site, caller_call.id);
    EXPECT_EQ(composed.call_context_guards[1].caller_memory_base, std::optional<StorageLocation>{rsp});
    EXPECT_EQ(composed.call_context_guards[1].caller_memory_offset, std::optional<std::int64_t>{0x104});
    EXPECT_EQ(composed.call_context_guards[1].callee_memory_base, std::optional<StorageLocation>{rcx});
    EXPECT_EQ(composed.call_context_guards[1].callee_memory_offset, std::optional<std::int64_t>{4});

    // Asking for one extra byte must preserve known fragments but leave the uncovered byte unresolved.
    GlobalDfgLocation wider_query{storage("unique", 0x850U, 5U), true, memory_space("ram")};
    wider_query.memory_base = rsp;
    wider_query.memory_offset = 0x104;
    const auto wider_output = service.resolve_call_output(caller_call.id, wider_query, policy);
    ASSERT_TRUE(wider_output) << (wider_output ? std::string{} : wider_output.error().message);
    EXPECT_TRUE(wider_output->has_unresolved_remainder)
        << "The fifth byte is outside both the caller seed and the leaf STORE; it must remain unknown.";
    EXPECT_EQ(wider_output->incomplete_reason, "partial_memory_byte_coverage");
    EXPECT_TRUE(std::ranges::any_of(wider_output->alternatives, [&](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::memory_result &&
               alternative.value.memory_reaches_entry && !alternative.value.memory_components.empty();
    })) << "Known nested STORE fragments remain reportable beside the uncovered caller-entry byte.";

    const auto after_call = service.resolve_value_at(
        caller.function.key,
        GlobalDfgProgramPoint{caller_load->id, GlobalDfgPointPosition::before, (*caller_graph)->graph_version},
        query, policy);
    ASSERT_TRUE(after_call) << (after_call ? std::string{} : after_call.error().message);
    ASSERT_FALSE(after_call->has_unresolved_remainder) << after_call->incomplete_reason;
    ASSERT_EQ(after_call->alternatives.size(), 1U);
    EXPECT_EQ(after_call->alternatives.front().value.memory_components, composed.value.memory_components);
    const auto captured_spans = spans.spans();
    const auto value_query_span = std::ranges::find_if(captured_spans, [](const auto& span) {
        return span.name == "global_dfg.query.resolve_value_at";
    });
    ASSERT_NE(value_query_span, captured_spans.end());
    const auto fragment_count = std::ranges::find(value_query_span->attributes,
        "recode.global_dfg.memory_fragment_count", &telemetry::Field::key);
    ASSERT_NE(fragment_count, value_query_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(fragment_count->value));
    EXPECT_EQ(std::get<std::int64_t>(fragment_count->value), 3);
    const auto composition_applied = std::ranges::find(value_query_span->attributes,
        "recode.global_dfg.memory_composition_applied", &telemetry::Field::key);
    ASSERT_NE(composition_applied, value_query_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(composition_applied->value));
    EXPECT_TRUE(std::get<bool>(composition_applied->value));

    const auto exact_rebase_span_count = std::ranges::count_if(spans.spans(), [](const auto& span) {
        return span.name == "global_dfg.query.resolve_call_output" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& attribute) {
                   return attribute.key == "recode.global_dfg.memory_rebase.exact_route_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) > 0;
               });
    });
    EXPECT_GE(exact_rebase_span_count, 2)
        << "Both complete and wider memory queries must record at least one exact nested rebase route.";

    // Call-input observations make each pointer adjustment reviewable in the same categorized report as the graphs.
    std::vector<report::GlobalDfgCallInputReportObservation> call_inputs;
    for (const auto& [call, target, argument] : {
             std::tuple{caller_call, relay_name, rcx}, std::tuple{relay_call, writer_name, rdx}}) {
        const auto input = service.resolve_call_input(call.id, GlobalDfgLocation{argument, false, {}});
        ASSERT_TRUE(input) << (input ? std::string{} : input.error().message);
        ASSERT_FALSE(input->has_unresolved_remainder) << input->incomplete_reason;
        ASSERT_EQ(input->alternatives.size(), 1U);
        call_inputs.push_back(report::GlobalDfgCallInputReportObservation{
            call.id, target, GlobalDfgLocation{argument, false, {}}, *input, std::nullopt});
    }
    const auto pointer_origin = std::ranges::find_if((*caller_graph)->values, [&](const GlobalDfgValue& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == caller_object;
    });
    ASSERT_NE(pointer_origin, (*caller_graph)->values.end());
    const std::vector<GlobalDfgSliceOrigin> traversals{
        {caller.function.key, pointer_origin->id, false, (*caller_graph)->graph_version}};

    // Render the actual fragment map and hop coordinates beside the graph diagrams, not just the fixture intent.
    std::string observed_fragments{"Observed address-order fragments: "};
    for (std::size_t index = 0U; index < composed.value.memory_components.size(); ++index) {
        const auto& component = composed.value.memory_components[index];
        if (index != 0U)
            observed_fragments += "; ";
        const auto source_function = component.source_value.function == caller.function.key
                                         ? caller_name
                                     : component.source_value.function == writer.function.key
                                         ? writer_name
                                         : std::string{"external function"};
        observed_fragments += std::format(
            "destination bytes [{},{}) <- {} V{} source bytes [{},{})",
            component.destination_byte_offset,
            component.destination_byte_offset + component.size_bytes,
            source_function, component.source_value.id,
            component.source_byte_offset, component.source_byte_offset + component.size_bytes);
        if (component.source_store)
            observed_fragments += std::format(" via O{} STORE", component.source_store->id);
    }
    const auto wider_fragments = std::ranges::find_if(wider_output->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::memory_result &&
               alternative.value.memory_reaches_entry;
    });
    ASSERT_NE(wider_fragments, wider_output->alternatives.end());
    const auto wider_unknown = std::ranges::find_if(wider_output->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    });
    ASSERT_NE(wider_unknown, wider_output->alternatives.end());
    const std::string observed_wider_query = std::format(
        "Observed five-byte query: partial (`{}`), with {} known fragments and an explicit Unknown remainder.",
        wider_output->incomplete_reason, wider_fragments->value.memory_components.size());

    // A known writer must not make a residual call target disappear when sparse fragments cross the relay.
    ASSERT_TRUE(service.update_call_targets(relay_call.id, {writer.function.key}, true));
    auto incomplete_target_policy = policy;
    incomplete_target_policy.expected_target_snapshot_version =
        service.get_function_inventory_snapshot().target_snapshot_version;
    const auto incomplete_target_output =
        service.resolve_call_output(caller_call.id, query, incomplete_target_policy);
    ASSERT_TRUE(incomplete_target_output)
        << (incomplete_target_output ? std::string{} : incomplete_target_output.error().message);
    EXPECT_TRUE(incomplete_target_output->has_unresolved_remainder)
        << "The partial writer's known byte map cannot prove that an unlisted target preserves the other bytes.";
    EXPECT_FALSE(incomplete_target_output->incomplete_reason.empty());
    EXPECT_TRUE(std::ranges::any_of(incomplete_target_output->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown &&
               alternative.value.detail == "an unresolved target may modify memory";
    })) << "The incomplete target set must keep an explicit Unknown beside the known fragment-derived route.";
    EXPECT_TRUE(std::ranges::any_of(incomplete_target_output->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::memory_result &&
               !alternative.value.memory_components.empty();
    })) << "Retaining Unknown must not discard the known writer's provenance-bearing byte map.";
    const std::string observed_residual_target =
        "After publishing the writer as known but leaving the target set open, the result retains both its "
        "provenance-bearing fragment map and an explicit Unknown alternative for a target that may modify memory.";

    report::verify_function_report(
        service, "CallsiteNestedStackAddressTranslationComposesPartialByteFragments",
        "The caller seeds four bytes at RSP+0x104, passes its object through a relay that adds 0x10, and the leaf "
        "writes two bytes at RDX-0x0b. The full query must retain caller bytes 0 and 3, overlay writer bytes 1-2, "
        "and expose an extra uncovered byte as unresolved. A follow-up opens the relay's target set and verifies "
        "that the known writer route remains visible beside an unresolved target.",
        {{caller, *caller_graph,
          {{"register:0x20:8", "RSP"}, {"register:0x8:8", "RCX"},
           {"unique:0x820:8", "caller object"}, {"unique:0x838:4", "four-byte post-call read"}},
          R"c(void fragment_stack_caller(void) {
    uint8_t frame[0x200];
    uint8_t *object = &frame[0x100];
    *(uint32_t *)&frame[0x104] = 0x11223344;
    fragment_stack_relay(object);
    uint32_t value = *(uint32_t *)&frame[0x104];
})c"},
         {relay, *relay_graph, {{"register:0x8:8", "RCX"}, {"register:0x10:8", "RDX"}},
          R"c(void fragment_stack_relay(uint8_t *object) {
    fragment_stack_writer(object + 0x10);
})c"},
         {writer, *writer_graph, {{"register:0x10:8", "RDX"}},
          R"c(void fragment_stack_writer(uint8_t *adjusted) {
    *(uint16_t *)(adjusted - 0x0b) = 0xaabb;
})c"}},
        {"The full query composes address-ordered fragments: caller byte 0, writer bytes 1-2, and caller byte 3.",
         "The exact route is RSP+0x104 -> relay RCX+4 -> writer RDX-0x0c; the STORE begins one byte inside it.",
         observed_fragments, observed_wider_query, observed_residual_target,
         "Backward and forward traversals start at the caller object pointer and include the relay and writer calls."},
        false, {}, call_inputs, traversals, true);
}

/// Verifies a query-session no-write contract preserves a value across one exact bodyless direct call.
/// The same graph is queried first without the contract to prove the default remains conservative, then with the
/// contract to show that only memory history becomes complete while the shared Low P-code graph stays unchanged.
TEST(GlobalDfgLowPcodeReports, ExactExternalNoWriteContractPreservesMemoryHistory) {
    telemetry::SpanCaptureScope spans;
    constexpr std::uint64_t entry = 0x91A000U;
    constexpr std::uint64_t external_target = 0x91B000U;
    constexpr std::uint64_t memory_address = 0xA500U;
    const auto loaded_value = storage("unique", 0x20U, 4U);
    const auto return_register = storage("register", 0x00U, 4U);
    const auto input = function_input(
        "external_no_write_memory_caller", "ram", entry,
        {one_operation_instruction("external_no_write_memory_caller", "ram", entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", memory_address, 8U),
                                              storage("const", 0x42U, 4U)}, memory_space("ram"))),
         one_operation_instruction("external_no_write_memory_caller", "ram", entry + 1U,
                                   operation(PcodeOpcode::call, std::nullopt,
                                             {storage("const", external_target, 8U)}),
                                   FlowInfo{FlowKind::call, Address{AddressSpaceId{"ram"}, external_target},
                                            std::nullopt, true, false}),
         one_operation_instruction("external_no_write_memory_caller", "ram", entry + 2U,
                                   operation(PcodeOpcode::load, loaded_value,
                                             {storage("const", 1U), storage("const", memory_address, 8U)},
                                             memory_space("ram"))),
         one_operation_instruction("external_no_write_memory_caller", "ram", entry + 3U,
                                   operation(PcodeOpcode::copy, return_register, {loaded_value})),
         one_operation_instruction("external_no_write_memory_caller", "ram", entry + 4U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {return_register}), return_flow())});

    GlobalDataFlowService service;
    const auto graph_result = service.build_function(input);
    ASSERT_TRUE(graph_result) << graph_result.error().message;
    const auto& graph = *graph_result;
    ASSERT_EQ(graph->call_boundaries.size(), 1U);
    ASSERT_EQ(graph->call_boundaries.front().kind, GlobalDfgCallKind::direct);
    ASSERT_EQ(graph->call_boundaries.front().direct_target, external_target);
    const auto load = std::ranges::find_if(graph->operations, [](const GlobalDfgOperation& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(load, graph->operations.end());
    const GlobalDfgLocation memory{storage("const", memory_address, 4U), true, AddressSpaceId{"ram"}};
    const auto default_result = service.resolve_value_at(
        input.function.key,
        GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before, graph->graph_version}, memory);
    ASSERT_TRUE(default_result) << default_result.error().message;
    EXPECT_TRUE(default_result->has_unresolved_remainder)
        << "A missing external body must stay a possible clobber without a scoped effect fact.";
    EXPECT_TRUE(std::ranges::any_of(default_result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::unknown;
    }));

    const auto inventory = service.get_function_inventory_snapshot();
    auto memory_overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>();
    memory_overlay->session_identity = "external-no-write-memory-contract-v1";
    memory_overlay->source_target_snapshot_version = inventory.target_snapshot_version;
    memory_overlay->epoch = 1U;
    memory_overlay->no_write_call_targets.push_back(Address{AddressSpaceId{"ram"}, external_target});
    GlobalDfgQueryPolicy query_policy;
    query_policy.expected_graph_version = graph->graph_version;
    query_policy.expected_target_snapshot_version = inventory.target_snapshot_version;
    query_policy.memory_region_overlay = memory_overlay;
    const auto contracted_result = service.resolve_value_at(
        input.function.key,
        GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before, graph->graph_version}, memory,
        query_policy);
    ASSERT_TRUE(contracted_result) << contracted_result.error().message;
    EXPECT_FALSE(contracted_result->has_unresolved_remainder) << contracted_result->incomplete_reason;
    ASSERT_EQ(contracted_result->alternatives.size(), 1U);
    EXPECT_EQ(contracted_result->alternatives.front().value.kind, GlobalDfgValueKind::constant);
    EXPECT_EQ(contracted_result->alternatives.front().value.constant_value, 0x42U);
    EXPECT_EQ(contracted_result->alternatives.front().certainty, GlobalDfgProofState::must);
    EXPECT_TRUE(std::ranges::any_of(contracted_result->alternatives.front().provenance,
        [&](const GlobalDfgNodeRef& reference) {
            return reference.function == input.function.key && reference.id == graph->operations.front().id;
        })) << "The preserved result must still point to its actual source STORE.";
    const GlobalDfgSliceOrigin load_origin{input.function.key, load->id, true, graph->graph_version};
    const auto contracted_backward = service.backward_slice(load_origin, query_policy);
    EXPECT_FALSE(contracted_backward.incomplete) << contracted_backward.incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(contracted_backward.edges, [&](const GlobalDfgSliceEdge& edge) {
        return edge.kind == GlobalDfgEdgeKind::memory_content &&
               edge.dependency.function == input.function.key &&
               edge.dependency.id == graph->operations.front().id;
    })) << "The bounded traversal must follow the preserved memory value to its actual STORE.";

    auto malformed_overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>(*memory_overlay);
    malformed_overlay->session_identity += "/malformed";
    malformed_overlay->epoch = 2U;
    malformed_overlay->no_write_call_targets = {Address{AddressSpaceId{}, external_target}};
    auto malformed_policy = query_policy;
    malformed_policy.memory_region_overlay = malformed_overlay;
    const auto malformed_result = service.resolve_value_at(
        input.function.key,
        GlobalDfgProgramPoint{load->id, GlobalDfgPointPosition::before, graph->graph_version}, memory,
        malformed_policy);
    ASSERT_FALSE(malformed_result);
    EXPECT_EQ(malformed_result.error().code, DiagnosticCode::invalid_argument)
        << "An unnamed address-space contract must not silently apply to any direct call.";

    GlobalDataFlowService service_with_body;
    const auto internal_writer = function_input(
        "installed_memory_writer", "ram", external_target,
        {one_operation_instruction("installed_memory_writer", "ram", external_target,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", memory_address, 8U),
                                              storage("const", 0x99U, 4U)}, memory_space("ram"))),
         one_operation_instruction("installed_memory_writer", "ram", external_target + 1U,
                                   operation(PcodeOpcode::return_op, std::nullopt,
                                             {storage("const", 0U, 8U)}), return_flow())});
    ASSERT_TRUE(service_with_body.build_function(internal_writer));
    const auto caller_graph_with_body = service_with_body.build_function(input);
    ASSERT_TRUE(caller_graph_with_body);
    const auto caller_load_with_body = std::ranges::find_if(
        (*caller_graph_with_body)->operations, [](const GlobalDfgOperation& operation) {
            return operation.low_pcode.opcode == PcodeOpcode::load;
        });
    ASSERT_NE(caller_load_with_body, (*caller_graph_with_body)->operations.end());
    const auto body_inventory = service_with_body.get_function_inventory_snapshot();
    auto body_overlay = std::make_shared<GlobalDfgQueryAnalysisMemoryOverlay>();
    body_overlay->session_identity = "installed-body-no-write-contract-negative-v1";
    body_overlay->source_target_snapshot_version = body_inventory.target_snapshot_version;
    body_overlay->epoch = 1U;
    body_overlay->no_write_call_targets.push_back(Address{AddressSpaceId{"ram"}, external_target});
    GlobalDfgQueryPolicy body_policy;
    body_policy.expected_graph_version = (*caller_graph_with_body)->graph_version;
    body_policy.expected_target_snapshot_version = body_inventory.target_snapshot_version;
    body_policy.memory_region_overlay = body_overlay;
    const auto installed_body_result = service_with_body.resolve_value_at(
        input.function.key,
        GlobalDfgProgramPoint{caller_load_with_body->id, GlobalDfgPointPosition::before,
                              (*caller_graph_with_body)->graph_version}, memory, body_policy);
    ASSERT_TRUE(installed_body_result) << installed_body_result.error().message;
    EXPECT_FALSE(installed_body_result->has_unresolved_remainder) << installed_body_result->incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(installed_body_result->alternatives, [](const auto& alternative) {
        return alternative.value.kind == GlobalDfgValueKind::constant &&
               alternative.value.constant_value == 0x99U;
    })) << "An installed callee body remains authoritative over an external no-write target fact.";

    const auto graph_after_query = service.get_local_graph(input.function.key);
    ASSERT_TRUE(graph_after_query);
    EXPECT_EQ(graph_after_query->get(), graph.get())
        << "The effect fact belongs to the query session and must not replace the installed graph.";

    EXPECT_TRUE(std::ranges::any_of(spans.spans(), [](const telemetry::CapturedSpanRecord& span) {
        return span.name == "global_dfg.query.resolve_value_at" && span.outcome == "ok" &&
               std::ranges::any_of(span.attributes, [](const telemetry::Field& field) {
                   return field.key == "recode.global_dfg.query.no_write_call_target_count" &&
                          std::holds_alternative<std::int64_t>(field.value) &&
                          std::get<std::int64_t>(field.value) == 1;
               });
    })) << "The memory query span must disclose the bounded session effect-contract count.";

    report::verify_function_report(
        service, "ExactExternalNoWriteContractPreservesMemoryHistory",
        "A caller stores 0x42 to one absolute memory range, calls an unavailable exact direct target, and reloads the range. The default query keeps an unknown call-effect remainder; a pinned query-session contract proves that this target cannot write memory, so the earlier STORE remains the complete MUST value. The contract does not resolve the callee's return, register, exception, or lifetime effects and does not mutate the shared graph.",
        {{input, graph, {{"unique:0x20:4", "loaded value"}, {"register:0x0:4", "return value"}},
          "uint32_t external_no_write_memory_caller(void) {\n"
          "    *(uint32_t *)0xa500 = 0x42;\n"
          "    exact_external_no_write();\n"
          "    return *(uint32_t *)0xa500;\n"
          "}"}},
        {"Without a query-scoped contract, the absent direct callee keeps an explicit Unknown memory effect.",
         "The exact target contract preserves the prior STORE as one complete MUST value with STORE provenance.",
         "An unnamed target address space is rejected, and an installed body remains authoritative over a no-write target fact.",
         "The query-session memory effect does not alter the installed Low P-code graph or default target registry."},
        false, {}, {}, {}, true, {}, {}, query_policy);
}

/// Verifies volatile and atomic LOAD operations remain explicit backward-slice barriers without prior unknown calls.
/// The fixtures place a known STORE before each marked LOAD so completeness depends on the access qualifier itself.
TEST(GlobalDfgLowPcodeReports, VolatileAndAtomicLoadsRemainMemoryTraversalBarriers) {
    constexpr std::uint64_t volatile_entry = 0x91C000U;
    constexpr std::uint64_t atomic_entry = 0x91D000U;
    constexpr std::uint64_t volatile_memory = 0xA600U;
    constexpr std::uint64_t atomic_memory = 0xA700U;
    const auto volatile_value = storage("unique", 0x20U, 4U);
    const auto volatile_return = storage("register", 0x00U, 4U);
    const auto atomic_value = storage("unique", 0x30U, 4U);
    const auto atomic_return = storage("register", 0x00U, 4U);
    const auto volatile_input = function_input(
        "volatile_load_barrier", "ram", volatile_entry,
        {one_operation_instruction("volatile_load_barrier", "ram", volatile_entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", volatile_memory, 8U),
                                              storage("const", 0x42U, 4U)}, memory_space("ram"))),
         one_operation_instruction("volatile_load_barrier", "ram", volatile_entry + 1U,
                                   operation(PcodeOpcode::load, volatile_value,
                                             {storage("const", 1U), storage("const", volatile_memory, 8U)},
                                             memory_space("ram"), true)),
         one_operation_instruction("volatile_load_barrier", "ram", volatile_entry + 2U,
                                   operation(PcodeOpcode::copy, volatile_return, {volatile_value})),
         one_operation_instruction("volatile_load_barrier", "ram", volatile_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {volatile_return}),
                                   return_flow())});
    const auto atomic_input = function_input(
        "atomic_load_barrier", "ram", atomic_entry,
        {one_operation_instruction("atomic_load_barrier", "ram", atomic_entry,
                                   operation(PcodeOpcode::store, std::nullopt,
                                             {storage("const", 1U), storage("const", atomic_memory, 8U),
                                              storage("const", 0x24U, 4U)}, memory_space("ram"))),
         one_operation_instruction("atomic_load_barrier", "ram", atomic_entry + 1U,
                                   operation(PcodeOpcode::load, atomic_value,
                                             {storage("const", 1U), storage("const", atomic_memory, 8U)},
                                             memory_space("ram"), false, true)),
         one_operation_instruction("atomic_load_barrier", "ram", atomic_entry + 2U,
                                   operation(PcodeOpcode::copy, atomic_return, {atomic_value})),
         one_operation_instruction("atomic_load_barrier", "ram", atomic_entry + 3U,
                                   operation(PcodeOpcode::return_op, std::nullopt, {atomic_return}),
                                   return_flow())});

    GlobalDataFlowService service;
    const auto volatile_graph = service.build_function(volatile_input);
    ASSERT_TRUE(volatile_graph) << volatile_graph.error().message;
    const auto atomic_graph = service.build_function(atomic_input);
    ASSERT_TRUE(atomic_graph) << atomic_graph.error().message;
    const auto volatile_load = std::ranges::find_if((*volatile_graph)->operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::load;
    });
    const auto atomic_load = std::ranges::find_if((*atomic_graph)->operations, [](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::load;
    });
    ASSERT_NE(volatile_load, (*volatile_graph)->operations.end());
    ASSERT_NE(atomic_load, (*atomic_graph)->operations.end());
    EXPECT_TRUE(volatile_load->low_pcode.volatile_access);
    EXPECT_TRUE(atomic_load->low_pcode.atomic_access);
    // Slice origins use interned SSA identities, so find the operation-output values rather than passing storage keys.
    const auto find_output_value = [](const auto& graph, const StorageLocation& output_storage) {
        return std::ranges::find_if(graph->values, [&](const GlobalDfgValue& value) {
            return value.kind == GlobalDfgValueKind::operation_output && value.storage == output_storage;
        });
    };
    const auto volatile_data = find_output_value(*volatile_graph, volatile_value);
    const auto atomic_data = find_output_value(*atomic_graph, atomic_value);
    ASSERT_NE(volatile_data, (*volatile_graph)->values.end());
    ASSERT_NE(atomic_data, (*atomic_graph)->values.end());
    const auto volatile_slice = service.backward_slice(
        GlobalDfgSliceOrigin{volatile_input.function.key, volatile_data->id, false, (*volatile_graph)->graph_version});
    const auto atomic_slice = service.backward_slice(
        GlobalDfgSliceOrigin{atomic_input.function.key, atomic_data->id, false, (*atomic_graph)->graph_version});
    EXPECT_TRUE(volatile_slice.incomplete);
    EXPECT_EQ(volatile_slice.incomplete_reason, "volatile_memory_access");
    EXPECT_TRUE(atomic_slice.incomplete);
    EXPECT_EQ(atomic_slice.incomplete_reason, "atomic_memory_access");

    // The report displays both known-store/load chains and marks each conservative traversal boundary.
    report::verify_function_report(
        service, "VolatileAndAtomicLoadsRemainMemoryTraversalBarriers",
        "Two functions each store a known constant before loading the same range. One LOAD is volatile and the other "
        "is atomic; backward value traversal must preserve each access as an explicit uncertainty barrier even though "
        "the graph contains no earlier unknown call.",
        {{volatile_input, *volatile_graph,
          {{"unique:0x20:4", "volatile read value"}, {"register:0x0:4", "volatile return value"}},
          "uint32_t volatile_load_barrier(void) {\n"
          "    *(uint32_t *)0xa600 = 0x42;\n"
          "    return *(volatile uint32_t *)0xa600;\n"
          "}"},
         {atomic_input, *atomic_graph,
          {{"unique:0x30:4", "atomic read value"}, {"register:0x0:4", "atomic return value"}},
          "uint32_t atomic_load_barrier(void) {\n"
          "    *(uint32_t *)0xa700 = 0x24;\n"
          "    return atomic_load((uint32_t *)0xa700);\n"
          "}"}},
        {"A volatile LOAD reports the volatile_memory_access frontier even when a known STORE precedes it.",
         "An atomic LOAD independently reports atomic_memory_access for the same reason.",
         "The service keeps both operations and their stored values in the canonical graphs; the traversal result "
         "does not claim that an externally observable or concurrent read is an exact snapshot."},
        false, {}, {},
        {GlobalDfgSliceOrigin{volatile_input.function.key, volatile_data->id, false, (*volatile_graph)->graph_version},
         GlobalDfgSliceOrigin{atomic_input.function.key, atomic_data->id, false, (*atomic_graph)->graph_version}},
        true);
}

} // namespace recode::services::global_dfg::tests
