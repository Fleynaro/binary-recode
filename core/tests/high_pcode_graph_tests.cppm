// Module purpose: This test module verifies native graph payload identity, round-trip behavior, exact SSA references,
// High CFG predecessor routing, raw ABI evidence, ABI-to-High candidate preservation, bounded caller/callee endpoint
// matching, and paging. Its independent
// graph oracle and mutation matrix protect the complete persisted bundle contract, while small constructed payloads
// stay separate from native export tests in the decompiler suite.
module;

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

export module recode.core.tests.high_pcode_graph;

import std;
import recode.core;

namespace recode::core::tests {
namespace {

/// Builds a three-block High CFG with two distinct predecessor slots entering one merge block.
/// @return Deterministic native topology with parallel slot numbering required by the phi fixture.
HighControlFlowGraphPayload make_merge_cfg() {
    return HighControlFlowGraphPayload{std::string(64U, 'a'),
                                       {{0U, "ram", 0x1000U}, {1U, "ram", 0x1010U}, {2U, "ram", 0x1020U}},
                                       {{0U, 2U, 0U, 0U, false, false, false, false, false, false},
                                        {1U, 2U, 0U, 1U, false, false, false, false, false, false}}};
}

/// Builds a diamond-shaped High CFG whose two outgoing edges retain one condition and opposite native truth slots.
/// @return Deterministic conditional topology with captured CBRANCH flags and value ID seven.
HighControlFlowGraphPayload make_condition_cfg() {
    using ConditionState = DecompilationHighControlFlowConditionState;
    return HighControlFlowGraphPayload{std::string(64U, 'b'),
                                       {{0U, "ram", 0x1000U}, {1U, "ram", 0x1010U}, {2U, "ram", 0x1020U}},
                                       {{.source_block = 0U,
                                         .target_block = 1U,
                                         .outgoing_ordinal = 0U,
                                         .incoming_ordinal = 0U,
                                         .back_edge = false,
                                         .loop_edge = false,
                                         .irreducible = false,
                                         .goto_edge = false,
                                         .loop_exit = false,
                                         .default_switch = false,
                                         .condition_state = ConditionState::cbranch,
                                         .branch_condition_value = 7U,
                                         .native_true_edge = false,
                                         .condition_boolean_flip = true,
                                         .fallthrough_when_true = false},
                                        {.source_block = 0U,
                                         .target_block = 2U,
                                         .outgoing_ordinal = 1U,
                                         .incoming_ordinal = 0U,
                                         .back_edge = false,
                                         .loop_edge = false,
                                         .irreducible = false,
                                         .goto_edge = false,
                                         .loop_exit = false,
                                         .default_switch = false,
                                         .condition_state = ConditionState::cbranch,
                                         .branch_condition_value = 7U,
                                         .native_true_edge = true,
                                         .condition_boolean_flip = true,
                                         .fallthrough_when_true = false}}};
}

/// Builds a minimal DFG whose CBRANCH input-one Varnode is the condition referenced by make_condition_cfg.
/// @param cfg Conditional High CFG whose exact content digest this DFG consumes.
/// @return Valid SSA payload with the native branch operand and source block captured.
FunctionDataFlowGraphPayload make_condition_dfg(const HighControlFlowGraphPayload& cfg) {
    const auto encoded_cfg = encode_high_control_flow_graph_payload(cfg);
    if (!encoded_cfg)
        throw std::logic_error(encoded_cfg.error().message);
    const auto digest = graph_payload_sha256(*encoded_cfg);
    if (!digest)
        throw std::logic_error(digest.error().message);
    FunctionDataFlowGraphPayload result;
    result.export_fingerprint = cfg.export_fingerprint;
    result.high_cfg_digest = *digest;
    result.values = {{0U, "const", 0x1010U, 4U, std::nullopt, {}}, {7U, "register", 0x8U, 1U, std::nullopt, {}}};
    result.operations = {{42U, "CBRANCH", 0U, "ram", 0x1000U, std::nullopt, {0U, 7U}, 0U, {}, {}}};
    result.instruction_provenance = {{"ram", 0x1000U, 1U, {42U}, {}}};
    return result;
}

/// Builds a compact SSA graph with a repeated use and a real two-route phi mapping.
/// @param cfg High CFG whose exact content digest is captured by the DFG payload.
/// @return Valid DFG where repeated ADD operands retain ordinals zero and one.
FunctionDataFlowGraphPayload make_merge_dfg(const HighControlFlowGraphPayload& cfg) {
    const auto encoded_cfg = encode_high_control_flow_graph_payload(cfg);
    if (!encoded_cfg)
        throw std::logic_error(encoded_cfg.error().message);
    const auto digest = graph_payload_sha256(*encoded_cfg);
    if (!digest)
        throw std::logic_error(digest.error().message);
    return FunctionDataFlowGraphPayload{
        cfg.export_fingerprint,
        *digest,
        {},
        {},
        {{0U, "const", 7U, 8U, std::nullopt, {}},
         {1U, "const", 9U, 8U, std::nullopt, {}},
         {2U, "unique", 0x20U, 8U, 40U, {}},
         {3U, "unique", 0x28U, 8U, 41U, {}},
         {4U, "register", 8U, 8U, std::nullopt, {}}},
        {{40U, "INT_ADD", 19U, "ram", 0x1000U, 2U, {0U, 0U}, 0U, {}, {101U}},
         {41U, "MULTIEQUAL", 68U, "ram", 0x1020U, 3U, {2U, 4U}, 2U, {{0U, 0U, 0U, 0U}, {1U, 1U, 0U, 1U}}, {102U}}},
        {{"ram", 0x1000U, 1U, {40U}, {101U}}, {"ram", 0x1020U, 1U, {41U}, {102U}}}};
}

/// Builds a canonical body candidate with one exact instruction-byte evidence record.
/// @return Function-body record used to check graph ownership and deterministic IDs.
HypothesisRecord make_body_record() {
    const Address entry{AddressSpaceId{"ram"}, 0x1000U};
    const FunctionBodyHypothesisPayload body{entry, {{0x1000U, 0x1021U}}, {0x1000U}, {{0x1000U, {0x90U}}}};
    const auto encoded = encode_function_body_hypothesis_payload(body);
    if (!encoded)
        throw std::logic_error(encoded.error().message);
    return HypothesisRecord::create(HypothesisIdentity{"FunctionBodyHypothesis.v1",
                                                       function_body_subject("fixture-resource", entry),
                                                       *encoded,
                                                       ScopeRef{"resource:fixture-resource"},
                                                       {}});
}

/// Builds a valid one-range candidate fixture whose instruction starts are consecutive byte addresses.
/// @param entry First instruction address and function entry.
/// @param count Number of exact body instruction-byte records to create.
/// @return Candidate payload suitable for isolated raw-register data-flow tests.
FunctionBodyHypothesisPayload make_abi_candidate_body(std::uint64_t entry, std::size_t count) {
    FunctionBodyHypothesisPayload body;
    body.entry = Address{AddressSpaceId{"ram"}, entry};
    body.body_ranges.push_back(FunctionBodyAddressRange{entry, entry + count});
    for (std::size_t index = 0; index < count; ++index) {
        const auto address = entry + index;
        body.instruction_starts.push_back(address);
        body.instruction_evidence.push_back(FunctionInstructionEvidence{address, {0x90U}});
    }
    return body;
}

/// Builds exact one-byte instruction snapshots at the consecutive addresses named by an ABI test body.
/// @param body Candidate payload whose entries supply instruction identities and ordering.
/// @return Provider-ready instruction snapshots with empty Low P-Code sequences.
std::vector<Instruction> make_abi_candidate_instructions(const FunctionBodyHypothesisPayload& body) {
    std::vector<Instruction> instructions;
    instructions.reserve(body.instruction_starts.size());
    for (const auto address : body.instruction_starts) {
        Instruction instruction;
        instruction.key = InstructionKey{EntityId{"abi-test-instruction"}, Address{body.entry.space, address}};
        instruction.length = 1U;
        instruction.pcode.instruction = instruction.key.address;
        instructions.push_back(std::move(instruction));
    }
    return instructions;
}

/// Describes an architecture register space without encoding any processor-specific name convention.
/// @param name Exact address-space identity supplied by the architecture contract.
/// @param addressable_unit_size Number of bytes represented by one offset unit.
/// @param kind Architecture-declared space kind used by the evidence extractor.
/// @return Fully typed address-space descriptor for a portable test architecture.
AddressSpaceDescriptor make_abi_test_space(std::string name, std::uint32_t addressable_unit_size,
                                           AddressSpaceKind kind) {
    return AddressSpaceDescriptor{
        AddressSpaceId{std::move(name)}, kind, 64U, addressable_unit_size, 8U, false, false, false};
}

/// Builds a native graph where one ABI register slot overlaps three same-instruction High values and two call uses.
/// @return Owned CFG/DFG records with ambiguous entry candidates and a call whose operand zero is its target.
Result<FunctionGraphHypothesisRecords> make_abi_high_value_candidate_graph() {
    const auto body = make_body_record();
    const auto cfg = make_merge_cfg();
    Decompilation decompilation;
    decompilation.function = FunctionKey{EntityId{"abi-high-value-fixture"}, Address{AddressSpaceId{"ram"}, 0x1000U}};
    decompilation.body_hypothesis = body.id;
    decompilation.status = DecompilationStatus::complete;
    decompilation.high_control_flow_blocks = cfg.blocks;
    decompilation.high_control_flow_edges = cfg.edges;
    decompilation.varnode_provenance = {{0U, "register", 8U, 8U, std::nullopt, "indirectTarget", {}},
                                        {1U, "register", 8U, 4U, std::nullopt, "lowHalf", {}},
                                        {2U, "register", 12U, 4U, std::nullopt, "highHalf", {}},
                                        {3U, "unique", 0x80U, 8U, 40U, "sum", {}}};
    decompilation.pcode_provenance = {
        {40U, "INT_ADD", 19U, "ram", 0x1000U, 3U, {1U, 2U}, {}, std::nullopt, {}},
        {41U, "CALL", 7U, "ram", 0x1000U, std::nullopt, {0U, 1U, 2U}, {}, std::nullopt, {}}};
    decompilation.instruction_provenance = {{"ram", 0x1000U, 1U, {40U, 41U}, {}}};

    Instruction raw_instruction;
    raw_instruction.key =
        InstructionKey{EntityId{"abi-high-value-instruction"}, Address{AddressSpaceId{"ram"}, 0x1000U}};
    raw_instruction.length = 1U;
    raw_instruction.pcode.instruction = raw_instruction.key.address;
    raw_instruction.pcode.operations = {
        PcodeOp{PcodeOpcode::copy,
                StorageLocation{"unique", 0x80U, 8U},
                {StorageLocation{"register", 8U, 8U}},
                std::nullopt,
                0U,
                std::nullopt},
        PcodeOp{
            PcodeOpcode::call, std::nullopt, {StorageLocation{"const", 0x2000U, 8U}}, std::nullopt, 1U, std::nullopt}};
    decompilation.raw_instructions.push_back(std::move(raw_instruction));

    const std::array register_spaces{make_abi_test_space("register", 1U, AddressSpaceKind::reg)};
    AbiCallingConventionProfile profile;
    profile.id = "candidate-fixture.v1";
    profile.compiler_spec_id = "candidate-fixture";
    profile.argument_register_slots.push_back(
        AbiRegisterSlot{0U, AbiValueClass::integer_or_pointer, StorageLocation{"register", 8U, 8U}});
    profile.stack_argument_alignment = 8U;
    const std::array profiles{profile};
    return create_function_graph_hypothesis_records(body, decompilation, "abi-high-value-fixture-v1", register_spaces,
                                                    profiles);
}

/// Builds a minimal native-like graph where an entry pointer is copied to a preserved register across a call.
/// @param include_raw_copy Whether Low P-Code contains the exact entry-register to saved-register COPY.
/// @param declare_saved_register_preserved Whether the captured calling-convention profile preserves that register.
/// @param overwrite_saved_register Whether raw P-Code writes the saved register after the call and before the access.
/// @param indirect_call Whether the call operation uses the CALLIND opcode instead of direct CALL.
/// @return Exact body and graph records used to exercise fail-closed entry-field recovery.
Result<std::tuple<HypothesisRecord, FunctionBodyHypothesisPayload, FunctionGraphHypothesisRecords>>
make_entry_pointer_across_call_fixture(bool include_raw_copy, bool declare_saved_register_preserved,
                                       bool overwrite_saved_register, bool indirect_call) {
    constexpr std::uint64_t entry_address = 0x1000U;
    constexpr std::uint64_t indirect_call_address = entry_address + 1U;
    const Address entry{AddressSpaceId{"ram"}, entry_address};
    FunctionBodyHypothesisPayload body;
    body.entry = entry;
    body.body_ranges.push_back(FunctionBodyAddressRange{entry_address, entry_address + 4U});
    for (std::uint64_t offset = entry_address; offset < entry_address + 4U; ++offset) {
        body.instruction_starts.push_back(offset);
        body.instruction_evidence.push_back(FunctionInstructionEvidence{offset, {0x90U}});
    }
    const auto encoded_body = encode_function_body_hypothesis_payload(body);
    if (!encoded_body)
        return std::unexpected(encoded_body.error());
    auto body_record = HypothesisRecord::create(HypothesisIdentity{"FunctionBodyHypothesis.v1",
                                                                   function_body_subject("entry-field-fixture", entry),
                                                                   *encoded_body,
                                                                   ScopeRef{"resource:entry-field-fixture"},
                                                                   {}});

    Decompilation decompilation;
    decompilation.function = FunctionKey{EntityId{"entry-field-fixture"}, entry};
    decompilation.body_hypothesis = body_record.id;
    decompilation.status = DecompilationStatus::complete;
    decompilation.high_control_flow_blocks.push_back(DecompilationHighControlFlowBlock{0U, "ram", entry_address});
    const auto call_opcode = indirect_call ? PcodeOpcode::call_ind : PcodeOpcode::call;
    const auto call_opcode_name = indirect_call ? "CALLIND" : "CALL";
    // High INDIRECT uses this iop value as a stable graph-local reference to the preceding CALL operation.
    decompilation.varnode_provenance = {
        {0U, "const", 0x3000U, 8U, std::nullopt, {}, {}},
        {1U, "register", 8U, 8U, std::nullopt, "param_1", {}},
        {2U, "iop", indirect_call_address, 8U, std::nullopt, {}, {}, 10U},
        {3U, "register", 24U, 8U, 11U, "param_1", {}},
        {4U, "const", 0x10U, 8U, std::nullopt, {}, {}},
        {5U, "unique", 0x80U, 8U, 12U, "effective_address", {}},
        {6U, "const", 1U, 4U, std::nullopt, {}, {}},
        {7U, "unique", 0x88U, 4U, 13U, "loaded_field", {}},
    };
    decompilation.pcode_provenance = {
        {10U,
         call_opcode_name,
         std::to_underlying(call_opcode),
         "ram",
         indirect_call_address,
         std::nullopt,
         {0U},
         {},
         0U,
         {},
         std::nullopt},
        {11U,
         "INDIRECT",
         std::to_underlying(PcodeOpcode::indirect),
         "ram",
         indirect_call_address,
         3U,
         {1U, 2U},
         {},
         0U,
         {},
         std::nullopt},
        {12U,
         "INT_ADD",
         std::to_underlying(PcodeOpcode::int_add),
         "ram",
         entry_address + 2U,
         5U,
         {3U, 4U},
         {},
         0U,
         {},
         std::nullopt},
        {13U,
         "LOAD",
         std::to_underlying(PcodeOpcode::load),
         "ram",
         entry_address + 3U,
         7U,
         {6U, 5U},
         {},
         0U,
         {},
         "ram"},
    };
    decompilation.instruction_provenance = {
        {"ram", indirect_call_address, 1U, {10U, 11U}, {}},
        {"ram", entry_address + 2U, 1U, {12U}, {}},
        {"ram", entry_address + 3U, 1U, {13U}, {}},
    };

    /// Creates one byte-addressed fixture instruction while preserving its raw P-Code order.
    /// @param offset Machine instruction address inside the candidate body.
    /// @param operations Original Low-P-Code operations supplied by this instruction.
    /// @return Instruction snapshot consumed by the same production graph builder as native exports.
    const auto make_instruction = [](std::uint64_t offset, std::vector<PcodeOp> operations) {
        Instruction instruction;
        instruction.key =
            InstructionKey{EntityId{"entry-field-fixture-instruction"}, Address{AddressSpaceId{"ram"}, offset}};
        instruction.length = 1U;
        instruction.pcode.instruction = instruction.key.address;
        instruction.pcode.operations = std::move(operations);
        return instruction;
    };
    std::vector<PcodeOp> save_operations;
    if (include_raw_copy)
        save_operations.push_back(
            PcodeOp{PcodeOpcode::copy, StorageLocation{"register", 24U, 8U}, {StorageLocation{"register", 8U, 8U}}});
    decompilation.raw_instructions.push_back(make_instruction(entry_address, std::move(save_operations)));
    std::vector<PcodeOp> call_operations{PcodeOp{call_opcode, std::nullopt, {StorageLocation{"const", 0x3000U, 8U}}}};
    if (overwrite_saved_register)
        call_operations.push_back(
            PcodeOp{PcodeOpcode::copy, StorageLocation{"register", 24U, 8U}, {StorageLocation{"const", 0U, 8U}}});
    decompilation.raw_instructions.push_back(make_instruction(indirect_call_address, std::move(call_operations)));
    decompilation.raw_instructions.push_back(make_instruction(
        entry_address + 2U, {PcodeOp{PcodeOpcode::int_add,
                                     StorageLocation{"unique", 0x80U, 8U},
                                     {StorageLocation{"register", 24U, 8U}, StorageLocation{"const", 0x10U, 8U}}}}));
    decompilation.raw_instructions.push_back(make_instruction(
        entry_address + 3U, {PcodeOp{PcodeOpcode::load,
                                     StorageLocation{"unique", 0x88U, 4U},
                                     {StorageLocation{"const", 1U, 4U}, StorageLocation{"unique", 0x80U, 8U}},
                                     AddressSpaceId{"ram"}},
                             // Duplicate reads model providers that restate one load while lowering processor flags.
                             PcodeOp{PcodeOpcode::load,
                                     StorageLocation{"unique", 0x88U, 4U},
                                     {StorageLocation{"const", 1U, 4U}, StorageLocation{"unique", 0x80U, 8U}},
                                     AddressSpaceId{"ram"}}}));

    const std::array register_spaces{make_abi_test_space("register", 1U, AddressSpaceKind::reg)};
    AbiCallingConventionProfile profile;
    profile.id = "entry-field-fixture.v1";
    profile.compiler_spec_id = "entry-field-fixture";
    profile.argument_register_slots.push_back(
        AbiRegisterSlot{0U, AbiValueClass::integer_or_pointer, StorageLocation{"register", 8U, 8U}});
    if (declare_saved_register_preserved)
        profile.callee_preserved_registers.push_back(StorageLocation{"register", 24U, 8U});
    profile.stack_argument_alignment = 8U;
    const std::array profiles{profile};
    auto graph_records = create_function_graph_hypothesis_records(body_record, decompilation, "entry-field-producer-v1",
                                                                  register_spaces, profiles);
    if (!graph_records)
        return std::unexpected(graph_records.error());
    return std::tuple{std::move(body_record), std::move(body), std::move(*graph_records)};
}

/// Derives entry-field candidates from a reusable raw/High graph fixture using the production inference contract.
/// @param fixture Body owner, decoded body payload, and immutable graph records produced from one fixture run.
/// @return Field candidates justified by the exact graph pair, or the production validation diagnostic.
Result<AbiCallEndpointStructFieldInference> derive_entry_pointer_fixture_fields(
    const std::tuple<HypothesisRecord, FunctionBodyHypothesisPayload, FunctionGraphHypothesisRecords>& fixture) {
    const auto& [body_record, body, graph_records] = fixture;
    const auto cfg = decode_high_control_flow_graph_payload(graph_records.high_cfg.identity.payload_key);
    const auto dfg = decode_function_data_flow_graph_payload(graph_records.data_flow.identity.payload_key);
    if (!cfg)
        return std::unexpected(cfg.error());
    if (!dfg)
        return std::unexpected(dfg.error());
    return derive_function_entry_struct_fields(body_record.id, body, graph_records.data_flow.id, *cfg, *dfg,
                                               body_record.identity.scope, 100U);
}

/// Builds a retained graph where the first raw entry-slot observation precedes a scaled High P-Code field write.
/// @return Exact body and graph records for testing constant PTRADD normalization through field inference.
Result<std::tuple<HypothesisRecord, FunctionBodyHypothesisPayload, FunctionGraphHypothesisRecords>>
make_later_direct_entry_field_fixture() {
    constexpr std::uint64_t entry_address = 0x2000U;
    auto body = make_abi_candidate_body(entry_address, 3U);
    const auto encoded_body = encode_function_body_hypothesis_payload(body);
    if (!encoded_body)
        return std::unexpected(encoded_body.error());
    auto body_record = HypothesisRecord::create(HypothesisIdentity{
        "FunctionBodyHypothesis.v1", function_body_subject("later-entry-field-fixture", body.entry), *encoded_body,
        ScopeRef{"resource:later-entry-field-fixture"}, {}});

    Decompilation decompilation;
    decompilation.function = FunctionKey{EntityId{"later-entry-field-fixture"}, body.entry};
    decompilation.body_hypothesis = body_record.id;
    decompilation.status = DecompilationStatus::complete;
    decompilation.high_control_flow_blocks.push_back(
        DecompilationHighControlFlowBlock{0U, "ram", entry_address});
    decompilation.varnode_provenance = {
        {0U, "register", 8U, 8U, std::nullopt, "param_1", {}},
        {1U, "const", 2U, 8U, std::nullopt, {}, {}},
        {2U, "const", 8U, 8U, std::nullopt, {}, {}},
        {3U, "unique", 0x80U, 8U, 10U, "field_address", {}},
        {4U, "const", 1U, 4U, std::nullopt, {}, {}},
        {5U, "const", 0x12345678U, 8U, std::nullopt, {}, {}},
    };
    decompilation.pcode_provenance = {
        {10U, "PTRADD", std::to_underlying(PcodeOpcode::ptradd), "ram", entry_address + 1U, 3U, {0U, 1U, 2U},
         {}, 0U, {}, std::nullopt},
        {11U, "STORE", std::to_underlying(PcodeOpcode::store), "ram", entry_address + 2U, std::nullopt, {4U, 3U, 5U},
         {}, 0U, {}, "ram"},
    };
    decompilation.instruction_provenance = {
        {"ram", entry_address + 1U, 1U, {10U}, {}},
        {"ram", entry_address + 2U, 1U, {11U}, {}},
    };

    /// Creates one exact raw instruction while keeping its Low-Pcode sequence at the supplied body address.
    /// @param offset Instruction address within the retained function body.
    /// @param operations Ordered Low-Pcode operations emitted by that instruction.
    /// @return Instruction snapshot consumed by the production High graph publisher.
    const auto make_instruction = [](std::uint64_t offset, std::vector<PcodeOp> operations) {
        Instruction instruction;
        instruction.key =
            InstructionKey{EntityId{"later-entry-field-instruction"}, Address{AddressSpaceId{"ram"}, offset}};
        instruction.length = 1U;
        instruction.pcode.instruction = instruction.key.address;
        instruction.pcode.operations = std::move(operations);
        return instruction;
    };
    decompilation.raw_instructions.push_back(make_instruction(
        entry_address,
        {PcodeOp{PcodeOpcode::copy, StorageLocation{"unique", 0x40U, 8U},
                 {StorageLocation{"register", 8U, 8U}}}}));
    decompilation.raw_instructions.push_back(make_instruction(
        entry_address + 1U,
        {PcodeOp{PcodeOpcode::ptradd, StorageLocation{"unique", 0x80U, 8U},
                 {StorageLocation{"register", 8U, 8U}, StorageLocation{"const", 2U, 8U},
                  StorageLocation{"const", 8U, 8U}}}}));
    decompilation.raw_instructions.push_back(make_instruction(
        entry_address + 2U,
        {PcodeOp{PcodeOpcode::store, std::nullopt,
                 {StorageLocation{"const", 1U, 4U}, StorageLocation{"unique", 0x80U, 8U},
                  StorageLocation{"const", 0x12345678U, 8U}},
                 AddressSpaceId{"ram"}}}));

    const std::array register_spaces{make_abi_test_space("register", 1U, AddressSpaceKind::reg)};
    AbiCallingConventionProfile profile;
    profile.id = "later-entry-field-fixture.v1";
    profile.compiler_spec_id = "later-entry-field-fixture";
    profile.argument_register_slots.push_back(
        AbiRegisterSlot{0U, AbiValueClass::integer_or_pointer, StorageLocation{"register", 8U, 8U}});
    profile.stack_argument_alignment = 8U;
    const std::array profiles{profile};
    auto graph_records = create_function_graph_hypothesis_records(body_record, decompilation,
                                                                   "later-entry-field-producer-v1", register_spaces,
                                                                   profiles);
    if (!graph_records)
        return std::unexpected(graph_records.error());
    return std::tuple{std::move(body_record), std::move(body), std::move(*graph_records)};
}

/// Builds a native-like pointer diamond whose two exact CBRANCH predecessors feed one real MULTIEQUAL base.
/// @param omit_first_branch_polarity Test-only request to build a matching graph pair with one incomplete CBRANCH edge.
/// @return Paired body/CFG/DFG records with two entry ABI pointer origins and one guarded fixed-field access.
Result<std::tuple<HypothesisRecord, FunctionBodyHypothesisPayload, FunctionGraphHypothesisRecords>>
make_phi_origin_entry_field_fixture(bool omit_first_branch_polarity = false) {
    constexpr std::uint64_t entry_address = 0x4000U;
    const Address entry{AddressSpaceId{"ram"}, entry_address};
    FunctionBodyHypothesisPayload body;
    body.entry = entry;
    body.body_ranges.push_back(FunctionBodyAddressRange{entry_address, entry_address + 0x32U});
    for (const auto address : {entry_address, entry_address + 0x10U, entry_address + 0x20U,
                               entry_address + 0x30U, entry_address + 0x31U}) {
        body.instruction_starts.push_back(address);
        body.instruction_evidence.push_back(FunctionInstructionEvidence{address, {0x90U}});
    }
    const auto encoded_body = encode_function_body_hypothesis_payload(body);
    if (!encoded_body)
        return std::unexpected(encoded_body.error());
    auto body_record = HypothesisRecord::create(HypothesisIdentity{
        "FunctionBodyHypothesis.v1", function_body_subject("phi-origin-field-fixture", entry), *encoded_body,
        ScopeRef{"resource:phi-origin-field-fixture"}, {}});

    Decompilation decompilation;
    decompilation.function = FunctionKey{EntityId{"phi-origin-field-fixture"}, entry};
    decompilation.body_hypothesis = body_record.id;
    decompilation.status = DecompilationStatus::complete;
    decompilation.high_control_flow_blocks = {{0U, "ram", entry_address},
                                               {1U, "ram", entry_address + 0x10U},
                                               {2U, "ram", entry_address + 0x20U},
                                               {3U, "ram", entry_address + 0x30U}};
    DecompilationHighControlFlowEdge true_edge{0U, 2U, 0U, 0U, false, false, false, false, false, false};
    true_edge.condition_state = DecompilationHighControlFlowConditionState::cbranch;
    true_edge.branch_condition_value = 3U;
    true_edge.native_true_edge = true;
    true_edge.condition_boolean_flip = false;
    true_edge.fallthrough_when_true = false;
    auto false_edge = true_edge;
    false_edge.target_block = 1U;
    false_edge.outgoing_ordinal = 1U;
    false_edge.native_true_edge = false;
    DecompilationHighControlFlowEdge left_to_merge{1U, 3U, 0U, 0U, false, false, false, false, false, false};
    left_to_merge.condition_state = DecompilationHighControlFlowConditionState::no_condition;
    DecompilationHighControlFlowEdge right_to_merge{2U, 3U, 0U, 1U, false, false, false, false, false, false};
    right_to_merge.condition_state = DecompilationHighControlFlowConditionState::no_condition;
    decompilation.high_control_flow_edges = {true_edge, false_edge, left_to_merge, right_to_merge};
    // The negative fixture must be re-exported as a matching pair so only branch precision, not graph identity, differs.
    if (omit_first_branch_polarity)
        decompilation.high_control_flow_edges.front().native_true_edge.reset();

    decompilation.varnode_provenance = {{0U, "register", 8U, 8U, std::nullopt, "left_pointer", {}},
                                        {1U, "register", 16U, 8U, std::nullopt, "right_pointer", {}},
                                        {2U, "register", 24U, 8U, std::nullopt, "selector", {}},
                                        {3U, "unique", 0x10U, 1U, 10U, "branch_predicate", {}},
                                        {4U, "const", entry_address + 0x20U, 8U, std::nullopt, {}, {}},
                                        {5U, "unique", 0x20U, 8U, 20U, "left_copy", {}},
                                        {6U, "unique", 0x28U, 8U, 22U, "right_copy", {}},
                                        {7U, "unique", 0x30U, 8U, 23U, "selected_pointer", {}},
                                        {8U, "const", 0x20U, 8U, std::nullopt, {}, {}},
                                        {9U, "unique", 0x38U, 8U, 24U, "field_address", {}},
                                        {10U, "const", 1U, 8U, std::nullopt, {}, {}},
                                        {11U, "unique", 0x40U, 4U, 25U, "loaded_field", {}},
                                        {12U, "const", entry_address + 0x30U, 8U, std::nullopt, {}, {}}};
    DecompilationPcodeOperationProvenance equal{10U, "INT_EQUAL", std::to_underlying(PcodeOpcode::int_equal),
                                                "ram", entry_address, 3U, {2U, 10U}, {}, 0U, {}, std::nullopt};
    DecompilationPcodeOperationProvenance cbranch{11U, "CBRANCH", std::to_underlying(PcodeOpcode::cbranch),
                                                  "ram", entry_address, std::nullopt, {4U, 3U}, {}, 0U, {},
                                                  std::nullopt};
    DecompilationPcodeOperationProvenance left_copy{20U, "COPY", std::to_underlying(PcodeOpcode::copy), "ram",
                                                    entry_address + 0x10U, 5U, {0U}, {}, 1U, {}, std::nullopt};
    DecompilationPcodeOperationProvenance left_branch{21U, "BRANCH", std::to_underlying(PcodeOpcode::branch),
                                                      "ram", entry_address + 0x10U, std::nullopt, {12U}, {}, 1U, {},
                                                      std::nullopt};
    DecompilationPcodeOperationProvenance right_copy{22U, "COPY", std::to_underlying(PcodeOpcode::copy), "ram",
                                                     entry_address + 0x20U, 6U, {1U}, {}, 2U, {}, std::nullopt};
    DecompilationPcodeOperationProvenance phi{23U, "MULTIEQUAL", std::to_underlying(PcodeOpcode::multiequal),
                                              "ram", entry_address + 0x30U, 7U, {5U, 6U}, {}, 3U, {},
                                              std::nullopt};
    phi.phi_inputs = {{0U, 1U, 0U, 0U}, {1U, 2U, 0U, 1U}};
    DecompilationPcodeOperationProvenance add{24U, "INT_ADD", std::to_underlying(PcodeOpcode::int_add), "ram",
                                              entry_address + 0x30U, 9U, {7U, 8U}, {}, 3U, {}, std::nullopt};
    DecompilationPcodeOperationProvenance load{25U, "LOAD", std::to_underlying(PcodeOpcode::load), "ram",
                                               entry_address + 0x31U, 11U, {10U, 9U}, {}, 3U, {}, "ram"};
    decompilation.pcode_provenance = {equal, cbranch, left_copy, left_branch, right_copy, phi, add, load};
    decompilation.instruction_provenance = {{"ram", entry_address, 1U, {10U, 11U}, {}},
                                            {"ram", entry_address + 0x10U, 1U, {20U, 21U}, {}},
                                            {"ram", entry_address + 0x20U, 1U, {22U}, {}},
                                            {"ram", entry_address + 0x30U, 1U, {23U, 24U}, {}},
                                            {"ram", entry_address + 0x31U, 1U, {25U}, {}}};

    /// Creates one exact raw instruction while preserving the storage reads that establish both ABI entry slots.
    /// @param offset Address of the provider instruction inside the candidate body.
    /// @param operations Ordered raw Low-Pcode operations observed at that address.
    /// @return Provider instruction consumed by the production graph builder.
    const auto make_instruction = [](std::uint64_t offset, std::vector<PcodeOp> operations) {
        Instruction instruction;
        instruction.key = InstructionKey{EntityId{"phi-origin-field-instruction"}, Address{AddressSpaceId{"ram"}, offset}};
        instruction.length = 1U;
        instruction.pcode.instruction = instruction.key.address;
        instruction.pcode.operations = std::move(operations);
        return instruction;
    };
    decompilation.raw_instructions.push_back(make_instruction(
        entry_address,
        {PcodeOp{PcodeOpcode::copy, StorageLocation{"unique", 0x100U, 8U},
                 {StorageLocation{"register", 8U, 8U}}},
         PcodeOp{PcodeOpcode::copy, StorageLocation{"unique", 0x108U, 8U},
                 {StorageLocation{"register", 16U, 8U}}},
         PcodeOp{PcodeOpcode::int_equal, StorageLocation{"unique", 0x110U, 1U},
                 {StorageLocation{"register", 24U, 8U}, StorageLocation{"const", 1U, 8U}}},
         PcodeOp{PcodeOpcode::cbranch, std::nullopt,
                 {StorageLocation{"const", entry_address + 0x20U, 8U}, StorageLocation{"unique", 0x110U, 1U}}}}));
    decompilation.raw_instructions.push_back(make_instruction(
        entry_address + 0x10U,
        {PcodeOp{PcodeOpcode::copy, StorageLocation{"unique", 0x120U, 8U},
                 {StorageLocation{"register", 8U, 8U}}},
         PcodeOp{PcodeOpcode::branch, std::nullopt, {StorageLocation{"const", entry_address + 0x30U, 8U}}}}));
    decompilation.raw_instructions.push_back(make_instruction(
        entry_address + 0x20U,
        {PcodeOp{PcodeOpcode::copy, StorageLocation{"unique", 0x128U, 8U},
                 {StorageLocation{"register", 16U, 8U}}}}));
    decompilation.raw_instructions.push_back(make_instruction(
        entry_address + 0x30U,
        {PcodeOp{PcodeOpcode::int_add, StorageLocation{"unique", 0x138U, 8U},
                 {StorageLocation{"unique", 0x120U, 8U}, StorageLocation{"const", 0x20U, 8U}}}}));
    decompilation.raw_instructions.push_back(make_instruction(
        entry_address + 0x31U,
        {PcodeOp{PcodeOpcode::load, StorageLocation{"unique", 0x140U, 4U},
                 {StorageLocation{"const", 1U, 4U}, StorageLocation{"unique", 0x138U, 8U}},
                 AddressSpaceId{"ram"}}}));

    const std::array register_spaces{make_abi_test_space("register", 1U, AddressSpaceKind::reg)};
    AbiCallingConventionProfile profile;
    profile.id = "phi-origin-field-fixture.v1";
    profile.compiler_spec_id = "phi-origin-field-fixture";
    profile.argument_register_slots = {
        AbiRegisterSlot{0U, AbiValueClass::integer_or_pointer, StorageLocation{"register", 8U, 8U}},
        AbiRegisterSlot{1U, AbiValueClass::integer_or_pointer, StorageLocation{"register", 16U, 8U}},
        AbiRegisterSlot{2U, AbiValueClass::integer_or_pointer, StorageLocation{"register", 24U, 8U}}};
    profile.stack_argument_alignment = 8U;
    const std::array profiles{profile};
    auto graph_records = create_function_graph_hypothesis_records(body_record, decompilation,
                                                                  "phi-origin-entry-field-producer-v1",
                                                                  register_spaces, profiles);
    if (!graph_records)
        return std::unexpected(graph_records.error());
    return std::tuple{std::move(body_record), std::move(body), std::move(*graph_records)};
}

/// Names one deliberately damaged CFG/DFG pair for the graph-invariant mutation matrix.
struct GraphInvariantMutation final {
    /// Stable report label describing the single invariant intentionally changed.
    std::string name;
    /// CFG or DFG member that contains the controlled mutation.
    HighControlFlowGraphPayload cfg;
    /// Paired DFG with its original export identity and exact CFG digest unless the case changes one deliberately.
    FunctionDataFlowGraphPayload dfg;
    /// Whether the independent structural oracle is expected to identify this case without the production digest API.
    bool structural_oracle_must_reject{true};
};

/// Checks complete CFG/DFG relationships with a direct scan independent of the production encoder and validator.
/// @param cfg Native High CFG topology to inspect.
/// @param dfg Native SSA graph and provenance records to inspect against that topology.
/// @return Stable names for every violated structural invariant, in deterministic check order.
[[nodiscard]] std::vector<std::string> inspect_graph_invariants_independently(const HighControlFlowGraphPayload& cfg,
                                                                              const FunctionDataFlowGraphPayload& dfg) {
    std::vector<std::string> violations;
    // Stable traversal order makes independent findings directly comparable in the checked-in report.
    const auto add_violation = [&](std::string_view invariant) { violations.emplace_back(invariant); };
    std::set<std::uint32_t> block_ids;
    for (const auto& block : cfg.blocks)
        if (!block_ids.insert(block.id).second)
            add_violation("duplicate_cfg_block_id");

    std::set<std::pair<std::uint32_t, std::uint32_t>> outgoing_slots;
    std::set<std::pair<std::uint32_t, std::uint32_t>> incoming_slots;
    for (const auto& edge : cfg.edges) {
        if (!block_ids.contains(edge.source_block) || !block_ids.contains(edge.target_block))
            add_violation("missing_cfg_edge_endpoint");
        if (!outgoing_slots.emplace(edge.source_block, edge.outgoing_ordinal).second)
            add_violation("reused_cfg_outgoing_slot");
        if (!incoming_slots.emplace(edge.target_block, edge.incoming_ordinal).second)
            add_violation("reused_cfg_incoming_slot");
    }
    if (cfg.export_fingerprint != dfg.export_fingerprint)
        add_violation("legacy_shared_fingerprint_changed");

    std::set<std::uint32_t> value_ids;
    for (const auto& value : dfg.values) {
        if (!value_ids.insert(value.id).second)
            add_violation("duplicate_value_id");
        if (value.width_bytes == 0U)
            add_violation("zero_width_value");
    }

    std::set<std::uint64_t> operation_ids;
    std::map<std::uint32_t, std::uint64_t> definitions;
    for (const auto& operation : dfg.operations) {
        if (!operation_ids.insert(operation.id).second)
            add_violation("duplicate_operation_id");
        if (operation.opcode.empty())
            add_violation("empty_operation_opcode");
        if (operation.output_value && !value_ids.contains(*operation.output_value))
            add_violation("missing_output_value");
        if (operation.output_value && !definitions.emplace(*operation.output_value, operation.id).second)
            add_violation("multiple_ssa_definitions");
        for (const auto input : operation.input_values)
            if (!value_ids.contains(input))
                add_violation("missing_input_value");
        if (operation.parent_block && !block_ids.contains(*operation.parent_block))
            add_violation("missing_operation_parent_block");

        const bool is_phi = operation.opcode == "MULTIEQUAL";
        if (is_phi && operation.phi_inputs.size() != operation.input_values.size())
            add_violation("phi_route_count_mismatch");
        if (!is_phi && !operation.phi_inputs.empty())
            add_violation("non_phi_operation_has_routes");
        for (std::size_t index = 0U; index < operation.phi_inputs.size(); ++index) {
            const auto& phi = operation.phi_inputs[index];
            if (phi.operand_ordinal != index)
                add_violation("phi_operand_ordinal_mismatch");
            const bool has_predecessor = phi.predecessor_block.has_value();
            const bool has_outgoing_slot = phi.predecessor_outgoing_ordinal.has_value();
            const bool has_incoming_slot = phi.incoming_ordinal.has_value();
            if (has_predecessor != has_outgoing_slot || has_predecessor != has_incoming_slot) {
                add_violation("partial_phi_route");
                continue;
            }
            if (!has_predecessor)
                continue;
            if (!operation.parent_block || !block_ids.contains(*phi.predecessor_block)) {
                add_violation("missing_phi_route_block");
                continue;
            }
            const auto route = std::ranges::find_if(cfg.edges, [&](const auto& edge) {
                return edge.source_block == *phi.predecessor_block && edge.target_block == *operation.parent_block &&
                       edge.outgoing_ordinal == *phi.predecessor_outgoing_ordinal &&
                       edge.incoming_ordinal == *phi.incoming_ordinal;
            });
            if (route == cfg.edges.end())
                add_violation("phi_route_not_in_cfg");
        }
    }

    for (const auto& value : dfg.values) {
        const auto definition = definitions.find(value.id);
        if (value.defining_operation) {
            if (definition == definitions.end() || definition->second != *value.defining_operation ||
                !operation_ids.contains(*value.defining_operation))
                add_violation("value_definition_backreference_mismatch");
        } else if (definition != definitions.end()) {
            add_violation("missing_value_definition_backreference");
        }
    }
    for (const auto& instruction : dfg.instruction_provenance) {
        if (instruction.length == 0U)
            add_violation("zero_length_instruction_provenance");
        for (const auto operation_id : instruction.pcode_operations)
            if (!operation_ids.contains(operation_id))
                add_violation("instruction_references_missing_operation");
    }
    return violations;
}

/// Builds named single-invariant mutations from one valid graph pair for independent and production validation.
/// @return Deterministically ordered invalid graph pairs covering topology, SSA, phi, and provenance contracts.
[[nodiscard]] std::vector<GraphInvariantMutation> make_graph_invariant_mutations() {
    const auto valid_cfg = make_merge_cfg();
    const auto valid_dfg = make_merge_dfg(valid_cfg);
    std::vector<GraphInvariantMutation> mutations;
    // Restart from the same valid pair for every mutation so one defect cannot mask another.
    const auto add = [&](std::string name, auto change, bool structural_oracle_must_reject = true) {
        auto cfg = valid_cfg;
        auto dfg = valid_dfg;
        change(cfg, dfg);
        mutations.push_back(
            GraphInvariantMutation{std::move(name), std::move(cfg), std::move(dfg), structural_oracle_must_reject});
    };

    add("duplicate_cfg_block_id", [](auto& cfg, auto&) { cfg.blocks.back().id = cfg.blocks.front().id; });
    add("missing_cfg_edge_endpoint", [](auto& cfg, auto&) { cfg.edges.front().source_block = 99U; });
    add("reused_cfg_incoming_slot", [](auto& cfg, auto&) { cfg.edges.back().incoming_ordinal = 0U; });
    add("zero_width_value", [](auto&, auto& dfg) { dfg.values.front().width_bytes = 0U; });
    add("duplicate_value_id", [](auto&, auto& dfg) { dfg.values[1U].id = dfg.values.front().id; });
    add("duplicate_operation_id", [](auto&, auto& dfg) { dfg.operations.back().id = dfg.operations.front().id; });
    add("missing_input_value", [](auto&, auto& dfg) { dfg.operations.front().input_values.back() = 99U; });
    add("multiple_ssa_definitions", [](auto&, auto& dfg) { dfg.operations.back().output_value = 2U; });
    add("value_definition_backreference_mismatch", [](auto&, auto& dfg) { dfg.values[2U].defining_operation = 41U; });
    add("missing_operation_parent_block", [](auto&, auto& dfg) { dfg.operations.back().parent_block = 99U; });
    add("phi_route_count_mismatch", [](auto&, auto& dfg) { dfg.operations.back().phi_inputs.pop_back(); });
    add("phi_operand_ordinal_mismatch",
        [](auto&, auto& dfg) { dfg.operations.back().phi_inputs.back().operand_ordinal = 0U; });
    add("phi_route_not_in_cfg",
        [](auto&, auto& dfg) { dfg.operations.back().phi_inputs.back().incoming_ordinal = 0U; });
    add("non_phi_operation_has_routes", [](auto&, auto& dfg) {
        dfg.operations.front().phi_inputs.push_back(DecompilationPhiInputProvenance{0U, 0U, 0U, 0U});
    });
    add("instruction_references_missing_operation",
        [](auto&, auto& dfg) { dfg.instruction_provenance.front().pcode_operations = {999U}; });
    add("legacy_shared_fingerprint_changed", [](auto&, auto& dfg) { dfg.export_fingerprint = std::string(64U, 'b'); });
    add(
        "changed_cfg_content_under_old_digest", [](auto& cfg, auto&) { cfg.blocks.front().entry_address = 0x1001U; },
        false);
    add("wrong_cfg_digest", [](auto&, auto& dfg) { dfg.high_cfg_digest = std::string(64U, 'b'); }, false);
    return mutations;
}

/// Validates a CFG/DFG pair through the production codecs and cross-payload consistency validator.
/// @param cfg Native High CFG candidate being tested.
/// @param dfg Native SSA DFG candidate paired with the CFG.
/// @return True only when both payloads encode and the production bundle validator accepts them together.
[[nodiscard]] bool production_accepts_graph_bundle(const HighControlFlowGraphPayload& cfg,
                                                   const FunctionDataFlowGraphPayload& dfg) {
    if (!encode_high_control_flow_graph_payload(cfg) || !encode_function_data_flow_graph_payload(dfg))
        return false;
    return static_cast<bool>(validate_high_pcode_graph_bundle(cfg, dfg));
}

/// Writes invariant-oracle output beneath the configured build report directory.
/// @param report Complete deterministic Markdown report to write.
/// @return Error text when directory creation or file output fails; otherwise no value.
[[nodiscard]] std::optional<std::string> write_graph_invariant_report(std::string_view report) {
    const auto path = std::filesystem::path{RECODE_HYPOTHESIS_CORE_REPORT_DIR} / "high-pcode-invariants.md";
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error)
        return "Unable to create the generated core hypothesis report directory: " + error.message();
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output)
        return "Unable to open the generated High P-Code invariant report.";
    output.write(report.data(), static_cast<std::streamsize>(report.size()));
    output.flush();
    if (!output)
        return "Unable to write or flush the generated graph report.";
    return std::nullopt;
}

/// Reads the reviewed source-tree baseline for the complete graph invariant mutation matrix.
/// @return Fixed UTF-8 report text with platform newline conversion, or no value when unavailable.
[[nodiscard]] std::optional<std::string> read_graph_invariant_report() {
    const auto path = std::filesystem::path{RECODE_CORE_TEST_SOURCE_DIR} / "reports" / "high-pcode-invariants.md";
    // Text mode maps Git's Windows checkout line endings back to the renderer's canonical LF text.
    std::ifstream input(path);
    if (!input)
        return std::nullopt;
    return std::string{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
}

/// Writes graph-identity contract output to the build-owned report directory for full-text comparison.
/// @param report Complete deterministic Markdown covering proposition IDs and producer provenance behavior.
/// @return Error text when directory creation or file output fails; otherwise no value.
[[nodiscard]] std::optional<std::string> write_graph_identity_report(std::string_view report) {
    const auto path = std::filesystem::path{RECODE_HYPOTHESIS_CORE_REPORT_DIR} / "graph-hypothesis-identity.md";
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error)
        return "Unable to create the generated graph identity report directory: " + error.message();
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output)
        return "Unable to open the generated graph identity report.";
    output.write(report.data(), static_cast<std::streamsize>(report.size()));
    output.flush();
    if (!output)
        return "Unable to write or flush the graph identity report.";
    return std::nullopt;
}

/// Reads the reviewed source baseline for producer-independent CFG/DFG proposition identity.
/// @return Exact fixed UTF-8 report bytes, or no value when the baseline is missing or unreadable.
[[nodiscard]] std::optional<std::string> read_graph_identity_report() {
    const auto path = std::filesystem::path{RECODE_CORE_TEST_SOURCE_DIR} / "reports" / "graph-hypothesis-identity.md";
    std::ifstream input(path, std::ios::binary);
    if (!input)
        return std::nullopt;
    auto report = std::string{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    // Source checkouts may preserve CRLF while generated reports intentionally use LF for deterministic comparison.
    std::erase(report, '\r');
    return report;
}

/// Formats a raw storage operand for deterministic review without assigning an ABI meaning.
/// @param storage Exact provider address space, offset, and width.
/// @return Stable hexadecimal location and byte-width label.
[[nodiscard]] std::string raw_storage_label(const StorageLocation& storage) {
    std::ostringstream label;
    label << storage.space.name() << "+0x" << std::hex << storage.offset << std::dec << ":" << storage.size;
    return label.str();
}

/// Writes the raw Low P-Code evidence report beneath the configured build report directory.
/// @param report Complete deterministic Markdown generated from the decoded graph and bounded pages.
/// @return Error text when directory creation or file output fails; otherwise no value.
[[nodiscard]] std::optional<std::string> write_raw_low_pcode_report(std::string_view report) {
    const auto path = std::filesystem::path{RECODE_HYPOTHESIS_CORE_REPORT_DIR} / "raw-low-pcode-evidence.md";
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error)
        return "Unable to create the generated raw Low P-Code report directory: " + error.message();
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output)
        return "Unable to open the generated raw Low P-Code report.";
    output.write(report.data(), static_cast<std::streamsize>(report.size()));
    output.flush();
    if (!output)
        return "Unable to write or flush the raw Low P-Code report.";
    return std::nullopt;
}

/// Reads the reviewed source-tree baseline for the pre-optimization storage-evidence contract.
/// @return Fixed UTF-8 report text with platform newline conversion, or no value when unavailable.
[[nodiscard]] std::optional<std::string> read_raw_low_pcode_report() {
    const auto path = std::filesystem::path{RECODE_CORE_TEST_SOURCE_DIR} / "reports" / "raw-low-pcode-evidence.md";
    // This Markdown contract uses text semantics, so checkout-only CRLF bytes must not change equality.
    std::ifstream input(path);
    if (!input)
        return std::nullopt;
    return std::string{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
}

/// Writes provider-prototype evidence output beneath the configured build report directory.
/// @param report Complete deterministic Markdown rendered from a decoded DFG and its typed page.
/// @return Error text when directory creation or file output fails; otherwise no value.
[[nodiscard]] std::optional<std::string> write_prototype_assumption_report(std::string_view report) {
    const auto path = std::filesystem::path{RECODE_HYPOTHESIS_CORE_REPORT_DIR} / "prototype-assumptions.md";
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error)
        return "Unable to create the generated prototype-assumption report directory: " + error.message();
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output)
        return "Unable to open the generated prototype-assumption report.";
    output.write(report.data(), static_cast<std::streamsize>(report.size()));
    output.flush();
    if (!output)
        return "Unable to write or flush the prototype-assumption report.";
    return std::nullopt;
}

/// Reads the reviewed source-tree baseline for exact native prototype-query capture.
/// @return Fixed UTF-8 report text with platform newline conversion, or no value when unavailable.
[[nodiscard]] std::optional<std::string> read_prototype_assumption_report() {
    const auto path = std::filesystem::path{RECODE_CORE_TEST_SOURCE_DIR} / "reports" / "prototype-assumptions.md";
    // Normalize only line delimiters; all provider assumptions and fingerprint characters remain compared exactly.
    std::ifstream input(path);
    if (!input)
        return std::nullopt;
    return std::string{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
}

/// Writes one deterministic branch-condition contract report beneath the configured build report directory.
/// @param report Complete Markdown generated from the constructed CFG/DFG bundle and its validation outcomes.
/// @return Error text when directory creation or file output fails; otherwise no value.
[[nodiscard]] std::optional<std::string> write_branch_condition_report(std::string_view report) {
    const auto path = std::filesystem::path{RECODE_HYPOTHESIS_CORE_REPORT_DIR} / "branch-condition-provenance.md";
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error)
        return "Unable to create the generated branch-condition report directory: " + error.message();
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output)
        return "Unable to open the generated branch-condition report.";
    output.write(report.data(), static_cast<std::streamsize>(report.size()));
    output.flush();
    if (!output)
        return "Unable to write or flush the branch-condition report.";
    return std::nullopt;
}

/// Reads the reviewed baseline for native High CFG edge-condition provenance.
/// @return Fixed UTF-8 report text with platform newline conversion, or no value when unavailable.
[[nodiscard]] std::optional<std::string> read_branch_condition_report() {
    const auto path = std::filesystem::path{RECODE_CORE_TEST_SOURCE_DIR} / "reports" / "branch-condition-provenance.md";
    // The renderer emits LF; text mode removes only the checkout-specific CRLF conversion on Windows.
    std::ifstream input(path);
    if (!input)
        return std::nullopt;
    return std::string{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
}

/// Verifies exact High CFG/DFG round trips retain repeated uses, source mappings, and phi input edge slots.
TEST(HighPcodeGraph, RoundTripsMatchingCfgAndDfgWithoutCollapsingOperandRoutes) {
    const auto cfg = make_merge_cfg();
    auto dfg = make_merge_dfg(cfg);
    const auto encoded_cfg = encode_high_control_flow_graph_payload(cfg);
    ASSERT_TRUE(encoded_cfg) << (encoded_cfg ? "" : encoded_cfg.error().message);
    const auto encoded_dfg = encode_function_data_flow_graph_payload(dfg);
    ASSERT_TRUE(encoded_dfg) << (encoded_dfg ? "" : encoded_dfg.error().message);

    const auto decoded_cfg = decode_high_control_flow_graph_payload(*encoded_cfg);
    ASSERT_TRUE(decoded_cfg) << (decoded_cfg ? "" : decoded_cfg.error().message + " Payload: " + *encoded_cfg);
    const auto decoded_dfg = decode_function_data_flow_graph_payload(*encoded_dfg);
    ASSERT_TRUE(decoded_dfg) << (decoded_dfg ? "" : decoded_dfg.error().message + " Payload: " + *encoded_dfg);
    const auto valid_bundle = validate_high_pcode_graph_bundle(*decoded_cfg, *decoded_dfg);
    ASSERT_TRUE(valid_bundle);

    EXPECT_EQ(*decoded_cfg, cfg);
    EXPECT_EQ(*decoded_dfg, dfg);
    ASSERT_EQ(decoded_dfg->operations[0].input_values.size(), 2U);
    EXPECT_EQ(decoded_dfg->operations[0].input_values[0], decoded_dfg->operations[0].input_values[1]);
    ASSERT_EQ(decoded_dfg->operations[1].phi_inputs.size(), 2U);
    EXPECT_EQ(decoded_dfg->operations[1].phi_inputs[0].incoming_ordinal, 0U);
    EXPECT_EQ(decoded_dfg->operations[1].phi_inputs[1].incoming_ordinal, 1U);

    // A historical v1 pair hashes the CFG without new nullable condition fields; replay must still validate it.
    auto legacy_json = nlohmann::json::parse(*encoded_cfg);
    for (auto& edge : legacy_json["edges"])
        for (const auto* key : {"conditionState", "branchConditionValue", "nativeTrueEdge", "conditionBooleanFlip",
                                "fallthroughWhenTrue"})
            edge.erase(key);
    const std::string legacy_bytes = legacy_json.dump();
    const auto legacy_digest = graph_payload_sha256(legacy_bytes);
    ASSERT_TRUE(legacy_digest);
    const auto legacy_cfg = decode_high_control_flow_graph_payload(legacy_bytes);
    ASSERT_TRUE(legacy_cfg) << (legacy_cfg ? "" : legacy_cfg.error().message);
    auto legacy_dfg = make_merge_dfg(cfg);
    legacy_dfg.high_cfg_digest = *legacy_digest;
    EXPECT_TRUE(validate_high_pcode_graph_bundle(*legacy_cfg, legacy_dfg));
}

/// Verifies CBRANCH condition identity, raw native polarity, and legacy unknown decoding remain explicit.
TEST(HighPcodeGraph, PreservesBranchConditionOperandsAndConservativeLegacyState) {
    const auto cfg = make_condition_cfg();
    const auto dfg = make_condition_dfg(cfg);
    const auto encoded_cfg = encode_high_control_flow_graph_payload(cfg);
    ASSERT_TRUE(encoded_cfg) << (encoded_cfg ? "" : encoded_cfg.error().message);
    const auto encoded_dfg = encode_function_data_flow_graph_payload(dfg);
    ASSERT_TRUE(encoded_dfg) << (encoded_dfg ? "" : encoded_dfg.error().message);
    const auto decoded_cfg = decode_high_control_flow_graph_payload(*encoded_cfg);
    ASSERT_TRUE(decoded_cfg) << (decoded_cfg ? "" : decoded_cfg.error().message);
    const auto decoded_dfg = decode_function_data_flow_graph_payload(*encoded_dfg);
    ASSERT_TRUE(decoded_dfg) << (decoded_dfg ? "" : decoded_dfg.error().message);
    const auto valid_bundle = validate_high_pcode_graph_bundle(*decoded_cfg, *decoded_dfg);
    ASSERT_TRUE(valid_bundle);

    ASSERT_EQ(decoded_cfg->edges.size(), 2U);
    EXPECT_EQ(decoded_cfg->edges[0].condition_state, DecompilationHighControlFlowConditionState::cbranch);
    EXPECT_EQ(decoded_cfg->edges[0].branch_condition_value, 7U);
    EXPECT_EQ(decoded_cfg->edges[0].native_true_edge, false);
    EXPECT_EQ(decoded_cfg->edges[0].condition_boolean_flip, true);
    EXPECT_EQ(decoded_cfg->edges[0].fallthrough_when_true, false);
    EXPECT_EQ(decoded_cfg->edges[1].native_true_edge, true);
    const auto edge_page = page_high_pcode_graph_payload(high_control_flow_graph_hypothesis_kind, *encoded_cfg,
                                                         HighPcodeGraphSection::control_flow_edges, 0U, 2U);
    ASSERT_TRUE(edge_page) << (edge_page ? "" : edge_page.error().message);
    ASSERT_EQ(edge_page->items.size(), 2U);
    const auto* paged_condition_edge = std::get_if<DecompilationHighControlFlowEdge>(&edge_page->items.front());
    ASSERT_NE(paged_condition_edge, nullptr);
    EXPECT_EQ(paged_condition_edge->branch_condition_value, 7U);
    EXPECT_EQ(paged_condition_edge->native_true_edge, false);

    // Old v1 rows have no condition fields; decoding must keep them unknown rather than inventing no-condition.
    auto legacy_json = nlohmann::json::parse(*encoded_cfg);
    for (auto& edge : legacy_json["edges"])
        for (const auto* key : {"conditionState", "branchConditionValue", "nativeTrueEdge", "conditionBooleanFlip",
                                "fallthroughWhenTrue"})
            edge.erase(key);
    const std::string legacy_bytes = legacy_json.dump();
    const auto legacy_cfg = decode_high_control_flow_graph_payload(legacy_bytes);
    ASSERT_TRUE(legacy_cfg) << (legacy_cfg ? "" : legacy_cfg.error().message);
    EXPECT_EQ(legacy_cfg->edges.front().condition_state, DecompilationHighControlFlowConditionState::unknown);
    EXPECT_FALSE(legacy_cfg->edges.front().branch_condition_value);
    const auto old_digest = graph_payload_sha256(legacy_bytes);
    ASSERT_TRUE(old_digest);
    auto legacy_dfg = make_condition_dfg(*legacy_cfg);
    legacy_dfg.high_cfg_digest = *old_digest;
    const auto legacy_bundle = validate_high_pcode_graph_bundle(*legacy_cfg, legacy_dfg);
    EXPECT_TRUE(legacy_bundle);

    auto malformed_json = nlohmann::json::parse(*encoded_cfg);
    malformed_json["edges"][0]["conditionState"] = "true";
    const auto malformed_state = decode_high_control_flow_graph_payload(malformed_json.dump());
    EXPECT_FALSE(malformed_state);

    auto missing_branch_value = dfg;
    missing_branch_value.values.erase(
        std::ranges::find_if(missing_branch_value.values, [](const auto& value) { return value.id == 7U; }));
    missing_branch_value.operations.front().input_values[1] = 0U;
    ASSERT_TRUE(encode_function_data_flow_graph_payload(missing_branch_value));
    const auto dangling_condition_reference = validate_high_pcode_graph_bundle(cfg, missing_branch_value);
    EXPECT_FALSE(dangling_condition_reference);

    auto cbranch_without_operand = cfg;
    cbranch_without_operand.edges.front().branch_condition_value.reset();
    const auto missing_condition_operand = encode_high_control_flow_graph_payload(cbranch_without_operand);
    EXPECT_FALSE(missing_condition_operand);
    auto no_condition_with_polarity = make_merge_cfg();
    no_condition_with_polarity.edges.front().condition_state = DecompilationHighControlFlowConditionState::no_condition;
    no_condition_with_polarity.edges.front().native_true_edge = false;
    const auto contradictory_condition_state = encode_high_control_flow_graph_payload(no_condition_with_polarity);
    EXPECT_FALSE(contradictory_condition_state);

    // Nullable booleans render their absence as unknown so the golden cannot conflate it with false.
    const auto render_nullable_bool = [](const std::optional<bool>& value) {
        return !value ? std::string{"unknown"} : (*value ? std::string{"true"} : std::string{"false"});
    };
    std::ostringstream report;
    report << "# CFG-EDGE-01: native branch-condition provenance\n\n"
           << "## Scenario and contract\n\n"
           << "A High CFG edge retains the native CBRANCH condition Varnode, its native true-output classification, "
              "and the PcodeOp Boolean-flip and fall-through flags. These are raw provider facts; they are not yet "
              "normalized into a Boolean guard or a path-feasibility proof.\n\n"
           << "## Inputs\n\n"
           << "- Constructed High CFG: one CBRANCH source block and two distinct targets.\n"
           << "- Constructed DFG: one CBRANCH operation whose input ordinal one references value ID `7`.\n"
           << "- Native flags: `booleanFlip=true`, `fallthroughWhenTrue=false`; both edges use the same exact "
              "condition value.\n\n"
           << "## High CFG condition routes\n\n"
           << "```mermaid\nflowchart LR\n  B0 -->|native false output| B1\n  B0 -->|native true output| B2\n```\n\n"
           << "| Source | Target | Outgoing | State | Condition value | Native true output | Boolean flip | "
              "Fall-through when true |\n"
           << "|---:|---:|---:|---|---:|---|---|---|\n";
    for (const auto& edge : decoded_cfg->edges)
        report << "| " << edge.source_block << " | " << edge.target_block << " | " << edge.outgoing_ordinal << " | "
               << high_control_flow_condition_state_name(edge.condition_state) << " | "
               << (edge.branch_condition_value ? std::to_string(*edge.branch_condition_value) : "unknown") << " | "
               << render_nullable_bool(edge.native_true_edge) << " | "
               << render_nullable_bool(edge.condition_boolean_flip) << " | "
               << render_nullable_bool(edge.fallthrough_when_true) << " |\n";
    report << "\n## Data flow and checks\n\n"
           << "```mermaid\nflowchart LR\n  V7[\"DFG value 7\"] -->|CBRANCH input 1| OP42[\"CBRANCH op 42\"]\n```\n\n"
           << "| Check | Result |\n|---|---|\n"
           << "| Exact CFG/DFG bundle and condition-value reference | " << (valid_bundle ? "PASS" : "FAIL") << " |\n"
           << "| Typed controlFlowEdges page retains value 7 and false output | "
           << (edge_page && paged_condition_edge != nullptr && paged_condition_edge->branch_condition_value == 7U &&
                       paged_condition_edge->native_true_edge == false
                   ? "PASS"
                   : "FAIL")
           << " |\n"
           << "| Legacy v1 edge without condition fields decodes as unknown | "
           << (legacy_cfg &&
                       legacy_cfg->edges.front().condition_state == DecompilationHighControlFlowConditionState::unknown
                   ? "PASS"
                   : "FAIL")
           << " |\n"
           << "| Legacy v1 CFG digest pair remains valid | " << (legacy_bundle ? "PASS" : "FAIL") << " |\n"
           << "| Unsupported condition-state spelling is rejected | " << (!malformed_state ? "PASS" : "FAIL") << " |\n"
           << "| Missing DFG condition value is rejected | " << (!dangling_condition_reference ? "PASS" : "FAIL")
           << " |\n"
           << "| CBRANCH state without a condition Varnode is rejected | "
           << (!missing_condition_operand ? "PASS" : "FAIL") << " |\n"
           << "| noCondition edge carrying polarity is rejected | "
           << (!contradictory_condition_state ? "PASS" : "FAIL") << " |\n\n"
           << "## Limits\n\n"
           << "Condition DAG construction, branch-polarity normalization, dominator guards, joins, loop widening, and "
              "memory-version binding are not implemented by this edge-provenance test. Older v1 rows remain unknown; "
              "absence is never upgraded to an unconditional condition.\n";
    const std::string actual_report = report.str();
    const auto write_error = write_branch_condition_report(actual_report);
    ASSERT_FALSE(write_error) << (write_error ? *write_error : "");
    const auto expected_report = read_branch_condition_report();
    ASSERT_TRUE(expected_report) << "the reviewed branch-condition report baseline is missing";
    EXPECT_EQ(actual_report, *expected_report);
}

/// Verifies native memory-space selectors survive durable graph encoding without changing older payload meaning.
/// The DFG stores a selector separately from the ordered address input so readers cannot mistake it for an address.
TEST(HighPcodeGraph, PreservesMemorySpaceSelectorsAndDecodesOlderOperations) {
    auto cfg = make_condition_cfg();
    auto dfg = make_condition_dfg(cfg);
    dfg.values.push_back(HighPcodeValue{.id = 8U, .address_space = "register", .width_bytes = 8U});
    dfg.values.push_back(HighPcodeValue{.id = 9U, .address_space = "const", .offset = 1U, .width_bytes = 4U});
    dfg.values.push_back(
        HighPcodeValue{.id = 10U, .address_space = "unique", .width_bytes = 4U, .defining_operation = 77U});
    dfg.operations.push_back(HighPcodeOperation{.id = 77U,
                                                .opcode = "LOAD",
                                                .opcode_value = 2U,
                                                .address_space = "ram",
                                                .address = 0x1000U,
                                                .output_value = 10U,
                                                .input_values = {9U, 8U},
                                                .parent_block = 0U,
                                                .memory_space = AddressSpaceId{"ram"}});
    dfg.operations.push_back(HighPcodeOperation{.id = 78U,
                                                .opcode = "STORE",
                                                .opcode_value = 3U,
                                                .address_space = "ram",
                                                .address = 0x1001U,
                                                .input_values = {9U, 8U, 10U},
                                                .parent_block = 0U,
                                                .memory_space = AddressSpaceId{"ram"}});

    const auto encoded = encode_function_data_flow_graph_payload(dfg);
    ASSERT_TRUE(encoded) << encoded.error().message;
    const auto decoded = decode_function_data_flow_graph_payload(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    ASSERT_EQ(decoded->operations.size(), 3U);
    for (const auto& operation : std::span{decoded->operations}.subspan(1U)) {
        ASSERT_TRUE(operation.memory_space.has_value());
        EXPECT_EQ(operation.memory_space->name(), "ram");
    }

    auto historical_json = nlohmann::json::parse(*encoded);
    for (auto& operation : historical_json["operations"])
        if (operation["opcode"] == "LOAD" || operation["opcode"] == "STORE")
            operation.erase("memorySpace");
    const auto historical = decode_function_data_flow_graph_payload(historical_json.dump());
    ASSERT_TRUE(historical) << historical.error().message;
    for (const auto& operation : std::span{historical->operations}.subspan(1U))
        EXPECT_FALSE(operation.memory_space.has_value());

    // The report records both exact selectors and old payload behavior without implying alias or reaching-store facts.
    std::ostringstream report;
    report << "# High P-Code Memory Selector Provenance\n\n"
              "The native memory-space selector is stored separately from ordered operation inputs. An omitted field "
              "in an older v1 operation remains unknown.\n\n"
              "| Operation | Opcode | Memory space | Ordered input values |\n"
              "|---:|---|---|---|\n";
    for (const auto& operation : decoded->operations) {
        if (operation.opcode != "LOAD" && operation.opcode != "STORE")
            continue;
        report << "| " << operation.id << " | " << operation.opcode << " | `" << operation.memory_space->name()
               << "` | ";
        for (std::size_t index = 0U; index < operation.input_values.size(); ++index) {
            if (index != 0U)
                report << ", ";
            report << operation.input_values[index];
        }
        report << " |\n";
    }
    for (const auto& operation : std::span{historical->operations}.subspan(1U))
        report << "| " << operation.id << " | " << operation.opcode << " | unknown (field absent) | preserved |\n";
    report << "\nAddress expression, alias classification, access range, and reaching STORE are not inferred by this "
              "payload field.\n";
    const auto generated_path = std::filesystem::path{RECODE_HYPOTHESIS_CORE_REPORT_DIR} / "memory-space-provenance.md";
    std::error_code file_error;
    std::filesystem::create_directories(generated_path.parent_path(), file_error);
    ASSERT_FALSE(file_error) << file_error.message();
    std::ofstream generated(generated_path, std::ios::binary | std::ios::trunc);
    ASSERT_TRUE(generated.good());
    const std::string generated_report = report.str();
    generated.write(generated_report.data(), static_cast<std::streamsize>(generated_report.size()));
    generated.close();
    ASSERT_TRUE(generated.good());
    const auto baseline_path =
        std::filesystem::path{RECODE_CORE_TEST_SOURCE_DIR} / "reports" / "memory-space-provenance.md";
    // This reviewed Markdown report is compared as text so Windows checkout newlines cannot mask schema changes.
    std::ifstream baseline(baseline_path);
    ASSERT_TRUE(baseline.good()) << "Reviewed memory-space report golden is missing: " << baseline_path.string();
    const std::string baseline_report{std::istreambuf_iterator<char>{baseline}, std::istreambuf_iterator<char>{}};
    EXPECT_EQ(generated_report, baseline_report) << "The complete generated report is in " << generated_path.string();

    dfg.operations.front().memory_space = AddressSpaceId{"ram"};
    EXPECT_FALSE(encode_function_data_flow_graph_payload(dfg));
}

/// Verifies graph validation rejects missing values, conflicting definitions, broken phi routes, and corrupt bytes.
TEST(HighPcodeGraph, RejectsBrokenSsaDefinitionsPhiEdgesAndMalformedPayloads) {
    const auto cfg = make_merge_cfg();
    auto dfg = make_merge_dfg(cfg);

    auto missing_input = dfg;
    missing_input.operations.front().input_values[1] = 99U;
    EXPECT_FALSE(encode_function_data_flow_graph_payload(missing_input));

    auto duplicate_definition = dfg;
    duplicate_definition.operations.front().output_value = 3U;
    EXPECT_FALSE(encode_function_data_flow_graph_payload(duplicate_definition));

    auto wrong_phi_route = dfg;
    wrong_phi_route.operations.back().phi_inputs.back().incoming_ordinal = 0U;
    const auto cfg_bytes = encode_high_control_flow_graph_payload(cfg);
    ASSERT_TRUE(cfg_bytes);
    const auto wrong_route_digest = graph_payload_sha256(*cfg_bytes);
    ASSERT_TRUE(wrong_route_digest);
    wrong_phi_route.high_cfg_digest = *wrong_route_digest;
    ASSERT_TRUE(encode_function_data_flow_graph_payload(wrong_phi_route));
    EXPECT_FALSE(validate_high_pcode_graph_bundle(cfg, wrong_phi_route));

    auto truncated = *cfg_bytes;
    truncated.pop_back();
    EXPECT_FALSE(decode_high_control_flow_graph_payload(truncated));
    EXPECT_FALSE(decode_function_data_flow_graph_payload("{\"schema\":\"unknown\"}"));
}

/// Verifies a whole-graph oracle and mutation matrix cover CFG, SSA, phi, provenance, and exact bundle identity.
TEST(HighPcodeGraph, CompleteGraphInvariantOracleDetectsRepresentativeMutations) {
    const auto valid_cfg = make_merge_cfg();
    const auto valid_dfg = make_merge_dfg(valid_cfg);
    const auto valid_findings = inspect_graph_invariants_independently(valid_cfg, valid_dfg);
    const bool valid_bundle_accepted = production_accepts_graph_bundle(valid_cfg, valid_dfg);
    bool every_case_matches_contract = valid_findings.empty() && valid_bundle_accepted;
    std::string report = "# IR-09: complete High P-Code graph invariant mutation matrix\n\n";
    report += "## Scenario and contract\n\n";
    report += "A complete native graph bundle must preserve CFG endpoint/slot integrity, unique SSA definitions, "
              "ordered inputs, exact phi routes, instruction provenance, and matching export identity. An independent "
              "test oracle scans the constructed bundle directly; the production codecs and bundle validator must "
              "also reject every deliberately corrupted candidate.\n\n";
    report += "## Inputs\n\n";
    report += "- Valid fixture: three High CFG blocks, two merge edges, five SSA values, two operations, and two "
              "instruction provenance rows.\n";
    report += "- Positive contract: the unmodified bundle has no structural violations and the production validator "
              "accepts it.\n";
    report += "- Mutation policy: each candidate starts from the same valid pair and changes one named invariant.\n\n";
    report += "## Invariant results\n\n";
    report += "| Candidate | Independent structural findings | Production bundle result | Oracle expectation |\n";
    report += "|---|---|---|---|\n";
    report += "| `valid_bundle` | " + std::string{valid_findings.empty() ? "None" : "unexpected violation"} + " | " +
              (valid_bundle_accepted ? "accepts" : "rejects (unexpected)") + " | " +
              (valid_findings.empty() && valid_bundle_accepted ? "PASS" : "FAIL") + " |\n";

    const auto mutations = make_graph_invariant_mutations();
    for (const auto& mutation : mutations) {
        const auto findings = inspect_graph_invariants_independently(mutation.cfg, mutation.dfg);
        const bool oracle_matches = mutation.structural_oracle_must_reject ? !findings.empty() : findings.empty();
        const bool production_accepts = production_accepts_graph_bundle(mutation.cfg, mutation.dfg);
        every_case_matches_contract = every_case_matches_contract && oracle_matches && !production_accepts;

        std::string finding_text = findings.empty() ? "None" : findings.front();
        for (std::size_t index = 1U; index < findings.size(); ++index)
            finding_text += ", " + findings[index];
        const std::string production_text = production_accepts ? "accepts (forbidden)" : "rejects";
        const std::string result_text = oracle_matches && !production_accepts ? "PASS" : "FAIL";
        report +=
            "| `" + mutation.name + "` | " + finding_text + " | " + production_text + " | " + result_text + " |\n";
    }

    report += "\n## Oracle scope and limits\n\n";
    report += "- The independent scan checks duplicate block/value/operation IDs, CFG endpoints and slot reuse, value "
              "widths and definition back-references, operation inputs/owners, ordered phi mappings against exact CFG "
              "edges, and instruction-to-operation references.\n";
    report += "- Exact canonical CFG payload digest mutations are intentionally outside that structural scan; the "
              "production bundle validator must reject both changed CFG bytes under an old digest and a wrong stored "
              "digest.\n";
    report += "- **" + std::string{every_case_matches_contract ? "PASS" : "FAIL"} +
              "**: the valid graph is accepted, every structural mutation has an independent finding, and all "
              "mutations are rejected by the production codec/bundle boundary.\n";

    const auto report_write_error = write_graph_invariant_report(report);
    ASSERT_FALSE(report_write_error) << report_write_error.value_or("");
    const auto expected_report = read_graph_invariant_report();
    ASSERT_TRUE(expected_report) << "Missing fixed report core/tests/reports/high-pcode-invariants.md";
    EXPECT_EQ(*expected_report, report);
    EXPECT_TRUE(every_case_matches_contract) << report;
}

/// Verifies typed pages retain repeated input edges, exact phi predecessor slots, and strict section boundaries.
TEST(HighPcodeGraph, PagesValuesOperationsAndRoleEdgesWithoutLosingNativeOperandIdentity) {
    const auto cfg = make_merge_cfg();
    const auto dfg = make_merge_dfg(cfg);
    const auto encoded_cfg = encode_high_control_flow_graph_payload(cfg);
    const auto encoded_dfg = encode_function_data_flow_graph_payload(dfg);
    ASSERT_TRUE(encoded_cfg);
    ASSERT_TRUE(encoded_dfg);

    const auto values = page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, *encoded_dfg,
                                                      HighPcodeGraphSection::values, 1U, 2U);
    ASSERT_TRUE(values) << (values ? "" : values.error().message);
    EXPECT_EQ(values->offset, 1U);
    EXPECT_EQ(values->total_items, 5U);
    ASSERT_EQ(values->items.size(), 2U);
    EXPECT_EQ(std::get<HighPcodeValue>(values->items[0]).id, 1U);
    EXPECT_EQ(std::get<HighPcodeValue>(values->items[1]).id, 2U);

    const auto repeated_inputs = page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, *encoded_dfg,
                                                               HighPcodeGraphSection::data_flow_edges, 0U, 2U);
    ASSERT_TRUE(repeated_inputs) << (repeated_inputs ? "" : repeated_inputs.error().message);
    EXPECT_EQ(repeated_inputs->total_items, 6U);
    ASSERT_EQ(repeated_inputs->items.size(), 2U);
    const auto& first_use = std::get<HighPcodeGraphEdge>(repeated_inputs->items[0]);
    const auto& second_use = std::get<HighPcodeGraphEdge>(repeated_inputs->items[1]);
    EXPECT_EQ(first_use.kind, HighPcodeGraphEdgeKind::use);
    EXPECT_EQ(first_use.source_id, 0U);
    EXPECT_EQ(first_use.target_id, 40U);
    EXPECT_EQ(first_use.operand_ordinal, 0U);
    EXPECT_EQ(second_use.source_id, 0U);
    EXPECT_EQ(second_use.operand_ordinal, 1U);

    const auto phi_page = page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, *encoded_dfg,
                                                        HighPcodeGraphSection::data_flow_edges, 3U, 3U);
    ASSERT_TRUE(phi_page) << (phi_page ? "" : phi_page.error().message);
    ASSERT_EQ(phi_page->items.size(), 3U);
    const auto& first_phi = std::get<HighPcodeGraphEdge>(phi_page->items[0]);
    const auto& second_phi = std::get<HighPcodeGraphEdge>(phi_page->items[1]);
    const auto& phi_definition = std::get<HighPcodeGraphEdge>(phi_page->items[2]);
    EXPECT_EQ(first_phi.kind, HighPcodeGraphEdgeKind::phi_input);
    EXPECT_EQ(first_phi.predecessor_block, 0U);
    EXPECT_EQ(first_phi.predecessor_outgoing_ordinal, 0U);
    EXPECT_EQ(first_phi.incoming_ordinal, 0U);
    EXPECT_EQ(second_phi.predecessor_block, 1U);
    EXPECT_EQ(second_phi.incoming_ordinal, 1U);
    EXPECT_EQ(phi_definition.kind, HighPcodeGraphEdgeKind::definition);
    EXPECT_FALSE(phi_definition.operand_ordinal.has_value());

    const auto cfg_edges = page_high_pcode_graph_payload(high_control_flow_graph_hypothesis_kind, *encoded_cfg,
                                                         HighPcodeGraphSection::control_flow_edges, 1U, 1U);
    ASSERT_TRUE(cfg_edges) << (cfg_edges ? "" : cfg_edges.error().message);
    EXPECT_EQ(cfg_edges->total_items, 2U);
    EXPECT_EQ(std::get<DecompilationHighControlFlowEdge>(cfg_edges->items.front()).incoming_ordinal, 1U);
    EXPECT_FALSE(page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, *encoded_dfg,
                                               HighPcodeGraphSection::data_flow_edges, 7U, 1U));
    EXPECT_FALSE(page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, *encoded_dfg,
                                               HighPcodeGraphSection::data_flow_edges, 0U, 0U));
    EXPECT_FALSE(page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, *encoded_dfg,
                                               HighPcodeGraphSection::control_flow_blocks, 0U, 1U));
}

/// Verifies exact provider storage operations survive DFG serialization and paging before High-P-Code optimization.
TEST(HighPcodeGraph, RetainsRawLowPcodeStorageAndCallBoundariesForLaterAbiAnalysis) {
    const auto cfg = make_merge_cfg();
    auto dfg = make_merge_dfg(cfg);
    const Address instruction{AddressSpaceId{"program"}, 0x1000U};
    dfg.raw_low_pcode = {RawLowPcodeOperationObservation{instruction, 0U,
                                                         PcodeOp{PcodeOpcode::copy,
                                                                 StorageLocation{"unique", 0x40U, 8U},
                                                                 {StorageLocation{"registers", 8U, 8U}},
                                                                 std::nullopt,
                                                                 0U,
                                                                 std::nullopt}},
                         RawLowPcodeOperationObservation{instruction, 1U,
                                                         PcodeOp{PcodeOpcode::call,
                                                                 std::nullopt,
                                                                 {StorageLocation{"const", 0x2000U, 8U}},
                                                                 std::nullopt,
                                                                 1U,
                                                                 std::nullopt}},
                         RawLowPcodeOperationObservation{instruction, 2U,
                                                         PcodeOp{static_cast<PcodeOpcode>(65000U),
                                                                 std::nullopt,
                                                                 {StorageLocation{"registers", 0x10U, 8U}},
                                                                 std::nullopt,
                                                                 2U,
                                                                 std::nullopt}}};
    const std::vector<RawLowPcodeOperationObservation> independently_expected{
        {Address{AddressSpaceId{"program"}, 0x1000U}, 0U,
         PcodeOp{PcodeOpcode::copy,
                 StorageLocation{"unique", 0x40U, 8U},
                 {StorageLocation{"registers", 8U, 8U}},
                 std::nullopt,
                 0U,
                 std::nullopt}},
        {Address{AddressSpaceId{"program"}, 0x1000U}, 1U,
         PcodeOp{
             PcodeOpcode::call, std::nullopt, {StorageLocation{"const", 0x2000U, 8U}}, std::nullopt, 1U, std::nullopt}},
        {Address{AddressSpaceId{"program"}, 0x1000U}, 2U,
         PcodeOp{static_cast<PcodeOpcode>(65000U),
                 std::nullopt,
                 {StorageLocation{"registers", 0x10U, 8U}},
                 std::nullopt,
                 2U,
                 std::nullopt}}};
    const auto encoded = encode_function_data_flow_graph_payload(dfg);
    ASSERT_TRUE(encoded) << (encoded ? "" : encoded.error().message);
    const auto decoded = decode_function_data_flow_graph_payload(*encoded);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
    ASSERT_EQ(decoded->raw_low_pcode, independently_expected);

    const auto first_page = page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, *encoded,
                                                          HighPcodeGraphSection::raw_low_pcode, 0U, 2U);
    ASSERT_TRUE(first_page) << (first_page ? "" : first_page.error().message);
    const auto second_page = page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, *encoded,
                                                           HighPcodeGraphSection::raw_low_pcode, 2U, 2U);
    ASSERT_TRUE(second_page) << (second_page ? "" : second_page.error().message);
    ASSERT_EQ(first_page->total_items, 3U);
    ASSERT_EQ(first_page->items.size(), 2U);
    ASSERT_EQ(second_page->items.size(), 1U);
    std::vector<RawLowPcodeOperationObservation> paged;
    for (const auto& item : first_page->items)
        paged.push_back(std::get<RawLowPcodeOperationObservation>(item));
    for (const auto& item : second_page->items)
        paged.push_back(std::get<RawLowPcodeOperationObservation>(item));
    const bool ordered_pages_match_provider = paged == independently_expected;

    auto broken_ordinal = dfg;
    broken_ordinal.raw_low_pcode[1U].operation_ordinal = 2U;
    EXPECT_FALSE(encode_function_data_flow_graph_payload(broken_ordinal));
    auto zero_width = dfg;
    zero_width.raw_low_pcode.front().operation.inputs.front().size = 0U;
    EXPECT_FALSE(encode_function_data_flow_graph_payload(zero_width));

    auto pre_extension_payload = *encode_function_data_flow_graph_payload(make_merge_dfg(cfg));
    const auto optional_raw_field = pre_extension_payload.find("\"rawLowPcode\":[],");
    ASSERT_NE(optional_raw_field, std::string::npos);
    pre_extension_payload.erase(optional_raw_field, std::string{"\"rawLowPcode\":[],"}.size());
    const auto optional_prototype_field = pre_extension_payload.find("\"prototypeAssumptions\":[],");
    ASSERT_NE(optional_prototype_field, std::string::npos);
    pre_extension_payload.erase(optional_prototype_field, std::string{"\"prototypeAssumptions\":[],"}.size());
    const auto optional_abi_field = pre_extension_payload.find("\"abiRegisterInputs\":{");
    ASSERT_NE(optional_abi_field, std::string::npos);
    const auto optional_abi_end = pre_extension_payload.find("},", optional_abi_field);
    ASSERT_NE(optional_abi_end, std::string::npos);
    pre_extension_payload.erase(optional_abi_field, optional_abi_end + 2U - optional_abi_field);
    const auto legacy_payload = decode_function_data_flow_graph_payload(pre_extension_payload);
    ASSERT_TRUE(legacy_payload) << (legacy_payload ? "" : legacy_payload.error().message);
    EXPECT_TRUE(legacy_payload->raw_low_pcode.empty());
    EXPECT_TRUE(legacy_payload->prototype_assumptions.empty());
    EXPECT_TRUE(legacy_payload->abi_register_inputs.observations.empty());
    EXPECT_TRUE(legacy_payload->abi_register_inputs.register_address_spaces.empty());

    std::ostringstream report;
    report << "# IR-03/F21: raw Low P-Code storage evidence before High optimization\n\n";
    report << "## 1. Scenario and contract\n\n";
    report << "Provider Low P-Code must remain available beside the optimized High DFG so later analysis can inspect "
              "register and call-site storage evidence. Retention does not prove that an observed register is a "
              "parameter, argument, return value, or clobber.\n\n";
    report << "## 2. Inputs\n\n";
    report << "- Instruction: `program:0x1000`; portable storage values use the fixture's declared address-space "
              "labels and byte widths.\n";
    report << "- No prototype, calling convention, semantic hypothesis, or parameter name is supplied.\n";
    report << "- Raw operations include a register read through `COPY`, a direct `CALL` target, and unknown numeric "
              "opcode 65000.\n\n";
    report << "## 3. Snapshot ledger\n\n";
    report << "- One deterministic DFG payload was encoded and decoded; no project event revision or live registry "
              "snapshot is involved.\n";
    report << "- A payload without the optional `rawLowPcode` field decodes as an empty raw section for additive "
              "backward compatibility.\n\n";
    report << "## 4. Decoded CFG and matching High CFG\n\n";
    report << "The unchanged synthetic High CFG has two incoming routes to one merge block:\n\n";
    report << "```mermaid\nflowchart TD\n  B0 -->|out 0 / in 0| B2\n  B1 -->|out 0 / in 1| B2\n```\n\n";
    report << "## 5. DFG and raw provider operations\n\n";
    report << "| Ordinal | Instruction | Opcode | Numeric | Family | Output | Ordered inputs |\n";
    report << "|---:|---|---|---:|---|---|---|\n";
    for (const auto& item : decoded->raw_low_pcode) {
        const auto semantics = pcode_operation_semantics(item.operation.opcode);
        report << "| " << item.operation_ordinal << " | `" << format_address(item.instruction_address) << "` | `"
               << pcode_opcode_name(item.operation.opcode) << "` | " << std::to_underlying(item.operation.opcode)
               << " | `" << pcode_semantic_kind_name(semantics.kind) << "` | ";
        if (item.operation.output)
            report << "`" << raw_storage_label(*item.operation.output) << "`";
        else
            report << "None";
        report << " | ";
        if (item.operation.inputs.empty()) {
            report << "None";
        } else {
            for (std::size_t index = 0U; index < item.operation.inputs.size(); ++index) {
                if (index != 0U)
                    report << ", ";
                report << "`" << raw_storage_label(item.operation.inputs[index]) << "`";
            }
        }
        report << " |\n";
    }
    report
        << "\nThe High DFG remains two SSA operations with six ordered use/definition edges; raw rows do not replace "
           "or mutate it.\n\n";
    report << "## 6. Memory observations\n\n";
    report << "No raw `LOAD` or `STORE` is present. Alias, reaching-store, and memory-version conclusions are "
              "therefore not applicable.\n\n";
    report << "## 7. Conditions and occurrences\n\n";
    report << "No branch or predicate appears in this raw fixture; path conditions and context binding are not "
              "inferred.\n\n";
    report << "## 8. Hypotheses and support graph\n\n";
    report << "The codec fixture publishes no hypothesis or derivation. In production, the DFG remains owned by the "
              "exact body and High CFG records.\n\n";
    report << "## 9. SameType\n\nNot applicable: storage overlap and raw copies do not establish type equality.\n\n";
    report << "## 10. Recovered fields, layouts, prototypes, and tags\n\n";
    report << "None. In particular, `registers+0x8:8` is recorded as storage only and is not promoted to a "
              "parameter or member.\n\n";
    report << "## 11. Resolution and selected outputs\n\n";
    report << "Not applicable: no resolver or compatibility projection is called.\n\n";
    report << "## 12. Query transcript\n\n";
    report << "- `rawLowPcode(offset=0, limit=2)` returned 2 of 3 rows.\n";
    report << "- `rawLowPcode(offset=2, limit=2)` returned the final row from the same immutable payload.\n";
    report << "- Concatenated page rows match the independently specified provider operations: "
           << (ordered_pages_match_provider ? "PASS" : "FAIL") << ".\n\n";
    report << "## 13. BEFORE / AFTER / DELTA\n\n";
    report << "No project state changed. The graph payload gained a separate raw section; the High CFG, High DFG, "
              "candidate, and support state remain unchanged.\n\n";
    report << "## 14. Invariant and oracle results\n\n";
    report << "- Raw operation count: " << decoded->raw_low_pcode.size() << " (expected 3).\n";
    report << "- Ordered raw round-trip equals independent inputs: "
           << (decoded->raw_low_pcode == independently_expected ? "PASS" : "FAIL") << ".\n";
    report << "- Raw page concatenation equals independent inputs: " << (ordered_pages_match_provider ? "PASS" : "FAIL")
           << ".\n";
    report << "- Non-contiguous per-instruction ordinals and zero-width storage were rejected: PASS.\n";
    report << "- Older payloads without the additive raw section decode with no raw observations: PASS.\n";
    report << "- No result in this test labels a raw register access as a proven ABI parameter.\n";

    const std::string rendered_report = report.str();
    const auto report_write_error = write_raw_low_pcode_report(rendered_report);
    ASSERT_FALSE(report_write_error) << report_write_error.value_or("");
    const auto expected_report = read_raw_low_pcode_report();
    ASSERT_TRUE(expected_report) << "Missing fixed report core/tests/reports/raw-low-pcode-evidence.md";
    EXPECT_EQ(*expected_report, rendered_report);
    EXPECT_TRUE(ordered_pages_match_provider) << rendered_report;
}

/// Verifies provider prototype inputs are durable DFG assumptions and affect graph identity without becoming facts.
TEST(HighPcodeGraph, RetainsPrototypeProviderAssumptionsInPagesAndFingerprint) {
    const auto cfg = make_merge_cfg();
    auto dfg = make_merge_dfg(cfg);
    DecompilationPrototype windows_prototype;
    windows_prototype.calling_convention = "windows-x64";
    windows_prototype.return_type = "uint64_t";
    windows_prototype.return_storage = StorageLocation{"register", 0U, 8U};
    windows_prototype.parameters.push_back(
        DecompilationPrototypeParameter{"first", "uint64_t", StorageLocation{"register", 8U, 8U}, {}});
    windows_prototype.parameters.front().indirect_storage = true;
    windows_prototype.parameters.push_back(
        DecompilationPrototypeParameter{"split",
                                        "uint64_t",
                                        std::nullopt,
                                        {StorageLocation{"register", 16U, 4U}, StorageLocation{"stack", 0x28U, 4U}}});
    windows_prototype.no_return = false;
    windows_prototype.inline_function = true;
    windows_prototype.variadic = true;
    windows_prototype.call_fixup = "test-fixup";
    windows_prototype.hidden_return_storage = StorageLocation{"register", 0x20U, 8U};
    dfg.prototype_assumptions = {{Address{AddressSpaceId{"program"}, 0x2000U}, windows_prototype},
                                 {Address{AddressSpaceId{"program"}, 0x3000U}, std::nullopt}};

    const auto encoded = encode_function_data_flow_graph_payload(dfg);
    ASSERT_TRUE(encoded) << (encoded ? "" : encoded.error().message);
    const auto decoded = decode_function_data_flow_graph_payload(*encoded);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
    EXPECT_EQ(decoded->prototype_assumptions, dfg.prototype_assumptions);
    std::string earlier_v1_payload = *encoded;
    /// Emulates an earlier additive v1 payload by removing optional fields with valid adjacent JSON punctuation.
    const auto erase_optional_field = [&earlier_v1_payload](std::string_view field) {
        const std::size_t field_offset = earlier_v1_payload.find(field);
        if (field_offset == std::string::npos)
            return false;
        const std::size_t erase_begin =
            field_offset > 0U && earlier_v1_payload[field_offset - 1U] == ',' ? field_offset - 1U : field_offset;
        std::size_t erase_end = field_offset + field.size();
        if (erase_end < earlier_v1_payload.size() && earlier_v1_payload[erase_end] == ',')
            ++erase_end;
        earlier_v1_payload.erase(erase_begin, erase_end - erase_begin);
        return true;
    };
    ASSERT_TRUE(erase_optional_field("\"variadic\":true"));
    ASSERT_TRUE(erase_optional_field("\"indirectStorage\":true"));
    ASSERT_TRUE(erase_optional_field("\"indirectStorage\":false"));
    const auto decoded_earlier_v1 = decode_function_data_flow_graph_payload(earlier_v1_payload);
    ASSERT_TRUE(decoded_earlier_v1) << (decoded_earlier_v1 ? "" : decoded_earlier_v1.error().message);
    ASSERT_TRUE(decoded_earlier_v1->prototype_assumptions.front().prototype);
    EXPECT_FALSE(decoded_earlier_v1->prototype_assumptions.front().prototype->variadic);
    EXPECT_FALSE(decoded_earlier_v1->prototype_assumptions.front().prototype->parameters.front().indirect_storage);

    const auto page = page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, *encoded,
                                                    HighPcodeGraphSection::prototype_assumptions, 0U, 8U);
    ASSERT_TRUE(page) << (page ? "" : page.error().message);
    ASSERT_EQ(page->total_items, dfg.prototype_assumptions.size());
    ASSERT_EQ(page->items.size(), dfg.prototype_assumptions.size());
    std::vector<DecompilationPrototypeQuery> paged;
    for (const auto& item : page->items)
        paged.push_back(std::get<DecompilationPrototypeQuery>(item));
    const bool ordered_queries_match_provider = paged == dfg.prototype_assumptions;

    auto duplicate_query = dfg;
    duplicate_query.prototype_assumptions.push_back(duplicate_query.prototype_assumptions.front());
    EXPECT_FALSE(encode_function_data_flow_graph_payload(duplicate_query));
    auto conflicting_storage = dfg;
    conflicting_storage.prototype_assumptions.front().prototype->return_storage_pieces.push_back(
        StorageLocation{"register", 0x18U, 8U});
    EXPECT_FALSE(encode_function_data_flow_graph_payload(conflicting_storage));
    auto zero_width_piece = dfg;
    zero_width_piece.prototype_assumptions.front().prototype->parameters[1U].storage_pieces[0U].size = 0U;
    EXPECT_FALSE(encode_function_data_flow_graph_payload(zero_width_piece));

    std::ostringstream report;
    report << "# IR-10/F22: prototype assumptions captured before optimized DFG interpretation\n\n";
    report << "## 1. Scenario and contract\n\n";
    report
        << "The DFG records the exact address-keyed prototype query results returned by its provider. A stored query "
           "is an input assumption; it does not establish that the signature is correct or that raw machine input "
           "evidence is absent. An explicit provider miss is retained as unknown.\n\n";
    report << "## 2. Ordered assumption table\n\n";
    report
        << "| Queried function | Provider result | Calling convention | Return | Ordered parameters | Other inputs |\n";
    report << "|---|---|---|---|---|---|\n";
    for (const auto& query : decoded->prototype_assumptions) {
        report << "| `" << format_address(query.function_address) << "` | ";
        if (!query.prototype) {
            report << "No prototype returned | Unknown | Unknown | Unknown | None |\n";
            continue;
        }
        const auto& prototype = *query.prototype;
        report << "Prototype returned | `" << prototype.calling_convention << "` | `" << prototype.return_type << "`";
        if (prototype.return_storage)
            report << " at `" << raw_storage_label(*prototype.return_storage) << "`";
        report << " | ";
        if (prototype.parameters.empty()) {
            report << "None";
        } else {
            for (std::size_t index = 0U; index < prototype.parameters.size(); ++index) {
                const auto& parameter = prototype.parameters[index];
                if (index != 0U)
                    report << "; ";
                report << index << ": `" << parameter.name << " " << parameter.type_name << "`";
                report << " indirectStorage=" << (parameter.indirect_storage ? "true" : "false");
                if (parameter.storage)
                    report << " at `" << raw_storage_label(*parameter.storage) << "`";
                for (const auto& piece : parameter.storage_pieces)
                    report << " piece `" << raw_storage_label(piece) << "`";
            }
        }
        report << " | noReturn=" << (prototype.no_return ? "true" : "false")
               << "; inline=" << (prototype.inline_function ? "true" : "false")
               << "; variadic=" << (prototype.variadic ? "true" : "false");
        if (prototype.call_fixup)
            report << "; fixup=`" << *prototype.call_fixup << "`";
        if (prototype.hidden_return_storage)
            report << "; hidden return at `" << raw_storage_label(*prototype.hidden_return_storage) << "`";
        report << " |\n";
    }
    report << "\n## 3. Snapshot and validation results\n\n";
    report << "- Encode/decode retained the prototype result, parameter ordering, split pieces, indirect-storage and "
              "inline/variadic flags, "
              "fixup, hidden return "
              "storage, and explicit miss: "
           << (decoded->prototype_assumptions == dfg.prototype_assumptions ? "PASS" : "FAIL") << ".\n";
    report << "- `prototypeAssumptions(offset=0, limit=8)` returned both provider outcomes in address order: "
           << (ordered_queries_match_provider ? "PASS" : "FAIL") << ".\n";
    report
        << "- Duplicate/out-of-order addresses, conflicting return storage, and zero-width ABI pieces were rejected: "
           "PASS.\n";
    report << "- These provider inputs remain conditional assumptions, not independent prototype evidence.\n";

    const std::string rendered_report = report.str();
    const auto report_write_error = write_prototype_assumption_report(rendered_report);
    ASSERT_FALSE(report_write_error) << report_write_error.value_or("");
    const auto expected_report = read_prototype_assumption_report();
    ASSERT_TRUE(expected_report) << "Missing fixed report core/tests/reports/prototype-assumptions.md";
    EXPECT_EQ(*expected_report, rendered_report);
    EXPECT_TRUE(ordered_queries_match_provider) << rendered_report;
}

/// Verifies proposition IDs hash graph content independently of producer provenance and native process pointers,
/// while preserving exact owners, raw ABI evidence, and convention-position rows through durable round-trips.
TEST(HighPcodeGraph, CreatesDeterministicOwnedHypothesesForOneNativeExport) {
    const auto body = make_body_record();
    const auto cfg = make_merge_cfg();
    auto dfg = make_merge_dfg(cfg);
    // The native export embeds three unstable pointer values here: a memory-space selector, one call spec, and one
    // INDIRECT target. Their surrounding graph relations remain stable across separate native decompilations.
    dfg.values.push_back(HighPcodeValue{5U, "const", 0x1FDC8585040U, 8U, std::nullopt, {}});
    dfg.values.push_back(HighPcodeValue{6U, "fspec", 0x1FDA0388C90U, 8U, std::nullopt, {}});
    dfg.values.push_back(HighPcodeValue{7U, "iop", 0x1FDC19BFA60U, 8U, std::nullopt, {}, 41U});
    dfg.values.push_back(HighPcodeValue{8U, "unique", 0x30U, 4U, 42U, {}});
    dfg.values.push_back(HighPcodeValue{9U, "unique", 0x38U, 8U, 44U, {}});
    // Native High P-Code uses lowercase display names, so selector normalization must rely on the opcode value.
    dfg.operations.push_back(HighPcodeOperation{42U,
                                                "load",
                                                std::to_underlying(PcodeOpcode::load),
                                                "ram",
                                                0x1000U,
                                                8U,
                                                {5U, 4U},
                                                0U,
                                                {},
                                                {},
                                                AddressSpaceId{"ram"}});
    dfg.operations.push_back(HighPcodeOperation{43U,
                                                "CALL",
                                                std::to_underlying(PcodeOpcode::call),
                                                "ram",
                                                0x1000U,
                                                std::nullopt,
                                                {6U},
                                                0U,
                                                {},
                                                {},
                                                std::nullopt});
    dfg.operations.push_back(HighPcodeOperation{44U,
                                                "INDIRECT",
                                                std::to_underlying(PcodeOpcode::indirect),
                                                "ram",
                                                0x1000U,
                                                9U,
                                                {2U, 7U},
                                                0U,
                                                {},
                                                {},
                                                std::nullopt});
    dfg.instruction_provenance.front().pcode_operations.insert(
        dfg.instruction_provenance.front().pcode_operations.end(), {42U, 43U, 44U});
    Decompilation decompilation;
    decompilation.function = FunctionKey{EntityId{"graph-test-function"}, Address{AddressSpaceId{"ram"}, 0x1000U}};
    decompilation.body_hypothesis = body.id;
    decompilation.status = DecompilationStatus::complete;
    Instruction provider_instruction;
    provider_instruction.key =
        InstructionKey{EntityId{"graph-test-instruction"}, Address{AddressSpaceId{"ram"}, 0x1000U}};
    provider_instruction.pcode.instruction = provider_instruction.key.address;
    provider_instruction.pcode.operations.push_back(PcodeOp{PcodeOpcode::copy,
                                                            StorageLocation{"unique", 0x40U, 8U},
                                                            {StorageLocation{"register", 8U, 8U}},
                                                            std::nullopt,
                                                            0U,
                                                            std::nullopt});
    provider_instruction.pcode.operations.push_back(PcodeOp{
        PcodeOpcode::call, std::nullopt, {StorageLocation{"const", 0x2000U, 8U}}, std::nullopt, 1U, std::nullopt});
    decompilation.raw_instructions.push_back(provider_instruction);
    DecompilationPrototype prototype_input;
    prototype_input.calling_convention = "windows-x64";
    prototype_input.return_type = "uint64_t";
    prototype_input.variadic = true;
    prototype_input.parameters.push_back(
        DecompilationPrototypeParameter{"input", "uint64_t", StorageLocation{"register", 8U, 8U}, {}});
    prototype_input.parameters.front().indirect_storage = true;
    decompilation.prototype_assumptions.push_back(
        DecompilationPrototypeQuery{provider_instruction.key.address, prototype_input});
    decompilation.high_control_flow_blocks = cfg.blocks;
    decompilation.high_control_flow_edges = cfg.edges;
    for (const auto& value : dfg.values)
        decompilation.varnode_provenance.push_back(DecompilationVarnodeProvenance{value.id,
                                                                                  value.address_space,
                                                                                  value.offset,
                                                                                  value.width_bytes,
                                                                                  value.defining_operation,
                                                                                  value.high_variable_name,
                                                                                  {},
                                                                                  value.referenced_operation});
    for (const auto& operation : dfg.operations)
        decompilation.pcode_provenance.push_back(DecompilationPcodeOperationProvenance{
            operation.id, operation.opcode, operation.opcode_value, operation.address_space, operation.address,
            operation.output_value, operation.input_values, operation.source_nodes, operation.parent_block,
            operation.phi_inputs,
            operation.memory_space ? std::optional<std::string>{operation.memory_space->name()} : std::nullopt});
    decompilation.instruction_provenance = dfg.instruction_provenance;

    const std::array abi_spaces{make_abi_test_space("register", 1U, AddressSpaceKind::reg)};
    // This fixture profile resolves the exact synthetic register used by both its raw read and later call snapshot.
    AbiCallingConventionProfile fixture_profile;
    fixture_profile.id = "fixture-profile.v1";
    fixture_profile.compiler_spec_id = "fixture";
    fixture_profile.argument_register_slots.push_back(
        AbiRegisterSlot{0U, AbiValueClass::integer_or_pointer, StorageLocation{"register", 8U, 8U}});
    fixture_profile.callee_preserved_registers.push_back(StorageLocation{"register", 0x80U, 8U});
    fixture_profile.stack_argument_alignment = 8U;
    const std::array convention_profiles{fixture_profile};
    const auto first = create_function_graph_hypothesis_records(body, decompilation, "native-x64-test-config-v1",
                                                                abi_spaces, convention_profiles);
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    const auto second = create_function_graph_hypothesis_records(body, decompilation, "native-x64-test-config-v1",
                                                                 abi_spaces, convention_profiles);
    ASSERT_TRUE(second);
    const auto changed_producer = create_function_graph_hypothesis_records(
        body, decompilation, "native-x64-test-config-v2", abi_spaces, convention_profiles);
    ASSERT_TRUE(changed_producer);
    // Reversing provider traversal models location-tree ordering when native pointer offsets allocate differently.
    auto reordered_values = decompilation;
    std::ranges::reverse(reordered_values.varnode_provenance);
    const auto reordered_value_export = create_function_graph_hypothesis_records(
        body, reordered_values, "native-x64-test-config-v1", abi_spaces, convention_profiles);
    ASSERT_TRUE(reordered_value_export)
        << (reordered_value_export ? "" : reordered_value_export.error().message);

    EXPECT_EQ(first->high_cfg.id, second->high_cfg.id);
    EXPECT_EQ(first->data_flow.id, second->data_flow.id);
    EXPECT_EQ(first->data_flow.id, reordered_value_export->data_flow.id);
    EXPECT_EQ(first->export_fingerprint, reordered_value_export->export_fingerprint);
    EXPECT_NE(first->export_fingerprint, changed_producer->export_fingerprint);
    EXPECT_EQ(first->high_cfg.id, changed_producer->high_cfg.id);
    EXPECT_EQ(first->data_flow.id, changed_producer->data_flow.id);

    // Repeated decompiles allocate new native addresses for these pseudo-values, but the same semantic DFG must reuse
    // the exact immutable proposition. A changed iop target remains a real graph change and therefore changes ID.
    auto changed_internal_pointer_offsets = decompilation;
    for (auto& value : changed_internal_pointer_offsets.varnode_provenance)
        if (value.create_index == 5U || value.create_index == 6U || value.create_index == 7U)
            value.offset += 0x100000U;
    const auto transient_pointer_export = create_function_graph_hypothesis_records(
        body, changed_internal_pointer_offsets, "native-x64-test-config-v1", abi_spaces, convention_profiles);
    ASSERT_TRUE(transient_pointer_export) << (transient_pointer_export ? "" : transient_pointer_export.error().message);
    EXPECT_EQ(first->data_flow.id, transient_pointer_export->data_flow.id);
    EXPECT_EQ(first->export_fingerprint, transient_pointer_export->export_fingerprint);

    // Low P-Code retains the same native pseudo-space pointers as High provenance, so their offsets must not split
    // one semantic graph identity across repeated native decompilations.
    auto raw_pointer_export = decompilation;
    raw_pointer_export.raw_instructions.front().pcode.operations.push_back(
        PcodeOp{PcodeOpcode::copy, StorageLocation{"unique", 0x50U, 8U},
                {StorageLocation{"iop", 0x1FDC19BFA60U, 8U}}, std::nullopt, 2U, std::nullopt});
    raw_pointer_export.raw_instructions.front().pcode.operations.push_back(
        PcodeOp{PcodeOpcode::copy, StorageLocation{"unique", 0x58U, 8U},
                {StorageLocation{"fspec", 0x1FDA0388C90U, 8U}}, std::nullopt, 3U, std::nullopt});
    raw_pointer_export.raw_instructions.front().pcode.operations.push_back(
        PcodeOp{PcodeOpcode::load, StorageLocation{"unique", 0x60U, 8U},
                {StorageLocation{"const", 0x1FDC8585040U, 8U}, StorageLocation{"register", 8U, 8U}},
                AddressSpaceId{"ram"}, 4U, std::nullopt});
    const auto first_raw_pointer_export = create_function_graph_hypothesis_records(
        body, raw_pointer_export, "native-x64-test-config-v1", abi_spaces, convention_profiles);
    ASSERT_TRUE(first_raw_pointer_export)
        << (first_raw_pointer_export ? "" : first_raw_pointer_export.error().message);
    const auto normalized_raw_pointer_graph = decode_function_data_flow_graph_payload(
        first_raw_pointer_export->data_flow.identity.payload_key);
    ASSERT_TRUE(normalized_raw_pointer_graph)
        << (normalized_raw_pointer_graph ? "" : normalized_raw_pointer_graph.error().message);
    EXPECT_EQ(normalized_raw_pointer_graph->raw_low_pcode[1].operation.inputs.front().offset, 0x2000U)
        << "A real direct-call target remains an exact constant address";
    EXPECT_EQ(normalized_raw_pointer_graph->raw_low_pcode[2].operation.inputs.front().offset, 0U);
    EXPECT_EQ(normalized_raw_pointer_graph->raw_low_pcode[3].operation.inputs.front().offset, 0U);
    EXPECT_EQ(normalized_raw_pointer_graph->raw_low_pcode[4].operation.inputs.front().offset, 0U);
    raw_pointer_export.raw_instructions.front().pcode.operations[2].inputs.front().offset += 0x100000U;
    raw_pointer_export.raw_instructions.front().pcode.operations[3].inputs.front().offset += 0x100000U;
    raw_pointer_export.raw_instructions.front().pcode.operations[4].inputs.front().offset += 0x100000U;
    const auto repeated_raw_pointer_export = create_function_graph_hypothesis_records(
        body, raw_pointer_export, "native-x64-test-config-v1", abi_spaces, convention_profiles);
    ASSERT_TRUE(repeated_raw_pointer_export)
        << (repeated_raw_pointer_export ? "" : repeated_raw_pointer_export.error().message);
    EXPECT_EQ(first_raw_pointer_export->data_flow.id, repeated_raw_pointer_export->data_flow.id);
    EXPECT_EQ(first_raw_pointer_export->export_fingerprint, repeated_raw_pointer_export->export_fingerprint);
    EXPECT_NE(first_raw_pointer_export->data_flow.id, first->data_flow.id)
        << "Additional stable raw operations still contribute to exact graph identity";
    auto dead_iop_value = decompilation;
    dead_iop_value.varnode_provenance.push_back(
        {10U, "iop", 0x1FDC19BFA60U, 8U, std::nullopt, {}, {}, 43U});
    const auto dead_iop_export = create_function_graph_hypothesis_records(
        body, dead_iop_value, "native-x64-test-config-v1", abi_spaces, convention_profiles);
    ASSERT_TRUE(dead_iop_export) << (dead_iop_export ? "" : dead_iop_export.error().message);
    const auto dead_iop_graph = decode_function_data_flow_graph_payload(dead_iop_export->data_flow.identity.payload_key);
    ASSERT_TRUE(dead_iop_graph) << (dead_iop_graph ? "" : dead_iop_graph.error().message);
    EXPECT_EQ(dead_iop_export->data_flow.id, first->data_flow.id);
    EXPECT_EQ(dead_iop_export->export_fingerprint, first->export_fingerprint);
    EXPECT_EQ(std::ranges::find(dead_iop_graph->values, 10U, &HighPcodeValue::id), dead_iop_graph->values.end())
        << "A dead native pseudo-value has no durable High-operation relation to preserve";
    const auto normalized_dfg = decode_function_data_flow_graph_payload(first->data_flow.identity.payload_key);
    ASSERT_TRUE(normalized_dfg);
    EXPECT_EQ(first->data_flow.identity.payload_key.find("\"referencedOperation\":null"), std::string::npos)
        << "An absent optional iop relation must not perturb the canonical payload or DFG identity";
    EXPECT_NE(first->data_flow.identity.payload_key.find("\"referencedOperation\":41"), std::string::npos)
        << "A real iop-to-operation relation must remain part of the canonical DFG proposition";
    for (const auto id : {5U, 6U, 7U}) {
        const auto value = std::ranges::find(normalized_dfg->values, id, &HighPcodeValue::id);
        ASSERT_NE(value, normalized_dfg->values.end());
        EXPECT_EQ(value->offset, 0U);
    }
    const auto normalized_load = std::ranges::find(normalized_dfg->operations, 42U, &HighPcodeOperation::id);
    ASSERT_NE(normalized_load, normalized_dfg->operations.end());
    ASSERT_TRUE(normalized_load->memory_space.has_value());
    EXPECT_EQ(normalized_load->memory_space->name(), "ram");
    const auto indirect_reference = std::ranges::find(normalized_dfg->values, 7U, &HighPcodeValue::id);
    ASSERT_NE(indirect_reference, normalized_dfg->values.end());
    EXPECT_EQ(indirect_reference->referenced_operation, 41U);
    auto changed_indirect_target = decompilation;
    auto indirect_value = std::ranges::find(changed_indirect_target.varnode_provenance, 7U,
                                            &DecompilationVarnodeProvenance::create_index);
    ASSERT_NE(indirect_value, changed_indirect_target.varnode_provenance.end());
    indirect_value->referenced_operation = 40U;
    const auto changed_iop_target_export = create_function_graph_hypothesis_records(
        body, changed_indirect_target, "native-x64-test-config-v1", abi_spaces, convention_profiles);
    ASSERT_TRUE(changed_iop_target_export)
        << (changed_iop_target_export ? "" : changed_iop_target_export.error().message);
    EXPECT_NE(first->data_flow.id, changed_iop_target_export->data_flow.id);
    auto changed_true_constant = decompilation;
    auto constant_value =
        std::ranges::find(changed_true_constant.varnode_provenance, 0U, &DecompilationVarnodeProvenance::create_index);
    ASSERT_NE(constant_value, changed_true_constant.varnode_provenance.end());
    ++constant_value->offset;
    const auto changed_constant_export = create_function_graph_hypothesis_records(
        body, changed_true_constant, "native-x64-test-config-v1", abi_spaces, convention_profiles);
    ASSERT_TRUE(changed_constant_export) << (changed_constant_export ? "" : changed_constant_export.error().message);
    EXPECT_NE(first->data_flow.id, changed_constant_export->data_flow.id);
    EXPECT_EQ(first->high_cfg.identity.subject, body.identity.subject);
    EXPECT_EQ(first->data_flow.identity.subject, body.identity.subject);
    EXPECT_EQ(first->high_cfg.identity.required_references, (std::vector<HypothesisId>{body.id}));
    EXPECT_EQ(first->data_flow.identity.required_references.size(), 2U);
    EXPECT_TRUE(std::ranges::find(first->data_flow.identity.required_references, body.id) !=
                first->data_flow.identity.required_references.end());
    EXPECT_TRUE(std::ranges::find(first->data_flow.identity.required_references, first->high_cfg.id) !=
                first->data_flow.identity.required_references.end());

    const auto restored_cfg = decode_high_control_flow_graph_payload(first->high_cfg.identity.payload_key);
    const auto restored_dfg = decode_function_data_flow_graph_payload(first->data_flow.identity.payload_key);
    ASSERT_TRUE(restored_cfg);
    ASSERT_TRUE(restored_dfg);
    ASSERT_EQ(restored_dfg->raw_low_pcode.size(), 2U);
    EXPECT_EQ(restored_dfg->raw_low_pcode.front().instruction_address, provider_instruction.key.address);
    EXPECT_EQ(restored_dfg->raw_low_pcode.front().operation.inputs.front().space.name(), "register");
    ASSERT_EQ(restored_dfg->abi_register_inputs.observations.size(), 1U);
    EXPECT_EQ(restored_dfg->abi_register_inputs.observations.front().entry_backed_pieces,
              (std::vector<StorageLocation>{{"register", 8U, 8U}}));
    ASSERT_EQ(restored_dfg->abi_register_inputs.call_boundaries.size(), 1U);
    EXPECT_EQ(restored_dfg->abi_register_inputs.call_boundaries.front().instruction_address,
              provider_instruction.key.address);
    EXPECT_EQ(restored_dfg->abi_register_inputs.call_boundaries.front().operation_ordinal, 1U);
    EXPECT_EQ(restored_dfg->abi_register_inputs.call_boundaries.front().entry_backed_pieces,
              (std::vector<StorageLocation>{{"register", 8U, 8U}}));
    EXPECT_TRUE(restored_dfg->abi_register_inputs.body_instructions_complete);
    ASSERT_EQ(restored_dfg->abi_register_inputs.convention_profiles.size(), 1U);
    EXPECT_EQ(restored_dfg->abi_register_inputs.convention_profiles.front(), fixture_profile);
    auto legacy_preserved_json = nlohmann::json::parse(first->data_flow.identity.payload_key);
    auto& legacy_profiles = legacy_preserved_json["abiRegisterInputs"]["conventionProfiles"];
    ASSERT_EQ(legacy_profiles.size(), 1U);
    legacy_profiles.front().erase("calleePreservedRegisters");
    const auto legacy_preserved = decode_function_data_flow_graph_payload(legacy_preserved_json.dump());
    ASSERT_TRUE(legacy_preserved) << (legacy_preserved ? "" : legacy_preserved.error().message);
    ASSERT_EQ(legacy_preserved->abi_register_inputs.convention_profiles.size(), 1U);
    EXPECT_TRUE(legacy_preserved->abi_register_inputs.convention_profiles.front().callee_preserved_registers.empty());
    ASSERT_EQ(restored_dfg->abi_register_inputs.register_slot_observations.size(), 2U);
    EXPECT_EQ(restored_dfg->abi_register_inputs.register_slot_observations[0].site,
              AbiRegisterSlotObservationSite::function_entry_input);
    EXPECT_EQ(restored_dfg->abi_register_inputs.register_slot_observations[1].site,
              AbiRegisterSlotObservationSite::call_argument);
    EXPECT_EQ(restored_dfg->abi_register_inputs.register_slot_observations[0].ordinal, 0U);
    EXPECT_EQ(restored_dfg->abi_register_inputs.register_slot_observations[1].ordinal, 0U);
    const auto abi_page =
        page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, first->data_flow.identity.payload_key,
                                      HighPcodeGraphSection::abi_register_inputs, 0U, 8U);
    ASSERT_TRUE(abi_page) << (abi_page ? "" : abi_page.error().message);
    ASSERT_EQ(abi_page->total_items, 1U);
    ASSERT_EQ(abi_page->items.size(), 1U);
    EXPECT_EQ(std::get<AbiRegisterInputObservation>(abi_page->items.front()),
              restored_dfg->abi_register_inputs.observations.front());
    const auto call_boundary_page =
        page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, first->data_flow.identity.payload_key,
                                      HighPcodeGraphSection::abi_call_boundaries, 0U, 8U);
    ASSERT_TRUE(call_boundary_page) << (call_boundary_page ? "" : call_boundary_page.error().message);
    ASSERT_EQ(call_boundary_page->total_items, 1U);
    ASSERT_EQ(call_boundary_page->items.size(), 1U);
    EXPECT_EQ(std::get<AbiCallBoundaryObservation>(call_boundary_page->items.front()),
              restored_dfg->abi_register_inputs.call_boundaries.front());
    const auto slot_page =
        page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, first->data_flow.identity.payload_key,
                                      HighPcodeGraphSection::abi_register_slots, 0U, 8U);
    ASSERT_TRUE(slot_page) << (slot_page ? "" : slot_page.error().message);
    ASSERT_EQ(slot_page->total_items, 2U);
    ASSERT_EQ(slot_page->items.size(), 2U);
    EXPECT_EQ(std::get<AbiRegisterSlotObservation>(slot_page->items.front()),
              restored_dfg->abi_register_inputs.register_slot_observations.front());
    auto unsupported_profile_reference = *restored_dfg;
    unsupported_profile_reference.abi_register_inputs.register_slot_observations.front().profile_id = "missing.v1";
    EXPECT_FALSE(encode_function_data_flow_graph_payload(unsupported_profile_reference));

    // Older payloads can omit this additive section while retaining the earlier register-input envelope.
    auto legacy_dfg_payload = nlohmann::json::parse(first->data_flow.identity.payload_key);
    legacy_dfg_payload["abiRegisterInputs"].erase("callBoundaries");
    legacy_dfg_payload["abiRegisterInputs"].erase("conventionMappingBudgetExceeded");
    legacy_dfg_payload["abiRegisterInputs"].erase("conventionProfiles");
    legacy_dfg_payload["abiRegisterInputs"].erase("registerSlotObservations");
    legacy_dfg_payload.erase("abiHighValueBindings");
    legacy_dfg_payload.erase("abiHighCallTargets");
    const auto legacy_dfg = decode_function_data_flow_graph_payload(legacy_dfg_payload.dump());
    ASSERT_TRUE(legacy_dfg) << (legacy_dfg ? "" : legacy_dfg.error().message);
    EXPECT_TRUE(legacy_dfg->abi_register_inputs.call_boundaries.empty());

    // A page row must point at a raw call operation, not merely any raw operation with a live register.
    auto mismatched_call_boundary = *restored_dfg;
    mismatched_call_boundary.abi_register_inputs.call_boundaries.front().operation_ordinal = 0U;
    EXPECT_FALSE(encode_function_data_flow_graph_payload(mismatched_call_boundary));
    EXPECT_EQ(restored_dfg->prototype_assumptions, decompilation.prototype_assumptions);
    auto changed_raw_input = decompilation;
    changed_raw_input.raw_instructions.front().pcode.operations.front().inputs.front().offset += 1U;
    const auto changed_raw_export = create_function_graph_hypothesis_records(
        body, changed_raw_input, "native-x64-test-config-v1", abi_spaces, convention_profiles);
    ASSERT_TRUE(changed_raw_export);
    EXPECT_EQ(first->high_cfg.id, changed_raw_export->high_cfg.id);
    EXPECT_NE(first->data_flow.id, changed_raw_export->data_flow.id);
    EXPECT_NE(first->export_fingerprint, changed_raw_export->export_fingerprint);
    auto changed_prototype_input = decompilation;
    changed_prototype_input.prototype_assumptions.front().prototype->calling_convention = "unprototyped";
    const auto changed_prototype_export = create_function_graph_hypothesis_records(
        body, changed_prototype_input, "native-x64-test-config-v1", abi_spaces, convention_profiles);
    ASSERT_TRUE(changed_prototype_export);
    EXPECT_EQ(first->high_cfg.id, changed_prototype_export->high_cfg.id);
    EXPECT_NE(first->data_flow.id, changed_prototype_export->data_flow.id);
    EXPECT_NE(first->export_fingerprint, changed_prototype_export->export_fingerprint);
    const auto changed_prototype_dfg =
        decode_function_data_flow_graph_payload(changed_prototype_export->data_flow.identity.payload_key);
    ASSERT_TRUE(changed_prototype_dfg);
    EXPECT_EQ(restored_dfg->abi_register_inputs, changed_prototype_dfg->abi_register_inputs);
    auto changed_variadic_input = decompilation;
    changed_variadic_input.prototype_assumptions.front().prototype->variadic = false;
    const auto changed_variadic_export = create_function_graph_hypothesis_records(
        body, changed_variadic_input, "native-x64-test-config-v1", abi_spaces, convention_profiles);
    ASSERT_TRUE(changed_variadic_export);
    EXPECT_EQ(first->high_cfg.id, changed_variadic_export->high_cfg.id);
    EXPECT_NE(first->data_flow.id, changed_variadic_export->data_flow.id);
    EXPECT_NE(first->export_fingerprint, changed_variadic_export->export_fingerprint);
    auto changed_indirect_storage = decompilation;
    changed_indirect_storage.prototype_assumptions.front().prototype->parameters.front().indirect_storage = false;
    const auto changed_indirect_export = create_function_graph_hypothesis_records(
        body, changed_indirect_storage, "native-x64-test-config-v1", abi_spaces, convention_profiles);
    ASSERT_TRUE(changed_indirect_export);
    EXPECT_EQ(first->high_cfg.id, changed_indirect_export->high_cfg.id);
    EXPECT_NE(first->data_flow.id, changed_indirect_export->data_flow.id);
    EXPECT_NE(first->export_fingerprint, changed_indirect_export->export_fingerprint);
    EXPECT_TRUE(validate_high_pcode_graph_bundle(*restored_cfg, *restored_dfg));

    auto corrupted_cfg_fingerprint = *restored_cfg;
    corrupted_cfg_fingerprint.export_fingerprint = std::string(64U, 'b');
    EXPECT_FALSE(validate_high_pcode_graph_bundle(corrupted_cfg_fingerprint, *restored_dfg));
    auto corrupted_dfg_fingerprint = *restored_dfg;
    corrupted_dfg_fingerprint.export_fingerprint = std::string(64U, 'c');
    EXPECT_FALSE(validate_high_pcode_graph_bundle(*restored_cfg, corrupted_dfg_fingerprint));

    // The checked-in text keeps producer churn, real graph changes, and legacy compatibility reviewable together.
    const auto legacy_cfg = make_merge_cfg();
    const auto legacy_merge_dfg = make_merge_dfg(legacy_cfg);
    const bool exact_rerun_reuses_both_ids =
        first->high_cfg.id == second->high_cfg.id && first->data_flow.id == second->data_flow.id;
    const bool producer_change_reuses_both_ids =
        first->high_cfg.id == changed_producer->high_cfg.id && first->data_flow.id == changed_producer->data_flow.id;
    const bool value_collection_order_is_canonical = first->data_flow.id == reordered_value_export->data_flow.id &&
                                                     first->export_fingerprint ==
                                                         reordered_value_export->export_fingerprint;
    const bool native_pointer_bit_changes_reuse_graph_ids =
        first->data_flow.id == transient_pointer_export->data_flow.id &&
        first->export_fingerprint == transient_pointer_export->export_fingerprint &&
        indirect_reference->referenced_operation == 41U &&
        first_raw_pointer_export->data_flow.id == repeated_raw_pointer_export->data_flow.id &&
        first_raw_pointer_export->export_fingerprint == repeated_raw_pointer_export->export_fingerprint;
    const bool unused_iop_values_are_excluded = dead_iop_export->data_flow.id == first->data_flow.id &&
                                                std::ranges::find(dead_iop_graph->values, 10U,
                                                                  &HighPcodeValue::id) == dead_iop_graph->values.end();
    const bool absent_optional_iop_relation_is_omitted =
        first->data_flow.identity.payload_key.find("\"referencedOperation\":null") == std::string::npos;
    const bool raw_evidence_change_keeps_cfg_and_changes_dfg = first->high_cfg.id == changed_raw_export->high_cfg.id &&
                                                               first->data_flow.id != changed_raw_export->data_flow.id;
    const bool legacy_shared_identity_remains_readable = production_accepts_graph_bundle(legacy_cfg, legacy_merge_dfg);
    const bool corrupted_content_ids_rejected =
        !validate_high_pcode_graph_bundle(corrupted_cfg_fingerprint, *restored_dfg) &&
        !validate_high_pcode_graph_bundle(*restored_cfg, corrupted_dfg_fingerprint);
    // Keep generated golden outcomes compact while making any failed invariant visible in the report diff.
    const auto mark = [](bool passed) { return passed ? "PASS" : "FAIL"; };
    std::ostringstream identity_report;
    identity_report
        << "# HYP-GRAPH-ID-01: semantic graph identity and producer provenance\n\n"
        << "The same function body can be exported by different native producer configurations. A CFG or DFG "
           "proposition is identified by its canonical graph content and exact mandatory owners; producer provenance "
           "remains on the supporting export recipe.\n\n"
        << "## Identity scenarios\n\n| Scenario | Observed contract | Result |\n|---|---|---|\n"
        << "| Repeat one exact body, CFG, DFG, and producer | Both proposition IDs remain stable | "
        << mark(exact_rerun_reuses_both_ids) << " |\n"
        << "| Reorder captured Varnodes while keeping their IDs | DFG values and export fingerprint remain stable | "
        << mark(value_collection_order_is_canonical) << " |\n"
        << "| Change producer configuration only | CFG and DFG IDs remain stable; export provenance changes | "
        << mark(producer_change_reuses_both_ids && first->export_fingerprint != changed_producer->export_fingerprint)
        << " |\n"
        << "| Change native iop/fspec/memory-space pointer bits in High and raw Low P-Code only | DFG ID and export "
           "provenance remain stable; iop target is retained by stable operation ID | "
        << mark(native_pointer_bit_changes_reuse_graph_ids)
        << " |\n"
        << "| Add an unreferenced native iop pseudo-value | No dangling operation pointer enters durable DFG identity | "
        << mark(unused_iop_values_are_excluded) << " |\n"
        << "| Add an optional iop relation field without a target | Existing canonical DFG bytes and IDs remain unchanged | "
        << mark(absent_optional_iop_relation_is_omitted) << " |\n"
        << "| Change only raw/DFG evidence | CFG ID remains stable and DFG ID changes | "
        << mark(raw_evidence_change_keeps_cfg_and_changes_dfg) << " |\n\n"
        << "## Compatibility and corruption checks\n\n"
        << "| Check | Expected | Result |\n|---|---|---|\n"
        << "| Historical shared CFG/DFG export fingerprint | Decodes and validates | "
        << mark(legacy_shared_identity_remains_readable) << " |\n"
        << "| Forged CFG or DFG content fingerprint | Rejected against canonical rows | "
        << mark(corrupted_content_ids_rejected) << " |\n\n"
        << "## Interpretation\n\n"
        << "Graph IDs distinguish changed graph propositions while ignoring producer-only variation and native "
           "process-pointer noise. The "
           "producer-qualified export fingerprint remains distinct so independent supporting analyses remain visible. "
           "Historical records are read through their shared fingerprint and are not rewritten or deleted by this "
           "identity change.\n";
    const std::string rendered_identity_report = identity_report.str();
    const auto identity_write_error = write_graph_identity_report(rendered_identity_report);
    ASSERT_FALSE(identity_write_error) << identity_write_error.value_or("");
    const auto expected_identity_report = read_graph_identity_report();
    ASSERT_TRUE(expected_identity_report) << "Missing reviewed core graph identity report baseline";
    EXPECT_EQ(rendered_identity_report, *expected_identity_report);
}

/// Verifies byte intersections create multiple exact High uses without collapsing slot, operation, or operand identity.
TEST(AbiHighValueBinding, PreservesAmbiguityAndSkipsTheCallTargetOperand) {
    const auto graph = make_abi_high_value_candidate_graph();
    ASSERT_TRUE(graph) << (graph ? "" : graph.error().message);
    const auto payload = decode_function_data_flow_graph_payload(graph->data_flow.identity.payload_key);
    ASSERT_TRUE(payload) << (payload ? "" : payload.error().message);

    ASSERT_EQ(payload->abi_high_value_binding_rule_version, abi_high_value_candidate_rule_version);
    ASSERT_EQ(payload->abi_register_inputs.register_slot_observations.size(), 2U);
    ASSERT_EQ(payload->abi_high_value_candidates.size(), 7U);
    EXPECT_EQ(payload->abi_high_value_unmatched_slot_observation_count, 0U);
    EXPECT_FALSE(payload->abi_high_value_binding_budget_exceeded);

    auto slot_one_call_uses = payload->abi_high_value_candidates | std::views::filter([](const auto& candidate) {
                                  return candidate.slot_observation_index == 1U && candidate.high_operation_id == 41U;
                              });
    std::vector<std::pair<std::uint32_t, std::uint32_t>> call_operands;
    for (const auto& candidate : slot_one_call_uses)
        call_operands.emplace_back(candidate.input_ordinal, candidate.high_value_id);
    EXPECT_EQ(call_operands, (std::vector<std::pair<std::uint32_t, std::uint32_t>>{{1U, 1U}, {2U, 2U}}));

    const auto partial_value = std::ranges::find_if(payload->abi_high_value_candidates, [](const auto& candidate) {
        return candidate.slot_observation_index == 0U && candidate.high_operation_id == 40U &&
               candidate.input_ordinal == 0U;
    });
    ASSERT_NE(partial_value, payload->abi_high_value_candidates.end());
    EXPECT_EQ(partial_value->matched_storage_pieces, (std::vector<StorageLocation>{{"register", 8U, 4U}}));

    const auto page =
        page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, graph->data_flow.identity.payload_key,
                                      HighPcodeGraphSection::abi_high_value_candidates, 0U, 16U);
    ASSERT_TRUE(page) << (page ? "" : page.error().message);
    ASSERT_EQ(page->total_items, payload->abi_high_value_candidates.size());
    ASSERT_EQ(page->items.size(), payload->abi_high_value_candidates.size());
    EXPECT_EQ(std::get<AbiHighValueCandidate>(page->items[5U]), payload->abi_high_value_candidates[5U]);

    // A candidate cannot be redirected to the call destination operand even when its storage overlaps the slot.
    auto target_as_argument = *payload;
    const auto target_candidate =
        std::ranges::find_if(target_as_argument.abi_high_value_candidates, [](const auto& candidate) {
            return candidate.slot_observation_index == 1U && candidate.high_operation_id == 41U;
        });
    ASSERT_NE(target_candidate, target_as_argument.abi_high_value_candidates.end());
    target_candidate->input_ordinal = 0U;
    EXPECT_FALSE(encode_function_data_flow_graph_payload(target_as_argument));

    // Each row must retain the complete intersection, preventing a payload from hiding overlapping bytes.
    auto truncated_bytes = *payload;
    truncated_bytes.abi_high_value_candidates.front().matched_storage_pieces.front().size = 1U;
    EXPECT_FALSE(encode_function_data_flow_graph_payload(truncated_bytes));
}

/// Verifies missing matches and resource cutoffs remain explicit unknowns, and legacy payloads report no pass version.
TEST(AbiHighValueBinding, EmptyAndBudgetLimitedResultsRemainInconclusive) {
    const auto graph = make_abi_high_value_candidate_graph();
    ASSERT_TRUE(graph) << (graph ? "" : graph.error().message);
    const auto restored = decode_function_data_flow_graph_payload(graph->data_flow.identity.payload_key);
    ASSERT_TRUE(restored) << (restored ? "" : restored.error().message);

    auto no_same_instruction_uses = *restored;
    for (auto& operation : no_same_instruction_uses.operations)
        operation.address = 0x1010U;
    ASSERT_TRUE(derive_abi_high_value_candidates(no_same_instruction_uses));
    EXPECT_TRUE(no_same_instruction_uses.abi_high_value_candidates.empty());
    EXPECT_EQ(no_same_instruction_uses.abi_high_value_unmatched_slot_observation_count, 2U);
    EXPECT_FALSE(no_same_instruction_uses.abi_high_value_binding_budget_exceeded);
    const auto no_match_encoded = encode_function_data_flow_graph_payload(no_same_instruction_uses);
    ASSERT_TRUE(no_match_encoded) << (no_match_encoded ? "" : no_match_encoded.error().message);
    const auto no_match_restored = decode_function_data_flow_graph_payload(*no_match_encoded);
    ASSERT_TRUE(no_match_restored);
    EXPECT_EQ(no_match_restored->abi_high_value_unmatched_slot_observation_count, 2U);

    auto bounded = *restored;
    ASSERT_TRUE(derive_abi_high_value_candidates(bounded, AbiHighValueBindingLimits{1U, 100U}));
    EXPECT_TRUE(bounded.abi_high_value_candidates.empty());
    EXPECT_EQ(bounded.abi_high_value_unmatched_slot_observation_count, 0U);
    EXPECT_TRUE(bounded.abi_high_value_binding_budget_exceeded);
    const auto bounded_encoded = encode_function_data_flow_graph_payload(bounded);
    ASSERT_TRUE(bounded_encoded) << (bounded_encoded ? "" : bounded_encoded.error().message);
    const auto bounded_restored = decode_function_data_flow_graph_payload(*bounded_encoded);
    ASSERT_TRUE(bounded_restored);
    EXPECT_TRUE(bounded_restored->abi_high_value_binding_budget_exceeded);

    // A legacy payload has no association version, so an empty page cannot be mistaken for a completed empty pass.
    auto legacy_json = nlohmann::json::parse(*no_match_encoded);
    legacy_json.erase("abiHighValueBindings");
    const auto legacy = decode_function_data_flow_graph_payload(legacy_json.dump());
    ASSERT_TRUE(legacy) << (legacy ? "" : legacy.error().message);
    EXPECT_TRUE(legacy->abi_high_value_binding_rule_version.empty());
    EXPECT_TRUE(legacy->abi_high_value_candidates.empty());
}

/// Bundles the exact caller, direct target body, and two local graphs used by endpoint-binding tests.
struct AbiCallEndpointFixture final {
    /// Stable caller body record owning the direct call and its candidate High values.
    HypothesisRecord caller_body_record;
    /// Decoded caller body interval used to validate callsite ownership.
    FunctionBodyHypothesisPayload caller_body;
    /// Stable caller graph record named by the direct call target relation.
    HypothesisRecord caller_data_flow_record;
    /// Caller DFG with one exact direct target and call-argument ABI uses.
    FunctionDataFlowGraphPayload caller_graph;
    /// Stable callee body candidate named by the caller's direct constant target.
    HypothesisRecord callee_body_record;
    /// Decoded callee body interval defining the target entry.
    FunctionBodyHypothesisPayload callee_body;
    /// Callee DFG with entry-backed ABI input values and no caller callsite dependencies.
    FunctionDataFlowGraphPayload callee_graph;
    /// Exact direct target interpretation used as the join key between the independent graphs.
    CallTargetHypothesisPayload call_target;
};

/// Builds caller and callee graph slices whose split High values overlap one exact integer ABI slot.
/// @return A validated direct-call join fixture, or the first deterministic graph/body codec diagnostic.
Result<AbiCallEndpointFixture> make_abi_call_endpoint_fixture() {
    auto graph_records = make_abi_high_value_candidate_graph();
    if (!graph_records)
        return std::unexpected(graph_records.error());
    auto caller_graph = decode_function_data_flow_graph_payload(graph_records->data_flow.identity.payload_key);
    if (!caller_graph)
        return std::unexpected(caller_graph.error());
    for (auto& profile : caller_graph->abi_register_inputs.convention_profiles)
        profile.return_register_slots.push_back(
            AbiRegisterSlot{0U, AbiValueClass::integer_or_pointer, StorageLocation{"register", 0U, 8U}});
    const auto caller_body_record = make_body_record();
    auto caller_body = decode_function_body_hypothesis_payload(caller_body_record.identity.payload_key);
    if (!caller_body)
        return std::unexpected(caller_body.error());

    // Replace only the call target value with the full direct constant; argument values and their slot bytes remain
    // unchanged so the same call operation can exercise both target and argument identity rules.
    caller_graph->values.front().address_space = "const";
    caller_graph->values.front().offset = 0x2000U;
    if (const auto derived = derive_abi_high_value_candidates(*caller_graph); !derived)
        return std::unexpected(derived.error());
    if (const auto derived = derive_abi_high_call_target_candidates(*caller_graph); !derived)
        return std::unexpected(derived.error());
    if (caller_graph->abi_high_call_target_candidates.size() != 1U)
        return std::unexpected(Error::make(DiagnosticCode::resource_mismatch,
                                           "The endpoint fixture did not produce one exact direct call target"));

    const auto callee_entry = Address{AddressSpaceId{"ram"}, 0x2000U};
    auto callee_body = make_abi_candidate_body(callee_entry.offset, 1U);
    const auto encoded_callee_body = encode_function_body_hypothesis_payload(callee_body);
    if (!encoded_callee_body)
        return std::unexpected(encoded_callee_body.error());
    const auto callee_body_record =
        HypothesisRecord::create(HypothesisIdentity{"FunctionBodyHypothesis.v1",
                                                    function_body_subject("fixture-resource", callee_entry),
                                                    *encoded_callee_body,
                                                    ScopeRef{"resource:fixture-resource"},
                                                    {}});

    // Reuse the split entry-value graph shape at the callee address, while removing the caller-only call operation.
    auto callee_graph = *caller_graph;
    std::erase_if(callee_graph.operations, [](const auto& operation) { return operation.id == 41U; });
    std::erase_if(callee_graph.raw_low_pcode,
                  [](const auto& raw) { return raw.operation.opcode == PcodeOpcode::call; });
    for (auto& operation : callee_graph.operations)
        operation.address = callee_entry.offset;
    for (auto& raw : callee_graph.raw_low_pcode)
        raw.instruction_address = callee_entry;
    for (auto& instruction : callee_graph.instruction_provenance) {
        instruction.address = callee_entry.offset;
        std::erase(instruction.pcode_operations, std::uint64_t{41U});
    }
    std::erase_if(callee_graph.abi_register_inputs.register_slot_observations,
                  [](const auto& slot) { return slot.site == AbiRegisterSlotObservationSite::call_argument; });
    for (auto& slot : callee_graph.abi_register_inputs.register_slot_observations)
        slot.instruction_address = callee_entry;
    for (auto& observation : callee_graph.abi_register_inputs.observations)
        observation.instruction_address = callee_entry;
    callee_graph.abi_register_inputs.call_boundaries.clear();
    if (const auto derived = derive_abi_high_value_candidates(callee_graph); !derived)
        return std::unexpected(derived.error());
    if (const auto derived = derive_abi_high_call_target_candidates(callee_graph); !derived)
        return std::unexpected(derived.error());

    const auto& target_row = caller_graph->abi_high_call_target_candidates.front();
    const auto& raw_target = caller_graph->raw_low_pcode[target_row.raw_call_observation_index];
    const CallTargetHypothesisPayload call_target{caller_body_record.id,
                                                  graph_records->data_flow.id,
                                                  raw_target.instruction_address,
                                                  target_row.raw_call_observation_index,
                                                  target_row.high_operation_id,
                                                  target_row.high_target_value_id,
                                                  CallTargetKind::direct,
                                                  callee_entry,
                                                  callee_body_record.id,
                                                  target_row.matched_storage_pieces,
                                                  std::string{direct_call_target_rule_version}};
    return AbiCallEndpointFixture{caller_body_record, *caller_body,           graph_records->data_flow, *caller_graph,
                                  callee_body_record, std::move(callee_body), std::move(callee_graph),  call_target};
}

/// Adds one exact CALL output and one matching raw/High RETURN value to the direct-call ABI fixture.
/// @return Graph pair whose scalar integer/pointer result uses register bytes zero through seven.
Result<AbiCallEndpointFixture> make_abi_call_return_endpoint_fixture() {
    auto fixture = make_abi_call_endpoint_fixture();
    if (!fixture)
        return std::unexpected(fixture.error());
    auto caller_call = std::ranges::find(fixture->caller_graph.operations, fixture->call_target.high_operation_id,
                                         &HighPcodeOperation::id);
    if (caller_call == fixture->caller_graph.operations.end())
        return std::unexpected(
            Error::make(DiagnosticCode::resource_mismatch, "The return fixture lost its exact High CALL operation"));
    caller_call->output_value = 4U;
    fixture->caller_graph.values.push_back(HighPcodeValue{4U, "register", 0U, 8U, caller_call->id, "callResult"});

    const Address return_site = fixture->callee_body.entry;
    fixture->callee_graph.values.push_back(HighPcodeValue{4U, "const", 0U, 8U, std::nullopt, "returnTarget"});
    fixture->callee_graph.values.push_back(HighPcodeValue{5U, "register", 0U, 8U, std::nullopt, "returnedValue"});
    fixture->callee_graph.operations.push_back(
        HighPcodeOperation{.id = 55U,
                           .opcode = "RETURN",
                           .opcode_value = std::to_underlying(PcodeOpcode::return_op),
                           .address_space = std::string{return_site.space.name()},
                           .address = return_site.offset,
                           .output_value = std::nullopt,
                           .input_values = {4U, 5U}});
    fixture->callee_graph.raw_low_pcode.push_back(RawLowPcodeOperationObservation{
        return_site, 1U,
        PcodeOp{
            PcodeOpcode::return_op, std::nullopt, {StorageLocation{"const", 0U, 8U}}, std::nullopt, 1U, std::nullopt}});
    if (fixture->callee_graph.instruction_provenance.empty())
        return std::unexpected(
            Error::make(DiagnosticCode::resource_mismatch, "The return fixture lacks callee instruction provenance"));
    fixture->callee_graph.instruction_provenance.front().pcode_operations.push_back(55U);
    return fixture;
}

/// Verifies exact return-register overlap, raw RETURN ownership, incomplete output, profile mismatch, and hard bounds.
TEST(AbiCallReturnEndpointBinding, MatchesExactCallOutputToReturnUsesAndKeepsUnknownOutcomesConservative) {
    const auto fixture = make_abi_call_return_endpoint_fixture();
    ASSERT_TRUE(fixture) << (fixture ? "" : fixture.error().message);
    const auto derived = derive_abi_call_return_endpoint_bindings(
        fixture->call_target, fixture->caller_body_record.id, fixture->caller_body, fixture->caller_graph,
        fixture->callee_body_record.id, fixture->callee_body, fixture->callee_graph);
    ASSERT_TRUE(derived) << (derived ? "" : derived.error().message);
    ASSERT_TRUE(derived->evidence_complete);
    ASSERT_FALSE(derived->budget_exceeded);
    ASSERT_EQ(derived->candidates.size(), 1U);
    EXPECT_EQ(derived->candidates.front().caller_operation_id, fixture->call_target.high_operation_id);
    EXPECT_EQ(derived->candidates.front().caller_output_value_id, 4U);
    EXPECT_EQ(derived->candidates.front().callee_raw_return_observation_index, 1U);
    EXPECT_EQ(derived->candidates.front().callee_return_operation_id, 55U);
    EXPECT_EQ(derived->candidates.front().callee_return_input_ordinal, 1U);
    EXPECT_EQ(derived->candidates.front().callee_return_value_id, 5U);
    EXPECT_EQ(derived->candidates.front().matched_storage_pieces, (std::vector<StorageLocation>{{"register", 0U, 8U}}));

    // A missing High CALL output cannot distinguish void, no-return, unknown, and prototype-suppressed cases.
    auto output_missing = fixture->caller_graph;
    auto missing_call =
        std::ranges::find(output_missing.operations, fixture->call_target.high_operation_id, &HighPcodeOperation::id);
    ASSERT_NE(missing_call, output_missing.operations.end());
    missing_call->output_value.reset();
    const auto incomplete = derive_abi_call_return_endpoint_bindings(
        fixture->call_target, fixture->caller_body_record.id, fixture->caller_body, output_missing,
        fixture->callee_body_record.id, fixture->callee_body, fixture->callee_graph);
    ASSERT_TRUE(incomplete);
    EXPECT_FALSE(incomplete->evidence_complete);
    EXPECT_TRUE(incomplete->candidates.empty());

    // Different exact compiler-profile identities suppress a link without claiming that no return exists.
    auto mismatched_profile = fixture->callee_graph;
    mismatched_profile.abi_register_inputs.convention_profiles.front().id = "different-return-profile.v1";
    const auto mismatch = derive_abi_call_return_endpoint_bindings(
        fixture->call_target, fixture->caller_body_record.id, fixture->caller_body, fixture->caller_graph,
        fixture->callee_body_record.id, fixture->callee_body, mismatched_profile);
    ASSERT_TRUE(mismatch);
    EXPECT_TRUE(mismatch->evidence_complete);
    EXPECT_TRUE(mismatch->candidates.empty());

    // A captured graph can contain no raw return-site association; an empty result is still not a void-type claim.
    auto return_site_absent = fixture->callee_graph;
    std::erase_if(return_site_absent.raw_low_pcode,
                  [](const auto& raw) { return raw.operation.opcode == PcodeOpcode::return_op; });
    const auto no_raw_return = derive_abi_call_return_endpoint_bindings(
        fixture->call_target, fixture->caller_body_record.id, fixture->caller_body, fixture->caller_graph,
        fixture->callee_body_record.id, fixture->callee_body, return_site_absent);
    ASSERT_TRUE(no_raw_return);
    EXPECT_TRUE(no_raw_return->evidence_complete);
    EXPECT_TRUE(no_raw_return->candidates.empty());

    // Overlapping class alternatives stay explicit; exhausting the pair cap removes every partial row.
    auto caller_alternatives = fixture->caller_graph;
    auto callee_alternatives = fixture->callee_graph;
    caller_alternatives.abi_register_inputs.convention_profiles.front().return_register_slots.push_back(
        AbiRegisterSlot{0U, AbiValueClass::floating_point, StorageLocation{"register", 0U, 8U}});
    callee_alternatives.abi_register_inputs.convention_profiles.front().return_register_slots.push_back(
        AbiRegisterSlot{0U, AbiValueClass::floating_point, StorageLocation{"register", 0U, 8U}});
    const auto bounded = derive_abi_call_return_endpoint_bindings(
        fixture->call_target, fixture->caller_body_record.id, fixture->caller_body, caller_alternatives,
        fixture->callee_body_record.id, fixture->callee_body, callee_alternatives,
        AbiCallReturnEndpointBindingLimits{1U, 8U});
    ASSERT_TRUE(bounded);
    EXPECT_TRUE(bounded->budget_exceeded);
    EXPECT_FALSE(bounded->evidence_complete);
    EXPECT_TRUE(bounded->candidates.empty());
}

/// Verifies canonical owner closure and graph-based rejection after a return operand changes.
TEST(AbiCallReturnEndpointBinding, CanonicallyPersistsAndRederivesExactReturnOwnership) {
    const auto fixture = make_abi_call_return_endpoint_fixture();
    ASSERT_TRUE(fixture) << (fixture ? "" : fixture.error().message);
    const auto derived = derive_abi_call_return_endpoint_bindings(
        fixture->call_target, fixture->caller_body_record.id, fixture->caller_body, fixture->caller_graph,
        fixture->callee_body_record.id, fixture->callee_body, fixture->callee_graph);
    ASSERT_TRUE(derived);
    ASSERT_EQ(derived->candidates.size(), 1U);
    const auto target =
        create_call_target_hypothesis_record(fixture->call_target, ScopeRef{"resource:fixture-resource"});
    ASSERT_TRUE(target) << (target ? "" : target.error().message);
    const AbiCallReturnEndpointBindingHypothesisPayload payload{target->id,
                                                                fixture->caller_body_record.id,
                                                                fixture->caller_data_flow_record.id,
                                                                fixture->callee_body_record.id,
                                                                HypothesisId{"callee-return-data-flow-fixture"},
                                                                derived->candidates.front(),
                                                                std::string{abi_call_return_endpoint_rule_version}};
    const auto encoded = encode_abi_call_return_endpoint_hypothesis_payload(payload);
    ASSERT_TRUE(encoded) << (encoded ? "" : encoded.error().message);
    const auto decoded = decode_abi_call_return_endpoint_hypothesis_payload(*encoded);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
    EXPECT_EQ(*decoded, payload);
    const auto record =
        create_abi_call_return_endpoint_hypothesis_record(payload, ScopeRef{"resource:fixture-resource"});
    ASSERT_TRUE(record) << (record ? "" : record.error().message);
    EXPECT_EQ(record->identity.kind, abi_call_return_endpoint_hypothesis_kind);
    EXPECT_EQ(record->identity.required_references, abi_call_return_endpoint_required_references(payload));
    EXPECT_EQ(record->identity.subject, abi_call_return_endpoint_subject(target->id, payload.candidate));
    ASSERT_TRUE(validate_abi_call_return_endpoint_hypothesis_against_graphs(
        payload, target->id, fixture->call_target, fixture->caller_body_record.id, fixture->caller_data_flow_record.id,
        fixture->caller_body, fixture->caller_graph, fixture->callee_body_record.id,
        HypothesisId{"callee-return-data-flow-fixture"}, fixture->callee_body, fixture->callee_graph));

    auto changed_graph = fixture->callee_graph;
    auto return_operation = std::ranges::find(changed_graph.operations, 55U, &HighPcodeOperation::id);
    ASSERT_NE(return_operation, changed_graph.operations.end());
    return_operation->input_values[1U] = 4U;
    EXPECT_FALSE(validate_abi_call_return_endpoint_hypothesis_against_graphs(
        payload, target->id, fixture->call_target, fixture->caller_body_record.id, fixture->caller_data_flow_record.id,
        fixture->caller_body, fixture->caller_graph, fixture->callee_body_record.id,
        HypothesisId{"callee-return-data-flow-fixture"}, fixture->callee_body, changed_graph));
}

/// Verifies one direct-call ABI position yields only the byte-matched caller/callee High-value alternatives.
TEST(AbiCallEndpointBinding, PreservesExactArgumentAndEntryUseAlternativesWithoutAssertingTypeEquality) {
    const auto fixture = make_abi_call_endpoint_fixture();
    ASSERT_TRUE(fixture) << (fixture ? "" : fixture.error().message);

    const auto bindings = derive_abi_call_endpoint_bindings(
        fixture->call_target, fixture->caller_body_record.id, fixture->caller_body, fixture->caller_graph,
        fixture->callee_body_record.id, fixture->callee_body, fixture->callee_graph);
    ASSERT_TRUE(bindings) << (bindings ? "" : bindings.error().message);
    ASSERT_FALSE(bindings->budget_exceeded);
    EXPECT_TRUE(bindings->evidence_complete);
    EXPECT_EQ(bindings->unmatched_caller_argument_count, 0U);
    ASSERT_EQ(bindings->candidates.size(), 2U);
    EXPECT_EQ(bindings->candidates[0U].caller_input_ordinal, 1U);
    EXPECT_EQ(bindings->candidates[0U].caller_value_id, 1U);
    EXPECT_EQ(bindings->candidates[0U].callee_value_id, 1U);
    EXPECT_EQ(bindings->candidates[0U].matched_storage_pieces, (std::vector<StorageLocation>{{"register", 8U, 4U}}));
    EXPECT_EQ(bindings->candidates[1U].caller_input_ordinal, 2U);
    EXPECT_EQ(bindings->candidates[1U].caller_value_id, 2U);
    EXPECT_EQ(bindings->candidates[1U].callee_value_id, 2U);
    EXPECT_EQ(bindings->candidates[1U].matched_storage_pieces, (std::vector<StorageLocation>{{"register", 12U, 4U}}));

    // The result carries only ABI endpoint correspondence; it never creates a SameType proposition from storage.
    EXPECT_EQ(bindings->candidates[0U].profile_id, "candidate-fixture.v1");
    EXPECT_EQ(bindings->candidates[0U].ordinal, 0U);
    EXPECT_EQ(bindings->candidates[0U].value_class, AbiValueClass::integer_or_pointer);
}

/// Verifies endpoint-rooted accesses preserve fixed offsets, scaled index terms, unresolved sites, and all-or-nothing limits.
TEST(AbiCallEndpointFieldAccess, MatchesExactEntryValueAndKeepsAddressUncertaintyExplicit) {
    const auto fixture = make_abi_call_endpoint_fixture();
    ASSERT_TRUE(fixture) << (fixture ? "" : fixture.error().message);
    const auto bindings = derive_abi_call_endpoint_bindings(
        fixture->call_target, fixture->caller_body_record.id, fixture->caller_body, fixture->caller_graph,
        fixture->callee_body_record.id, fixture->callee_body, fixture->callee_graph);
    ASSERT_TRUE(bindings) << (bindings ? "" : bindings.error().message);
    ASSERT_FALSE(bindings->candidates.empty());

    const auto call_target_record =
        create_call_target_hypothesis_record(fixture->call_target, ScopeRef{"resource:fixture-resource"});
    ASSERT_TRUE(call_target_record) << (call_target_record ? "" : call_target_record.error().message);
    const HypothesisId callee_graph_id{"callee-data-flow-fixture"};
    AbiCallEndpointBindingHypothesisPayload endpoint{call_target_record->id,
                                                     fixture->caller_body_record.id,
                                                     fixture->caller_data_flow_record.id,
                                                     fixture->callee_body_record.id,
                                                     callee_graph_id,
                                                     bindings->candidates.front(),
                                                     std::string{abi_call_endpoint_rule_version}};
    const auto endpoint_record =
        create_abi_call_endpoint_hypothesis_record(endpoint, ScopeRef{"resource:fixture-resource"});
    ASSERT_TRUE(endpoint_record) << (endpoint_record ? "" : endpoint_record.error().message);

    auto graph = fixture->callee_graph;
    const auto base_value = std::ranges::find(graph.values, endpoint.candidate.callee_value_id, &HighPcodeValue::id);
    ASSERT_NE(base_value, graph.values.end());
    const auto base_width = base_value->width_bytes;
    graph.values.push_back(HighPcodeValue{70U, "const", 0x20U, base_width, std::nullopt, {}});
    graph.values.push_back(HighPcodeValue{71U, "unique", 0x80U, base_width, std::nullopt, {}});
    graph.values.push_back(HighPcodeValue{72U, "unique", 0x90U, base_width, 60U, {}});
    graph.values.push_back(HighPcodeValue{73U, "unique", 0xa0U, 4U, 61U, {}});
    graph.values.push_back(HighPcodeValue{74U, "unique", 0xb0U, base_width, 62U, {}});
    graph.values.push_back(HighPcodeValue{75U, "unique", 0xc0U, 4U, 64U, {}});
    // This exact chain spells p + 0x20 + index * 4; only p is the endpoint base, while the index remains evidence.
    graph.values.push_back(HighPcodeValue{76U, "register", 0x20U, base_width, std::nullopt, "index"});
    graph.values.push_back(HighPcodeValue{77U, "const", 4U, base_width, std::nullopt, {}});
    graph.values.push_back(HighPcodeValue{78U, "unique", 0xd0U, base_width, 65U, {}});
    graph.values.push_back(HighPcodeValue{79U, "unique", 0xe0U, base_width, 66U, {}});
    graph.values.push_back(HighPcodeValue{80U, "unique", 0xf0U, base_width, 67U, {}});
    graph.values.push_back(HighPcodeValue{81U, "unique", 0x100U, 4U, 68U, {}});
    graph.operations.push_back(HighPcodeOperation{60U,
                                                  "INT_ADD",
                                                  std::to_underlying(PcodeOpcode::int_add),
                                                  "ram",
                                                  0x2010U,
                                                  72U,
                                                  {endpoint.candidate.callee_value_id, 70U},
                                                  std::nullopt,
                                                  {},
                                                  {},
                                                  std::nullopt});
    graph.operations.push_back(HighPcodeOperation{61U,
                                                  "LOAD",
                                                  std::to_underlying(PcodeOpcode::load),
                                                  "ram",
                                                  0x2011U,
                                                  73U,
                                                  {0U, 72U},
                                                  std::nullopt,
                                                  {},
                                                  {},
                                                  AddressSpaceId{"ram"}});
    graph.operations.push_back(HighPcodeOperation{62U,
                                                  "INT_ADD",
                                                  std::to_underlying(PcodeOpcode::int_add),
                                                  "ram",
                                                  0x2012U,
                                                  74U,
                                                  {endpoint.candidate.callee_value_id, 71U},
                                                  std::nullopt,
                                                  {},
                                                  {},
                                                  std::nullopt});
    graph.operations.push_back(HighPcodeOperation{63U,
                                                  "STORE",
                                                  std::to_underlying(PcodeOpcode::store),
                                                  "ram",
                                                  0x2013U,
                                                  std::nullopt,
                                                  {0U, 74U, endpoint.candidate.callee_value_id},
                                                  std::nullopt,
                                                  {},
                                                  {},
                                                  AddressSpaceId{"ram"}});
    graph.operations.push_back(HighPcodeOperation{64U,
                                                  "LOAD",
                                                  std::to_underlying(PcodeOpcode::load),
                                                  "ram",
                                                  0x2014U,
                                                  75U,
                                                  {0U, 99U},
                                                  std::nullopt,
                                                  {},
                                                  {},
                                                  AddressSpaceId{"ram"}});
    graph.operations.push_back(HighPcodeOperation{65U,
                                                  "INT_MULT",
                                                  std::to_underlying(PcodeOpcode::int_mult),
                                                  "ram",
                                                  0x2015U,
                                                  78U,
                                                  {76U, 77U},
                                                  std::nullopt,
                                                  {},
                                                  {},
                                                  std::nullopt});
    graph.operations.push_back(HighPcodeOperation{66U,
                                                  "INT_ADD",
                                                  std::to_underlying(PcodeOpcode::int_add),
                                                  "ram",
                                                  0x2016U,
                                                  79U,
                                                  {endpoint.candidate.callee_value_id, 70U},
                                                  std::nullopt,
                                                  {},
                                                  {},
                                                  std::nullopt});
    graph.operations.push_back(HighPcodeOperation{67U,
                                                  "INT_ADD",
                                                  std::to_underlying(PcodeOpcode::int_add),
                                                  "ram",
                                                  0x2017U,
                                                  80U,
                                                  {79U, 78U},
                                                  std::nullopt,
                                                  {},
                                                  {},
                                                  std::nullopt});
    graph.operations.push_back(HighPcodeOperation{68U,
                                                  "LOAD",
                                                  std::to_underlying(PcodeOpcode::load),
                                                  "ram",
                                                  0x2018U,
                                                  81U,
                                                  {0U, 80U},
                                                  std::nullopt,
                                                  {},
                                                  {},
                                                  AddressSpaceId{"ram"}});

    const auto observations = derive_abi_call_endpoint_field_accesses(endpoint_record->id, endpoint, graph, 8U);
    ASSERT_TRUE(observations) << (observations ? "" : observations.error().message);
    ASSERT_EQ(observations->candidates.size(), 3U);
    EXPECT_EQ(observations->candidates[0U].access_operation_id, 61U);
    EXPECT_EQ(observations->candidates[0U].direction, MemoryAccessDirection::read);
    EXPECT_EQ(observations->candidates[0U].fixed_field_offset_bytes, std::optional<std::int64_t>{0x20});
    EXPECT_EQ(observations->candidates[0U].access_width_bytes, std::optional<std::uint32_t>{4U});
    EXPECT_EQ(observations->candidates[1U].access_operation_id, 63U);
    EXPECT_EQ(observations->candidates[1U].direction, MemoryAccessDirection::write);
    EXPECT_FALSE(observations->candidates[1U].fixed_field_offset_bytes)
        << "An independent affine term means this write has no fixed endpoint-relative byte offset";
    EXPECT_EQ(observations->candidates[1U].address_expression.terms.size(), 2U);
    const auto& indexed_read = observations->candidates[2U];
    EXPECT_EQ(indexed_read.access_operation_id, 68U);
    EXPECT_EQ(indexed_read.access_width_bytes, std::optional<std::uint32_t>{4U});
    EXPECT_FALSE(indexed_read.fixed_field_offset_bytes)
        << "A dynamic address term cannot be promoted to an unconditional scalar offset";
    ASSERT_EQ(indexed_read.address_expression.displacement_bits, 0x20U);
    ASSERT_EQ(indexed_read.address_expression.terms.size(), 2U);
    const auto base_term = std::ranges::find(indexed_read.address_expression.terms,
                                             endpoint.candidate.callee_value_id, &MemoryExpressionTerm::value_id);
    ASSERT_NE(base_term, indexed_read.address_expression.terms.end());
    EXPECT_EQ(base_term->coefficient, 1U);
    const auto index_term = std::ranges::find(indexed_read.address_expression.terms, 76U,
                                              &MemoryExpressionTerm::value_id);
    ASSERT_NE(index_term, indexed_read.address_expression.terms.end());
    EXPECT_EQ(index_term->coefficient, 4U);
    EXPECT_EQ(index_term->atom_kind, MemoryExpressionAtomKind::value);
    EXPECT_EQ(observations->unresolved_address_access_count, 1U);
    EXPECT_FALSE(observations->evidence_complete);
    EXPECT_FALSE(observations->budget_exceeded);

    // A split integer fragment can still report a memory access, but it cannot stand in for the complete pointer slot.
    const auto partial_slot_type = derive_abi_call_endpoint_pointee_same_type(endpoint_record->id, endpoint, graph,
                                                                              ScopeRef{"resource:fixture-resource"});
    ASSERT_TRUE(partial_slot_type) << (partial_slot_type ? "" : partial_slot_type.error().message);
    EXPECT_FALSE(partial_slot_type->has_value())
        << "A partial four-byte overlap must remain an ABI observation without pointee SameType";

    const auto bounded = derive_abi_call_endpoint_field_accesses(endpoint_record->id, endpoint, graph, 1U);
    ASSERT_TRUE(bounded) << (bounded ? "" : bounded.error().message);
    EXPECT_TRUE(bounded->candidates.empty());
    EXPECT_TRUE(bounded->budget_exceeded);
    EXPECT_FALSE(bounded->evidence_complete);

    auto forged = endpoint;
    ++forged.candidate.callee_value_id;
    const auto rejected = derive_abi_call_endpoint_field_accesses(endpoint_record->id, forged, graph, 8U);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, DiagnosticCode::resource_mismatch);
    const auto invalid_limit = derive_abi_call_endpoint_field_accesses(endpoint_record->id, endpoint, graph, 0U);
    ASSERT_FALSE(invalid_limit);
    EXPECT_EQ(invalid_limit.error().code, DiagnosticCode::invalid_argument);
}

/// Verifies profile disagreement and bounded-search exhaustion never produce guessed endpoint links.
TEST(AbiCallEndpointBinding, KeepsMismatchesAndBudgetExhaustionInconclusive) {
    const auto fixture = make_abi_call_endpoint_fixture();
    ASSERT_TRUE(fixture) << (fixture ? "" : fixture.error().message);

    auto profile_mismatch = fixture->callee_graph;
    profile_mismatch.abi_register_inputs.register_slot_observations.front().profile_id = "different-profile.v1";
    const auto unmatched = derive_abi_call_endpoint_bindings(
        fixture->call_target, fixture->caller_body_record.id, fixture->caller_body, fixture->caller_graph,
        fixture->callee_body_record.id, fixture->callee_body, profile_mismatch);
    ASSERT_TRUE(unmatched) << (unmatched ? "" : unmatched.error().message);
    EXPECT_TRUE(unmatched->candidates.empty());
    EXPECT_EQ(unmatched->unmatched_caller_argument_count, 2U);
    EXPECT_FALSE(unmatched->budget_exceeded);

    const auto bounded =
        derive_abi_call_endpoint_bindings(fixture->call_target, fixture->caller_body_record.id, fixture->caller_body,
                                          fixture->caller_graph, fixture->callee_body_record.id, fixture->callee_body,
                                          fixture->callee_graph, AbiCallEndpointBindingLimits{1U, 100U});
    ASSERT_TRUE(bounded) << (bounded ? "" : bounded.error().message);
    EXPECT_TRUE(bounded->candidates.empty());
    EXPECT_EQ(bounded->unmatched_caller_argument_count, 0U);
    EXPECT_TRUE(bounded->budget_exceeded);
    EXPECT_FALSE(bounded->evidence_complete);

    auto legacy_callee = fixture->callee_graph;
    legacy_callee.abi_high_value_binding_rule_version.clear();
    legacy_callee.abi_high_value_candidates.clear();
    const auto legacy = derive_abi_call_endpoint_bindings(
        fixture->call_target, fixture->caller_body_record.id, fixture->caller_body, fixture->caller_graph,
        fixture->callee_body_record.id, fixture->callee_body, legacy_callee);
    ASSERT_TRUE(legacy) << (legacy ? "" : legacy.error().message);
    EXPECT_TRUE(legacy->candidates.empty());
    EXPECT_EQ(legacy->unmatched_caller_argument_count, 0U);
    EXPECT_FALSE(legacy->evidence_complete);
    EXPECT_FALSE(legacy->budget_exceeded);

    auto forged_target = fixture->call_target;
    forged_target.high_target_value_id += 99U;
    const auto rejected = derive_abi_call_endpoint_bindings(
        forged_target, fixture->caller_body_record.id, fixture->caller_body, fixture->caller_graph,
        fixture->callee_body_record.id, fixture->callee_body, fixture->callee_graph);
    EXPECT_FALSE(rejected);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, DiagnosticCode::resource_mismatch);
}

/// Verifies durable ABI endpoint payload identity and graph re-derivation reject changed use provenance.
TEST(AbiCallEndpointBinding, CanonicallyPersistsRequiredOwnersAndRejectsMutatedGraphUses) {
    const auto fixture = make_abi_call_endpoint_fixture();
    ASSERT_TRUE(fixture) << (fixture ? "" : fixture.error().message);
    const auto derived = derive_abi_call_endpoint_bindings(
        fixture->call_target, fixture->caller_body_record.id, fixture->caller_body, fixture->caller_graph,
        fixture->callee_body_record.id, fixture->callee_body, fixture->callee_graph);
    ASSERT_TRUE(derived) << (derived ? "" : derived.error().message);
    ASSERT_TRUE(derived->evidence_complete);
    ASSERT_FALSE(derived->candidates.empty());

    const auto call_target_record =
        create_call_target_hypothesis_record(fixture->call_target, ScopeRef{"resource:fixture-resource"});
    ASSERT_TRUE(call_target_record) << (call_target_record ? "" : call_target_record.error().message);
    const auto caller_data_flow_id = fixture->caller_data_flow_record.id;
    const HypothesisId callee_data_flow_id{"callee-data-flow-fixture"};
    const AbiCallEndpointBindingHypothesisPayload payload{call_target_record->id,
                                                          fixture->caller_body_record.id,
                                                          caller_data_flow_id,
                                                          fixture->callee_body_record.id,
                                                          callee_data_flow_id,
                                                          derived->candidates.front(),
                                                          std::string{abi_call_endpoint_rule_version}};

    const auto encoded = encode_abi_call_endpoint_hypothesis_payload(payload);
    ASSERT_TRUE(encoded) << (encoded ? "" : encoded.error().message);
    const auto decoded = decode_abi_call_endpoint_hypothesis_payload(*encoded);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message) << "\n" << *encoded;
    EXPECT_EQ(*decoded, payload);
    EXPECT_FALSE(decode_abi_call_endpoint_hypothesis_payload(*encoded + " "));

    const auto references = abi_call_endpoint_required_references(payload);
    ASSERT_EQ(references.size(), 5U);
    EXPECT_TRUE(std::ranges::is_sorted(references));
    const auto record = create_abi_call_endpoint_hypothesis_record(payload, ScopeRef{"resource:fixture-resource"});
    ASSERT_TRUE(record) << (record ? "" : record.error().message);
    EXPECT_EQ(record->identity.kind, abi_call_endpoint_hypothesis_kind);
    EXPECT_EQ(record->identity.subject,
              abi_call_endpoint_subject(call_target_record->id, payload.candidate.profile_id, payload.candidate.ordinal,
                                        payload.candidate.value_class));
    EXPECT_EQ(record->identity.required_references, references);

    EXPECT_TRUE(validate_abi_call_endpoint_hypothesis_against_graphs(
        payload, call_target_record->id, fixture->call_target, fixture->caller_body_record.id, caller_data_flow_id,
        fixture->caller_body, fixture->caller_graph, fixture->callee_body_record.id, callee_data_flow_id,
        fixture->callee_body, fixture->callee_graph));
    auto changed_use = payload;
    ++changed_use.candidate.callee_value_id;
    const auto forged = validate_abi_call_endpoint_hypothesis_against_graphs(
        changed_use, call_target_record->id, fixture->call_target, fixture->caller_body_record.id, caller_data_flow_id,
        fixture->caller_body, fixture->caller_graph, fixture->callee_body_record.id, callee_data_flow_id,
        fixture->callee_body, fixture->callee_graph);
    ASSERT_FALSE(forged);
    EXPECT_EQ(forged.error().code, DiagnosticCode::resource_mismatch);
}

/// Verifies direct and indirect raw calls bind only to matching High target operand zero with exact bytes.
TEST(AbiHighCallTargetBinding, DirectAndIndirectTargetsPreserveCallKindAndTargetUseIdentity) {
    const auto graph = make_abi_high_value_candidate_graph();
    ASSERT_TRUE(graph) << (graph ? "" : graph.error().message);
    const auto decoded = decode_function_data_flow_graph_payload(graph->data_flow.identity.payload_key);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);

    auto direct = *decoded;
    direct.values.front().address_space = "const";
    direct.values.front().offset = 0x2000U;
    ASSERT_TRUE(derive_abi_high_value_candidates(direct));
    ASSERT_TRUE(derive_abi_high_call_target_candidates(direct));
    ASSERT_EQ(direct.abi_high_call_target_binding_rule_version, abi_high_call_target_candidate_rule_version);
    ASSERT_EQ(direct.abi_high_call_target_candidates.size(), 1U);
    EXPECT_EQ(direct.abi_high_call_target_unmatched_raw_call_count, 0U);
    EXPECT_EQ(
        direct.abi_high_call_target_candidates.front(),
        (AbiHighCallTargetCandidate{
            1U, 41U, 0U, AbiHighCallTargetEvidenceKind::storage_overlap, {StorageLocation{"const", 0x2000U, 8U}}}));

    const auto direct_encoded = encode_function_data_flow_graph_payload(direct);
    ASSERT_TRUE(direct_encoded) << (direct_encoded ? "" : direct_encoded.error().message);
    const auto direct_page = page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, *direct_encoded,
                                                           HighPcodeGraphSection::abi_high_call_targets, 0U, 8U);
    ASSERT_TRUE(direct_page) << (direct_page ? "" : direct_page.error().message);
    ASSERT_EQ(direct_page->total_items, 1U);
    EXPECT_EQ(std::get<AbiHighCallTargetCandidate>(direct_page->items.front()),
              direct.abi_high_call_target_candidates.front());
    const auto direct_roundtrip = decode_function_data_flow_graph_payload(*direct_encoded);
    ASSERT_TRUE(direct_roundtrip) << (direct_roundtrip ? "" : direct_roundtrip.error().message);
    EXPECT_EQ(direct_roundtrip->abi_high_call_target_candidates, direct.abi_high_call_target_candidates);

    auto ambiguous = direct;
    auto second_direct_call = ambiguous.operations[1U];
    second_direct_call.id = 42U;
    ambiguous.operations.push_back(second_direct_call);
    ambiguous.instruction_provenance.front().pcode_operations.push_back(42U);
    ASSERT_TRUE(derive_abi_high_value_candidates(ambiguous));
    ASSERT_TRUE(derive_abi_high_call_target_candidates(ambiguous));
    ASSERT_EQ(ambiguous.abi_high_call_target_candidates.size(), 2U);
    EXPECT_EQ(ambiguous.abi_high_call_target_candidates[0U].high_operation_id, 41U);
    EXPECT_EQ(ambiguous.abi_high_call_target_candidates[1U].high_operation_id, 42U);
    const auto ambiguous_bytes = encode_function_data_flow_graph_payload(ambiguous);
    ASSERT_TRUE(ambiguous_bytes) << (ambiguous_bytes ? "" : ambiguous_bytes.error().message);
    const auto ambiguous_roundtrip = decode_function_data_flow_graph_payload(*ambiguous_bytes);
    ASSERT_TRUE(ambiguous_roundtrip) << (ambiguous_roundtrip ? "" : ambiguous_roundtrip.error().message);
    EXPECT_EQ(ambiguous_roundtrip->abi_high_call_target_candidates, ambiguous.abi_high_call_target_candidates);

    // The indirect variant models the raw register target and explicitly adds its entry-origin observation.
    auto indirect = *decoded;
    const StorageLocation register_target{"register", 8U, 8U};
    indirect.raw_low_pcode[1U].operation.opcode = PcodeOpcode::call_ind;
    indirect.raw_low_pcode[1U].operation.inputs.front() = register_target;
    indirect.operations[1U].opcode = "CALLIND";
    indirect.operations[1U].opcode_value = std::to_underlying(PcodeOpcode::call_ind);
    indirect.abi_register_inputs.observations.push_back(AbiRegisterInputObservation{
        Address{AddressSpaceId{"ram"}, 0x1000U}, 1U, 0U, register_target, {register_target}, false});
    auto target_entry_slot = indirect.abi_register_inputs.register_slot_observations.front();
    target_entry_slot.operation_ordinal = 1U;
    target_entry_slot.input_ordinal = 0U;
    target_entry_slot.input_storage = register_target;
    const auto first_callsite_slot =
        std::ranges::find_if(indirect.abi_register_inputs.register_slot_observations, [](const auto& slot) {
            return slot.site == AbiRegisterSlotObservationSite::call_argument;
        });
    ASSERT_NE(first_callsite_slot, indirect.abi_register_inputs.register_slot_observations.end());
    indirect.abi_register_inputs.register_slot_observations.insert(first_callsite_slot, target_entry_slot);
    ASSERT_TRUE(derive_abi_high_value_candidates(indirect));
    ASSERT_TRUE(derive_abi_high_call_target_candidates(indirect));
    ASSERT_EQ(indirect.abi_high_call_target_candidates.size(), 1U);
    EXPECT_EQ(
        indirect.abi_high_call_target_candidates.front(),
        (AbiHighCallTargetCandidate{1U, 41U, 0U, AbiHighCallTargetEvidenceKind::storage_overlap, {register_target}}));
    const auto indirect_encoded = encode_function_data_flow_graph_payload(indirect);
    ASSERT_TRUE(indirect_encoded) << (indirect_encoded ? "" : indirect_encoded.error().message);
    const auto indirect_roundtrip = decode_function_data_flow_graph_payload(*indirect_encoded);
    ASSERT_TRUE(indirect_roundtrip) << (indirect_roundtrip ? "" : indirect_roundtrip.error().message);
    EXPECT_EQ(indirect_roundtrip->abi_high_call_target_candidates, indirect.abi_high_call_target_candidates);

    // A row cannot silently change call kind, target operand value, or the bytes that justify its association.
    auto wrong_raw_call = direct;
    wrong_raw_call.abi_high_call_target_candidates.front().raw_call_observation_index = 0U;
    EXPECT_FALSE(encode_function_data_flow_graph_payload(wrong_raw_call));
    auto wrong_target_value = direct;
    wrong_target_value.abi_high_call_target_candidates.front().high_target_value_id = 1U;
    EXPECT_FALSE(encode_function_data_flow_graph_payload(wrong_target_value));
    auto hidden_target_bytes = direct;
    hidden_target_bytes.abi_high_call_target_candidates.front().matched_storage_pieces.front().size = 4U;
    EXPECT_FALSE(encode_function_data_flow_graph_payload(hidden_target_bytes));
}

/// Verifies a no-prototype native fspec token stays distinct from address bytes while the exact direct raw target is
/// retained as a separately validated same-site may-link.
TEST(AbiHighCallTargetBinding, NativeFunctionSpecUsesExactDirectTargetAndExplicitPrototypeMiss) {
    const auto graph_records = make_abi_high_value_candidate_graph();
    ASSERT_TRUE(graph_records) << (graph_records ? "" : graph_records.error().message);
    auto graph = decode_function_data_flow_graph_payload(graph_records->data_flow.identity.payload_key);
    ASSERT_TRUE(graph) << (graph ? "" : graph.error().message);

    graph->raw_low_pcode[1U].operation.inputs.front() = StorageLocation{"ram", 0x2000U, 8U};
    const auto high_call = std::ranges::find_if(graph->operations, [](const auto& operation) {
        return operation.opcode == "CALL" || operation.opcode == "call";
    });
    ASSERT_NE(high_call, graph->operations.end());
    ASSERT_FALSE(high_call->input_values.empty());
    const auto original_target = std::ranges::find(graph->values, high_call->input_values.front(), &HighPcodeValue::id);
    ASSERT_NE(original_target, graph->values.end());
    const auto fspec_value_id = std::ranges::max(graph->values, {}, &HighPcodeValue::id).id + 1U;
    graph->values.push_back(
        HighPcodeValue{fspec_value_id, "fspec", 0x5150U, original_target->width_bytes, std::nullopt, {}});
    high_call->input_values.front() = fspec_value_id;
    // This minimal target-overlay test does not claim the separate caller argument High-use pass remains complete.
    graph->abi_high_value_binding_rule_version.clear();
    graph->abi_high_value_candidates.clear();
    graph->abi_high_value_unmatched_slot_observation_count = 0U;
    graph->prototype_assumptions.push_back(
        DecompilationPrototypeQuery{Address{AddressSpaceId{"ram"}, 0x2000U}, std::nullopt});
    ASSERT_TRUE(derive_abi_high_call_target_candidates(*graph));
    ASSERT_EQ(graph->abi_high_call_target_candidates.size(), 1U);
    const auto& candidate = graph->abi_high_call_target_candidates.front();
    EXPECT_EQ(candidate.evidence_kind, AbiHighCallTargetEvidenceKind::native_function_spec);
    EXPECT_TRUE(candidate.matched_storage_pieces.empty())
        << "An fspec token is not address storage, so no byte intersection may be fabricated";
    EXPECT_EQ(graph->abi_high_call_target_unmatched_raw_call_count, 0U);

    const auto target_entry = direct_call_target_entry(*graph, candidate);
    ASSERT_TRUE(target_entry) << (target_entry ? "" : target_entry.error().message);
    ASSERT_TRUE(*target_entry);
    EXPECT_EQ(**target_entry, (Address{AddressSpaceId{"ram"}, 0x2000U}));
    const auto encoded = encode_function_data_flow_graph_payload(*graph);
    ASSERT_TRUE(encoded) << (encoded ? "" : encoded.error().message);
    const auto decoded = decode_function_data_flow_graph_payload(*encoded);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
    EXPECT_EQ(decoded->abi_high_call_target_candidates.front(), candidate);
    const auto page = page_high_pcode_graph_payload(function_data_flow_graph_hypothesis_kind, *encoded,
                                                    HighPcodeGraphSection::abi_high_call_targets, 0U, 4U);
    ASSERT_TRUE(page) << (page ? "" : page.error().message);
    ASSERT_EQ(page->total_items, 1U);
    EXPECT_EQ(std::get<AbiHighCallTargetCandidate>(page->items.front()).evidence_kind,
              AbiHighCallTargetEvidenceKind::native_function_spec);

    // The durable call relation retains raw RAM target bytes as its evidence payload, while its distinct rule records
    // that the native target operand was an fspec token rather than an address-valued High varnode.
    const auto caller_body = make_abi_candidate_body(0x1000U, 0x30U);
    const HypothesisId caller_body_id{"native-fspec-caller-body"};
    CallTargetHypothesisPayload target_payload{caller_body_id,
                                               HypothesisId{"native-fspec-caller-dfg"},
                                               Address{AddressSpaceId{"ram"}, 0x1000U},
                                               candidate.raw_call_observation_index,
                                               candidate.high_operation_id,
                                               candidate.high_target_value_id,
                                               CallTargetKind::direct,
                                               Address{AddressSpaceId{"ram"}, 0x2000U},
                                               HypothesisId{"native-fspec-target-body"},
                                               {StorageLocation{"ram", 0x2000U, 8U}},
                                               std::string{direct_call_target_native_fspec_rule_version}};
    const auto call_target_record = create_call_target_hypothesis_record(target_payload, ScopeRef{"fixture"});
    ASSERT_TRUE(call_target_record) << (call_target_record ? "" : call_target_record.error().message);
    const auto decoded_target = decode_call_target_hypothesis_payload(call_target_record->identity.payload_key);
    ASSERT_TRUE(decoded_target) << (decoded_target ? "" : decoded_target.error().message);
    EXPECT_EQ(*decoded_target, target_payload);
    ASSERT_TRUE(validate_call_target_hypothesis_against_graph(target_payload, caller_body_id, caller_body, *graph));

    auto mismatched_target_rule = target_payload;
    mismatched_target_rule.rule_version = std::string{direct_call_target_rule_version};
    EXPECT_FALSE(encode_call_target_hypothesis_payload(mismatched_target_rule));
    auto mismatched_raw_target = *graph;
    mismatched_raw_target.raw_low_pcode[candidate.raw_call_observation_index].operation.inputs.front().offset += 1U;
    EXPECT_FALSE(validate_call_target_hypothesis_against_graph(target_payload, caller_body_id, caller_body,
                                                               mismatched_raw_target));

    // Without an address-matched explicit provider miss, the High fspec token does not identify a code address.
    auto missing_assumption = *graph;
    missing_assumption.prototype_assumptions.clear();
    ASSERT_TRUE(derive_abi_high_call_target_candidates(missing_assumption));
    EXPECT_TRUE(missing_assumption.abi_high_call_target_candidates.empty());
    EXPECT_EQ(missing_assumption.abi_high_call_target_unmatched_raw_call_count, 1U);
    auto forged_assumption = *graph;
    forged_assumption.prototype_assumptions.front().function_address.offset += 1U;
    EXPECT_FALSE(encode_function_data_flow_graph_payload(forged_assumption));
}

/// Verifies unmatched calls, budget cutoffs, and legacy schemas remain explicitly unknown rather than negative proof.
TEST(AbiHighCallTargetBinding, EmptyBudgetLimitedAndLegacyResultsRemainInconclusive) {
    const auto graph = make_abi_high_value_candidate_graph();
    ASSERT_TRUE(graph) << (graph ? "" : graph.error().message);
    const auto decoded = decode_function_data_flow_graph_payload(graph->data_flow.identity.payload_key);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);

    auto unmatched = *decoded;
    for (auto& operation : unmatched.operations)
        operation.address = 0x1010U;
    ASSERT_TRUE(derive_abi_high_value_candidates(unmatched));
    ASSERT_TRUE(derive_abi_high_call_target_candidates(unmatched));
    EXPECT_TRUE(unmatched.abi_high_call_target_candidates.empty());
    EXPECT_EQ(unmatched.abi_high_call_target_unmatched_raw_call_count, 1U);
    EXPECT_FALSE(unmatched.abi_high_call_target_binding_budget_exceeded);
    const auto unmatched_bytes = encode_function_data_flow_graph_payload(unmatched);
    ASSERT_TRUE(unmatched_bytes) << (unmatched_bytes ? "" : unmatched_bytes.error().message);

    // Persisted v1 exact-storage target rows remain readable after v2 adds the separately named fspec evidence kind.
    auto legacy_storage = *decoded;
    legacy_storage.values.front().address_space = "const";
    legacy_storage.values.front().offset = 0x2000U;
    ASSERT_TRUE(derive_abi_high_value_candidates(legacy_storage));
    ASSERT_TRUE(derive_abi_high_call_target_candidates(legacy_storage));
    const auto encoded_legacy_storage = encode_function_data_flow_graph_payload(legacy_storage);
    ASSERT_TRUE(encoded_legacy_storage) << (encoded_legacy_storage ? "" : encoded_legacy_storage.error().message);
    auto legacy_storage_json = nlohmann::json::parse(*encoded_legacy_storage);
    legacy_storage_json["abiHighCallTargets"]["ruleVersion"] =
        std::string{abi_high_call_target_candidate_legacy_rule_version};
    legacy_storage_json["abiHighCallTargets"]["candidates"][0].erase("evidenceKind");
    const auto legacy_storage_roundtrip = decode_function_data_flow_graph_payload(legacy_storage_json.dump());
    ASSERT_TRUE(legacy_storage_roundtrip) << (legacy_storage_roundtrip ? "" : legacy_storage_roundtrip.error().message);
    ASSERT_EQ(legacy_storage_roundtrip->abi_high_call_target_candidates.size(), 1U);
    EXPECT_EQ(legacy_storage_roundtrip->abi_high_call_target_candidates.front().evidence_kind,
              AbiHighCallTargetEvidenceKind::storage_overlap);

    auto bounded = *decoded;
    ASSERT_TRUE(derive_abi_high_call_target_candidates(bounded, 0U, 100U));
    EXPECT_TRUE(bounded.abi_high_call_target_candidates.empty());
    EXPECT_EQ(bounded.abi_high_call_target_unmatched_raw_call_count, 0U);
    EXPECT_TRUE(bounded.abi_high_call_target_binding_budget_exceeded);
    const auto bounded_bytes = encode_function_data_flow_graph_payload(bounded);
    ASSERT_TRUE(bounded_bytes) << (bounded_bytes ? "" : bounded_bytes.error().message);
    const auto bounded_roundtrip = decode_function_data_flow_graph_payload(*bounded_bytes);
    ASSERT_TRUE(bounded_roundtrip);
    EXPECT_TRUE(bounded_roundtrip->abi_high_call_target_binding_budget_exceeded);

    auto row_bounded = *decoded;
    // Give operand zero exact raw storage so the zero-row cap exercises candidate suppression rather than no-match.
    row_bounded.values.front().address_space = "const";
    row_bounded.values.front().offset = 0x2000U;
    ASSERT_TRUE(derive_abi_high_value_candidates(row_bounded));
    ASSERT_TRUE(derive_abi_high_call_target_candidates(row_bounded, 100U, 0U));
    EXPECT_TRUE(row_bounded.abi_high_call_target_candidates.empty());
    EXPECT_EQ(row_bounded.abi_high_call_target_unmatched_raw_call_count, 0U);
    EXPECT_TRUE(row_bounded.abi_high_call_target_binding_budget_exceeded);

    // A schema from before this overlay has no version or rows and must not be read as a completed empty pass.
    auto legacy_json = nlohmann::json::parse(*unmatched_bytes);
    legacy_json.erase("abiHighCallTargets");
    const auto legacy = decode_function_data_flow_graph_payload(legacy_json.dump());
    ASSERT_TRUE(legacy) << (legacy ? "" : legacy.error().message);
    EXPECT_TRUE(legacy->abi_high_call_target_binding_rule_version.empty());
    EXPECT_TRUE(legacy->abi_high_call_target_candidates.empty());
}

/// Verifies only a complete raw/High constant target creates a portable call-to-body candidate relation.
TEST(CallTargetHypothesis, DirectConstantTargetRequiresExactGraphBytesAndRoundTrips) {
    const auto graph_records = make_abi_high_value_candidate_graph();
    ASSERT_TRUE(graph_records) << (graph_records ? "" : graph_records.error().message);
    auto graph = decode_function_data_flow_graph_payload(graph_records->data_flow.identity.payload_key);
    ASSERT_TRUE(graph) << (graph ? "" : graph.error().message);
    graph->values.front().address_space = "const";
    graph->values.front().offset = 0x2000U;
    ASSERT_TRUE(derive_abi_high_value_candidates(*graph));
    ASSERT_TRUE(derive_abi_high_call_target_candidates(*graph));
    ASSERT_EQ(graph->abi_high_call_target_candidates.size(), 1U);

    const auto& row = graph->abi_high_call_target_candidates.front();
    const auto target_entry = direct_call_target_entry(*graph, row);
    ASSERT_TRUE(target_entry) << (target_entry ? "" : target_entry.error().message);
    ASSERT_TRUE(*target_entry);
    EXPECT_EQ(**target_entry, (Address{AddressSpaceId{"ram"}, 0x2000U}));

    const auto body_id = graph_records->high_cfg.identity.required_references.front();
    const auto caller_body = make_abi_candidate_body(0x1000U, 0x30U);
    CallTargetHypothesisPayload payload{body_id,
                                        graph_records->data_flow.id,
                                        Address{AddressSpaceId{"ram"}, 0x1000U},
                                        row.raw_call_observation_index,
                                        row.high_operation_id,
                                        row.high_target_value_id,
                                        CallTargetKind::direct,
                                        **target_entry,
                                        HypothesisId{"target-body-candidate"},
                                        row.matched_storage_pieces,
                                        std::string{direct_call_target_rule_version}};
    const auto record = create_call_target_hypothesis_record(payload, ScopeRef{"resource:fixture-resource"});
    ASSERT_TRUE(record) << (record ? "" : record.error().message);
    EXPECT_EQ(record->identity.kind, call_target_hypothesis_kind);
    EXPECT_EQ(record->identity.required_references, call_target_required_references(payload));
    const auto decoded = decode_call_target_hypothesis_payload(record->identity.payload_key);
    ASSERT_TRUE(decoded) << (decoded ? "" : decoded.error().message);
    EXPECT_EQ(*decoded, payload);
    ASSERT_TRUE(validate_call_target_hypothesis_against_graph(payload, body_id, caller_body, *graph));

    // A computed value must remain unresolved even if its captured address-space label resembles a constant.
    auto computed = *graph;
    computed.values.front().defining_operation = 99U;
    const auto computed_target = direct_call_target_entry(computed, row);
    ASSERT_TRUE(computed_target) << (computed_target ? "" : computed_target.error().message);
    EXPECT_FALSE(*computed_target);

    auto wrong_bytes = payload;
    wrong_bytes.matched_target_storage_pieces.front().offset += 1U;
    EXPECT_FALSE(encode_call_target_hypothesis_payload(wrong_bytes));
}

/// Verifies a same-site indirect target becomes a durable candidate only when its exact High SSA expression is constant.
TEST(CallTargetHypothesis, ResolvesAndPersistsExactIndirectConstantTarget) {
    const auto graph_records = make_abi_high_value_candidate_graph();
    ASSERT_TRUE(graph_records) << (graph_records ? "" : graph_records.error().message);
    auto graph = decode_function_data_flow_graph_payload(graph_records->data_flow.identity.payload_key);
    ASSERT_TRUE(graph) << (graph ? "" : graph.error().message);

    const StorageLocation raw_target{"register", 8U, 8U};
    graph->raw_low_pcode[1U].operation.opcode = PcodeOpcode::call_ind;
    graph->raw_low_pcode[1U].operation.inputs.front() = raw_target;
    auto call_operation = std::ranges::find(graph->operations, std::uint64_t{41U}, &HighPcodeOperation::id);
    ASSERT_NE(call_operation, graph->operations.end());
    call_operation->opcode = "CALLIND";
    call_operation->opcode_value = std::to_underlying(PcodeOpcode::call_ind);
    call_operation->input_values.front() = 6U;
    graph->values.push_back(HighPcodeValue{4U, "const", 0x1ff0U, 8U, std::nullopt, {}, std::nullopt});
    graph->values.push_back(HighPcodeValue{5U, "const", 0x10U, 8U, std::nullopt, {}, std::nullopt});
    graph->values.push_back(HighPcodeValue{6U, "unique", 0x90U, 8U, 42U, "computedTarget", std::nullopt});
    graph->operations.push_back(HighPcodeOperation{42U,
                                                   "INT_ADD",
                                                   std::to_underlying(PcodeOpcode::int_add),
                                                   "ram",
                                                   0x1000U,
                                                   6U,
                                                   {4U, 5U},
                                                   std::nullopt,
                                                   {},
                                                   {},
                                                   std::nullopt});
    graph->instruction_provenance.front().pcode_operations.push_back(42U);

    // The raw CALLIND consumes an entry-backed register, while its same-site High operand is a pure computed value.
    graph->abi_register_inputs.observations.push_back(AbiRegisterInputObservation{
        Address{AddressSpaceId{"ram"}, 0x1000U}, 1U, 0U, raw_target, {raw_target}, false});
    auto target_slot = graph->abi_register_inputs.register_slot_observations.front();
    target_slot.operation_ordinal = 1U;
    target_slot.input_ordinal = 0U;
    target_slot.input_storage = raw_target;
    const auto first_callsite_slot = std::ranges::find_if(
        graph->abi_register_inputs.register_slot_observations,
        [](const auto& slot) { return slot.site == AbiRegisterSlotObservationSite::call_argument; });
    ASSERT_NE(first_callsite_slot, graph->abi_register_inputs.register_slot_observations.end());
    graph->abi_register_inputs.register_slot_observations.insert(first_callsite_slot, target_slot);

    ASSERT_TRUE(derive_abi_high_value_candidates(*graph));
    ASSERT_TRUE(derive_abi_high_call_target_candidates(*graph));
    ASSERT_EQ(graph->abi_high_call_target_candidates.size(), 1U);
    const auto& target_row = graph->abi_high_call_target_candidates.front();
    EXPECT_EQ(target_row.evidence_kind, AbiHighCallTargetEvidenceKind::high_constant_value);
    EXPECT_TRUE(target_row.matched_storage_pieces.empty());
    EXPECT_EQ(target_row.resolved_constant_value, 0x2000U);

    const auto encoded_graph = encode_function_data_flow_graph_payload(*graph);
    ASSERT_TRUE(encoded_graph) << (encoded_graph ? "" : encoded_graph.error().message);
    const auto decoded_graph = decode_function_data_flow_graph_payload(*encoded_graph);
    ASSERT_TRUE(decoded_graph) << (decoded_graph ? "" : decoded_graph.error().message);
    EXPECT_EQ(decoded_graph->abi_high_call_target_candidates.front(), target_row);
    auto altered_summary = *graph;
    altered_summary.abi_high_call_target_candidates.front().resolved_constant_value = 0x3000U;
    EXPECT_FALSE(encode_function_data_flow_graph_payload(altered_summary))
        << "A persisted constant summary must be rederived from its exact High SSA expression";
    const auto updated_graph_record = HypothesisRecord::create(HypothesisIdentity{
        std::string{function_data_flow_graph_hypothesis_kind}, graph_records->data_flow.identity.subject, *encoded_graph,
        graph_records->data_flow.identity.scope, graph_records->data_flow.identity.required_references});
    const auto entry = resolved_call_target_entry(*decoded_graph, target_row);
    ASSERT_TRUE(entry) << (entry ? "" : entry.error().message);
    ASSERT_TRUE(*entry);
    EXPECT_EQ(**entry, (Address{AddressSpaceId{"ram"}, 0x2000U}));

    const auto body_id = graph_records->high_cfg.identity.required_references.front();
    const auto caller_body = make_abi_candidate_body(0x1000U, 0x30U);
    const CallTargetHypothesisPayload payload{body_id,
                                              updated_graph_record.id,
                                              Address{AddressSpaceId{"ram"}, 0x1000U},
                                              target_row.raw_call_observation_index,
                                              target_row.high_operation_id,
                                              target_row.high_target_value_id,
                                              CallTargetKind::indirect,
                                              **entry,
                                              HypothesisId{"indirect-target-body"},
                                              {},
                                              std::string{indirect_call_target_constant_rule_version}};
    const auto record = create_call_target_hypothesis_record(payload, ScopeRef{"resource:fixture-resource"});
    ASSERT_TRUE(record) << (record ? "" : record.error().message);
    const auto decoded_payload = decode_call_target_hypothesis_payload(record->identity.payload_key);
    ASSERT_TRUE(decoded_payload) << (decoded_payload ? "" : decoded_payload.error().message);
    EXPECT_EQ(*decoded_payload, payload);
    ASSERT_TRUE(validate_call_target_hypothesis_against_graph(payload, body_id, caller_body, *decoded_graph));

    // One conflicting phi alternative invalidates the constant conclusion instead of selecting a convenient path.
    auto conflicting = *graph;
    conflicting.values.push_back(HighPcodeValue{7U, "const", 0x3000U, 8U, std::nullopt, {}, std::nullopt});
    conflicting.values.push_back(HighPcodeValue{8U, "unique", 0xa0U, 8U, 43U, "ambiguousTarget", std::nullopt});
    conflicting.operations.push_back(HighPcodeOperation{43U,
                                                        "MULTIEQUAL",
                                                        std::to_underlying(PcodeOpcode::multiequal),
                                                        "ram",
                                                        0x1000U,
                                                        8U,
                                                        {4U, 7U},
                                                        std::nullopt,
                                                        {},
                                                        {},
                                                        std::nullopt});
    const std::array ambiguous_values{8U};
    const auto ambiguous = derive_high_pcode_constant_values(conflicting, ambiguous_values);
    ASSERT_TRUE(ambiguous) << (ambiguous ? "" : ambiguous.error().message);
    ASSERT_EQ(ambiguous->size(), 1U);
    EXPECT_FALSE(ambiguous->front());

    // A matching numeric opcode cannot authorize folding when the stored mnemonic says a different operation.
    auto mismatched_opcode = *graph;
    const auto target_value =
        std::ranges::find(mismatched_opcode.values, target_row.high_target_value_id, &HighPcodeValue::id);
    ASSERT_NE(target_value, mismatched_opcode.values.end());
    ASSERT_TRUE(target_value->defining_operation);
    const auto defining_operation = std::ranges::find(mismatched_opcode.operations, *target_value->defining_operation,
                                                       &HighPcodeOperation::id);
    ASSERT_NE(defining_operation, mismatched_opcode.operations.end());
    defining_operation->opcode = "INT_MULT";
    const std::array mismatched_value_id{target_row.high_target_value_id};
    const auto mismatched = derive_high_pcode_constant_values(mismatched_opcode, mismatched_value_id);
    ASSERT_TRUE(mismatched) << (mismatched ? "" : mismatched.error().message);
    ASSERT_EQ(mismatched->size(), 1U);
    EXPECT_FALSE(mismatched->front());
}

/// Verifies raw register reads retain entry-backed bytes, including split ranges after a partial write.
TEST(AbiRegisterEvidence, TracksRawUsesAndPartialRegisterWritesWithoutInventingParameters) {
    const auto body = make_abi_candidate_body(0x9000U, 3U);
    auto instructions = make_abi_candidate_instructions(body);
    const StorageLocation second_argument{"cpu-bank", 0x10U, 8U};
    const StorageLocation first_argument{"cpu-bank", 0x20U, 8U};
    instructions[0].pcode.operations.push_back(
        PcodeOp{PcodeOpcode::copy, StorageLocation{"unique", 0x00U, 8U}, {second_argument}});
    instructions[1].pcode.operations.push_back(
        PcodeOp{PcodeOpcode::copy, StorageLocation{"cpu-bank", 0x12U, 4U}, {StorageLocation{"const", 0U, 4U}}});
    instructions[1].pcode.operations.push_back(
        PcodeOp{PcodeOpcode::copy, first_argument, {StorageLocation{"const", 0U, 8U}}});
    instructions[2].pcode.operations.push_back(
        PcodeOp{PcodeOpcode::int_add, StorageLocation{"unique", 0x08U, 8U}, {second_argument, first_argument}});
    const std::array spaces{make_abi_test_space("cpu-bank", 1U, AddressSpaceKind::reg)};

    const auto evidence = find_abi_register_input_observations(body, instructions, spaces);

    ASSERT_TRUE(evidence) << (evidence ? "" : evidence.error().message);
    ASSERT_TRUE(evidence->body_instructions_complete);
    ASSERT_EQ(evidence->register_address_spaces, (std::vector<std::string>{"cpu-bank"}));
    ASSERT_EQ(evidence->observations.size(), 2U);
    EXPECT_EQ(evidence->observations[0].instruction_address.offset, 0x9000U);
    EXPECT_EQ(evidence->observations[0].input_ordinal, 0U);
    EXPECT_EQ(evidence->observations[0].entry_backed_pieces, (std::vector<StorageLocation>{second_argument}));
    EXPECT_EQ(evidence->observations[1].instruction_address.offset, 0x9002U);
    EXPECT_EQ(evidence->observations[1].input_ordinal, 0U);
    EXPECT_EQ(evidence->observations[1].entry_backed_pieces,
              (std::vector<StorageLocation>{{"cpu-bank", 0x10U, 2U}, {"cpu-bank", 0x16U, 2U}}));
    EXPECT_FALSE(evidence->observations[0].control_flow_overapproximated);
    EXPECT_FALSE(evidence->observations[1].control_flow_overapproximated);
    // The fully overwritten first-argument storage is absent, so these rows cannot be mistaken for a full signature.
    EXPECT_TRUE(std::ranges::none_of(
        evidence->observations, [&](const auto& observation) { return observation.input_storage == first_argument; }));
}

/// Seeds a profile-defined incoming register when a native no-prototype CALL exposes only its destination operand.
TEST(AbiRegisterEvidence, TracksProfileInputSlotsAtCallsWithoutRawRegisterOperands) {
    const auto body = make_abi_candidate_body(0x9F00U, 1U);
    auto instructions = make_abi_candidate_instructions(body);
    instructions.front().pcode.operations.push_back(
        PcodeOp{PcodeOpcode::call, std::nullopt, {StorageLocation{"const", 0xA000U, 8U}}});
    const std::array spaces{make_abi_test_space("custom-regs", 1U, AddressSpaceKind::reg)};
    AbiCallingConventionProfile profile;
    profile.id = "custom-no-prototype.v1";
    profile.compiler_spec_id = "custom-compiler";
    profile.argument_register_slots = {
        AbiRegisterSlot{0U, AbiValueClass::integer_or_pointer, StorageLocation{"custom-regs", 0x40U, 8U}}};
    profile.stack_argument_alignment = 8U;
    const std::array profiles{profile};

    auto evidence = find_abi_register_input_observations(body, instructions, spaces, profiles);
    ASSERT_TRUE(evidence) << (evidence ? "" : evidence.error().message);
    EXPECT_TRUE(evidence->observations.empty())
        << "No raw register operand may be invented for an unprototyped High CALL";
    ASSERT_EQ(evidence->call_boundaries.size(), 1U);
    EXPECT_EQ(evidence->call_boundaries.front().entry_backed_pieces,
              (std::vector<StorageLocation>{{"custom-regs", 0x40U, 8U}}));
    const auto mapped = map_abi_register_slots(*evidence, profiles);
    ASSERT_TRUE(mapped) << (mapped ? "" : mapped.error().message);
    ASSERT_EQ(evidence->register_slot_observations.size(), 1U);
    EXPECT_EQ(evidence->register_slot_observations.front().site, AbiRegisterSlotObservationSite::call_argument);
    EXPECT_FALSE(evidence->register_slot_observations.front().input_ordinal);
    EXPECT_EQ(evidence->register_slot_observations.front().entry_backed_pieces,
              (std::vector<StorageLocation>{{"custom-regs", 0x40U, 8U}}));
}

/// Verifies a may-origin join keeps a value from one branch and unresolved indirect flow is marked as widened.
TEST(AbiRegisterEvidence, JoinsAlternativePathsAndLabelsUnresolvedControlFlow) {
    const auto body = make_abi_candidate_body(0xA000U, 4U);
    auto instructions = make_abi_candidate_instructions(body);
    const StorageLocation entry_register{"bank", 0x30U, 8U};
    instructions[0].flow.kind = FlowKind::conditional_branch;
    instructions[0].flow.target = Address{body.entry.space, 0xA002U};
    instructions[0].pcode.operations.push_back(
        PcodeOp{PcodeOpcode::cbranch, std::nullopt, {StorageLocation{"const", 1U, 1U}}});
    instructions[1].flow.kind = FlowKind::branch;
    instructions[1].flow.target = Address{body.entry.space, 0xA003U};
    instructions[1].flow.has_fallthrough = false;
    instructions[1].pcode.operations.push_back(
        PcodeOp{PcodeOpcode::copy, StorageLocation{"bank", 0x30U, 8U}, {StorageLocation{"const", 0U, 8U}}});
    instructions[2].flow.kind = FlowKind::branch;
    instructions[2].flow.target = Address{body.entry.space, 0xA003U};
    instructions[2].flow.has_fallthrough = false;
    instructions[2].pcode.operations.push_back(
        PcodeOp{PcodeOpcode::copy, StorageLocation{"unique", 0x10U, 8U}, {StorageLocation{"const", 0U, 8U}}});
    instructions[3].pcode.operations.push_back(
        PcodeOp{PcodeOpcode::copy, StorageLocation{"unique", 0x18U, 8U}, {entry_register}});
    const std::array spaces{make_abi_test_space("bank", 1U, AddressSpaceKind::reg)};
    const auto branch_evidence = find_abi_register_input_observations(body, instructions, spaces);

    ASSERT_TRUE(branch_evidence) << (branch_evidence ? "" : branch_evidence.error().message);
    ASSERT_EQ(branch_evidence->observations.size(), 1U);
    EXPECT_EQ(branch_evidence->observations.front().instruction_address.offset, 0xA003U);
    EXPECT_EQ(branch_evidence->observations.front().entry_backed_pieces,
              (std::vector<StorageLocation>{entry_register}));
    EXPECT_FALSE(branch_evidence->observations.front().control_flow_overapproximated);

    const auto indirect_body = make_abi_candidate_body(0xA100U, 2U);
    auto indirect_instructions = make_abi_candidate_instructions(indirect_body);
    indirect_instructions[0].flow.kind = FlowKind::indirect_branch;
    indirect_instructions[0].flow.has_fallthrough = false;
    indirect_instructions[0].pcode.operations.push_back(
        PcodeOp{PcodeOpcode::copy, StorageLocation{"unique", 0x20U, 8U}, {StorageLocation{"const", 0U, 8U}}});
    indirect_instructions[1].pcode.operations.push_back(
        PcodeOp{PcodeOpcode::copy, StorageLocation{"unique", 0x28U, 8U}, {entry_register}});
    indirect_instructions[1].pcode.operations.push_back(
        PcodeOp{PcodeOpcode::call, std::nullopt, {StorageLocation{"const", 0xB200U, 8U}}});
    const auto indirect_evidence = find_abi_register_input_observations(indirect_body, indirect_instructions, spaces);

    ASSERT_TRUE(indirect_evidence) << (indirect_evidence ? "" : indirect_evidence.error().message);
    ASSERT_EQ(indirect_evidence->observations.size(), 1U);
    EXPECT_EQ(indirect_evidence->observations.front().instruction_address.offset, 0xA101U);
    EXPECT_TRUE(indirect_evidence->observations.front().control_flow_overapproximated);
    ASSERT_EQ(indirect_evidence->call_boundaries.size(), 1U);
    EXPECT_EQ(indirect_evidence->call_boundaries.front().instruction_address.offset, 0xA101U);
    EXPECT_EQ(indirect_evidence->call_boundaries.front().entry_backed_pieces,
              (std::vector<StorageLocation>{entry_register}));
    EXPECT_TRUE(indirect_evidence->call_boundaries.front().control_flow_overapproximated);

    // Equal offsets in another address space are external targets; widening them would invent reachable body paths.
    const auto foreign_target_body = make_abi_candidate_body(0xA200U, 2U);
    auto foreign_target_instructions = make_abi_candidate_instructions(foreign_target_body);
    foreign_target_instructions[0].flow.kind = FlowKind::branch;
    foreign_target_instructions[0].flow.target = Address{AddressSpaceId{"data"}, 0xA210U};
    foreign_target_instructions[0].flow.has_fallthrough = false;
    foreign_target_instructions[1].pcode.operations.push_back(
        PcodeOp{PcodeOpcode::copy, StorageLocation{"unique", 0x30U, 8U}, {entry_register}});
    auto foreign_target_range = foreign_target_body;
    foreign_target_range.body_ranges.front().end_exclusive = 0xA220U;
    const auto foreign_target_evidence =
        find_abi_register_input_observations(foreign_target_range, foreign_target_instructions, spaces);

    ASSERT_TRUE(foreign_target_evidence) << (foreign_target_evidence ? "" : foreign_target_evidence.error().message);
    EXPECT_TRUE(foreign_target_evidence->observations.empty());
}

/// Verifies calls stop entry provenance and space kinds, rather than familiar names, select register operands.
TEST(AbiRegisterEvidence, UnknownCallsClobberAndArchitectureKindsControlClassification) {
    const auto body = make_abi_candidate_body(0xB000U, 3U);
    auto instructions = make_abi_candidate_instructions(body);
    const StorageLocation entry_register{"custom-regs", 0x40U, 8U};
    instructions[0].pcode.operations.push_back(PcodeOp{PcodeOpcode::int_add,
                                                       StorageLocation{"unique", 0x00U, 8U},
                                                       {entry_register, StorageLocation{"register", 0x40U, 8U}}});
    instructions[1].pcode.operations.push_back(
        PcodeOp{PcodeOpcode::call, std::nullopt, {StorageLocation{"const", 0x5000U, 8U}}});
    instructions[2].pcode.operations.push_back(
        PcodeOp{PcodeOpcode::copy, StorageLocation{"unique", 0x08U, 8U}, {entry_register}});
    const std::array spaces{make_abi_test_space("custom-regs", 1U, AddressSpaceKind::reg),
                            make_abi_test_space("register", 1U, AddressSpaceKind::other),
                            make_abi_test_space("wide-regs", 2U, AddressSpaceKind::reg)};

    const auto evidence = find_abi_register_input_observations(body, instructions, spaces);

    ASSERT_TRUE(evidence) << (evidence ? "" : evidence.error().message);
    ASSERT_EQ(evidence->observations.size(), 1U);
    EXPECT_EQ(evidence->observations.front().instruction_address.offset, 0xB000U);
    EXPECT_EQ(evidence->observations.front().input_storage, entry_register);
    EXPECT_EQ(evidence->unsupported_register_address_spaces, (std::vector<std::string>{"wide-regs"}));
    EXPECT_EQ(evidence->register_address_spaces, (std::vector<std::string>{"custom-regs"}));
    ASSERT_EQ(evidence->call_boundaries.size(), 1U);
    EXPECT_EQ(evidence->call_boundaries.front().instruction_address.offset, 0xB001U);
    EXPECT_EQ(evidence->call_boundaries.front().operation_ordinal, 0U);
    EXPECT_EQ(evidence->call_boundaries.front().entry_backed_pieces, (std::vector<StorageLocation>{entry_register}));
    EXPECT_FALSE(evidence->call_boundaries.front().control_flow_overapproximated);
    auto incomplete_instructions = instructions;
    incomplete_instructions.pop_back();
    const auto incomplete = find_abi_register_input_observations(body, incomplete_instructions, spaces);
    ASSERT_TRUE(incomplete) << (incomplete ? "" : incomplete.error().message);
    EXPECT_FALSE(incomplete->body_instructions_complete);
    EXPECT_TRUE(incomplete->observations.empty());
}

/// Verifies the early node cap returns explicit uncertainty before allocating CFG state or emitting partial rows.
TEST(AbiRegisterEvidence, RejectsCandidateBodiesAboveTheBoundWithoutPartialEvidence) {
    FunctionBodyHypothesisPayload body;
    body.entry = Address{AddressSpaceId{"ram"}, 0xC000U};
    body.body_ranges.push_back(FunctionBodyAddressRange{0xC000U, 0xC000U + 100'001U});
    body.instruction_starts.reserve(100'001U);
    for (std::uint64_t offset = 0U; offset < 100'001U; ++offset)
        body.instruction_starts.push_back(body.entry.offset + offset);
    const std::array spaces{make_abi_test_space("wide-bank", 1U, AddressSpaceKind::reg)};

    const auto evidence = find_abi_register_input_observations(body, {}, spaces);

    ASSERT_TRUE(evidence) << (evidence ? "" : evidence.error().message);
    EXPECT_TRUE(evidence->analysis_budget_exceeded);
    EXPECT_FALSE(evidence->body_instructions_complete);
    EXPECT_TRUE(evidence->observations.empty());
}

/// Verifies an entry pointer crossing CALL or CALLIND creates a field only with exact preserved-register proof.
TEST(AbiCallEndpointStructField, RecoversEntryPointerFieldOnlyWithPreservedCopyProof) {
    for (const bool indirect_call : {false, true}) {
        SCOPED_TRACE(indirect_call ? "CALLIND" : "CALL");
        const auto fixture = make_entry_pointer_across_call_fixture(true, true, false, indirect_call);
        ASSERT_TRUE(fixture) << (fixture ? "" : fixture.error().message);
        const auto debug_graph =
            decode_function_data_flow_graph_payload(std::get<2>(*fixture).data_flow.identity.payload_key);
        ASSERT_TRUE(debug_graph) << (debug_graph ? "" : debug_graph.error().message);
        const auto entry_slot =
            std::ranges::find(debug_graph->abi_register_inputs.register_slot_observations,
                              AbiRegisterSlotObservationSite::function_entry_input, &AbiRegisterSlotObservation::site);
        ASSERT_NE(entry_slot, debug_graph->abi_register_inputs.register_slot_observations.end());
        EXPECT_EQ(entry_slot->instruction_address.offset, 0x1000U);
        EXPECT_EQ(entry_slot->input_storage, (std::optional<StorageLocation>{StorageLocation{"register", 8U, 8U}}));
        ASSERT_EQ(debug_graph->raw_low_pcode.size(), 5U);
        const auto debug_accesses = derive_memory_access_observations(std::get<2>(*fixture).data_flow.id.value(),
                                                                      debug_graph->values, debug_graph->operations);
        ASSERT_TRUE(debug_accesses) << (debug_accesses ? "" : debug_accesses.error().message);
        ASSERT_EQ(debug_accesses->size(), 1U);
        ASSERT_TRUE(debug_accesses->front().address_expression.has_value());
        ASSERT_EQ(debug_accesses->front().address_expression->terms.size(), 1U);

        const auto inference = derive_entry_pointer_fixture_fields(*fixture);

        ASSERT_TRUE(inference) << (inference ? "" : inference.error().message);
        const auto cfg = decode_high_control_flow_graph_payload(std::get<2>(*fixture).high_cfg.identity.payload_key);
        ASSERT_TRUE(cfg) << (cfg ? "" : cfg.error().message);
        ASSERT_TRUE(inference->evidence_complete);
        ASSERT_FALSE(inference->budget_exceeded);
        ASSERT_EQ(inference->candidates.size(), 1U);
        const auto& candidate = inference->candidates.front();
        ASSERT_EQ(candidate.access_operation_ids, (std::vector<std::uint64_t>{13U}));
        ASSERT_EQ(candidate.derivations.size(), 1U);
        const auto& premises = candidate.derivations.front().premises;
        EXPECT_EQ(premises.size(), 2U);
        EXPECT_NE(std::ranges::find(premises, std::get<0>(*fixture).id), premises.end());
        EXPECT_NE(std::ranges::find(premises, std::get<2>(*fixture).data_flow.id), premises.end());
        const auto payload = decode_struct_field_hypothesis_payload(candidate.hypothesis.identity.payload_key);
        ASSERT_TRUE(payload) << (payload ? "" : payload.error().message);
        EXPECT_EQ(payload->byte_offset, 0x10U);
        EXPECT_EQ(payload->storage_width_bytes, 4U);
        EXPECT_FALSE(payload->field_type);
        // Validation must share the producer's preserved-register alias proof or it would reject this stored recipe.
        EXPECT_TRUE(validate_function_entry_struct_field_derivation_against_graph(
            candidate.hypothesis, candidate.derivations.front(), std::get<0>(*fixture).id, std::get<1>(*fixture),
            std::get<2>(*fixture).data_flow.id, *cfg, *debug_graph, std::get<0>(*fixture).identity.scope));
    }

    /// Rejects one exact proof premise at a time and requires complete, empty output instead of a guessed field.
    /// @param include_raw_copy Whether the entry pointer is copied into the target register.
    /// @param declare_saved_register_preserved Whether the active convention protects that register across calls.
    /// @param overwrite_saved_register Whether raw P-Code clobbers the saved bytes before the memory access.
    /// @param scenario Stable trace label identifying the failed premise under test.
    const auto expect_no_field = [](bool include_raw_copy, bool declare_saved_register_preserved,
                                    bool overwrite_saved_register, std::string_view scenario) {
        SCOPED_TRACE(scenario);
        const auto fixture = make_entry_pointer_across_call_fixture(include_raw_copy, declare_saved_register_preserved,
                                                                    overwrite_saved_register, false);
        EXPECT_TRUE(fixture) << (fixture ? "" : fixture.error().message);
        if (!fixture)
            return;
        const auto inference = derive_entry_pointer_fixture_fields(*fixture);
        EXPECT_TRUE(inference) << (inference ? "" : inference.error().message);
        if (!inference)
            return;
        EXPECT_TRUE(inference->evidence_complete);
        EXPECT_FALSE(inference->budget_exceeded);
        EXPECT_TRUE(inference->candidates.empty());
    };

    expect_no_field(true, false, false, "the ABI profile does not preserve the target register");
    expect_no_field(false, true, false, "the entry pointer has no exact raw register copy");
    expect_no_field(true, true, true, "the target register is overwritten before the load");
}

/// Verifies a constant-scaled PTRADD store remains a fixed field after raw ABI sampling of its entry pointer.
TEST(AbiCallEndpointStructField, RecoversDirectEntryFieldAfterEarlierSlotObservation) {
    const auto fixture = make_later_direct_entry_field_fixture();
    ASSERT_TRUE(fixture) << (fixture ? "" : fixture.error().message);
    const auto& [body_record, body, graph_records] = *fixture;
    const auto cfg = decode_high_control_flow_graph_payload(graph_records.high_cfg.identity.payload_key);
    const auto dfg = decode_function_data_flow_graph_payload(graph_records.data_flow.identity.payload_key);
    ASSERT_TRUE(cfg) << (cfg ? "" : cfg.error().message);
    ASSERT_TRUE(dfg) << (dfg ? "" : dfg.error().message);

    const auto entry_slot = std::ranges::find(
        dfg->abi_register_inputs.register_slot_observations, AbiRegisterSlotObservationSite::function_entry_input,
        &AbiRegisterSlotObservation::site);
    ASSERT_NE(entry_slot, dfg->abi_register_inputs.register_slot_observations.end());
    EXPECT_EQ(entry_slot->instruction_address.offset, body.entry.offset);
    const auto slot_index = static_cast<std::uint32_t>(
        std::distance(dfg->abi_register_inputs.register_slot_observations.begin(), entry_slot));
    const auto entry_value = std::ranges::find_if(dfg->values, [](const auto& value) {
        return !value.defining_operation && value.address_space == "register" && value.offset == 8U &&
               value.width_bytes == 8U;
    });
    ASSERT_NE(entry_value, dfg->values.end());
    EXPECT_FALSE(std::ranges::any_of(dfg->abi_high_value_candidates, [&](const auto& candidate) {
        return candidate.slot_observation_index == slot_index && candidate.high_value_id == entry_value->id;
    })) << "The generic ABI-use relation stays same-instruction scoped; this field proof supplies narrower evidence";

    const auto inference = derive_function_entry_struct_fields(
        body_record.id, body, graph_records.data_flow.id, *cfg, *dfg, body_record.identity.scope, 100U);
    ASSERT_TRUE(inference) << (inference ? "" : inference.error().message);
    ASSERT_TRUE(inference->evidence_complete);
    ASSERT_FALSE(inference->budget_exceeded);
    const auto field = std::ranges::find_if(inference->candidates, [](const auto& candidate) {
        const auto payload = decode_struct_field_hypothesis_payload(candidate.hypothesis.identity.payload_key);
        return payload && payload->byte_offset == 0x10U && payload->storage_width_bytes == 8U;
    });
    std::ostringstream evidence_summary;
    evidence_summary << "slot storage=" << entry_slot->slot_storage.space.name() << ':' << entry_slot->slot_storage.offset
                     << '+' << entry_slot->slot_storage.size << " backed-pieces=" << entry_slot->entry_backed_pieces.size()
                     << " site=" << static_cast<int>(entry_slot->site) << " overapprox="
                     << entry_slot->control_flow_overapproximated << " class=" << static_cast<int>(entry_slot->value_class)
                     << " inference-candidates=" << inference->candidates.size();
    for (const auto& value : dfg->values)
        if (value.address_space == "register" && value.offset == 8U)
            evidence_summary << " value=" << value.id << '/' << value.width_bytes << "/defined="
                             << value.defining_operation.has_value();
    const auto accesses = derive_memory_access_observations(graph_records.data_flow.id.value(), dfg->values,
                                                            dfg->operations);
    if (accesses)
        for (const auto& access : *accesses) {
            evidence_summary << " access=" << access.operation_id << '/' << access.instruction_address;
            if (access.address_expression)
                for (const auto& term : access.address_expression->terms)
                    evidence_summary << ":term=" << term.value_id << '/' << term.coefficient << '/'
                                     << static_cast<int>(term.atom_kind);
        }
    for (const auto& operation : dfg->operations) {
        evidence_summary << " op=" << operation.id << '/' << operation.address << '/' << operation.opcode
                         << "/block=" << (operation.parent_block ? std::to_string(*operation.parent_block) : "none");
        for (const auto input : operation.input_values)
            evidence_summary << "/in=" << input;
    }
    ASSERT_NE(field, inference->candidates.end()) << evidence_summary.str();
    ASSERT_EQ(field->access_operation_ids, (std::vector<std::uint64_t>{11U}));
    ASSERT_EQ(field->derivations.size(), 1U);
    EXPECT_TRUE(validate_function_entry_struct_field_derivation_against_graph(
        field->hypothesis, field->derivations.front(), body_record.id, body, graph_records.data_flow.id, *cfg, *dfg,
        body_record.identity.scope));
}

/// Verifies one phi access remains split into exact branch-guarded fields on its two complete ABI input subjects.
TEST(AbiCallEndpointStructField, PreservesExactPhiOriginGuardsForEntryPointers) {
    const auto fixture = make_phi_origin_entry_field_fixture();
    ASSERT_TRUE(fixture) << (fixture ? "" : fixture.error().message);
    const auto& [body_record, body, graph_records] = *fixture;
    const auto cfg = decode_high_control_flow_graph_payload(graph_records.high_cfg.identity.payload_key);
    const auto dfg = decode_function_data_flow_graph_payload(graph_records.data_flow.identity.payload_key);
    ASSERT_TRUE(cfg) << (cfg ? "" : cfg.error().message);
    ASSERT_TRUE(dfg) << (dfg ? "" : dfg.error().message);

    const auto inference = derive_function_entry_struct_fields(
        body_record.id, body, graph_records.data_flow.id, *cfg, *dfg, body_record.identity.scope, 100U);
    ASSERT_TRUE(inference) << (inference ? "" : inference.error().message);
    ASSERT_TRUE(inference->evidence_complete);
    ASSERT_FALSE(inference->budget_exceeded);
    const auto context = ConditionContextRef{
        std::string{function_entry_phi_struct_field_context_prefix} + graph_records.data_flow.id.value()};
    const auto condition = extract_condition_expression(graph_records.data_flow.id, *dfg, 3U, context);
    ASSERT_TRUE(condition);
    ASSERT_EQ(cfg->edges.size(), 4U);
    const auto true_guard = derive_condition_edge_guard(cfg->edges[0], &*condition, context);
    const auto false_guard = derive_condition_edge_guard(cfg->edges[1], &*condition, context);
    ASSERT_TRUE(true_guard);
    ASSERT_TRUE(false_guard);
    ASSERT_EQ(true_guard->summary.precision, GuardPrecision::exact);
    ASSERT_EQ(false_guard->summary.precision, GuardPrecision::exact);
    ASSERT_NE(true_guard->summary.expression, false_guard->summary.expression);

    ASSERT_EQ(inference->candidates.size(), 2U);

    std::set<std::string> observed_subjects;
    std::set<ConditionExpressionId> observed_guards;
    for (const auto& candidate : inference->candidates) {
        const auto payload = decode_struct_field_hypothesis_payload(candidate.hypothesis.identity.payload_key);
        ASSERT_TRUE(payload) << (payload ? "" : payload.error().message);
        EXPECT_EQ(payload->byte_offset, 0x20U);
        EXPECT_EQ(payload->storage_width_bytes, 4U);
        EXPECT_FALSE(payload->field_type);
        EXPECT_EQ(payload->guard_precision, GuardPrecision::exact);
        EXPECT_EQ(payload->condition_context, context);
        ASSERT_TRUE(payload->guard_expression);
        EXPECT_EQ(candidate.access_operation_ids, (std::vector<std::uint64_t>{25U}));
        ASSERT_EQ(candidate.derivations.size(), 1U);
        EXPECT_TRUE(candidate.derivations.front().recipe_key.starts_with(
            function_entry_phi_struct_field_rule_version));
        auto expected_premises = std::vector<HypothesisId>{body_record.id, graph_records.data_flow.id};
        std::ranges::sort(expected_premises);
        EXPECT_EQ(candidate.derivations.front().premises, expected_premises);
        EXPECT_TRUE(validate_function_entry_struct_field_derivation_against_graph(
            candidate.hypothesis, candidate.derivations.front(), body_record.id, body, graph_records.data_flow.id, *cfg,
            *dfg, body_record.identity.scope));
        observed_subjects.insert(payload->type_subject.value());
        observed_guards.insert(*payload->guard_expression);
    }
    EXPECT_EQ(observed_subjects.size(), 2U)
        << "The two ABI inputs keep separate stable pointee subjects after the merge";
    EXPECT_EQ(observed_guards,
              (std::set<ConditionExpressionId>{*true_guard->summary.expression, *false_guard->summary.expression}));

    // A phi input is not attributable to one ABI origin once its paired graph omits exact entry-edge polarity.
    const auto incomplete_fixture = make_phi_origin_entry_field_fixture(true);
    ASSERT_TRUE(incomplete_fixture) << (incomplete_fixture ? "" : incomplete_fixture.error().message);
    const auto& [incomplete_body_record, incomplete_body, incomplete_records] = *incomplete_fixture;
    const auto incomplete_cfg = decode_high_control_flow_graph_payload(incomplete_records.high_cfg.identity.payload_key);
    const auto incomplete_dfg =
        decode_function_data_flow_graph_payload(incomplete_records.data_flow.identity.payload_key);
    ASSERT_TRUE(incomplete_cfg) << (incomplete_cfg ? "" : incomplete_cfg.error().message);
    ASSERT_TRUE(incomplete_dfg) << (incomplete_dfg ? "" : incomplete_dfg.error().message);
    const auto rejected = derive_function_entry_struct_fields(
        incomplete_body_record.id, incomplete_body, incomplete_records.data_flow.id, *incomplete_cfg, *incomplete_dfg,
        incomplete_body_record.identity.scope, 100U);
    ASSERT_TRUE(rejected) << (rejected ? "" : rejected.error().message);
    EXPECT_TRUE(rejected->candidates.empty())
        << "Incomplete branch polarity must withhold both path-dependent member candidates";
}

} // namespace
} // namespace recode::core::tests
