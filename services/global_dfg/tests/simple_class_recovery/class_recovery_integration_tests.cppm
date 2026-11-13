// Module purpose: This integration suite uses hand-authored Low P-code and an independent source-model oracle to
// verify interprocedural class-like layout recovery. It exercises guarded variants, nested pointers, arrays, stack
// arguments, transitive call inputs and returns, recursion, bounded traversal, telemetry, and deterministic reports.
module;

#include <gtest/gtest.h>

export module global_dfg.simple_class_recovery.integration_tests;

import std;
import recode.core.contracts.global_dfg;
import global_dfg.simple_class_recovery.contracts;
import recode.core.flow;
import recode.core.instruction;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.observability.telemetry;
import recode.service.global_dfg;
import global_dfg.simple_class_recovery;
import recode.test_report_snapshots;
import global_dfg.report_generator;
import global_dfg.test_support;

namespace recode::services::global_dfg::tests {

using namespace recode::core;
using namespace recode::core::contracts;
using namespace recode::services::global_dfg::simple_class_recovery;
namespace telemetry = recode::observability::telemetry;
namespace report = recode::services::global_dfg::report;

/// Compiled XXX layout counterpart used to check field displacements inferred through Entity and Actor pointers.
struct ClassRecoveryXxxLayoutOracle {
    /// Reserved prefix covering bytes before the first machine-observed field.
    std::uint8_t reserved[0x20U]{};
    /// Four-byte field observed only through Entity-family code.
    std::uint32_t field_0x20{};
    /// Four-byte field observed only through Actor-family code.
    std::uint32_t field_0x24{};
};

/// Compiled oracle for three adjacent logical members that fill one 16-bit packed storage unit.
struct ClassRecoveryPackedFlagsLayoutOracle final {
    /// Reserved object prefix placing the packed unit at byte offset 0x20.
    std::uint8_t reserved[0x20U]{};
    /// Three-bit low flag occupying container bits [0,3) on the fixture's little-endian target.
    std::uint16_t enabled : 3U;
    /// Seven-bit mode beginning at bit three and crossing the byte boundary at bit eight.
    std::uint16_t mode : 7U;
    /// Six-bit generation value occupying the high end of the same container.
    std::uint16_t generation : 6U;
};

static_assert(sizeof(ClassRecoveryPackedFlagsLayoutOracle) == 0x22U);

/// Compiled layout counterpart for the Entity declarations printed in the independent source-model report.
/// The typed oracle makes the target compiler's inherited-member offsets observable to the integration test.
struct ClassRecoveryEntityLayoutOracle {
    /// Eight-byte identifier at the beginning of the common Entity prefix.
    std::uint64_t id{};
    /// Four-byte discriminator immediately following the identifier.
    std::uint32_t type{};
    /// Four-byte reserved slot that keeps the pointer aligned at byte offset 0x10.
    std::uint32_t reserved_0c{};
    /// Pointer-sized stand-in for the source model's XXX pointer field.
    void* field_0x10{};
};

/// Compiled Vehicle layout whose explicit reserved bytes place the value at the fixture's offset 0x20.
struct ClassRecoveryVehicleLayoutOracle final : ClassRecoveryEntityLayoutOracle {
    /// Eight reserved bytes covering offsets 0x18 through 0x1f after the Entity base.
    std::uint8_t reserved_18[8U]{};
    /// Eight-byte vehicle-specific value at offset 0x20.
    std::uint64_t vehicle_value{};
    /// Pointer that refers back to this same complete Vehicle object.
    ClassRecoveryVehicleLayoutOracle* self_reference{};
};

/// Compiled Ped layout whose explicit reserved bytes place the value at the fixture's offset 0x24.
struct ClassRecoveryPedLayoutOracle final : ClassRecoveryEntityLayoutOracle {
    /// Twelve reserved bytes covering offsets 0x18 through 0x23 after the Entity base.
    std::uint8_t reserved_18[12U]{};
    /// Four-byte ped-specific value at offset 0x24.
    std::uint32_t ped_value{};
};

/// Compiled layout counterpart for the Actor declarations printed in the independent source-model report.
struct ClassRecoveryActorLayoutOracle {
    /// Eight-byte identifier at the beginning of the common Actor prefix.
    std::uint64_t id{};
    /// Four-byte discriminator immediately following the identifier.
    std::uint32_t type{};
    /// Four-byte reserved slot that keeps the pointer aligned at byte offset 0x10.
    std::uint32_t reserved_0c{};
    /// Pointer-sized stand-in for the source model's XXX pointer field.
    void* field_0x10{};
};

/// Compiled Player layout whose explicit reserved bytes place the value at the fixture's offset 0x30.
struct ClassRecoveryPlayerLayoutOracle final : ClassRecoveryActorLayoutOracle {
    /// Twenty-four reserved bytes covering offsets 0x18 through 0x2f after the Actor base.
    std::uint8_t reserved_18[24U]{};
    /// Eight-byte player-specific value at offset 0x30.
    std::uint64_t player_value{};
};

/// Compiled NPC layout whose explicit reserved bytes place the value at the fixture's offset 0x34.
struct ClassRecoveryNpcLayoutOracle final : ClassRecoveryActorLayoutOracle {
    /// Twenty-eight reserved bytes covering offsets 0x18 through 0x33 after the Actor base.
    std::uint8_t reserved_18[28U]{};
    /// Four-byte NPC-specific value at offset 0x34.
    std::uint32_t npc_value{};
};

/// Shared byte counts keep Low P-code accesses and oracle rows aligned with the compiled source-model layouts.
inline constexpr std::int64_t entity_base_layout_size_bytes =
    static_cast<std::int64_t>(sizeof(ClassRecoveryEntityLayoutOracle));
/// Reserved Entity-derived payload before the Vehicle-specific value.
inline constexpr std::int64_t vehicle_padding_after_base_bytes = 8;
/// Reserved Entity-derived payload before the Ped-specific value.
inline constexpr std::int64_t ped_padding_after_base_bytes = 12;
/// Reserved Actor-derived payload before the Player-specific value.
inline constexpr std::int64_t player_padding_after_base_bytes = 24;
/// Reserved Actor-derived payload before the NPC-specific value.
inline constexpr std::int64_t npc_padding_after_base_bytes = 28;
/// Byte offset of the Vehicle-specific field shared by the fixture and oracle.
inline constexpr std::int64_t vehicle_value_offset_bytes =
    entity_base_layout_size_bytes + vehicle_padding_after_base_bytes;
/// Byte offset of the Ped-specific field shared by the fixture and oracle.
inline constexpr std::int64_t ped_value_offset_bytes =
    entity_base_layout_size_bytes + ped_padding_after_base_bytes;
/// Byte offset of the Player-specific field shared by the fixture and oracle.
inline constexpr std::int64_t player_value_offset_bytes =
    static_cast<std::int64_t>(sizeof(ClassRecoveryActorLayoutOracle)) + player_padding_after_base_bytes;
/// Byte offset of the NPC-specific field shared by the fixture and oracle.
inline constexpr std::int64_t npc_value_offset_bytes =
    static_cast<std::int64_t>(sizeof(ClassRecoveryActorLayoutOracle)) + npc_padding_after_base_bytes;
/// Byte offset of Vehicle's pointer back to its own instance.
inline constexpr std::int64_t vehicle_self_reference_offset_bytes = vehicle_value_offset_bytes + 8;

static_assert(entity_base_layout_size_bytes == 0x18);
static_assert(sizeof(ClassRecoveryActorLayoutOracle) == 0x18);
static_assert(vehicle_value_offset_bytes == 0x20);
static_assert(vehicle_self_reference_offset_bytes == 0x28);
static_assert(ped_value_offset_bytes == 0x24);
static_assert(player_value_offset_bytes == 0x30);
static_assert(npc_value_offset_bytes == 0x34);

/// Computes a direct member's byte offset within its complete fixture object using the active target ABI.
/// @tparam TObject Complete object type containing the member.
/// @tparam TMember Direct member type used to obtain the member address.
/// @param object Complete object whose base address defines offset zero.
/// @param member Direct data member whose byte position is being checked.
/// @return Nonnegative byte displacement from the complete object to the member.
template <typename TObject, typename TMember>
[[nodiscard]] std::int64_t class_layout_member_offset(const TObject& object, const TMember& member) noexcept {
    const auto object_address = reinterpret_cast<std::uintptr_t>(&object);
    const auto member_address = reinterpret_cast<std::uintptr_t>(&member);
    return static_cast<std::int64_t>(member_address - object_address);
}

/// Assembles deterministic one-operation-per-instruction fixtures and resolves symbolic local branch labels.
/// The helper emits the same core-owned decoded instruction records consumed by service graph construction.
class ClassRecoveryFixture final {
public:
    /// Creates an empty function fixture at the supplied code address.
    /// @param name Stable function name used by graph identities and report labels.
    /// @param entry First machine instruction address in the fixture.
    ClassRecoveryFixture(std::string name, std::uint64_t entry)
        : name_(std::move(name)), entry_(entry), next_(entry) {}

    /// Appends one ordinary Low P-code operation at the next machine instruction address.
    /// @param low_operation Exact raw operation and storage operands supplied to the local graph builder.
    /// @return Assigned instruction address used to trace report provenance.
    std::uint64_t emit(PcodeOp low_operation) {
        return append(std::move(low_operation), FlowInfo{});
    }

    /// Binds a unique local label to the next instruction address.
    /// @param label_name Symbolic branch target referenced by branch and cbranch helpers.
    /// @return No value; duplicate labels are fixture construction errors.
    void label(std::string label_name) {
        labels_.insert_or_assign(std::move(label_name), next_);
    }

    /// Appends a conditional branch with an exact fallthrough and deferred target fixup.
    /// @param target_label Label naming the taken-edge destination block.
    /// @param condition One-byte Low P-code condition varnode.
    /// @return Address assigned to the conditional branch.
    std::uint64_t cbranch(std::string target_label, StorageLocation condition) {
        FlowInfo flow;
        flow.kind = FlowKind::conditional_branch;
        flow.has_fallthrough = true;
        const auto address = append(operation(PcodeOpcode::cbranch, std::nullopt,
                                              {storage("const", 0U), std::move(condition)}), flow);
        fixups_.emplace_back(instructions_.size() - 1U, std::move(target_label));
        return address;
    }

    /// Appends a direct machine call with its constant target and normal continuation.
    /// @param target_entry Absolute entry address encoded by the raw CALL operand.
    /// @return Address assigned to the call operation.
    std::uint64_t call(std::uint64_t target_entry) {
        FlowInfo flow;
        flow.kind = FlowKind::call;
        flow.target = Address{AddressSpaceId{"ram"}, target_entry};
        flow.has_fallthrough = true;
        return append(operation(PcodeOpcode::call, std::nullopt, {storage("const", target_entry)}), flow);
    }

    /// Appends a terminal Low P-code RETURN instruction.
    /// @return Address assigned to the return operation.
    std::uint64_t return_from_function() {
        FlowInfo flow;
        flow.kind = FlowKind::return_op;
        flow.has_fallthrough = false;
        flow.terminal = true;
        return append(operation(PcodeOpcode::return_op, std::nullopt, {storage("const", 0U)}), flow);
    }

    /// Resolves every branch label and returns the completed portable function input.
    /// @param profile Optional established ABI stack and return-address facts attached to this function.
    /// @return Standalone Low P-code snapshot with exact instruction membership.
    /// @errors Throws logic_error if a branch references an absent label.
    [[nodiscard]] GlobalDfgFunctionInput finish(
        std::optional<GlobalDfgMachineEffectProfile> profile = std::nullopt) {
        for (const auto& [instruction_index, label_name] : fixups_) {
            const auto found = labels_.find(label_name);
            if (found == labels_.end())
                throw std::logic_error("Unresolved class-recovery fixture label: " + label_name);
            auto& target_instruction = instructions_.at(instruction_index);
            auto& low_operation = target_instruction.pcode.operations.front();
            low_operation.inputs.front() = storage("const", found->second);
            target_instruction.flow.target = Address{AddressSpaceId{"ram"}, found->second};
        }
        return function_input(name_, "ram", entry_, std::move(instructions_), std::move(profile));
    }

private:
    /// Appends an instruction record and advances the monotonically increasing fixture address.
    /// @param low_operation Raw Low P-code operation retained without source-level additions.
    /// @param flow Provider-decoded control-flow fact paired with this instruction.
    /// @return Address assigned before the fixture cursor advances.
    std::uint64_t append(PcodeOp low_operation, FlowInfo flow) {
        const auto address = next_++;
        instructions_.push_back(one_operation_instruction(
            name_, "ram", address, std::move(low_operation), std::move(flow)));
        return address;
    }

    /// Stable function label used to construct instruction and function identities.
    std::string name_;
    /// Absolute code entry retained by the generated function key.
    std::uint64_t entry_{};
    /// Address assigned to the next emitted instruction.
    std::uint64_t next_{};
    /// Completed instruction sequence in machine execution layout order.
    std::vector<Instruction> instructions_;
    /// Local labels resolved only after every fixture block has been emitted.
    std::map<std::string, std::uint64_t> labels_;
    /// Deferred instruction/label pairs for exact local branch target construction.
    std::vector<std::pair<std::size_t, std::string>> fixups_;
};

/// Emits a pointer-based field LOAD followed by a preserving data consumer.
/// @param fixture Function receiving the generated address and memory operations.
/// @param base Exact storage slice holding the object pointer or nested pointer value.
/// @param field_offset Signed constant byte offset added to base.
/// @param width Access width in bytes, retained by both the output varnode and memory fact.
/// @param temporary Stable unique-space seed for address and loaded value temporaries.
/// @param consumer Optional destination storage that keeps the loaded value live in the local DFG.
/// @return Output storage receiving the memory content before the optional COPY.
[[nodiscard]] StorageLocation emit_field_load(ClassRecoveryFixture& fixture, StorageLocation base,
                                              std::int64_t field_offset, std::uint32_t width,
                                              std::uint64_t temporary,
                                              std::optional<StorageLocation> consumer = std::nullopt) {
    const auto address = storage("unique", temporary, 8U);
    const auto value = storage("unique", temporary + 8U, width);
    fixture.emit(operation(PcodeOpcode::int_add, address,
                           {std::move(base), storage("const", std::bit_cast<std::uint64_t>(field_offset), 8U)}));
    fixture.emit(operation(PcodeOpcode::load, value, {storage("const", 1U), address}, memory_space("ram")));
    if (consumer)
        fixture.emit(operation(PcodeOpcode::copy, *consumer, {value}));
    return value;
}

/// Emits a pointer-based field STORE with a constant machine value.
/// @param fixture Function receiving the generated address and memory operations.
/// @param base Exact storage slice holding the object pointer or nested pointer value.
/// @param field_offset Signed constant byte offset added to base.
/// @param width Access width in bytes written by the Low P-code STORE.
/// @param temporary Stable unique-space seed for the computed address.
/// @param bits Constant bit pattern written to the selected field.
/// @return No value; the memory access remains directly inspectable in the immutable graph.
void emit_field_store(ClassRecoveryFixture& fixture, StorageLocation base, std::int64_t field_offset,
                      std::uint32_t width, std::uint64_t temporary, std::uint64_t bits) {
    const auto address = storage("unique", temporary, 8U);
    fixture.emit(operation(PcodeOpcode::int_add, address,
                           {std::move(base), storage("const", std::bit_cast<std::uint64_t>(field_offset), 8U)}));
    fixture.emit(operation(PcodeOpcode::store, std::nullopt,
                           {storage("const", 1U), address, storage("const", bits, width)}, memory_space("ram")));
}

/// Emits a pointer-based field STORE whose content comes from an existing SSA storage value.
/// This form preserves call-return and self-pointer provenance that a constant-only store would erase.
/// @param fixture Function receiving the generated address and memory operation.
/// @param base Exact storage slice holding the object pointer or a saved copy of it.
/// @param field_offset Signed constant byte offset added to base.
/// @param width Access width in bytes; it must match the value slice's width or fixture creation fails.
/// @param temporary Unique-space seed for the computed address.
/// @param value Storage containing the value written to memory.
/// @return No value; the memory access remains inspectable in the immutable graph.
void emit_field_store_value(ClassRecoveryFixture& fixture, StorageLocation base, std::int64_t field_offset,
                            std::uint32_t width, std::uint64_t temporary, StorageLocation value) {
    // A mismatched slice would silently produce Low P-code whose report width disagrees with the requested field.
    if (value.size != width)
        throw std::invalid_argument("Class-recovery fixture STORE width must match its source value slice");
    const auto address = storage("unique", temporary, 8U);
    fixture.emit(operation(PcodeOpcode::int_add, address,
                           {std::move(base), storage("const", std::bit_cast<std::uint64_t>(field_offset), 8U)}));
    fixture.emit(operation(PcodeOpcode::store, std::nullopt,
                           {storage("const", 1U), address, std::move(value)}, memory_space("ram")));
}

/// Emits a pointer-field LOAD followed by one access on the pointed-to object.
/// @param fixture Function receiving the nested pointer chain.
/// @param receiver Candidate class pointer whose selected field stores the nested pointer.
/// @param temporary Unique-space seed that keeps every generated pointer and address distinct.
/// @param pointer_field_offset Parent-object offset of the pointer being followed.
/// @param nested_field_offset Offset of the field accessed through that pointer.
/// @param write_nested True to STORE the nested field; false to LOAD and retain its value.
/// @param consumer Optional register/unique destination that keeps a nested LOAD live for traversal.
/// @return Memory access content storage for the nested LOAD, or an empty unique slice after a STORE.
[[nodiscard]] StorageLocation emit_nested_xxx_access(ClassRecoveryFixture& fixture, StorageLocation receiver,
                                                     std::uint64_t temporary, std::int64_t pointer_field_offset,
                                                     std::int64_t nested_field_offset, bool write_nested,
                                                     std::optional<StorageLocation> consumer = std::nullopt) {
    const auto pointer = emit_field_load(fixture, std::move(receiver), pointer_field_offset, 8U, temporary);
    if (write_nested) {
        emit_field_store(fixture, pointer, nested_field_offset, 4U, temporary + 0x20U, 0x55U);
        return storage("unique", temporary + 0x28U, 4U);
    }
    return emit_field_load(fixture, pointer, nested_field_offset, 4U, temporary + 0x20U,
                           std::move(consumer));
}

/// Locates a direct call boundary by its raw absolute target value.
/// @param graph Immutable caller graph containing the call-site index.
/// @param entry Absolute callee entry encoded by the direct CALL.
/// @return Matching call boundary or null if the graph has no such call.
[[nodiscard]] const GlobalDfgCallBoundary* direct_call(const GlobalDfgLocalGraph& graph, std::uint64_t entry) {
    const auto found = std::ranges::find(graph.call_boundaries, entry, &GlobalDfgCallBoundary::direct_target);
    return found == graph.call_boundaries.end() ? nullptr : &*found;
}

/// Locates an access at one exact normalized field offset for fixture assertions and report traversal origins.
/// @param graph Immutable local graph containing the memory-access records.
/// @param offset Signed byte offset expected in the normalized object-relative address.
/// @param write True to select STORE evidence, false to select LOAD evidence.
/// @return First access matching direction and offset or graph.memory_accesses.end().
[[nodiscard]] std::vector<GlobalDfgMemoryAccess>::const_iterator find_access(
    const GlobalDfgLocalGraph& graph, std::int64_t offset, bool write = false) {
    return std::ranges::find_if(graph.memory_accesses, [&](const auto& access) {
        return access.is_write == write && access.normalized_offset == offset;
    });
}

/// Builds a shared Entity method with common fields, a local type switch, two variant fields, and nested XXX access.
/// @param entry Function entry address for the shared callee graph.
/// @param receiver Exact first-argument storage slice representing Entity* this.
/// @return Portable function input with type==1 and type==2 guarded field evidence.
[[nodiscard]] GlobalDfgFunctionInput build_entity_access(std::uint64_t entry, StorageLocation receiver) {
    const auto vehicle_condition = storage("unique", entry + 0x28U, 1U);
    const auto ped_condition = storage("unique", entry + 0x30U, 1U);
    ClassRecoveryFixture fixture{"entity_access_X", entry};
    static_cast<void>(emit_field_load(fixture, receiver, 0x00, 8U, entry + 0x100U,
                                     storage("unique", entry + 0x110U, 8U)));
    // Compare the exact LOAD output so discriminator provenance identifies its machine memory fact directly.
    const auto tag = emit_field_load(fixture, receiver, 0x08, 4U, entry + 0x120U);
    fixture.emit(operation(PcodeOpcode::int_equal, vehicle_condition, {tag, storage("const", 1U, 4U)}));
    fixture.cbranch("vehicle", vehicle_condition);
    fixture.emit(operation(PcodeOpcode::int_equal, ped_condition, {tag, storage("const", 2U, 4U)}));
    fixture.cbranch("ped", ped_condition);
    fixture.return_from_function();
    fixture.label("vehicle");
    static_cast<void>(emit_field_load(fixture, receiver, vehicle_value_offset_bytes, 8U, entry + 0x200U,
                                     storage("unique", entry + 0x210U, 8U)));
    static_cast<void>(emit_nested_xxx_access(fixture, receiver, entry + 0x220U, 0x10, 0x20, false,
                                             storage("unique", entry + 0x230U, 4U)));
    const auto self_reference = emit_field_load(fixture, receiver, vehicle_self_reference_offset_bytes, 8U,
                                                entry + 0x238U);
    // This second LOAD follows Vehicle* back to Vehicle::vehicle_value, so it keeps the full eight-byte field width.
    static_cast<void>(emit_field_load(fixture, self_reference, vehicle_value_offset_bytes, 8U, entry + 0x258U));
    emit_field_store(fixture, receiver, vehicle_value_offset_bytes, 8U, entry + 0x240U, 0x101U);
    fixture.return_from_function();
    fixture.label("ped");
    static_cast<void>(emit_field_load(fixture, receiver, ped_value_offset_bytes, 4U, entry + 0x300U,
                                     storage("unique", entry + 0x310U, 4U)));
    static_cast<void>(emit_nested_xxx_access(fixture, receiver, entry + 0x320U, 0x10, 0x20, false));
    emit_field_store(fixture, receiver, ped_value_offset_bytes, 4U, entry + 0x340U, 0x202U);
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds guarded callers whose same-object discriminator values must remain separate at a common Entity callee.
/// @param name Stable caller function name included in call-context evidence.
/// @param entry Caller code entry address.
/// @param callee_entry Shared Entity method address.
/// @param receiver First argument storage passed unchanged to the callee.
/// @param discriminator Constant required to reach the direct call.
/// @return Portable caller input with a tag LOAD, exact branch guard, and one direct call.
[[nodiscard]] GlobalDfgFunctionInput build_guarded_caller(std::string name, std::uint64_t entry,
                                                           std::uint64_t callee_entry, StorageLocation receiver,
                                                           std::uint64_t discriminator) {
    const auto condition = storage("unique", entry + 0x28U, 1U);
    ClassRecoveryFixture fixture{name, entry};
    // Keep the caller's compared tag equal to the LOAD output so query-time context mapping has exact provenance.
    const auto tag = emit_field_load(fixture, receiver, 0x08, 4U, entry + 0x100U);
    fixture.emit(operation(PcodeOpcode::int_equal, condition,
                           {tag, storage("const", discriminator, 4U)}));
    fixture.cbranch("invoke", condition);
    fixture.return_from_function();
    fixture.label("invoke");
    fixture.call(callee_entry);
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds a guarded constructor caller whose type check directly dominates the constructor call.
/// @param name Stable caller name retained in interprocedural context evidence.
/// @param entry Caller function entry address.
/// @param constructor_entry Direct target of the derived constructor.
/// @param receiver Exact first-argument storage containing the object pointer.
/// @param discriminator Tag constant required to call the constructor.
/// @return Low P-code function that returns immediately after the guarded constructor call.
[[nodiscard]] GlobalDfgFunctionInput build_guarded_constructor_caller(std::string name, std::uint64_t entry,
                                                                      std::uint64_t constructor_entry,
                                                                      StorageLocation receiver,
                                                                      std::uint64_t discriminator) {
    const auto condition = storage("unique", entry + 0x28U, 1U);
    ClassRecoveryFixture fixture{std::move(name), entry};
    const auto tag = emit_field_load(fixture, receiver, 0x08, 4U, entry + 0x100U);
    fixture.emit(operation(PcodeOpcode::int_equal, condition,
                           {tag, storage("const", discriminator, 4U)}));
    fixture.cbranch("construct", condition);
    fixture.return_from_function();
    fixture.label("construct");
    fixture.call(constructor_entry);
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds a second independent discriminator hierarchy with structurally matching nested XXX accesses.
/// @param entry Shared Actor method address.
/// @param receiver Exact first-argument storage slice representing Actor* this.
/// @return Portable function input guarded by type values 10 and 11.
[[nodiscard]] GlobalDfgFunctionInput build_actor_access(std::uint64_t entry, StorageLocation receiver) {
    const auto player_condition = storage("unique", entry + 0x28U, 1U);
    const auto npc_condition = storage("unique", entry + 0x30U, 1U);
    ClassRecoveryFixture fixture{"actor_access_X", entry};
    static_cast<void>(emit_field_load(fixture, receiver, 0x00, 8U, entry + 0x100U,
                                     storage("unique", entry + 0x110U, 8U)));
    // Reuse the direct LOAD result as the compared discriminator value for exact local tag provenance.
    const auto tag = emit_field_load(fixture, receiver, 0x08, 4U, entry + 0x120U);
    fixture.emit(operation(PcodeOpcode::int_equal, player_condition, {tag, storage("const", 10U, 4U)}));
    fixture.cbranch("player", player_condition);
    fixture.emit(operation(PcodeOpcode::int_equal, npc_condition, {tag, storage("const", 11U, 4U)}));
    fixture.cbranch("npc", npc_condition);
    fixture.return_from_function();
    fixture.label("player");
    static_cast<void>(emit_field_load(fixture, receiver, player_value_offset_bytes, 8U, entry + 0x200U,
                                     storage("unique", entry + 0x210U, 8U)));
    static_cast<void>(emit_nested_xxx_access(fixture, receiver, entry + 0x220U, 0x10, 0x24, false,
                                             storage("unique", entry + 0x230U, 4U)));
    emit_field_store(fixture, receiver, player_value_offset_bytes, 8U, entry + 0x250U, 0x303U);
    fixture.return_from_function();
    fixture.label("npc");
    static_cast<void>(emit_field_load(fixture, receiver, npc_value_offset_bytes, 4U, entry + 0x300U,
                                     storage("unique", entry + 0x310U, 4U)));
    static_cast<void>(emit_nested_xxx_access(fixture, receiver, entry + 0x320U, 0x10, 0x24, false));
    emit_field_store(fixture, receiver, npc_value_offset_bytes, 4U, entry + 0x350U, 0x404U);
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds an unguarded nested-object writer so child-field stores remain independent of a parent discriminator proof.
/// @param name Stable function name identifying the parent hierarchy in graph provenance.
/// @param entry Function code entry address.
/// @param receiver Exact first-argument storage slice holding the parent object pointer.
/// @param field_offset Nested XXX field displacement stored by this function.
/// @return Portable Low P-code function storing four bytes through the selected nested pointer field.
[[nodiscard]] GlobalDfgFunctionInput build_nested_xxx_writer(std::string name, std::uint64_t entry,
                                                             StorageLocation receiver,
                                                             std::int64_t field_offset) {
    ClassRecoveryFixture fixture{std::move(name), entry};
    static_cast<void>(emit_nested_xxx_access(fixture, receiver, entry + 0x100U, 0x10,
                                             field_offset, true));
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds the XXX constructor that returns its incoming instance pointer without touching any XXX field.
/// @param entry Constructor function code entry.
/// @param receiver First-argument storage containing XXX* this.
/// @return Low P-code function whose RAX return is an unchanged copy of the incoming instance address.
[[nodiscard]] GlobalDfgFunctionInput build_xxx_constructor(std::uint64_t entry, StorageLocation receiver) {
    ClassRecoveryFixture fixture{"xxx_constructor", entry};
    fixture.emit(operation(PcodeOpcode::copy, storage("register", 0x00U, 8U), {std::move(receiver)}));
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds the Entity constructor, which initializes its base fields and adopts the XXX constructor's return value.
/// @param entry Entity constructor code entry.
/// @param xxx_constructor_entry Direct target of the shared XXX constructor.
/// @param receiver First-argument storage containing Entity* this.
/// @return Low P-code function with id, discriminator, and nested-pointer stores before returning this.
[[nodiscard]] GlobalDfgFunctionInput build_entity_constructor(std::uint64_t entry,
                                                               std::uint64_t xxx_constructor_entry,
                                                               StorageLocation receiver) {
    const auto saved_receiver = storage("unique", entry + 0x100U, 8U);
    ClassRecoveryFixture fixture{"entity_constructor", entry};
    fixture.emit(operation(PcodeOpcode::copy, saved_receiver, {receiver}));
    fixture.emit(operation(PcodeOpcode::copy, receiver, {storage("register", 0x10U, 8U)}));
    fixture.call(xxx_constructor_entry);
    emit_field_store(fixture, saved_receiver, 0x00, 8U, entry + 0x110U, 0U);
    emit_field_store(fixture, saved_receiver, 0x08, 4U, entry + 0x120U, 0U);
    emit_field_store_value(fixture, saved_receiver, 0x10, 8U, entry + 0x130U,
                           storage("register", 0x00U, 8U));
    fixture.emit(operation(PcodeOpcode::copy, storage("register", 0x00U, 8U), {saved_receiver}));
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds Vehicle construction by initializing Entity state before guarded Vehicle-specific fields.
/// @param entry Vehicle constructor code entry.
/// @param entity_constructor_entry Direct target of the Entity base constructor.
/// @param receiver First-argument storage containing Vehicle* this.
/// @return Low P-code function that initializes base state, records the Vehicle tag, and writes a self pointer.
[[nodiscard]] GlobalDfgFunctionInput build_vehicle_constructor(std::uint64_t entry,
                                                               std::uint64_t entity_constructor_entry,
                                                               StorageLocation receiver) {
    const auto saved_receiver = storage("unique", entry + 0x100U, 8U);
    const auto saved_nested = storage("unique", entry + 0x108U, 8U);
    ClassRecoveryFixture fixture{"vehicle_constructor", entry};
    fixture.emit(operation(PcodeOpcode::copy, saved_receiver, {receiver}));
    fixture.emit(operation(PcodeOpcode::copy, saved_nested, {storage("register", 0x10U, 8U)}));
    fixture.emit(operation(PcodeOpcode::copy, receiver, {saved_receiver}));
    fixture.emit(operation(PcodeOpcode::copy, storage("register", 0x10U, 8U), {saved_nested}));
    fixture.call(entity_constructor_entry);
    // The base call may alter object memory, so the derived constructor establishes its discriminator afterward.
    emit_field_store(fixture, saved_receiver, 0x08, 4U, entry + 0x110U, 1U);
    emit_field_store(fixture, saved_receiver, vehicle_value_offset_bytes, 8U, entry + 0x118U, 0x101U);
    emit_field_store_value(fixture, saved_receiver, vehicle_self_reference_offset_bytes, 8U, entry + 0x128U,
                           saved_receiver);
    fixture.emit(operation(PcodeOpcode::copy, storage("register", 0x00U, 8U), {saved_receiver}));
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds the Actor constructor, initializing its common fields and shared XXX pointer through call-return data.
/// @param entry Actor constructor code entry.
/// @param xxx_constructor_entry Direct target of the shared XXX constructor.
/// @param receiver First-argument storage containing Actor* this.
/// @return Low P-code function with Actor base-field stores and an identity return.
[[nodiscard]] GlobalDfgFunctionInput build_actor_constructor(std::uint64_t entry,
                                                              std::uint64_t xxx_constructor_entry,
                                                              StorageLocation receiver) {
    const auto saved_receiver = storage("unique", entry + 0x100U, 8U);
    ClassRecoveryFixture fixture{"actor_constructor", entry};
    fixture.emit(operation(PcodeOpcode::copy, saved_receiver, {receiver}));
    fixture.emit(operation(PcodeOpcode::copy, receiver, {storage("register", 0x10U, 8U)}));
    fixture.call(xxx_constructor_entry);
    emit_field_store(fixture, saved_receiver, 0x00, 8U, entry + 0x110U, 0U);
    emit_field_store(fixture, saved_receiver, 0x08, 4U, entry + 0x120U, 0U);
    emit_field_store_value(fixture, saved_receiver, 0x10, 8U, entry + 0x130U,
                           storage("register", 0x00U, 8U));
    fixture.emit(operation(PcodeOpcode::copy, storage("register", 0x00U, 8U), {saved_receiver}));
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds Player construction by initializing Actor state before guarded Player-specific fields.
/// @param entry Player constructor code entry.
/// @param actor_constructor_entry Direct target of the Actor base constructor.
/// @param receiver First-argument storage containing Player* this.
/// @return Low P-code function that delegates common initialization, tags Player, and returns the original pointer.
[[nodiscard]] GlobalDfgFunctionInput build_player_constructor(std::uint64_t entry,
                                                              std::uint64_t actor_constructor_entry,
                                                              StorageLocation receiver) {
    const auto saved_receiver = storage("unique", entry + 0x100U, 8U);
    const auto saved_nested = storage("unique", entry + 0x108U, 8U);
    ClassRecoveryFixture fixture{"player_constructor", entry};
    fixture.emit(operation(PcodeOpcode::copy, saved_receiver, {receiver}));
    fixture.emit(operation(PcodeOpcode::copy, saved_nested, {storage("register", 0x10U, 8U)}));
    fixture.emit(operation(PcodeOpcode::copy, receiver, {saved_receiver}));
    fixture.emit(operation(PcodeOpcode::copy, storage("register", 0x10U, 8U), {saved_nested}));
    fixture.call(actor_constructor_entry);
    // The Actor call can change object memory, so the derived constructor establishes its discriminator afterward.
    emit_field_store(fixture, saved_receiver, 0x08, 4U, entry + 0x110U, 10U);
    emit_field_store(fixture, saved_receiver, player_value_offset_bytes, 8U, entry + 0x120U, 0x303U);
    fixture.emit(operation(PcodeOpcode::copy, storage("register", 0x00U, 8U), {saved_receiver}));
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds one standalone handler that guards an Actor method with a distinct discriminator constant.
/// @param name Stable caller function name.
/// @param entry Caller function entry address.
/// @param callee_entry Shared Actor method address.
/// @param receiver Actor pointer passed through the first machine argument.
/// @param discriminator Required type value that reaches the call.
/// @return Portable guarded caller function snapshot.
[[nodiscard]] GlobalDfgFunctionInput build_actor_caller(std::string name, std::uint64_t entry,
                                                        std::uint64_t callee_entry, StorageLocation receiver,
                                                        std::uint64_t discriminator) {
    const auto condition = storage("unique", entry + 0x28U, 1U);
    ClassRecoveryFixture fixture{name, entry};
    // Direct tag LOAD provenance lets the shared callee inherit only this caller's exact equality guard.
    const auto tag = emit_field_load(fixture, receiver, 0x08, 4U, entry + 0x100U);
    fixture.emit(operation(PcodeOpcode::int_equal, condition,
                           {tag, storage("const", discriminator, 4U)}));
    fixture.cbranch("invoke", condition);
    fixture.return_from_function();
    fixture.label("invoke");
    fixture.call(callee_entry);
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds a transparent parameter relay whose only semantic action is a direct call to the next function.
/// @param name Stable function name retained in call-chain provenance.
/// @param entry Function entry address.
/// @param target Entry address of the next function in the parameter transit chain.
/// @return Portable Low P-code function with CALL followed by RETURN and no receiver rewrite.
[[nodiscard]] GlobalDfgFunctionInput build_parameter_relay(std::string name, std::uint64_t entry,
                                                            std::uint64_t target) {
    ClassRecoveryFixture fixture{name, entry};
    fixture.call(target);
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds a leaf method that reads an object field and returns it in the machine RAX register.
/// @param name Stable function label for graph and source-model reporting.
/// @param entry Leaf method code entry.
/// @param receiver First argument storage for the owning class instance.
/// @param field_offset Object-relative field displacement that supplies the return value.
/// @param temporary Unique-space seed for the computed memory address and loaded scalar.
/// @return Portable Low P-code function with a field read, RAX COPY, and RETURN.
[[nodiscard]] GlobalDfgFunctionInput build_return_leaf(std::string name, std::uint64_t entry,
                                                       StorageLocation receiver, std::int64_t field_offset,
                                                       std::uint64_t temporary) {
    ClassRecoveryFixture fixture{name, entry};
    const auto field = emit_field_load(fixture, receiver, field_offset, 8U, temporary);
    fixture.emit(operation(PcodeOpcode::copy, storage("register", 0x00U, 8U), {field}));
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds a return relay that relies on the callee's RAX value as its own implicit return value.
/// @param name Stable relay function name.
/// @param entry Relay function entry address.
/// @param child_entry Child function address whose return reaches this function's exit.
/// @return Portable call-through function with no artificial RAX self-copy.
[[nodiscard]] GlobalDfgFunctionInput build_return_relay(std::string name, std::uint64_t entry,
                                                        std::uint64_t child_entry) {
    ClassRecoveryFixture fixture{name, entry};
    fixture.call(child_entry);
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds a camera class with ordinary fields and a field_offset + index * stride array address.
/// @param entry Camera method code entry address.
/// @param receiver Exact first-argument storage holding Camera* this.
/// @param index Exact machine storage consumed as the array index.
/// @return Portable fixture whose indexed reads and writes expose stride four at offset 0x40.
[[nodiscard]] GlobalDfgFunctionInput build_camera_array_method(std::uint64_t entry, StorageLocation receiver,
                                                               StorageLocation index) {
    const auto array_base = storage("unique", entry + 0x100U, 8U);
    const auto scaled_index = storage("unique", entry + 0x108U, 8U);
    const auto element_address = storage("unique", entry + 0x110U, 8U);
    const auto array_element = storage("unique", entry + 0x118U, 4U);
    ClassRecoveryFixture fixture{"camera_sample", entry};
    static_cast<void>(emit_field_load(fixture, receiver, 0, 4U, entry + 0x20U,
                                     storage("unique", entry + 0x28U, 4U)));
    emit_field_store(fixture, receiver, 8, 4U, entry + 0x30U, 0xCAFEU);
    fixture.emit(operation(PcodeOpcode::int_add, array_base,
                           {receiver, storage("const", 0x40U, 8U)}));
    fixture.emit(operation(PcodeOpcode::int_mult, scaled_index,
                           {index, storage("const", 4U, 8U)}));
    fixture.emit(operation(PcodeOpcode::int_add, element_address, {array_base, scaled_index}));
    fixture.emit(operation(PcodeOpcode::load, array_element, {storage("const", 1U), element_address},
                           memory_space("ram")));
    fixture.emit(operation(PcodeOpcode::copy, storage("unique", entry + 0x120U, 4U), {array_element}));
    fixture.emit(operation(PcodeOpcode::store, std::nullopt,
                           {storage("const", 1U), element_address, storage("const", 0x1234U, 4U)},
                           memory_space("ram")));
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds a Win64 caller that passes its fifth argument pointer through the outgoing stack-argument slot.
/// @param entry Caller function code entry address.
/// @param callee_entry Five-argument function entry.
/// @param object_address Constant address of the payload object passed as argument five.
/// @param profile Established Win64 stack pointer and return-address effect facts.
/// @return Portable caller input that materializes the object pointer, stores argument five, and calls the method.
[[nodiscard]] GlobalDfgFunctionInput build_fifth_argument_caller(std::uint64_t entry, std::uint64_t callee_entry,
                                                                 std::uint64_t object_address,
                                                                 GlobalDfgMachineEffectProfile profile) {
    const auto rsp = *profile.stack_pointer;
    const auto pointer_value = storage("unique", entry + 0x08U, 8U);
    const auto outgoing_address = storage("unique", entry + 0x10U, 8U);
    ClassRecoveryFixture fixture{"fifth_argument_caller", entry};
    fixture.emit(operation(PcodeOpcode::copy, pointer_value, {storage("const", object_address, 8U)}));
    fixture.emit(operation(PcodeOpcode::int_add, outgoing_address,
                           {rsp, storage("const", 0x20U, 8U)}));
    fixture.emit(operation(PcodeOpcode::store, std::nullopt,
                           {storage("const", 1U), outgoing_address, pointer_value},
                           memory_space("ram")));
    fixture.call(callee_entry);
    fixture.return_from_function();
    return fixture.finish(std::move(profile));
}

/// Builds a function whose fifth ABI argument is loaded from the entry stack and used as a class pointer.
/// @param entry Callee code entry address.
/// @param profile Established Win64 stack pointer and return-address effect facts.
/// @return Portable five-argument function input with a stack pointer LOAD and field_0x40 dereference.
[[nodiscard]] GlobalDfgFunctionInput build_fifth_argument_method(std::uint64_t entry,
                                                                 GlobalDfgMachineEffectProfile profile) {
    const auto rsp = *profile.stack_pointer;
    const auto argument_address = storage("unique", entry + 0x100U, 8U);
    const auto fifth_pointer = storage("unique", entry + 0x108U, 8U);
    const auto field_address = storage("unique", entry + 0x110U, 8U);
    const auto field_value = storage("unique", entry + 0x118U, 8U);
    ClassRecoveryFixture fixture{"fifth_argument_method", entry};
    fixture.emit(operation(PcodeOpcode::int_add, argument_address,
                           {rsp, storage("const", 0x28U, 8U)}));
    fixture.emit(operation(PcodeOpcode::load, fifth_pointer,
                           {storage("const", 1U), argument_address}, memory_space("ram")));
    fixture.emit(operation(PcodeOpcode::int_add, field_address,
                           {fifth_pointer, storage("const", 0x40U, 8U)}));
    fixture.emit(operation(PcodeOpcode::load, field_value,
                           {storage("const", 1U), field_address}, memory_space("ram")));
    fixture.emit(operation(PcodeOpcode::copy, storage("register", 0xA0U, 8U), {field_value}));
    fixture.return_from_function();
    return fixture.finish(std::move(profile));
}

/// Builds the terminating node of an indirect recursive A-to-B-to-C-to-A call cycle.
/// @param entry Function A entry address.
/// @param next_entry Function B entry called only when the counter is nonzero.
/// @param receiver Exact first-argument pointer storage carried through the cycle.
/// @return Portable function with a zero-counter base case and one recursive path.
[[nodiscard]] GlobalDfgFunctionInput build_recursive_entry(std::uint64_t entry, std::uint64_t next_entry,
                                                           StorageLocation receiver) {
    const auto counter = storage("unique", entry + 0x10U, 4U);
    const auto condition = storage("unique", entry + 0x18U, 1U);
    ClassRecoveryFixture fixture{"recursive_A", entry};
    static_cast<void>(emit_field_load(fixture, receiver, 8, 4U, entry + 0x100U, counter));
    fixture.emit(operation(PcodeOpcode::int_equal, condition, {counter, storage("const", 0U, 4U)}));
    fixture.cbranch("stop", condition);
    fixture.call(next_entry);
    fixture.emit(operation(PcodeOpcode::copy, storage("unique", entry + 0x200U, 8U),
                           {storage("register", 0x00U, 8U)}));
    fixture.return_from_function();
    fixture.label("stop");
    fixture.emit(operation(PcodeOpcode::copy, storage("register", 0x00U, 8U), {storage("const", 0U, 8U)}));
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds a generic class oracle candidate with an exact function-local receiver storage root.
/// @param family Opaque analysis grouping key with no source-language name.
/// @param function Function graph containing the candidate receiver.
/// @param receiver Exact storage slice used as the candidate object pointer.
/// @param end_offset One-past-last byte offset scanned for this candidate.
/// @param graph_version Optional graph revision pinned by the integration fixture.
/// @return Portable class-recovery request row.
[[nodiscard]] GlobalDfgClassRecoveryCandidate recovery_candidate(
    std::string family, const GlobalDfgFunctionInput& function, StorageLocation receiver,
    std::int64_t end_offset = 0x100, std::optional<std::uint64_t> graph_version = std::nullopt) {
    return GlobalDfgClassRecoveryCandidate{std::move(family), function.function.key, std::move(receiver),
                                           0, end_offset, graph_version};
}

/// Stores one source-model field expectation used only after machine analysis has completed.
struct OracleField final {
    /// Semantic field name included only in the report and comparison output.
    std::string semantic_name;
    /// Generic recovered layout identity expected from machine evidence.
    std::string type_id;
    /// Expected signed byte displacement from the containing object.
    std::int64_t offset{};
    /// Expected access width in bytes.
    std::uint32_t width{};
    /// True when the field is reached through a scaled array index.
    bool array{};
    /// Expected array element stride, when array is true.
    std::optional<std::uint32_t> stride;
    /// True when the field is the hierarchy discriminator.
    bool discriminator{};
    /// True when the field contains a nested object pointer.
    bool pointer{};
    /// True when the field is shared across two or more observed tag values.
    bool shared{};
    /// Optional target identity expected when pointer provenance proves a unique pointee layout.
    std::optional<std::string> pointer_target_type_id;
};

/// Stores an expected source-model field and its actual comparison result.
struct OracleComparison final {
    /// Expected field and generic recovered layout location.
    OracleField expected;
    /// True only when the recovered location and all expected attributes agree.
    bool matched{};
};

/// Stores one asserted interprocedural route and its bounded Global DFG query outcome for the recovery report.
struct ClassRecoveryPathObservation final {
    /// Human-readable scenario name shown above the route diagram.
    std::string title;
    /// Completeness status and stable reason taken from the underlying resolver or traversal result.
    std::string query_status;
    /// Mermaid flowchart source for the route whose call edges are asserted by the integration test.
    std::string mermaid_diagram;
};

/// Finds one generic recovered layout by its stable identity.
/// @param result Completed class-recovery result.
/// @param type_id Machine-generated identity requested by the oracle.
/// @return Matching layout or null when the analyzer did not recover it.
[[nodiscard]] const GlobalDfgRecoveredType* recovered_type(
    const GlobalDfgClassRecoveryResult& result, std::string_view type_id) {
    const auto found = std::ranges::find(result.types, type_id, &GlobalDfgRecoveredType::type_id);
    return found == result.types.end() ? nullptr : &*found;
}

/// Finds an exact byte-range field inside one recovered layout.
/// @param type Recovered layout owning the field vector.
/// @param offset Expected signed byte displacement.
/// @param width Expected access width in bytes.
/// @param array True to require an indexed-array field.
/// @param stride Expected array element byte stride when array is true.
/// @return Exact matching field or null.
[[nodiscard]] const GlobalDfgRecoveredField* recovered_field(
    const GlobalDfgRecoveredType& type, std::int64_t offset, std::uint32_t width,
    bool array = false, std::optional<std::uint32_t> stride = std::nullopt) {
    const auto found = std::ranges::find_if(type.fields, [&](const auto& field) {
        return field.offset == offset && field.width_bytes == width && field.indexed_array == array &&
               field.array_element_stride_bytes == stride;
    });
    return found == type.fields.end() ? nullptr : &*found;
}

/// Finds one exact packed logical range in a recovered layout.
/// @param type Recovered object or nested-pointer layout owning the bit fields.
/// @param offset Byte displacement of the physical storage container.
/// @param storage_width_bytes Physical container width in bytes.
/// @param begin_bit Inclusive least-significant-bit index expected by the oracle.
/// @param end_bit Exclusive least-significant-bit index expected by the oracle.
/// @return Exact recovered range or null when the analyzer did not prove it.
[[nodiscard]] const GlobalDfgRecoveredBitField* recovered_bit_field(
    const GlobalDfgRecoveredType& type, std::int64_t offset, std::uint32_t storage_width_bytes,
    std::uint32_t begin_bit, std::uint32_t end_bit) {
    const auto found = std::ranges::find_if(type.bit_fields, [&](const auto& field) {
        return field.offset == offset && field.storage_width_bytes == storage_width_bytes &&
               field.bit_range == GlobalDfgBitRange{begin_bit, end_bit};
    });
    return found == type.bit_fields.end() ? nullptr : &*found;
}

/// Escapes potentially structural Mermaid characters while preserving their rendered spelling in a label.
/// @param value Source or destination bit-range text used in a quoted node or edge label.
/// @return Mermaid-safe text with shape delimiters encoded as visible HTML entities.
[[nodiscard]] std::string mermaid_bit_label(std::string_view value) {
    std::string escaped;
    for (const char character : value) {
        switch (character) {
            case '&': escaped += "&amp;"; break;
            case '"': escaped += "&quot;"; break;
            case '[': escaped += "&#91;"; break;
            case ']': escaped += "&#93;"; break;
            case '(': escaped += "&#40;"; break;
            case ')': escaped += "&#41;"; break;
            case '|': escaped += "&#124;"; break;
            case '\n':
            case '\r': escaped += "<br/>"; break;
            default: escaped.push_back(character); break;
        }
    }
    return escaped;
}

/// Formats one half-open bit interval in least-significant-bit coordinates.
/// @param range Exact interval returned by the transparent value-flow service.
/// @return Human-readable interval using the service's canonical half-open notation.
[[nodiscard]] std::string bit_range_text(GlobalDfgBitRange range) {
    return "[" + std::to_string(range.begin_bit) + "," + std::to_string(range.end_bit) + ")";
}

/// Names the semantic interpretation of one transition without changing the service's precision claim.
/// @param semantics Public transformation category returned by Transparent value-flow traversal.
/// @return Stable readable label suitable for the fixture's Markdown evidence.
[[nodiscard]] std::string_view value_flow_semantics_text(GlobalDfgValueFlowSemantics semantics) noexcept {
    switch (semantics) {
        case GlobalDfgValueFlowSemantics::exact_identity: return "exact identity";
        case GlobalDfgValueFlowSemantics::extraction_or_composition: return "extract or compose";
        case GlobalDfgValueFlowSemantics::inversion: return "inversion";
        case GlobalDfgValueFlowSemantics::sign_replication: return "sign replication";
        case GlobalDfgValueFlowSemantics::constant_fill: return "constant fill";
        case GlobalDfgValueFlowSemantics::computed_dependency: return "computed dependency";
        case GlobalDfgValueFlowSemantics::unresolved_dependency: return "unresolved dependency";
    }
    return "unknown relation";
}

/// Names range certainty separately from a transformation's semantic category.
/// @param precision Public precision contract returned for one value-flow transition.
/// @return Stable exact, conservative, or unresolved label for report readers.
[[nodiscard]] std::string_view value_flow_precision_text(GlobalDfgValueFlowPrecision precision) noexcept {
    switch (precision) {
        case GlobalDfgValueFlowPrecision::exact_mapping: return "exact mapping";
        case GlobalDfgValueFlowPrecision::conservative_support: return "conservative support";
        case GlobalDfgValueFlowPrecision::unresolved: return "unresolved range";
    }
    return "unknown precision";
}

/// Renders only the exact transition path retained with one recovered packed field.
/// @param evidence Packed field evidence containing service-returned range transitions and operation witnesses.
/// @return Mermaid flowchart with source and destination bit coordinates on each semantic edge.
[[nodiscard]] std::string render_packed_bitfield_route(const GlobalDfgClassBitFieldEvidence& evidence,
                                                       const GlobalDfgLocalGraph& graph) {
    std::vector<GlobalDfgNodeRef> nodes;
    for (const auto& transition : evidence.value_flow_route) {
        if (transition.source && std::ranges::find(nodes, *transition.source) == nodes.end())
            nodes.push_back(*transition.source);
        if (std::ranges::find(nodes, transition.destination) == nodes.end())
            nodes.push_back(transition.destination);
    }
    const auto node_name = [&](const GlobalDfgNodeRef& node) {
        if (node.id == evidence.container_value && !node.is_operation)
            return std::string{evidence.is_write ? "stored container / " : "loaded container / "} +
                   std::to_string(evidence.storage_width_bytes * 8U) + " bits";
        auto name = std::string{node.is_operation ? "O" : "V"} + std::to_string(node.id);
        if (!node.is_operation) {
            const auto value = std::ranges::find(graph.values, node.id, &GlobalDfgValue::id);
            if (value != graph.values.end() && value->storage)
                name += " / " + value->storage->space.name() + ":0x" +
                        std::format("{:x}", value->storage->offset) + ":" +
                        std::to_string(value->storage->size);
        }
        return name;
    };
    std::ostringstream output;
    output << "flowchart LR\n";
    for (std::size_t index = 0U; index < nodes.size(); ++index) {
        output << "N" << index << "[\"" << mermaid_bit_label(node_name(nodes[index])) << "\"]\n";
    }
    for (const auto& transition : evidence.value_flow_route) {
        if (!transition.source)
            continue;
        const auto source = static_cast<std::size_t>(std::ranges::find(nodes, *transition.source) - nodes.begin());
        const auto destination = static_cast<std::size_t>(
            std::ranges::find(nodes, transition.destination) - nodes.begin());
        const auto pair_count = std::min(transition.source_ranges.size(), transition.destination_ranges.size());
        for (std::size_t range_index = 0U; range_index < pair_count; ++range_index) {
            const auto label = std::string{value_flow_semantics_text(transition.semantics)} + " / " +
                               bit_range_text(transition.source_ranges[range_index]) + " to " +
                               bit_range_text(transition.destination_ranges[range_index]) + " / " +
                               std::string{pcode_opcode_name(transition.operation)} + " / " +
                               std::string{value_flow_precision_text(transition.precision)} + " / guard " +
                               transition.guard;
            // Dashed styling keeps computed support visually distinct from an exact bit-for-bit mapping.
            const bool exact_mapping = transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
                                       transition.semantics != GlobalDfgValueFlowSemantics::computed_dependency;
            output << "N" << source << (exact_mapping ? " -->|" : " -.->|") << mermaid_bit_label(label) << "| N"
                   << destination << "\n";
        }
    }
    if (evidence.value_flow_route.empty())
        output << "Empty[\"No exact bit-range route returned\"]\n";
    return output.str();
}

/// Escapes Markdown table syntax and line breaks in evidence strings.
/// @param value Arbitrary function, guard, or type identity.
/// @return One-line Markdown table cell.
[[nodiscard]] std::string markdown_cell(std::string_view value) {
    std::string result;
    for (const auto character : value) {
        if (character == '|')
            result += "\\|";
        else if (character == '\r' || character == '\n')
            result.push_back(' ');
        else
            result.push_back(character);
    }
    return result;
}

/// Renders only query-returned call-boundary edges that belong to a named fixture path.
/// @param slice Bounded dependency slice returned by the Global DFG service.
/// @param edge_kind Exact interprocedural relationship retained for this route.
/// @param functions Function names that define the route and exclude unrelated caller alternatives.
/// @return Mermaid flowchart in semantic dependency direction, or a visible empty-route node.
[[nodiscard]] std::string render_call_route_diagram(
    const GlobalDfgSliceResult& slice, GlobalDfgEdgeKind edge_kind,
    std::span<const std::string_view> functions) {
    std::vector<GlobalDfgNodeRef> nodes;
    std::vector<const GlobalDfgSliceEdge*> edges;
    for (const auto& edge : slice.edges) {
        if (edge.kind != edge_kind)
            continue;
        const auto dependency_function = edge.dependency.function.entity.value();
        const auto dependent_function = edge.dependent.function.entity.value();
        if (std::ranges::find(functions, dependency_function) == functions.end() ||
            std::ranges::find(functions, dependent_function) == functions.end())
            continue;
        edges.push_back(&edge);
        if (std::ranges::find(nodes, edge.dependency) == nodes.end())
            nodes.push_back(edge.dependency);
        if (std::ranges::find(nodes, edge.dependent) == nodes.end())
            nodes.push_back(edge.dependent);
    }

    std::ostringstream output;
    output << "flowchart LR\n";
    for (std::size_t index = 0; index < nodes.size(); ++index) {
        const auto& node = nodes[index];
        output << "N" << index << "[\"" << node.function.entity.value() << " / "
               << (node.is_operation ? "O" : "V") << node.id << "\"]\n";
    }
    for (const auto* edge : edges) {
        const auto dependency = static_cast<std::size_t>(std::ranges::find(nodes, edge->dependency) - nodes.begin());
        const auto dependent = static_cast<std::size_t>(std::ranges::find(nodes, edge->dependent) - nodes.begin());
        const auto label = edge_kind == GlobalDfgEdgeKind::call_argument_binding ? "argument binding" : "call return";
        output << "N" << dependency << " -->|" << label << "| N" << dependent << "\n";
    }
    if (edges.empty())
        output << "Empty[\"No matching call-boundary edge returned\"]\n";
    return output.str();
}

/// Summarizes one slice's bounded search outcome without implying that partial evidence is complete.
/// @param slice Actual backward or forward traversal result returned by the service.
/// @return Stable completeness, reason, state, and selected-route edge counts for a report caption.
[[nodiscard]] std::string slice_status(const GlobalDfgSliceResult& slice) {
    return std::string{slice.incomplete ? "partial: " : "complete"} +
           (slice.incomplete ? slice.incomplete_reason : std::string{""}) + "; states " +
           std::to_string(slice.visited_states) + "; edges " + std::to_string(slice.edges.size());
}

/// Formats one signed field displacement in stable hexadecimal notation.
/// @param offset Signed object-relative byte offset.
/// @return Hexadecimal offset with a leading minus sign when needed.
[[nodiscard]] std::string offset_text(std::int64_t offset) {
    const auto magnitude = offset < 0 ? static_cast<std::uint64_t>(-(offset + 1)) + 1U
                                      : static_cast<std::uint64_t>(offset);
    std::ostringstream output;
    output << (offset < 0 ? "-0x" : "0x") << std::hex << magnitude;
    return output.str();
}

/// Gives the fixture's scaled-index register a readable name while retaining its exact byte range.
/// @param storage Storage slice supplying an indexed field address.
/// @return Human-readable register alias plus machine identity, or the exact generic storage identity.
[[nodiscard]] std::string index_storage_text(const StorageLocation& storage) {
    if (storage.space.name() == "register" && storage.offset == 0x10U && storage.size == 4U)
        return "RDX_index (register:0x10:4)";
    return storage.space.name() + ":0x" + std::format("{:x}", storage.offset) + ":" +
           std::to_string(storage.size);
}

/// Formats observed discriminator constants without source-language names.
/// @param values Exact machine constants retained with one field observation.
/// @return Stable decimal list or none.
[[nodiscard]] std::string discriminator_text(std::span<const std::uint64_t> values) {
    if (values.empty())
        return "none";
    std::string text;
    for (const auto value : values) {
        if (!text.empty())
            text += ", ";
        text += std::to_string(value);
    }
    return text;
}

/// Renders actual recovery output beside independent source-model expectations.
/// @param result Machine-derived class recovery output.
/// @param oracle_source Commented fixture declarations; never passed to the analyzer.
/// @param comparisons Expected source fields and exact machine comparison outcomes.
/// @param extra_evidence_count Number of recovered ranges not present in the source oracle.
/// @param context_observations Interprocedural guard and caller-path results returned by the service.
/// @param call_input_observations ABI entry-location resolutions, including the fifth stack argument.
/// @param path_observations Query-backed parameter, return, stack, and recursion routes shown at the report end.
/// @return Deterministic Markdown containing hierarchy, field, provenance, and uncertainty views.
[[nodiscard]] std::string render_class_recovery_report(
    const GlobalDfgClassRecoveryResult& result, std::string_view oracle_source,
    std::span<const OracleComparison> comparisons, std::size_t extra_evidence_count,
    std::span<const report::GlobalDfgContextReportObservation> context_observations,
    std::span<const report::GlobalDfgCallInputReportObservation> call_input_observations,
    std::span<const ClassRecoveryPathObservation> path_observations) {
    const std::string fence(3U, static_cast<char>(96));
    std::ostringstream output;
    output << "# Interprocedural Class-Recovery Report\n\n"
           << "The analyzer sees only Low P-code and Global DFG records. Generic recovered identities are generated "
              "from machine evidence; discriminator variants do not by themselves prove source-language inheritance.\n\n"
           << "## Analysis summary\n\n| Measure | Result |\n|---|---:|\n"
           << "| Recovered type-like layouts | " << result.types.size() << " |\n"
           << "| Retained memory-access evidence | " << result.evidence.size() << " |\n"
           << "| Recovered logical bit fields | " << result.bit_field_evidence.size() << " |\n"
           << "| Transparent value-flow queries | " << result.value_flow_query_count << " |\n"
           << "| Value-flow transitions examined | " << result.value_flow_transition_count << " |\n"
           << "| Visited graph/query states | " << result.visited_states << " |\n"
           << "| Coherent target snapshot | " << result.target_snapshot_version << " |\n"
           << "| Completeness | " << (result.incomplete ? "partial" : "complete") << " |\n"
           << "| Oracle fields matched | "
           << std::ranges::count_if(comparisons, [](const auto& row) { return row.matched; }) << " / "
           << comparisons.size() << " |\n"
           << "| Extra recovered ranges | " << extra_evidence_count << " |\n\n";
    if (result.incomplete_reasons.empty())
        output << "No recovery budget or modeling limit was reported.\n\n";
    else {
        output << "Incomplete reasons: ";
        for (std::size_t index = 0; index < result.incomplete_reasons.size(); ++index) {
            if (index != 0U)
                output << ", ";
            output << "\"" << markdown_cell(result.incomplete_reasons[index]) << "\"";
        }
        output << ".\n\n";
    }
    output << "Packed-field value-flow analysis: "
           << (result.bit_field_analysis_incomplete ? "partial" : "complete") << ".";
    if (!result.bit_field_incomplete_reasons.empty()) {
        output << " Reasons: ";
        for (std::size_t index = 0U; index < result.bit_field_incomplete_reasons.size(); ++index) {
            if (index != 0U)
                output << ", ";
            output << '`' << markdown_cell(result.bit_field_incomplete_reasons[index]) << '`';
        }
    }
    output << "\n\n";
    output << "## Independent source-model oracle\n\n"
           << "The declarations below explain the fixture only; they are never parsed by the analyzer.\n\n"
           << "The XXX constructor returns its incoming instance address and performs no field writes. Entity and "
              "Actor field uses therefore supply separate XXX field evidence; their pointer slots resolve to one "
              "nested target because both store the return of the same direct constructor call. Vehicle's "
              "self-reference is linked back to its discriminator variant because the constructor stores the "
              "known tag before the self-pointer field.\n\n"
           << fence << "cpp\n" << oracle_source << "\n" << fence << "\n\n"
           << "## Recovered layout relationships\n\n" << fence << "mermaid\nflowchart LR\n";
    for (std::size_t index = 0; index < result.types.size(); ++index) {
        const auto& type = result.types[index];
        output << "T" << index << "[\"" << markdown_cell(type.type_id);
        if (type.discriminator_value)
            output << " | tag == " << *type.discriminator_value;
        if (type.nested_pointer_target)
            output << " | nested target";
        output << "\"]\n";
    }
    for (std::size_t index = 0; index < result.types.size(); ++index) {
        const auto& type = result.types[index];
        if (type.parent_type_id) {
            const auto parent = std::ranges::find(result.types, *type.parent_type_id,
                                                   &GlobalDfgRecoveredType::type_id);
            if (parent != result.types.end())
                output << "T" << std::distance(result.types.begin(), parent) << " -->|tag variant| T" << index
                       << "\n";
        }
        for (const auto& field : type.fields) {
            if (!field.pointer_target_type_id)
                continue;
            const auto target = std::ranges::find(result.types, *field.pointer_target_type_id,
                                                  &GlobalDfgRecoveredType::type_id);
            if (target != result.types.end())
                output << "T" << index << " -->|field " << offset_text(field.offset) << "| T"
                       << std::distance(result.types.begin(), target) << "\n";
        }
    }
    output << fence << "\n\n## Recovered field layouts\n\n";
    for (const auto& type : result.types) {
        output << "### " << markdown_cell(type.type_id) << "\n\n"
               << "- Parent layout: " << (type.parent_type_id ? markdown_cell(*type.parent_type_id) : "none")
               << "\n- Discriminator offset: "
               << (type.discriminator_offset ? offset_text(*type.discriminator_offset) : "none")
               << "\n- Discriminator value: "
               << (type.discriminator_value ? std::to_string(*type.discriminator_value) : "none")
               << "\n- Candidate families: ";
        for (std::size_t index = 0; index < type.contributing_families.size(); ++index) {
            if (index != 0U)
                output << ", ";
            output << markdown_cell(type.contributing_families[index]);
        }
        output << "\n\n| Offset | Width | Reads | Writes | Role | Array stride | Tags |\n"
                  "|---:|---:|---:|---:|---|---:|---|\n";
        if (type.fields.empty())
            output << "| — | — | — | — | no fields | — | — |\n";
        for (const auto& field : type.fields) {
            std::string role = field.discriminator ? "discriminator" : "field";
            if (field.pointer)
                role += "; pointer";
            if (field.shared_across_variants)
                role += "; shared across observed tags";
            if (field.indexed_array)
                role += "; indexed element";
            output << "| " << offset_text(field.offset) << " | " << field.width_bytes << " | " << field.read_count
                   << " | " << field.write_count << " | " << role << " | "
                   << (field.array_element_stride_bytes ? std::to_string(*field.array_element_stride_bytes) : "—")
                   << " | " << discriminator_text(field.discriminator_values) << " |\n";
            if (field.pointer_target_type_id)
                output << "\nPointer target for " << offset_text(field.offset) << ": "
                       << markdown_cell(*field.pointer_target_type_id) << ".\n";
        }
        if (!type.bit_fields.empty()) {
            output << "\n#### Logical bit fields from transparent value flow\n\n"
                      "Each row is a logical range inside the physical byte container above. Ranges use the "
                      "service's least-significant-bit coordinates; computed dependencies are excluded from exact "
                      "field mapping.\n\n"
                   << "| Container offset | Bytes read | Logical bit range | Reads | Writes | Tags |\n"
                      "|---:|---:|---:|---:|---:|---|\n";
            for (const auto& bit_field : type.bit_fields)
                output << "| " << offset_text(bit_field.offset) << " | " << bit_field.storage_width_bytes << " | `"
                       << bit_range_text(bit_field.bit_range) << "` | " << bit_field.read_count << " | "
                       << bit_field.write_count << " | " << discriminator_text(bit_field.discriminator_values)
                       << " |\n";
        }
        output << "\n";
    }
    output << "## Memory-access evidence\n\n"
           << "Each row is one machine LOAD or STORE. Pointer-chain offsets show the nested dereferences from a "
              "candidate root; caller and local guards remain explicit machine evidence. A prior exact STORE of a "
              "family-known discriminator can tag later accesses in the same basic block; a call or block transition "
              "clears that local constructor fact. The tag source operation is retained in evidence provenance.\n\n"
           << "| Family | Function / operation | Graph revision | Access | Object path | Offset | Width | Local guard | Tags | Index × stride | Context |\n"
              "|---|---|---:|---|---|---:|---:|---|---|---|---|\n";
    for (const auto& evidence : result.evidence) {
        std::string path = "root";
        for (const auto offset : evidence.pointer_chain)
            path += " → " + offset_text(offset);
        const auto array = evidence.indexed_array_access && evidence.array_index_storage
                               ? index_storage_text(*evidence.array_index_storage) + " × " +
                                     (evidence.array_element_stride_bytes
                                                  ? std::to_string(*evidence.array_element_stride_bytes)
                                                  : "unknown")
                               : evidence.indexed_array_access ? "unknown index" : "—";
        output << "| " << markdown_cell(evidence.family_id) << " | "
               << markdown_cell(evidence.function.entity.value() + " / O" + std::to_string(evidence.operation))
               << " | " << evidence.graph_version << " | " << (evidence.is_write ? "STORE" : "LOAD") << " | "
               << path << " | "
               << offset_text(evidence.field_offset) << " | " << evidence.access_width_bytes << " | "
               << markdown_cell(evidence.local_guard) << " | "
               << discriminator_text(evidence.discriminator_values) << " | " << markdown_cell(array) << " | "
               << (evidence.context_incomplete ? "partial" : "complete") << " |\n";
    }
    if (result.evidence.empty())
        output << "| — | — | — | — | — | — | — | — | — | no evidence |\n";
    output << "\n## Indexed field-address equations\n\n"
           << "The base displacement and scaled runtime index are kept as separate machine facts and rendered as an "
              "explicit address equation.\n\n"
           << "| Family | Function | Access | Element width | Address equation |\n"
              "|---|---|---|---:|---|\n";
    bool has_indexed_evidence = false;
    for (const auto& evidence : result.evidence) {
        if (!evidence.indexed_array_access)
            continue;
        has_indexed_evidence = true;
        const auto index = evidence.array_index_storage ? index_storage_text(*evidence.array_index_storage)
                                                        : std::string{"unknown index"};
        const auto stride = evidence.array_element_stride_bytes
                                ? std::to_string(*evidence.array_element_stride_bytes)
                                : std::string{"unknown stride"};
        output << "| " << markdown_cell(evidence.family_id) << " | "
               << markdown_cell(evidence.function.entity.value()) << " | "
               << (evidence.is_write ? "STORE" : "LOAD") << " | " << evidence.access_width_bytes << " | `"
               << offset_text(evidence.field_offset) << " + " << markdown_cell(index) << " * " << stride
               << "` |\n";
    }
    if (!has_indexed_evidence)
        output << "| — | — | — | — | no indexed access proven |\n";
    output << "\n## Oracle comparison\n\n"
           << "Rows compare generic layout ID, offset, access width, array stride, and field role. Semantic labels are "
              "introduced only after the machine analysis.\n\n"
           << "| Oracle field | Recovered layout | Offset | Width | Expected role | Result |\n"
              "|---|---|---:|---:|---|---|\n";
    for (const auto& comparison : comparisons) {
        const auto& expected = comparison.expected;
        std::string role = expected.discriminator ? "discriminator" : "field";
        if (expected.pointer)
            role += "; pointer";
        if (expected.shared)
            role += "; shared";
        if (expected.array)
            role += "; array stride " + std::to_string(expected.stride.value_or(0U));
        output << "| " << markdown_cell(expected.semantic_name) << " | " << markdown_cell(expected.type_id) << " | "
               << offset_text(expected.offset) << " | " << expected.width << " | " << role << " | "
               << (comparison.matched ? "MATCH" : "MISSING OR MISMATCH") << " |\n";
    }
    output << "\nExtra recovered ranges outside the oracle: **" << extra_evidence_count << "**.\n\n"
           << "## Interprocedural discriminator contexts\n\n"
           << "Caller guards remain separate from each callee-local field guard. The rows below are returned context "
              "records; a shared base layout is concluded only after the final aggregation step.\n\n"
           << "| Query | Call-site chain | Caller guard | Callee-local guard | Compatibility | Object binding | Context |\n"
              "|---|---|---|---|---|---|---|\n";
    for (const auto& observation : context_observations) {
        const auto& context_result = observation.result;
        if (context_result.contexts.empty()) {
            output << "| " << markdown_cell(observation.label) << " | no caller context discovered | — | — | — | — | "
                   << (context_result.incomplete ? "incomplete" : "empty result") << " |\n";
            continue;
        }
        for (const auto& context : context_result.contexts) {
            std::string call_chain;
            for (const auto& call_site : context.call_chain) {
                if (!call_chain.empty())
                    call_chain += "<br/>";
                call_chain += markdown_cell(call_site);
            }
            // Preserve the query's three-valued compatibility result; an unknown match is not a compatible proof.
            const auto compatibility = context.compatibility == GlobalDfgContextCompatibility::compatible
                                           ? "compatible"
                                       : context.compatibility == GlobalDfgContextCompatibility::incompatible
                                           ? "incompatible"
                                           : "unknown";
            const auto context_status = context.unresolved_context
                                            ? "unresolved alternatives remain"
                                            : context_result.incomplete ? "partial query" : "resolved context";
            output << "| " << markdown_cell(observation.label) << " | "
                   << (call_chain.empty() ? "entry context" : call_chain) << " | "
                   << markdown_cell(context.caller_guard) << " | "
                   << markdown_cell(context.local_guard.expression) << " ("
                   << (context.local_guard.complete ? "complete" : "incomplete") << ") | " << compatibility
                   << " | " << (context.object_binding_proven ? "proven" : "unproven") << " | "
                   << context_status << " |\n";
        }
    }
    if (context_observations.empty())
        output << "| — | no contextual query supplied | — | — | — | — | — |\n";

    output << "\n## Caller-provided stack inputs\n\n"
           << "Demanded callee-entry slots are resolved at each caller's pre-call state. Provenance names the actual "
              "graph operations retained by the query, including the stack STORE when one supplies the argument.\n\n"
           << "| Call site | Callee | Entry slot | Callee LOAD | Resolved source and guard | Source provenance | Result |\n"
              "|---|---|---|---|---|---|---|\n";
    for (const auto& observation : call_input_observations) {
        std::string location = observation.requested_location.storage.space.name() + ":0x" +
                               std::format("{:x}", observation.requested_location.storage.offset) + ":" +
                               std::to_string(observation.requested_location.storage.size);
        if (observation.requested_location.memory_contents)
            location += " contents";
        std::string values;
        std::string provenance;
        for (const auto& alternative : observation.result.alternatives) {
            if (!values.empty())
                values += "<br/>";
            if (alternative.value.constant_value)
                values += "const:0x" + std::format("{:x}", *alternative.value.constant_value);
            else if (alternative.value.function && alternative.value.value_id)
                values += alternative.value.function->entity.value() + " V" +
                          std::to_string(*alternative.value.value_id);
            else if (alternative.value.storage)
                values += alternative.value.storage->space.name() + ":0x" +
                          std::format("{:x}", alternative.value.storage->offset) + ":" +
                          std::to_string(alternative.value.storage->size);
            else
                values += alternative.value.detail.empty() ? "unknown value" : markdown_cell(alternative.value.detail);
            if (alternative.guard != "true")
                values += " when " + markdown_cell(alternative.guard);
            for (const auto& source : alternative.provenance) {
                if (!provenance.empty())
                    provenance += "<br/>";
                provenance += markdown_cell(source.function.entity.value()) + "/" +
                              (source.is_operation ? "O" : "V") + std::to_string(source.id);
            }
        }
        const auto callee_load = observation.callee_load
                                    ? markdown_cell(observation.callee_load->function.entity.value()) + " O" +
                                          std::to_string(observation.callee_load->id)
                                    : "not supplied";
        const auto status = observation.result.has_unresolved_remainder
                                ? "partial: " + markdown_cell(observation.result.incomplete_reason)
                                : "complete";
        output << "| " << markdown_cell(observation.call_site) << " | "
               << markdown_cell(observation.callee_function) << " | `" << markdown_cell(location) << "` | "
               << callee_load << " | " << (values.empty() ? "no resolved value" : values) << " | "
               << (provenance.empty() ? "none" : provenance) << " | " << status << " |\n";
    }
    if (call_input_observations.empty())
        output << "| — | — | — | — | no stack input query | — | — |\n";

    output << "\n## Verified interprocedural traversal paths\n\n"
           << "Each route below is asserted against bounded Global DFG query results. The companion report shows the "
              "complete returned edge graph, guards, and any unresolved frontier for each selected traversal.\n\n";
    for (const auto& path : path_observations) {
        output << "### " << markdown_cell(path.title) << "\n\n"
               << "Query status: **" << markdown_cell(path.query_status) << "**.\n\n"
               << fence << "mermaid\n" << path.mermaid_diagram << "\n" << fence << "\n\n";
    }
    if (path_observations.empty())
        output << "No interprocedural traversal path was supplied.\n\n";
    auto report = output.str();
    if (report.ends_with("\n\n"))
        report.pop_back();
    return report;
}

/// Renders a focused packed-layout report with machine-derived bit ranges beside the independent source oracle.
/// @param type Recovered type-like layout containing the packed storage field.
/// @param result Complete recovery result whose raw bit evidence and flow routes remain auditable.
/// @param oracle_source Commented packed declaration used only to verify the expected field positions.
/// @param source_names Oracle field names keyed by exact expected bit range; names never enter analysis.
/// @return Deterministic Markdown that distinguishes physical byte accesses from logical bit-field layout.
[[nodiscard]] std::string render_packed_bitfield_recovery_report(
    const GlobalDfgRecoveredType& type, const GlobalDfgClassRecoveryResult& result,
    std::string_view oracle_source,
    const std::map<std::pair<std::uint32_t, std::uint32_t>, std::string>& source_names,
    const GlobalDfgLocalGraph& graph) {
    const std::string fence(3U, static_cast<char>(96));
    std::ostringstream output;
    output << "# Packed-Structure Class-Recovery Report\n\n"
           << "The analyzer receives only Low P-code and public Global DFG queries. The byte access below remains a "
              "two-byte storage unit; recovered members are half-open value-bit intervals from exact transparent "
              "read routes, numbered from the least-significant bit. Source names come only from the independent oracle.\n\n"
           << "## Recovery summary\n\n| Measure | Result |\n|---|---:|\n"
           << "| Recovered layout | " << markdown_cell(type.type_id) << " |\n"
           << "| Physical access evidence | " << result.evidence.size() << " |\n"
           << "| Logical bit-field evidence | " << result.bit_field_evidence.size() << " |\n"
           << "| Transparent value-flow queries | " << result.value_flow_query_count << " |\n"
           << "| Semantic transitions examined | " << result.value_flow_transition_count << " |\n"
           << "| Byte-layout recovery incomplete | " << (result.incomplete ? "yes" : "no") << " |\n"
           << "| Packed-field value flow partial | " << (result.bit_field_analysis_incomplete ? "yes" : "no")
           << " |\n\n"
           << "Packed-field value-flow reasons: ";
    if (result.bit_field_incomplete_reasons.empty())
        output << "none.\n\n";
    else {
        for (std::size_t index = 0U; index < result.bit_field_incomplete_reasons.size(); ++index) {
            if (index != 0U)
                output << ", ";
            output << '`' << markdown_cell(result.bit_field_incomplete_reasons[index]) << '`';
        }
        output << ". Partial traversals retain exact reads and any store routes returned below.\n\n";
    }
    output
           << "## Independent packed-layout oracle\n\n"
           << "This declaration documents the fixture's expected layout; it is never parsed by recovery.\n\n"
           << fence << "cpp\n" << oracle_source << "\n" << fence << "\n\n"
           << "## Physical storage and recovered logical members\n\n"
           << "The Low P-code reads and writes the complete 16-bit container at object offset `0x20`. Transparent "
              "flow selects three adjacent fields inside that same container: the seven-bit member begins at bit 3 "
              "and crosses the byte boundary, while the six-bit generation member occupies the high bits. A write "
              "count means a full-width container STORE physically covered the bit interval; the route separately "
              "shows whether the selected field was copied or computed.\n\n"
           << "| Object byte offset | Container bytes | Recovered field | Container bits | Reads | Writes | Oracle member | Result |\n"
              "|---:|---:|---|---:|---:|---:|---|---|\n";
    for (const auto& field : type.bit_fields) {
        const auto source_name = source_names.find({field.bit_range.begin_bit, field.bit_range.end_bit});
        const auto logical_name = "field_bits_" + std::to_string(field.bit_range.begin_bit) + "_" +
                                  std::to_string(field.bit_range.end_bit);
        output << "| " << offset_text(field.offset) << " | " << field.storage_width_bytes << " bytes | `"
               << logical_name << "` | `" << bit_range_text(field.bit_range) << "` | " << field.read_count << " | "
               << field.write_count << " | "
               << (source_name == source_names.end() ? "no oracle member" : source_name->second) << " | "
               << (source_name == source_names.end() ? "EXTRA" : "MATCH") << " |\n";
    }
    if (type.bit_fields.empty())
        output << "| none | none | no packed field recovered | none | 0 | 0 | enabled and mode | MISSING |\n";
    output << "\n## Transparent value-flow routes\n\n"
           << "Read edges below use only exact payload mappings to establish field boundaries. Solid arrows show "
              "exact mappings; dotted arrows show computed, conservative, or unresolved dependencies. Container-write "
              "routes explain how updated bits reach the STORE but never turn computed support into an exact copy. "
              "P-code operations appear as witnesses.\n\n";
    for (const auto& field : type.bit_fields) {
        output << "### Field at object +" << offset_text(field.offset) << " bits `"
               << bit_range_text(field.bit_range) << "`\n\n";
        const auto matching_routes = std::ranges::find_if(result.bit_field_evidence, [&](const auto& evidence) {
            return evidence.field_offset == field.offset && evidence.storage_width_bytes == field.storage_width_bytes &&
                   evidence.bit_range == field.bit_range;
        });
        if (matching_routes == result.bit_field_evidence.end()) {
            output << "No retained route evidence.\n\n";
            continue;
        }
        for (const auto& evidence : result.bit_field_evidence) {
            if (evidence.field_offset != field.offset ||
                evidence.storage_width_bytes != field.storage_width_bytes || evidence.bit_range != field.bit_range)
                continue;
            output << "#### " << (evidence.is_write ? "Container STORE coverage" : "Read extraction") << "\n\n"
                   << "Physical access: **" << evidence.storage_width_bytes << " bytes** from `"
                   << evidence.function.entity.value() << "`, memory access `O" << evidence.memory_access
                   << "`. Value-flow origin: `V" << evidence.container_value << "`; transitions: "
                   << evidence.value_flow_route.size() << ".\n\n"
                   << fence << "mermaid\n" << render_packed_bitfield_route(evidence, graph) << fence << "\n\n";
        }
    }
    return output.str();
}

/// Writes generated report bytes and compares them with a checked-in golden.
/// @param name Stable report filename stem.
/// @param contents Complete deterministic Markdown to write and compare.
/// @param update_golden Legacy per-test switch retained for call-site compatibility; CMake snapshot mode is authoritative.
/// @return No value; GoogleTest records filesystem or complete-text comparison failures.
void verify_class_recovery_report(std::string_view name, std::string_view contents, bool update_golden = false) {
    const auto category = std::filesystem::path{report::report_category_for_name(name)};
    const auto report_name = std::string{name} + ".md";
    const auto generated_path = std::filesystem::path{RECODE_SIMPLE_CLASS_RECOVERY_REPORT_PATH} / category / report_name;
    const auto golden_path =
        std::filesystem::path{RECODE_SIMPLE_CLASS_RECOVERY_GOLDEN_REPORT_PATH} / category / report_name;
    // CMake chooses VERIFY or REWRITE centrally so individual tests cannot silently update a baseline.
    static_cast<void>(update_golden);
    const auto comparison = recode::tests::report_snapshots::verify_or_rewrite(generated_path, golden_path, contents);
    EXPECT_TRUE(comparison.success) << comparison.message;
}

/// Builds an untagged configuration structure method with observed fields at offsets zero and eight.
/// @param entry Function entry address.
/// @param receiver First-argument pointer storage for Configuration* this.
/// @return Portable Low P-code input containing a read/write pair on each field.
[[nodiscard]] GlobalDfgFunctionInput build_configuration_method(std::uint64_t entry, StorageLocation receiver) {
    ClassRecoveryFixture fixture{"configuration_read_write", entry};
    static_cast<void>(emit_field_load(fixture, receiver, 0, 4U, entry + 0x10U,
                                     storage("unique", entry + 0x18U, 4U)));
    emit_field_store(fixture, receiver, 0, 4U, entry + 0x20U, 0x11U);
    static_cast<void>(emit_field_load(fixture, receiver, 8, 8U, entry + 0x30U,
                                     storage("unique", entry + 0x38U, 8U)));
    emit_field_store(fixture, receiver, 8, 8U, entry + 0x40U, 0x22U);
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds one packed-structure method that extracts all three adjacent bit fields, updates the unaligned mode and
/// high generation fields, and stores the recomposed two-byte container. Exact byte order is attached to the
/// snapshot so low-bit placement is reviewable rather than guessed from P-code alone.
/// @param entry Function entry address used by the graph identity and report.
/// @param receiver Storage slice containing the candidate object pointer.
/// @return Low P-code snapshot for 3-bit, 7-bit, and 6-bit fields filling one 16-bit container.
[[nodiscard]] GlobalDfgFunctionInput build_packed_flags_method(std::uint64_t entry, StorageLocation receiver) {
    ClassRecoveryFixture fixture{"packed_flags_update", entry};
    const auto loaded = emit_field_load(fixture, receiver, 0x20, 2U, entry + 0x10U);
    const auto enabled = storage("unique", entry + 0x30U, 2U);
    const auto shifted_mode = storage("unique", entry + 0x32U, 2U);
    const auto mode = storage("unique", entry + 0x34U, 2U);
    const auto incremented_mode = storage("unique", entry + 0x36U, 2U);
    const auto wrapped_mode = storage("unique", entry + 0x38U, 2U);
    const auto shifted_back = storage("unique", entry + 0x3aU, 2U);
    const auto shifted_generation = storage("unique", entry + 0x40U, 2U);
    const auto generation = storage("unique", entry + 0x42U, 2U);
    const auto incremented_generation = storage("unique", entry + 0x44U, 2U);
    const auto wrapped_generation = storage("unique", entry + 0x46U, 2U);
    const auto shifted_generation_back = storage("unique", entry + 0x50U, 2U);
    const auto preserved_enabled = storage("unique", entry + 0x3cU, 2U);
    const auto recomposed_mode = storage("unique", entry + 0x52U, 2U);
    const auto recomposed = storage("unique", entry + 0x54U, 2U);
    fixture.emit(operation(PcodeOpcode::int_and, enabled, {loaded, storage("const", 0x7U, 2U)}));
    fixture.emit(operation(PcodeOpcode::int_right, shifted_mode, {loaded, storage("const", 3U, 2U)}));
    fixture.emit(operation(PcodeOpcode::int_and, mode, {shifted_mode, storage("const", 0x7fU, 2U)}));
    fixture.emit(operation(PcodeOpcode::int_add, incremented_mode, {mode, storage("const", 1U, 2U)}));
    fixture.emit(operation(PcodeOpcode::int_and, wrapped_mode,
                           {incremented_mode, storage("const", 0x7fU, 2U)}));
    fixture.emit(operation(PcodeOpcode::int_left, shifted_back,
                           {wrapped_mode, storage("const", 3U, 2U)}));
    fixture.emit(operation(PcodeOpcode::int_right, shifted_generation,
                           {loaded, storage("const", 10U, 2U)}));
    fixture.emit(operation(PcodeOpcode::int_and, generation,
                           {shifted_generation, storage("const", 0x3fU, 2U)}));
    fixture.emit(operation(PcodeOpcode::int_add, incremented_generation,
                           {generation, storage("const", 1U, 2U)}));
    fixture.emit(operation(PcodeOpcode::int_and, wrapped_generation,
                           {incremented_generation, storage("const", 0x3fU, 2U)}));
    fixture.emit(operation(PcodeOpcode::int_left, shifted_generation_back,
                           {wrapped_generation, storage("const", 10U, 2U)}));
    fixture.emit(operation(PcodeOpcode::int_and, preserved_enabled,
                           {loaded, storage("const", 0x7U, 2U)}));
    fixture.emit(operation(PcodeOpcode::int_or, recomposed_mode, {preserved_enabled, shifted_back}));
    fixture.emit(operation(PcodeOpcode::int_or, recomposed, {recomposed_mode, shifted_generation_back}));
    emit_field_store_value(fixture, receiver, 0x20, 2U, entry + 0x60U, recomposed);
    // The method returns the observed low field so its exact extraction has a meaningful external use.
    fixture.emit(operation(PcodeOpcode::copy, storage("register", 0x00U, 2U), {enabled}));
    fixture.return_from_function();
    auto input = fixture.finish();
    input.memory_big_endian = false;
    return input;
}

/// Builds the final relay edge in the recursive call cycle.
/// @param entry Current function entry address.
/// @param target Entry address of the next function in A-to-B-to-C-to-A.
/// @return Portable function containing only a recursive CALL and RETURN.
[[nodiscard]] GlobalDfgFunctionInput build_recursive_relay(std::string name, std::uint64_t entry,
                                                            std::uint64_t target) {
    ClassRecoveryFixture fixture{std::move(name), entry};
    fixture.call(target);
    fixture.return_from_function();
    return fixture.finish();
}

/// Builds a public top-level call into the recursive fixture so query-time call contexts have an external root.
/// @param entry Driver code entry address.
/// @param recursive_entry Function A entry address.
/// @return Portable driver function with one call and a return.
[[nodiscard]] GlobalDfgFunctionInput build_recursion_driver(std::uint64_t entry,
                                                            std::uint64_t recursive_entry) {
    ClassRecoveryFixture fixture{"recursion_driver", entry};
    fixture.call(recursive_entry);
    fixture.return_from_function();
    return fixture.finish();
}

/// Returns a readable multi-line source sketch for one ordinary Global DFG report section.
/// @param name Stable fixture function name.
/// @return Indented C-like fixture explanation; line breaks are preserved by the report's fenced code block.
[[nodiscard]] std::string source_sketch(std::string_view name) {
    // The report generator writes sketches verbatim inside a code fence, so author each example in its final readable form.
    if (name == "xxx_constructor")
        return R"c(XXX *xxx_constructor(XXX *self) {
    // Return the instance address without writing either XXX data field.
    return self;
})c";
    if (name == "packed_flags_update")
        return R"c(struct PackedFlags {
    unsigned short enabled : 3;
    unsigned short mode : 7;
    unsigned short generation : 6;
};

unsigned short packed_flags_update(PackedFlags *p) {
    unsigned short raw = load_2_bytes((char *)p + 0x20);
    unsigned short enabled = raw & 0x7;
    unsigned short mode = (raw >> 3) & 0x7f;
    unsigned short generation = (raw >> 10) & 0x3f;
    unsigned short next_mode = (mode + 1) & 0x7f;
    unsigned short next_generation = (generation + 1) & 0x3f;
    unsigned short updated = enabled | (next_mode << 3) | (next_generation << 10);
    store_2_bytes((char *)p + 0x20, updated);
    return enabled;
})c";
    if (name == "entity_constructor")
        return R"c(Entity *entity_constructor(Entity *self, XXX *nested) {
    self->id = 0;
    self->type = 0;
    self->field_0x10 = xxx_constructor(nested);
    return self;
})c";
    if (name == "vehicle_constructor")
        return R"c(Vehicle *vehicle_constructor(Vehicle *self, XXX *nested) {
    entity_constructor(self, nested);
    self->type = 1;
    self->vehicle_value = 0x101;
    self->self_reference = self;
    return self;
})c";
    if (name == "actor_constructor")
        return R"c(Actor *actor_constructor(Actor *self, XXX *nested) {
    self->id = 0;
    self->type = 0;
    self->field_0x10 = xxx_constructor(nested);
    return self;
})c";
    if (name == "player_constructor")
        return R"c(Player *player_constructor(Player *self, XXX *nested) {
    actor_constructor(self, nested);
    self->type = 10;
    self->player_value = 0x303;
    return self;
})c";
    if (name == "construct_vehicle_guarded")
        return R"c(void construct_vehicle_guarded(Vehicle *self, XXX *nested) {
    if (self->type == 1) {
        vehicle_constructor(self, nested);
    }
})c";
    if (name == "construct_player_guarded")
        return R"c(void construct_player_guarded(Player *self, XXX *nested) {
    if (self->type == 10) {
        player_constructor(self, nested);
    }
})c";
    if (name == "entity_access_X")
        return R"c(void entity_access_X(Entity *p) {
    read p->id;
    switch (p->type) {
        case 1:
            read ((Vehicle *)p)->vehicle_value;
            read p->field_0x10->field_0x20;
            read ((Vehicle *)p)->self_reference->vehicle_value;
            break;
        case 2:
            read ((Ped *)p)->ped_value;
            write p->field_0x10->field_0x20;
            break;
    }
})c";
    if (name == "actor_access_X")
        return R"c(void actor_access_X(Actor *p) {
    read p->id;
    switch (p->type) {
        case 10:
            read ((Player *)p)->player_value;
            read p->field_0x10->field_0x24;
            break;
        case 11:
            read ((NPC *)p)->npc_value;
            write p->field_0x10->field_0x24;
            break;
    }
})c";
    if (name == "entity_nested_writer")
        return R"c(void nested_writer(Parent *p) {
    write p->field_0x10->field_0x20;
})c";
    if (name == "actor_nested_writer")
        return R"c(void nested_writer(Parent *p) {
    write p->field_0x10->field_0x24;
})c";
    if (name == "camera_sample")
        return R"c(void camera_sample(Camera *p, uint32_t i) {
    read p->zoom;
    write p->mode;
    read p->samples[i];
    write p->samples[i];
})c";
    if (name == "fifth_argument_method")
        return R"c(void fifth_argument_method(
    uint64_t a,
    uint64_t b,
    uint64_t c,
    uint64_t d,
    Payload *p) {
    read p->field_0x40;
})c";
    if (name == "recursive_A")
        return R"c(uint64_t recursive_A(Node *p) {
    if (p->remaining == 0) {
        return 0;
    }
    return recursive_B(p);
})c";
    if (name.starts_with("entity_return_"))
        return R"c(uint64_t entity_return_method(Entity *p) {
    return p->id;
})c";
    if (name.starts_with("entity_parameter_"))
        return R"c(void entity_parameter_relay(Entity *p) {
    entity_access_X(p);
})c";
    if (name == "handle_vehicle")
        return R"c(void guarded_entity_caller(Vehicle *p, XXX *nested) {
    if (p->type == expected_type) {
        entity_access_X(p);
    }
})c";
    if (name == "handle_ped")
        return R"c(void guarded_entity_caller(Entity *p) {
    if (p->type == expected_type) {
        entity_access_X(p);
    }
})c";
    if (name.starts_with("actor_player"))
        return R"c(void guarded_actor_caller(Player *p, XXX *nested) {
    if (p->type == expected_type) {
        actor_access_X(p);
    }
})c";
    if (name.starts_with("actor_npc"))
        return R"c(void guarded_actor_caller(Actor *p) {
    if (p->type == expected_type) {
        actor_access_X(p);
    }
})c";
    if (name == "configuration_read_write")
        return R"c(void configuration_read_write(Configuration *p) {
    read p->enabled;
    write p->mask;
})c";
    if (name == "fifth_argument_caller")
        return R"c(void fifth_argument_caller(void) {
    Payload payload;
    fifth_argument_method(0, 0, 0, 0, &payload);
})c";
    if (name.starts_with("recursive_"))
        return R"c(uint64_t recursive_relay(Node *p) {
    return recursive_child(p);
})c";
    return R"c(void fixture_function(void) {
    /* The graph section below shows this function's raw Low P-code. */
})c";
}

/// Reconstructs two discriminator hierarchies, untagged classes, nested targets, arrays, stack parameters, and returns.
/// The source declarations are used only as a post-analysis oracle; every recovered field originates in Low P-code.
TEST(GlobalDfgClassRecovery, ReconstructsInterproceduralLayoutsFromLowPcode) {
    constexpr std::uint64_t entity_x_entry = 0x10000U;
    constexpr std::uint64_t vehicle_entry = 0x11000U;
    constexpr std::uint64_t ped_entry = 0x12000U;
    constexpr std::uint64_t parameter_b_entry = 0x13000U;
    constexpr std::uint64_t parameter_a_entry = 0x13100U;
    constexpr std::uint64_t entity_nested_entry = 0x15000U;
    constexpr std::uint64_t xxx_constructor_entry = 0x16000U;
    constexpr std::uint64_t entity_constructor_entry = 0x16100U;
    constexpr std::uint64_t vehicle_constructor_entry = 0x16200U;
    constexpr std::uint64_t construct_vehicle_entry = 0x17000U;
    constexpr std::uint64_t return_c_entry = 0x14000U;
    constexpr std::uint64_t return_b_entry = 0x14100U;
    constexpr std::uint64_t return_a_entry = 0x14200U;
    constexpr std::uint64_t actor_x_entry = 0x20000U;
    constexpr std::uint64_t player_entry = 0x21000U;
    constexpr std::uint64_t npc_entry = 0x22000U;
    constexpr std::uint64_t actor_nested_entry = 0x25000U;
    constexpr std::uint64_t actor_constructor_entry = 0x26000U;
    constexpr std::uint64_t player_constructor_entry = 0x26100U;
    constexpr std::uint64_t construct_player_entry = 0x27000U;
    constexpr std::uint64_t camera_entry = 0x30000U;
    constexpr std::uint64_t configuration_entry = 0x31000U;
    constexpr std::uint64_t fifth_method_entry = 0x40000U;
    constexpr std::uint64_t fifth_caller_entry = 0x40100U;
    constexpr std::uint64_t recursive_a_entry = 0x50000U;
    constexpr std::uint64_t recursive_b_entry = 0x50100U;
    constexpr std::uint64_t recursive_c_entry = 0x50200U;
    constexpr std::uint64_t recursion_driver_entry = 0x50300U;
    constexpr std::uint64_t fifth_object_address = 0x710000U;

    const auto receiver = storage("register", 0x08U, 8U);
    const auto array_index = storage("register", 0x10U, 4U);
    const auto rax = storage("register", 0x00U, 8U);
    const auto rsp = storage("register", 0x20U, 8U);
    GlobalDfgMachineEffectProfile win64_profile;
    win64_profile.id = "fixture-win64-stack-argument";
    win64_profile.return_address_size = 8U;
    win64_profile.stack_pointer = rsp;
    win64_profile.convention_is_established = true;

    // Install the shared targets and leaf producers before their callers so direct call edges are available
    // immediately; the recursive component is completed after all three local graphs have been published.
    std::vector<GlobalDfgFunctionInput> inputs;
    inputs.push_back(build_xxx_constructor(xxx_constructor_entry, receiver));
    inputs.push_back(build_entity_constructor(entity_constructor_entry, xxx_constructor_entry, receiver));
    inputs.push_back(build_vehicle_constructor(vehicle_constructor_entry, entity_constructor_entry, receiver));
    inputs.push_back(build_actor_constructor(actor_constructor_entry, xxx_constructor_entry, receiver));
    inputs.push_back(build_player_constructor(player_constructor_entry, actor_constructor_entry, receiver));
    inputs.push_back(build_entity_access(entity_x_entry, receiver));
    inputs.push_back(build_nested_xxx_writer("entity_nested_writer", entity_nested_entry, receiver, 0x20));
    inputs.push_back(build_actor_access(actor_x_entry, receiver));
    inputs.push_back(build_nested_xxx_writer("actor_nested_writer", actor_nested_entry, receiver, 0x24));
    inputs.push_back(build_return_leaf("entity_return_C", return_c_entry, receiver, 0, return_c_entry + 0x100U));
    inputs.push_back(build_camera_array_method(camera_entry, receiver, array_index));
    inputs.push_back(build_configuration_method(configuration_entry, receiver));
    inputs.push_back(build_fifth_argument_method(fifth_method_entry, win64_profile));
    inputs.push_back(build_recursive_entry(recursive_a_entry, recursive_b_entry, receiver));
    inputs.push_back(build_recursive_relay("recursive_B", recursive_b_entry, recursive_c_entry));
    inputs.push_back(build_recursive_relay("recursive_C", recursive_c_entry, recursive_a_entry));
    inputs.push_back(build_recursion_driver(recursion_driver_entry, recursive_a_entry));

    // The shared guarded callers provide distinct tag contexts for each base layout.
    inputs.push_back(build_guarded_caller("handle_vehicle", vehicle_entry, entity_x_entry, receiver, 1U));
    inputs.push_back(build_guarded_caller("handle_ped", ped_entry, entity_x_entry, receiver, 2U));
    inputs.push_back(build_actor_caller("actor_player_guard", player_entry, actor_x_entry, receiver, 10U));
    inputs.push_back(build_actor_caller("actor_npc_guard", npc_entry, actor_x_entry, receiver, 11U));
    inputs.push_back(build_guarded_constructor_caller("construct_vehicle_guarded", construct_vehicle_entry,
                                                      vehicle_constructor_entry, receiver, 1U));
    inputs.push_back(build_guarded_constructor_caller("construct_player_guarded", construct_player_entry,
                                                      player_constructor_entry, receiver, 10U));

    // These two call relays prove the receiver argument can cross an otherwise transparent A-to-B-to-X path.
    inputs.push_back(build_parameter_relay("entity_parameter_B", parameter_b_entry, entity_x_entry));
    inputs.push_back(build_parameter_relay("entity_parameter_A", parameter_a_entry, parameter_b_entry));

    // The RAX chain intentionally contains no copy in return_B, so the query must obtain its value from C's exit.
    inputs.push_back(build_return_relay("entity_return_B", return_b_entry, return_c_entry));
    ClassRecoveryFixture return_a{"entity_return_A", return_a_entry};
    return_a.call(return_b_entry);
    return_a.emit(operation(PcodeOpcode::copy, storage("unique", return_a_entry + 0x20U, 8U), {rax}));
    return_a.return_from_function();
    inputs.push_back(return_a.finish());

    // The caller STORE and callee LOAD use the Microsoft x64 fifth stack-argument slot.
    inputs.push_back(build_fifth_argument_caller(fifth_caller_entry, fifth_method_entry,
                                                 fifth_object_address, win64_profile));

    telemetry::SpanCaptureScope span_capture;
    GlobalDataFlowService service;
    std::map<std::string, GlobalDfgFunctionInput> inputs_by_name;
    std::map<std::string, std::shared_ptr<const GlobalDfgLocalGraph>> graphs_by_name;
    for (const auto& input : inputs) {
        const auto built = service.build_function(input);
        ASSERT_TRUE(built) << (built ? "" : built.error().message);
        inputs_by_name.emplace(input.function.name, input);
        graphs_by_name.emplace(input.function.name, *built);
    }
    const auto graph_named = [&](std::string_view name) -> const GlobalDfgLocalGraph& {
        return *graphs_by_name.at(std::string{name});
    };

    const auto& xxx_constructor_graph = graph_named("xxx_constructor");
    EXPECT_TRUE(xxx_constructor_graph.memory_accesses.empty())
        << "The XXX constructor must not make its two context-specific fields appear initialized here.";
    const auto xxx_identity_return = std::ranges::find_if(xxx_constructor_graph.operations, [&](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::copy &&
               item.low_pcode.output == std::optional<StorageLocation>{rax} &&
               item.low_pcode.inputs.size() == 1U &&
               item.low_pcode.inputs.front() == receiver;
    });
    ASSERT_NE(xxx_identity_return, xxx_constructor_graph.operations.end())
        << "The XXX constructor must return the exact instance address supplied as its first argument.";
    const auto& entity_constructor_graph = graph_named("entity_constructor");
    const auto& vehicle_constructor_graph = graph_named("vehicle_constructor");
    const auto& actor_constructor_graph = graph_named("actor_constructor");
    const auto& player_constructor_graph = graph_named("player_constructor");
    ASSERT_NE(direct_call(entity_constructor_graph, xxx_constructor_entry), nullptr);
    ASSERT_NE(direct_call(vehicle_constructor_graph, entity_constructor_entry), nullptr);
    ASSERT_NE(direct_call(actor_constructor_graph, xxx_constructor_entry), nullptr);
    ASSERT_NE(direct_call(player_constructor_graph, actor_constructor_entry), nullptr);

    // Verify that the explicit reserved bytes in the typed source-model oracle produce the Low P-code offsets.
    ClassRecoveryXxxLayoutOracle xxx_layout{};
    ClassRecoveryVehicleLayoutOracle vehicle_layout{};
    ClassRecoveryPedLayoutOracle ped_layout{};
    ClassRecoveryPlayerLayoutOracle player_layout{};
    ClassRecoveryNpcLayoutOracle npc_layout{};
    EXPECT_EQ(class_layout_member_offset(xxx_layout, xxx_layout.field_0x20), 0x20);
    EXPECT_EQ(class_layout_member_offset(xxx_layout, xxx_layout.field_0x24), 0x24);
    EXPECT_EQ(class_layout_member_offset(vehicle_layout, vehicle_layout.vehicle_value), vehicle_value_offset_bytes);
    EXPECT_EQ(class_layout_member_offset(vehicle_layout, vehicle_layout.self_reference),
              vehicle_self_reference_offset_bytes);
    EXPECT_EQ(class_layout_member_offset(ped_layout, ped_layout.ped_value), ped_value_offset_bytes);
    EXPECT_EQ(class_layout_member_offset(player_layout, player_layout.player_value), player_value_offset_bytes);
    EXPECT_EQ(class_layout_member_offset(npc_layout, npc_layout.npc_value), npc_value_offset_bytes);

    const auto entity_graph = graphs_by_name.at("entity_access_X");
    const auto actor_graph = graphs_by_name.at("actor_access_X");
    const auto entity_vehicle_access = find_access(*entity_graph, vehicle_value_offset_bytes, false);
    const auto entity_ped_access = find_access(*entity_graph, ped_value_offset_bytes, false);
    const auto actor_player_access = find_access(*actor_graph, player_value_offset_bytes, false);
    const auto actor_npc_access = find_access(*actor_graph, npc_value_offset_bytes, false);
    ASSERT_NE(entity_vehicle_access, entity_graph->memory_accesses.end());
    ASSERT_NE(entity_ped_access, entity_graph->memory_accesses.end());
    ASSERT_NE(actor_player_access, actor_graph->memory_accesses.end());
    ASSERT_NE(actor_npc_access, actor_graph->memory_accesses.end());
    const auto entity_vehicle_contexts = service.find_contexts_of_access(
        entity_graph->function, entity_vehicle_access->id);
    const auto entity_ped_contexts = service.find_contexts_of_access(entity_graph->function, entity_ped_access->id);
    const auto actor_player_contexts = service.find_contexts_of_access(actor_graph->function, actor_player_access->id);
    const auto actor_npc_contexts = service.find_contexts_of_access(actor_graph->function, actor_npc_access->id);
    ASSERT_TRUE(entity_vehicle_contexts);
    ASSERT_TRUE(entity_ped_contexts);
    ASSERT_TRUE(actor_player_contexts);
    ASSERT_TRUE(actor_npc_contexts);
    EXPECT_TRUE(std::ranges::any_of(entity_vehicle_contexts->contexts, [](const auto& context) {
        return context.caller_guard.find("const:1:4") != std::string::npos;
    }));
    EXPECT_TRUE(std::ranges::any_of(entity_ped_contexts->contexts, [](const auto& context) {
        return context.caller_guard.find("const:2:4") != std::string::npos;
    }));

    GlobalDfgQueryPolicy query_policy;
    query_policy.maximum_call_depth = 12U;
    query_policy.maximum_visited_states = 4096U;
    // Return resolution and argument binding must agree that XXX construction returns its unchanged second argument.
    const auto* entity_nested_call = direct_call(entity_constructor_graph, xxx_constructor_entry);
    ASSERT_NE(entity_nested_call, nullptr);
    const auto entity_nested_argument = service.resolve_call_input(
        entity_nested_call->id, GlobalDfgLocation{receiver, false, {}}, query_policy);
    const auto entity_nested_return = service.resolve_call_output(
        entity_nested_call->id, GlobalDfgLocation{rax, false, {}}, query_policy);
    ASSERT_TRUE(entity_nested_argument);
    ASSERT_TRUE(entity_nested_return);
    EXPECT_FALSE(entity_nested_argument->has_unresolved_remainder) << entity_nested_argument->incomplete_reason;
    EXPECT_FALSE(entity_nested_return->has_unresolved_remainder) << entity_nested_return->incomplete_reason;
    ASSERT_EQ(entity_nested_argument->alternatives.size(), 1U);
    ASSERT_EQ(entity_nested_return->alternatives.size(), 1U);
    const auto forwarded_nested_pointer = std::ranges::find_if(entity_constructor_graph.operations,
                                                                 [&](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::copy &&
               item.low_pcode.output == std::optional<StorageLocation>{receiver} &&
               item.low_pcode.inputs == std::vector<StorageLocation>{storage("register", 0x10U, 8U)};
    });
    ASSERT_NE(forwarded_nested_pointer, entity_constructor_graph.operations.end());
    ASSERT_TRUE(forwarded_nested_pointer->output);
    EXPECT_EQ(entity_nested_argument->alternatives.front().value.function,
              std::optional<FunctionKey>{entity_constructor_graph.function});
    EXPECT_EQ(entity_nested_return->alternatives.front().value.function,
              std::optional<FunctionKey>{xxx_constructor_graph.function});
    EXPECT_EQ(entity_nested_argument->alternatives.front().value.value_id,
              forwarded_nested_pointer->output);
    EXPECT_EQ(entity_nested_return->alternatives.front().value.value_id, xxx_identity_return->output)
        << "The return-only XXX constructor must source RAX from its untouched RCX instance argument.";
    GlobalDfgClassRecoveryPolicy recovery_policy;
    recovery_policy.query = query_policy;
    recovery_policy.maximum_evidence = 4096U;
    // Establish that the hierarchy split is grounded in two independent local guard observations.
    const auto entity_discriminator = service.analyze_discriminator(
        GlobalDfgObjectFamilyCandidate{entity_graph->function, receiver, 0, 0x80, entity_graph->graph_version},
        query_policy);
    std::set<std::uint64_t> entity_discriminator_values;
    for (const auto& observation : entity_discriminator.evidence)
        if (observation.same_object_proven && observation.discriminator_value)
            entity_discriminator_values.insert(*observation.discriminator_value);
    EXPECT_EQ(entity_discriminator_values, (std::set<std::uint64_t>{1U, 2U}))
        << "The Entity method's local tag guards must expose both variant values before layout aggregation.";
    const auto entity_id_access = find_access(*entity_graph, 0, false);
    ASSERT_NE(entity_id_access, entity_graph->memory_accesses.end());
    std::set<std::uint64_t> entity_id_caller_tags;
    for (const auto& observation : entity_discriminator.evidence)
        if (observation.field_access == entity_id_access->id && observation.contextual &&
            observation.same_object_proven && observation.discriminator_value)
            entity_id_caller_tags.insert(*observation.discriminator_value);
    EXPECT_EQ(entity_id_caller_tags, (std::set<std::uint64_t>{1U, 2U}))
        << "Both guarded caller paths must classify the same unguarded Entity.id read as common base evidence.";
    std::vector<GlobalDfgClassRecoveryCandidate> candidates{
        recovery_candidate("family-entity", inputs_by_name.at("entity_constructor"), receiver, 0x80,
                           graphs_by_name.at("entity_constructor")->graph_version),
        // Use the constructor's materialized receiver copy as the candidate anchor so local tag loads and
        // guarded field stores share the exact storage identity consumed by the graph's memory index.
        recovery_candidate("family-entity", inputs_by_name.at("vehicle_constructor"),
                           storage("unique", vehicle_constructor_entry + 0x100U, 8U), 0x80,
                           graphs_by_name.at("vehicle_constructor")->graph_version),
        recovery_candidate("family-entity", inputs_by_name.at("entity_access_X"), receiver, 0x80,
                           entity_graph->graph_version),
        recovery_candidate("family-entity", inputs_by_name.at("entity_nested_writer"), receiver, 0x80,
                           graphs_by_name.at("entity_nested_writer")->graph_version),
        recovery_candidate("family-actor", inputs_by_name.at("actor_access_X"), receiver, 0x80,
                           actor_graph->graph_version),
        recovery_candidate("family-actor", inputs_by_name.at("actor_constructor"), receiver, 0x80,
                           graphs_by_name.at("actor_constructor")->graph_version),
        recovery_candidate("family-actor", inputs_by_name.at("player_constructor"),
                           storage("unique", player_constructor_entry + 0x100U, 8U), 0x80,
                           graphs_by_name.at("player_constructor")->graph_version),
        recovery_candidate("family-actor", inputs_by_name.at("actor_nested_writer"), receiver, 0x80,
                           graphs_by_name.at("actor_nested_writer")->graph_version),
        recovery_candidate("family-camera", inputs_by_name.at("camera_sample"), receiver, 0x80,
                           graphs_by_name.at("camera_sample")->graph_version),
        recovery_candidate("family-configuration", inputs_by_name.at("configuration_read_write"), receiver, 0x40,
                           graphs_by_name.at("configuration_read_write")->graph_version),
        recovery_candidate("family-stack-argument", inputs_by_name.at("fifth_argument_method"),
                           storage("unique", fifth_method_entry + 0x108U, 8U), 0x80,
                           graphs_by_name.at("fifth_argument_method")->graph_version),
        recovery_candidate("family-recursive-node", inputs_by_name.at("recursive_A"), receiver, 0x20,
                           graphs_by_name.at("recursive_A")->graph_version)};
    GlobalDfgClassRecoveryAnalyzer analyzer{service};
    const auto recovered_result = analyzer.recover(candidates, recovery_policy);
    ASSERT_TRUE(recovered_result) << (recovered_result ? "" : recovered_result.error().message);
    const auto& recovered = *recovered_result;
    std::ostringstream recovery_reason_text;
    for (const auto& reason : recovered.incomplete_reasons)
        recovery_reason_text << reason << " ";
    EXPECT_FALSE(recovered.incomplete) << "Recovery reasons: " << recovery_reason_text.str();

    const auto* entity_base = recovered_type(recovered, "recovered:family-entity");
    const auto* actor_base = recovered_type(recovered, "recovered:family-actor");
    const auto* camera_layout = recovered_type(recovered, "recovered:family-camera");
    const auto* configuration_layout = recovered_type(recovered, "recovered:family-configuration");
    const auto* stack_layout = recovered_type(recovered, "recovered:family-stack-argument");
    const auto* recursive_layout = recovered_type(recovered, "recovered:family-recursive-node");
    ASSERT_NE(entity_base, nullptr);
    ASSERT_NE(actor_base, nullptr);
    ASSERT_NE(camera_layout, nullptr);
    ASSERT_NE(configuration_layout, nullptr);
    ASSERT_NE(stack_layout, nullptr);
    ASSERT_NE(recursive_layout, nullptr);
    const auto* entity_nested_pointer = recovered_field(*entity_base, 0x10, 8U);
    const auto* actor_nested_pointer = recovered_field(*actor_base, 0x10, 8U);
    ASSERT_NE(entity_nested_pointer, nullptr);
    ASSERT_NE(actor_nested_pointer, nullptr);
    ASSERT_TRUE(entity_nested_pointer->pointer_target_type_id);
    ASSERT_TRUE(actor_nested_pointer->pointer_target_type_id);
    EXPECT_EQ(entity_nested_pointer->pointer_target_type_id, actor_nested_pointer->pointer_target_type_id)
        << "Separate hierarchies must converge on the same nested target only when their machine field shapes match.";
    const auto* nested_layout = recovered_type(recovered, *entity_nested_pointer->pointer_target_type_id);
    ASSERT_NE(nested_layout, nullptr);
    EXPECT_TRUE(nested_layout->nested_pointer_target);
    const std::set<std::string> actual_nested_families(nested_layout->contributing_families.begin(),
                                                       nested_layout->contributing_families.end());
    EXPECT_EQ(actual_nested_families, (std::set<std::string>{"family-actor", "family-entity"}));
    const auto* entity_context_nested_field = recovered_field(*nested_layout, 0x20, 4U);
    const auto* actor_context_nested_field = recovered_field(*nested_layout, 0x24, 4U);
    ASSERT_NE(entity_context_nested_field, nullptr)
        << "Entity-family evidence must supply the first field without an XXX-constructor default write.";
    ASSERT_NE(actor_context_nested_field, nullptr)
        << "Actor-family evidence must supply the second field without an XXX-constructor default write.";
    EXPECT_GT(entity_context_nested_field->read_count + entity_context_nested_field->write_count, 0U);
    EXPECT_GT(actor_context_nested_field->read_count + actor_context_nested_field->write_count, 0U);
    const auto entity_nested_use = std::ranges::any_of(recovered.evidence, [](const auto& evidence) {
        return evidence.family_id == "family-entity" && evidence.pointer_chain == std::vector<std::int64_t>{0x10} &&
               evidence.field_offset == 0x20;
    });
    const auto actor_nested_use = std::ranges::any_of(recovered.evidence, [](const auto& evidence) {
        return evidence.family_id == "family-actor" && evidence.pointer_chain == std::vector<std::int64_t>{0x10} &&
               evidence.field_offset == 0x24;
    });
    EXPECT_TRUE(entity_nested_use);
    EXPECT_TRUE(actor_nested_use);
    EXPECT_FALSE(std::ranges::any_of(recovered.evidence, [](const auto& evidence) {
        return evidence.family_id == "family-actor" && evidence.pointer_chain == std::vector<std::int64_t>{0x10} &&
               evidence.field_offset == 0x20;
    }));
    EXPECT_FALSE(std::ranges::any_of(recovered.evidence, [](const auto& evidence) {
        return evidence.family_id == "family-entity" && evidence.pointer_chain == std::vector<std::int64_t>{0x10} &&
               evidence.field_offset == 0x24;
    }));
    const auto* vehicle_variant = recovered_type(recovered, "recovered:family-entity:variant:1");
    ASSERT_NE(vehicle_variant, nullptr);
    ASSERT_NE(recovered_type(recovered, "recovered:family-entity:variant:2"), nullptr);
    ASSERT_NE(recovered_type(recovered, "recovered:family-actor:variant:10"), nullptr);
    ASSERT_NE(recovered_type(recovered, "recovered:family-actor:variant:11"), nullptr);
    const auto* vehicle_self_pointer = recovered_field(*vehicle_variant, vehicle_self_reference_offset_bytes, 8U);
    std::ostringstream self_pointer_diagnostic;
    for (const auto& type : recovered.types) {
        if (type.nested_pointer_target ||
            std::ranges::find(type.contributing_families, "family-entity") == type.contributing_families.end())
            continue;
        self_pointer_diagnostic << type.type_id << " fields=";
        for (const auto& field : type.fields)
            self_pointer_diagnostic << "[0x" << std::hex << field.offset << ":" << std::dec << field.width_bytes
                                    << ",tags=" << discriminator_text(field.discriminator_values) << "]";
        self_pointer_diagnostic << "; ";
    }
    for (const auto& evidence : recovered.evidence)
        if (evidence.family_id == "family-entity" && evidence.field_offset == vehicle_self_reference_offset_bytes)
            self_pointer_diagnostic << evidence.function.entity.value() << " tags="
                                    << discriminator_text(evidence.discriminator_values) << " incomplete="
                                    << evidence.context_incomplete << " guard=" << evidence.local_guard << "; ";
    ASSERT_NE(vehicle_self_pointer, nullptr) << self_pointer_diagnostic.str();
    EXPECT_TRUE(vehicle_self_pointer->pointer);
    EXPECT_EQ(vehicle_self_pointer->pointer_target_type_id,
              std::optional<std::string>{vehicle_variant->type_id})
        << "The pointer initialized from Vehicle.this must close a recovered self-reference edge.";
    // Derived constructors write their discriminator after a potentially memory-writing base call; later member
    // STOREs must inherit that exact same-block tag and retain provenance to the STORE that established it.
    const auto vehicle_tag_store = find_access(vehicle_constructor_graph, 0x08, true);
    const auto player_tag_store = find_access(player_constructor_graph, 0x08, true);
    ASSERT_NE(vehicle_tag_store, vehicle_constructor_graph.memory_accesses.end());
    ASSERT_NE(player_tag_store, player_constructor_graph.memory_accesses.end());
    const auto vehicle_value_initialization = std::ranges::find_if(recovered.evidence, [&](const auto& evidence) {
        return evidence.function == vehicle_constructor_graph.function && evidence.field_offset == 0x20 &&
               evidence.is_write;
    });
    const auto player_value_initialization = std::ranges::find_if(recovered.evidence, [&](const auto& evidence) {
        return evidence.function == player_constructor_graph.function && evidence.field_offset == 0x30 &&
               evidence.is_write;
    });
    ASSERT_NE(vehicle_value_initialization, recovered.evidence.end());
    ASSERT_NE(player_value_initialization, recovered.evidence.end());
    EXPECT_EQ(vehicle_value_initialization->local_guard, "true");
    EXPECT_EQ(vehicle_value_initialization->discriminator_values, (std::vector<std::uint64_t>{1U}));
    EXPECT_TRUE(std::ranges::any_of(vehicle_value_initialization->provenance, [&](const auto& source) {
        return source.id == vehicle_tag_store->operation && source.is_operation;
    }));
    EXPECT_EQ(player_value_initialization->local_guard, "true");
    EXPECT_EQ(player_value_initialization->discriminator_values, (std::vector<std::uint64_t>{10U}));
    EXPECT_TRUE(std::ranges::any_of(player_value_initialization->provenance, [&](const auto& source) {
        return source.id == player_tag_store->operation && source.is_operation;
    }));
    EXPECT_EQ(entity_base->discriminator_offset, std::optional<std::int64_t>{8});
    EXPECT_EQ(actor_base->discriminator_offset, std::optional<std::int64_t>{8});

    // This oracle describes expected layouts and API relationships only; the analyzer receives Low P-code instead.
    const std::string source_model = R"cpp(struct XXX {
    unsigned char reserved[0x20];
    unsigned int field_0x20;
    unsigned int field_0x24;
};
// Returns self unchanged; the XXX constructor deliberately writes no field defaults.
XXX *xxx_constructor(XXX *self);

struct Entity {
    unsigned long long id;
    unsigned int type;
    unsigned int reserved_0c;
    XXX *field_0x10;
};
Entity *entity_constructor(Entity *self, XXX *nested);
void entity_access_X(Entity *self);
void entity_nested_writer(Entity *self);
void entity_parameter_B(Entity *self);
void entity_parameter_A(Entity *self);
unsigned long long entity_return_C(Entity *self);
unsigned long long entity_return_B(Entity *self);
unsigned long long entity_return_A(Entity *self);

struct Vehicle : Entity {
    // Explicit fixture padding keeps this member at the Low P-code displacement 0x20.
    unsigned char reserved_18[8];
    unsigned long long vehicle_value;
    Vehicle *self_reference;
};
Vehicle *vehicle_constructor(Vehicle *self, XXX *nested);
void handle_vehicle(Vehicle *self, XXX *nested);
void construct_vehicle_guarded(Vehicle *self, XXX *nested);

struct Ped : Entity {
    // Explicit fixture padding keeps this member at the Low P-code displacement 0x24.
    unsigned char reserved_18[12];
    unsigned int ped_value;
};
void handle_ped(Ped *self);

struct Actor {
    unsigned long long id;
    unsigned int type;
    unsigned int reserved_0c;
    XXX *field_0x10;
};
Actor *actor_constructor(Actor *self, XXX *nested);
void actor_access_X(Actor *self);
void actor_nested_writer(Actor *self);

struct Player : Actor {
    // Explicit fixture padding keeps this member at the Low P-code displacement 0x30.
    unsigned char reserved_18[24];
    unsigned long long player_value;
};
Player *player_constructor(Player *self, XXX *nested);
void actor_player_guard(Player *self, XXX *nested);
void construct_player_guarded(Player *self, XXX *nested);

struct NPC : Actor {
    // Explicit fixture padding keeps this member at the Low P-code displacement 0x34.
    unsigned char reserved_18[28];
    unsigned int npc_value;
};
void actor_npc_guard(NPC *self);

struct Camera {
    unsigned int zoom;
    unsigned int reserved_04;
    unsigned int mode;
    unsigned char reserved_0c[0x34];
    unsigned int samples[8];
};
void camera_sample(Camera *self, unsigned int index);

struct Configuration {
    unsigned int enabled;
    unsigned char reserved_04[4];
    unsigned long long mask;
};
void configuration_read_write(Configuration *self);

struct Payload {
    unsigned char reserved[0x40];
    unsigned long long field_0x40;
};
unsigned long long fifth_argument_method(
    unsigned long long arg0,
    unsigned long long arg1,
    unsigned long long arg2,
    unsigned long long arg3,
    Payload *self);

struct Node {
    unsigned char reserved[8];
    unsigned int remaining;
};
unsigned long long recursive_A(Node *self);
unsigned long long recursive_B(Node *self);
unsigned long long recursive_C(Node *self);
)cpp";

    // Tie all four printable padding declarations to the same sizes used by typed layouts and P-code addresses.
    const auto vehicle_source_declaration = std::format(
        "struct Vehicle : Entity {{\n"
        "    // Explicit fixture padding keeps this member at the Low P-code displacement 0x20.\n"
        "    unsigned char reserved_18[{}];\n"
        "    unsigned long long vehicle_value;\n"
        "    Vehicle *self_reference;",
        vehicle_padding_after_base_bytes);
    const auto ped_source_declaration = std::format(
        "struct Ped : Entity {{\n"
        "    // Explicit fixture padding keeps this member at the Low P-code displacement 0x24.\n"
        "    unsigned char reserved_18[{}];\n"
        "    unsigned int ped_value;",
        ped_padding_after_base_bytes);
    const auto player_source_declaration = std::format(
        "struct Player : Actor {{\n"
        "    // Explicit fixture padding keeps this member at the Low P-code displacement 0x30.\n"
        "    unsigned char reserved_18[{}];\n"
        "    unsigned long long player_value;",
        player_padding_after_base_bytes);
    const auto npc_source_declaration = std::format(
        "struct NPC : Actor {{\n"
        "    // Explicit fixture padding keeps this member at the Low P-code displacement 0x34.\n"
        "    unsigned char reserved_18[{}];\n"
        "    unsigned int npc_value;",
        npc_padding_after_base_bytes);
    EXPECT_NE(source_model.find(vehicle_source_declaration),
              std::string::npos);
    EXPECT_NE(source_model.find(ped_source_declaration),
              std::string::npos);
    EXPECT_NE(source_model.find(player_source_declaration),
              std::string::npos);
    EXPECT_NE(source_model.find(npc_source_declaration),
              std::string::npos);
    const std::vector<OracleField> oracle_fields{
        {"Entity.id", entity_base->type_id, 0x00, 8U, false, {}, false, false, true},
        {"Entity.type", entity_base->type_id, 0x08, 4U, false, {}, true, false, true},
        {"Entity.field_0x10", entity_base->type_id, 0x10, 8U, false, {}, false, true, true,
         nested_layout->type_id},
        {"Vehicle.vehicle_value", "recovered:family-entity:variant:1", vehicle_value_offset_bytes,
         8U, false, {}, false, false, false},
        {"Vehicle.self_reference", "recovered:family-entity:variant:1", vehicle_self_reference_offset_bytes,
         8U, false, {}, false, true, false, "recovered:family-entity:variant:1"},
        {"Ped.ped_value", "recovered:family-entity:variant:2", ped_value_offset_bytes,
         4U, false, {}, false, false, false},
        {"Actor.id", actor_base->type_id, 0x00, 8U, false, {}, false, false, true},
        {"Actor.type", actor_base->type_id, 0x08, 4U, false, {}, true, false, true},
        {"Actor.field_0x10", actor_base->type_id, 0x10, 8U, false, {}, false, true, true,
         nested_layout->type_id},
        {"Player.player_value", "recovered:family-actor:variant:10", player_value_offset_bytes,
         8U, false, {}, false, false, false},
        {"NPC.npc_value", "recovered:family-actor:variant:11", npc_value_offset_bytes,
         4U, false, {}, false, false, false},
        {"XXX.field_0x20", nested_layout->type_id, 0x20, 4U, false, {}, false, false, false},
        {"XXX.field_0x24", nested_layout->type_id, 0x24, 4U, false, {}, false, false, false},
        {"Camera.zoom", camera_layout->type_id, 0x00, 4U, false, {}, false, false, false},
        {"Camera.mode", camera_layout->type_id, 0x08, 4U, false, {}, false, false, false},
        {"Camera.samples[i]", camera_layout->type_id, 0x40, 4U, true, 4U, false, false, false},
        {"Configuration.enabled", configuration_layout->type_id, 0x00, 4U, false, {}, false, false, false},
        {"Configuration.mask", configuration_layout->type_id, 0x08, 8U, false, {}, false, false, false},
        {"Payload.field_0x40", stack_layout->type_id, 0x40, 8U, false, {}, false, false, false},
        {"Node.remaining", recursive_layout->type_id, 0x08, 4U, false, {}, false, false, false}};
    std::vector<OracleComparison> comparisons;
    comparisons.reserve(oracle_fields.size());
    for (const auto& expected : oracle_fields) {
        const auto* type = recovered_type(recovered, expected.type_id);
        const auto* field = type ? recovered_field(*type, expected.offset, expected.width,
                                                   expected.array, expected.stride)
                                 : nullptr;
        const bool matched = field && field->discriminator == expected.discriminator &&
                             field->pointer == expected.pointer &&
                             field->shared_across_variants == expected.shared &&
                             (!expected.pointer_target_type_id ||
                              field->pointer_target_type_id == expected.pointer_target_type_id);
        comparisons.push_back(OracleComparison{expected, matched});
    }
    const auto matched_count = std::ranges::count_if(comparisons, [](const auto& row) { return row.matched; });
    std::size_t extra_recovered_ranges = 0U;
    for (const auto& type : recovered.types)
        for (const auto& field : type.fields)
            if (std::ranges::none_of(oracle_fields, [&](const auto& expected) {
                    return expected.type_id == type.type_id && expected.offset == field.offset &&
                           expected.width == field.width_bytes && expected.array == field.indexed_array &&
                           expected.stride == field.array_element_stride_bytes;
                }))
                ++extra_recovered_ranges;
    const double oracle_accuracy = comparisons.empty()
                                       ? 0.0
                                       : 100.0 * static_cast<double>(matched_count) /
                                             static_cast<double>(comparisons.size());
    EXPECT_EQ(matched_count, oracle_fields.size());
    EXPECT_EQ(extra_recovered_ranges, 0U);
    EXPECT_DOUBLE_EQ(oracle_accuracy, 100.0)
        << "Every source-oracle field range, variant, pointer target, and array stride is a critical assertion.";
    const auto* entity_id = recovered_field(*entity_base, 0x00, 8U);
    const auto* entity_tag = recovered_field(*entity_base, 0x08, 4U);
    const auto* actor_id = recovered_field(*actor_base, 0x00, 8U);
    const auto* actor_tag = recovered_field(*actor_base, 0x08, 4U);
    ASSERT_NE(entity_id, nullptr);
    ASSERT_NE(entity_tag, nullptr);
    ASSERT_NE(actor_id, nullptr);
    ASSERT_NE(actor_tag, nullptr);
    EXPECT_TRUE(entity_id->shared_across_variants);
    EXPECT_TRUE(entity_tag->discriminator);
    EXPECT_TRUE(entity_tag->shared_across_variants);
    EXPECT_TRUE(actor_id->shared_across_variants);
    EXPECT_TRUE(actor_tag->discriminator);
    EXPECT_TRUE(actor_tag->shared_across_variants);
    const auto* camera_array = recovered_field(*camera_layout, 0x40, 4U, true, 4U);
    ASSERT_NE(camera_array, nullptr);
    EXPECT_EQ(camera_array->read_count, 1U);
    EXPECT_EQ(camera_array->write_count, 1U);


    const auto& parameter_a_graph = graph_named("entity_parameter_A");
    const auto& parameter_b_graph = graph_named("entity_parameter_B");
    const auto* call_a_to_b = direct_call(parameter_a_graph, parameter_b_entry);
    const auto* call_b_to_x = direct_call(parameter_b_graph, entity_x_entry);
    ASSERT_NE(call_a_to_b, nullptr);
    ASSERT_NE(call_b_to_x, nullptr);
    const auto parameter_binding = service.resolve_call_input(
        call_a_to_b->id, GlobalDfgLocation{receiver, false, {}}, query_policy);
    ASSERT_TRUE(parameter_binding);
    EXPECT_FALSE(parameter_binding->has_unresolved_remainder) << parameter_binding->incomplete_reason;
    ASSERT_EQ(parameter_binding->alternatives.size(), 1U);
    EXPECT_EQ(parameter_binding->alternatives.front().value.function,
              std::optional<FunctionKey>{parameter_a_graph.function});
    ASSERT_TRUE(entity_vehicle_access->content_value);
    const auto parameter_slice = service.backward_slice(
        GlobalDfgSliceOrigin{entity_graph->function, *entity_vehicle_access->content_value, false,
                             entity_graph->graph_version},
        query_policy);
    EXPECT_TRUE(std::ranges::any_of(parameter_slice.nodes, [](const auto& node) {
        return node.function.entity.value() == "entity_parameter_A";
    })) << "Backward traversal from the field value must cross both explicit receiver relays.";
    const auto has_parameter_edge = [&](std::string_view caller, std::string_view callee) {
        return std::ranges::any_of(parameter_slice.edges, [&](const auto& edge) {
            return edge.kind == GlobalDfgEdgeKind::call_argument_binding &&
                   edge.dependency.function.entity.value() == caller &&
                   edge.dependent.function.entity.value() == callee;
        });
    };
    EXPECT_TRUE(has_parameter_edge("entity_parameter_A", "entity_parameter_B"));
    EXPECT_TRUE(has_parameter_edge("entity_parameter_B", "entity_access_X"));

    const auto& return_a_graph = graph_named("entity_return_A");
    const auto& return_b_graph = graph_named("entity_return_B");
    const auto& return_c_graph = graph_named("entity_return_C");
    const auto* return_call_a_to_b = direct_call(return_a_graph, return_b_entry);
    const auto* return_call_b_to_c = direct_call(return_b_graph, return_c_entry);
    ASSERT_NE(return_call_a_to_b, nullptr);
    ASSERT_NE(return_call_b_to_c, nullptr);
    const auto c_rax = std::ranges::find_if(return_c_graph.values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::operation_output && value.storage == rax;
    });
    ASSERT_NE(c_rax, return_c_graph.values.end());
    const auto a_return_effect = std::ranges::find_if(return_a_graph.values, [&](const auto& value) {
        return value.kind == GlobalDfgValueKind::call_effect && value.storage == rax &&
               value.call_site == return_call_a_to_b->id;
    });
    ASSERT_NE(a_return_effect, return_a_graph.values.end());
    const auto return_resolution = service.resolve_call_output(
        return_call_a_to_b->id, GlobalDfgLocation{rax, false, {}}, query_policy);
    ASSERT_TRUE(return_resolution);
    EXPECT_FALSE(return_resolution->has_unresolved_remainder) << return_resolution->incomplete_reason;
    EXPECT_TRUE(std::ranges::any_of(return_resolution->alternatives, [&](const auto& alternative) {
        return alternative.value.function == std::optional<FunctionKey>{return_c_graph.function} &&
               alternative.value.value_id == c_rax->id;
    })) << "RAX must resolve through return_B to the field-derived value in return_C.";
    const auto return_backward = service.backward_slice(
        GlobalDfgSliceOrigin{return_a_graph.function, a_return_effect->id, false, return_a_graph.graph_version},
        query_policy);
    EXPECT_TRUE(std::ranges::any_of(return_backward.nodes, [](const auto& node) {
        return node.function.entity.value() == "entity_return_C";
    }));
    const auto c_return_forward = service.forward_slice(
        GlobalDfgSliceOrigin{return_c_graph.function, c_rax->id, false, return_c_graph.graph_version},
        query_policy);
    EXPECT_TRUE(std::ranges::any_of(c_return_forward.nodes, [](const auto& node) {
        return node.function.entity.value() == "entity_return_A";
    }));
    const auto has_return_boundary = [&](std::string_view source, std::string_view destination) {
        return std::ranges::any_of(c_return_forward.edges, [&](const auto& edge) {
            return edge.kind == GlobalDfgEdgeKind::call_effect &&
                   edge.dependency.function.entity.value() == source &&
                   edge.dependent.function.entity.value() == destination;
        });
    };
    EXPECT_TRUE(has_return_boundary("entity_return_C", "entity_return_B"));
    EXPECT_TRUE(has_return_boundary("entity_return_B", "entity_return_A"))
        << "The forward query must expose both call-result boundaries, not only reach the final function by name.";

    const auto& fifth_caller_graph = graph_named("fifth_argument_caller");
    const auto& fifth_method_graph = graph_named("fifth_argument_method");
    const auto* fifth_call = direct_call(fifth_caller_graph, fifth_method_entry);
    ASSERT_NE(fifth_call, nullptr);
    const auto fifth_input = service.resolve_call_input(
        fifth_call->id, GlobalDfgLocation{storage("stack", 0x28U, 8U), false, {}}, query_policy);
    ASSERT_TRUE(fifth_input);
    EXPECT_FALSE(fifth_input->has_unresolved_remainder) << fifth_input->incomplete_reason;
    ASSERT_EQ(fifth_input->alternatives.size(), 1U);
    const auto fifth_pointer_value = storage("unique", fifth_caller_entry + 0x08U, 8U);
    EXPECT_EQ(fifth_input->alternatives.front().value.function,
              std::optional<FunctionKey>{fifth_caller_graph.function});
    EXPECT_EQ(fifth_input->alternatives.front().value.storage,
              std::optional<StorageLocation>{fifth_pointer_value});
    const auto fifth_stack_load = find_access(fifth_method_graph, 0x28, false);
    ASSERT_NE(fifth_stack_load, fifth_method_graph.memory_accesses.end());
    EXPECT_EQ(fifth_stack_load->size_bytes, 8U);
    const auto fifth_field = find_access(fifth_method_graph, 0x40, false);
    ASSERT_NE(fifth_field, fifth_method_graph.memory_accesses.end());
    EXPECT_EQ(fifth_field->size_bytes, 8U);
    const auto fifth_stack_store = find_access(fifth_caller_graph, 0x20, true);
    ASSERT_NE(fifth_stack_store, fifth_caller_graph.memory_accesses.end());
    ASSERT_TRUE(fifth_stack_store->content_value);
    // The ABI query and both slice directions must agree that the caller's fifth-argument STORE feeds the callee's
    // entry-stack LOAD; this protects the hidden-memory route that an ordinary register def-use edge cannot show.
    const auto fifth_argument_backward = service.backward_slice(
        GlobalDfgSliceOrigin{fifth_method_graph.function, *fifth_field->content_value, false,
                             fifth_method_graph.graph_version}, query_policy);
    const auto fifth_argument_forward = service.forward_slice(
        GlobalDfgSliceOrigin{fifth_caller_graph.function, *fifth_stack_store->content_value, false,
                             fifth_caller_graph.graph_version}, query_policy);
    const auto has_fifth_argument_boundary = [&](const auto& slice) {
        const auto caller_call_to_store = std::ranges::any_of(slice.edges, [&](const auto& edge) {
            return edge.kind == GlobalDfgEdgeKind::call_argument_binding &&
                   edge.dependency.function == fifth_caller_graph.function &&
                   edge.dependency.id == fifth_stack_store->operation &&
                   edge.dependent.function == fifth_caller_graph.function &&
                   edge.dependent.id == fifth_call->operation;
        });
        const auto callee_load_to_call = std::ranges::any_of(slice.edges, [&](const auto& edge) {
            return edge.kind == GlobalDfgEdgeKind::call_argument_binding &&
                   edge.dependency.function == fifth_caller_graph.function &&
                   edge.dependency.id == fifth_call->operation &&
                   edge.dependent.function == fifth_method_graph.function &&
                   edge.dependent.id == fifth_stack_load->operation;
        });
        return caller_call_to_store && callee_load_to_call;
    };
    EXPECT_TRUE(has_fifth_argument_boundary(fifth_argument_backward))
        << "Backward DFG traversal must return from the class field through the callee stack LOAD to the caller STORE.";
    EXPECT_TRUE(has_fifth_argument_boundary(fifth_argument_forward))
        << "Forward DFG traversal must carry the caller stack STORE through the call boundary into the callee LOAD.";

    const auto& recursive_a_graph = graph_named("recursive_A");
    const auto& recursive_b_graph = graph_named("recursive_B");
    const auto& recursive_c_graph = graph_named("recursive_C");
    const auto& recursion_driver_graph = graph_named("recursion_driver");
    const auto* recursive_call = direct_call(recursion_driver_graph, recursive_a_entry);
    ASSERT_NE(recursive_call, nullptr);
    const auto* recursive_a_to_b = direct_call(recursive_a_graph, recursive_b_entry);
    const auto* recursive_b_to_c = direct_call(recursive_b_graph, recursive_c_entry);
    const auto* recursive_c_to_a = direct_call(recursive_c_graph, recursive_a_entry);
    ASSERT_NE(recursive_a_to_b, nullptr);
    ASSERT_NE(recursive_b_to_c, nullptr);
    ASSERT_NE(recursive_c_to_a, nullptr);
    const auto recursive_exit = service.resolve_call_output(
        recursive_call->id, GlobalDfgLocation{rax, false, {}}, query_policy);
    ASSERT_TRUE(recursive_exit);
    EXPECT_LE(recursive_exit->visited_states, query_policy.maximum_visited_states)
        << "The recursive return query must stop at its explicit state budget.";
    auto stop_return = recursive_a_graph.operations.end();
    for (auto operation = recursive_a_graph.operations.begin(); operation != recursive_a_graph.operations.end();
         ++operation)
        if (operation->low_pcode.opcode == PcodeOpcode::return_op)
            stop_return = operation;
    ASSERT_NE(stop_return, recursive_a_graph.operations.end());
    const auto stop_return_value = service.resolve_value_at(
        recursive_a_graph.function, GlobalDfgProgramPoint{stop_return->id, GlobalDfgPointPosition::before},
        GlobalDfgLocation{rax, false, {}}, query_policy);
    ASSERT_TRUE(stop_return_value);
    ASSERT_FALSE(stop_return_value->alternatives.empty());
    const auto zero_path = std::ranges::find_if(recursive_exit->alternatives, [](const auto& alternative) {
        return alternative.value.function && alternative.value.function->entity.value() == "recursive_A" &&
               alternative.guard.find("const:0:4") != std::string::npos;
    });
    ASSERT_NE(zero_path, recursive_exit->alternatives.end())
        << "The zero-counter branch must remain a distinct guarded exit even when recursion is unresolved.";
    ASSERT_TRUE(zero_path->value.value_id);
    const auto zero_value = std::ranges::find(recursive_a_graph.values, *zero_path->value.value_id,
                                              &GlobalDfgValue::id);
    ASSERT_NE(zero_value, recursive_a_graph.values.end());
    ASSERT_TRUE(zero_value->defining_operation);
    const auto zero_definition = std::ranges::find(recursive_a_graph.operations, *zero_value->defining_operation,
                                                   &GlobalDfgOperation::id);
    ASSERT_NE(zero_definition, recursive_a_graph.operations.end());
    ASSERT_EQ(zero_definition->low_pcode.opcode, PcodeOpcode::copy);
    ASSERT_FALSE(zero_definition->low_pcode.inputs.empty());
    EXPECT_EQ(zero_definition->low_pcode.inputs.front().space.name(), "const");
    EXPECT_EQ(zero_definition->low_pcode.inputs.front().offset, 0U)
        << "The bounded call query's zero-guard alternative must trace to the explicit constant-zero COPY.";
    EXPECT_TRUE(recursive_exit->has_unresolved_remainder);
    EXPECT_EQ(recursive_exit->incomplete_reason, "call_depth_or_cycle");

    // Render every immutable function graph first, then place selected interprocedural traversals at the end.
    std::vector<report::GlobalDfgReportFunction> report_functions;
    report_functions.reserve(inputs.size());
    for (const auto& input : inputs) {
        const auto& graph = graph_named(input.function.name);
        std::map<std::string, std::string> register_names;
        for (const auto& value : graph.values) {
            if (!value.storage || value.storage->space.name() != "register")
                continue;
            const auto& slice = *value.storage;
            if (slice.offset == 0x00U && slice.size == 8U)
                register_names.insert_or_assign("register:0x0:8", "RAX");
            else if (slice.offset == 0x08U && slice.size == 8U)
                register_names.insert_or_assign("register:0x8:8", "RCX_this");
            else if (slice.offset == 0x10U && slice.size == 4U)
                register_names.insert_or_assign("register:0x10:4", "RDX_index");
            else if (slice.offset == 0x20U && slice.size == 8U)
                register_names.insert_or_assign("register:0x20:8", "RSP");
        }
        report_functions.push_back(report::GlobalDfgReportFunction{
            input, graphs_by_name.at(input.function.name), std::move(register_names),
            source_sketch(input.function.name)});
    }
    // The ordinary report preserves source-sketch newlines verbatim; keep the guarded function readable in its golden.
    const auto entity_code_sketch = source_sketch("entity_access_X");
    EXPECT_NE(entity_code_sketch.find("\n    switch (p->type)"), std::string::npos);
    EXPECT_NE(entity_code_sketch.find("\n            read p->field_0x10->field_0x20;"), std::string::npos);
    const auto& camera_graph = graph_named("camera_sample");
    const auto camera_element_operation = std::ranges::find_if(camera_graph.operations, [](const auto& item) {
        return item.low_pcode.opcode == PcodeOpcode::load && item.low_pcode.output &&
               item.low_pcode.output->space.name() == "unique" && item.low_pcode.output->size == 4U &&
               item.instruction_address.offset > camera_entry + 3U;
    });
    ASSERT_NE(camera_element_operation, camera_graph.operations.end());
    const auto camera_element_access = std::ranges::find(camera_graph.memory_accesses,
                                                         camera_element_operation->id,
                                                         &GlobalDfgMemoryAccess::operation);
    ASSERT_NE(camera_element_access, camera_graph.memory_accesses.end());
    ASSERT_TRUE(camera_element_access->content_value);
    ASSERT_TRUE(fifth_field->content_value);
    const GlobalDfgSliceOrigin return_effect_origin{
        return_a_graph.function, a_return_effect->id, false, return_a_graph.graph_version};
    std::vector<GlobalDfgSliceOrigin> traversal_origins{
        GlobalDfgSliceOrigin{entity_graph->function, *entity_vehicle_access->content_value, false,
                             entity_graph->graph_version},
        return_effect_origin,
        GlobalDfgSliceOrigin{camera_graph.function, *camera_element_access->content_value, false,
                             camera_graph.graph_version},
        GlobalDfgSliceOrigin{fifth_method_graph.function, *fifth_field->content_value, false,
                             fifth_method_graph.graph_version},
        GlobalDfgSliceOrigin{fifth_caller_graph.function, *fifth_stack_store->content_value, false,
                             fifth_caller_graph.graph_version}};
    const auto recursive_counter = find_access(recursive_a_graph, 8, false);
    ASSERT_NE(recursive_counter, recursive_a_graph.memory_accesses.end());
    ASSERT_TRUE(recursive_counter->content_value);
    traversal_origins.push_back(GlobalDfgSliceOrigin{
        recursive_a_graph.function, *recursive_counter->content_value, false, recursive_a_graph.graph_version});

    const GlobalDfgNodeRef fifth_load_ref{fifth_method_graph.function, fifth_method_graph.graph_version,
                                          fifth_stack_load->operation, true};
    const std::vector<report::GlobalDfgCallInputReportObservation> call_input_observations{
        report::GlobalDfgCallInputReportObservation{
            fifth_call->id, "fifth_argument_method",
            GlobalDfgLocation{storage("stack", 0x28U, 8U), false, {}}, *fifth_input, fifth_load_ref}};
    const std::vector<report::GlobalDfgContextReportObservation> context_observations{
        {"Entity vehicle_value contexts", *entity_vehicle_contexts},
        {"Entity ped_value contexts", *entity_ped_contexts},
        {"Actor player_value contexts", *actor_player_contexts},
        {"Actor npc_value contexts", *actor_npc_contexts}};
    const std::array<std::string_view, 3U> parameter_route_functions{
        "entity_parameter_A", "entity_parameter_B", "entity_access_X"};
    const std::array<std::string_view, 3U> return_route_functions{
        "entity_return_A", "entity_return_B", "entity_return_C"};
    const std::array<std::string_view, 2U> fifth_route_functions{
        "fifth_argument_caller", "fifth_argument_method"};
    std::vector<ClassRecoveryPathObservation> path_observations;
    path_observations.push_back(ClassRecoveryPathObservation{
        "Transitive parameter: entity_parameter_A → entity_parameter_B → entity_access_X",
        "Backward slice " + slice_status(parameter_slice),
        render_call_route_diagram(parameter_slice, GlobalDfgEdgeKind::call_argument_binding,
                                  parameter_route_functions)});
    path_observations.push_back(ClassRecoveryPathObservation{
        "Transitive RAX return: entity_return_C → entity_return_B → entity_return_A",
        "Forward slice " + slice_status(c_return_forward) + "; backward slice " + slice_status(return_backward),
        render_call_route_diagram(c_return_forward, GlobalDfgEdgeKind::call_effect, return_route_functions)});
    path_observations.push_back(ClassRecoveryPathObservation{
        "Fifth stack pointer: caller STORE → CALL → callee entry LOAD",
        "Forward slice " + slice_status(fifth_argument_forward) + "; backward slice " +
            slice_status(fifth_argument_backward),
        render_call_route_diagram(fifth_argument_forward, GlobalDfgEdgeKind::call_argument_binding,
                                  fifth_route_functions)});
    path_observations.push_back(ClassRecoveryPathObservation{
        "Implicit recursion with an explicit zero-counter exit",
        "resolve_call_output partial: " + recursive_exit->incomplete_reason + "; visited states " +
            std::to_string(recursive_exit->visited_states) + "; zero-counter alternative retained",
        "flowchart LR\n"
        "Driver[\"recursion_driver CALL\"] --> A{\"recursive_A remaining == 0?\"}\n"
        "A -->|yes| Zero[\"RAX = 0\"]\n"
        "A -->|no| B[\"recursive_B\"]\n"
        "B --> C[\"recursive_C\"]\n"
        "C --> A\n"});
    for (const auto& path : path_observations)
        EXPECT_EQ(path.mermaid_diagram.find("Empty"), std::string::npos)
            << "Every report route must include query-returned call edges or its asserted recursion cycle.";
    report::verify_function_report(
        service, "InterproceduralClassRecoveryGlobalDfg",
        "A large hand-authored Low P-code program exercises constructor-linked nested XXX fields across two discriminator families, a recursive Vehicle pointer, untagged layouts, an indexed field array, a fifth stack pointer argument, parameter and return relays, and a terminating recursive call cycle.",
        std::move(report_functions),
        {"Local and contextual discriminator evidence remains machine-derived.",
         "Class recovery consumes no source declaration, semantic field name, or prototype.",
         "The fifth class pointer is written at caller RSP+0x20 and loaded at callee entry RSP+0x28.",
         "Entity and Actor field_0x10 stores share the same direct XXX-constructor return identity.",
         "Vehicle.self_reference stores Vehicle.this and the report links that pointer back to the Vehicle variant.",
         "Backward and forward slices show the fifth-argument route through the caller STORE, CALL, and callee LOAD.",
         "The return relay contains no artificial RAX self-copy in its middle function.",
         "Recursive output resolution retains the zero-counter base case within bounded query work."},
        false, context_observations, call_input_observations, traversal_origins, true, {},
        report::GlobalDfgReportRoots{std::filesystem::path{RECODE_SIMPLE_CLASS_RECOVERY_REPORT_PATH},
                                     std::filesystem::path{RECODE_SIMPLE_CLASS_RECOVERY_GOLDEN_REPORT_PATH}});

    // The class-focused view renders layouts and oracle accuracy separately from the graph inventory above.
    auto recovery_report = render_class_recovery_report(recovered, source_model, comparisons, extra_recovered_ranges,
                                                        context_observations, call_input_observations,
                                                        path_observations);
    EXPECT_NE(recovery_report.find("struct XXX {\n    unsigned char reserved[0x20];"), std::string::npos);
    EXPECT_NE(recovery_report.find("unsigned int field_0x20;\n    unsigned int field_0x24;"), std::string::npos);
    EXPECT_NE(recovery_report.find("XXX *xxx_constructor(XXX *self);"), std::string::npos);
    EXPECT_NE(recovery_report.find("Entity *entity_constructor(Entity *self, XXX *nested);"), std::string::npos);
    EXPECT_NE(recovery_report.find("Player *player_constructor(Player *self, XXX *nested);"), std::string::npos);
    EXPECT_NE(recovery_report.find("tag source operation is retained in evidence provenance"), std::string::npos);
    EXPECT_NE(recovery_report.find("Vehicle *self_reference;"), std::string::npos);
    EXPECT_NE(recovery_report.find("struct Camera {\n    unsigned int zoom;"), std::string::npos);
    const std::string mermaid_fence(3U, static_cast<char>(96));
    // Count triple-fence markers rather than backtick characters because inline equations use single backticks too.
    std::size_t fenced_block_delimiters = 0U;
    for (auto position = recovery_report.find(mermaid_fence); position != std::string::npos;
         position = recovery_report.find(mermaid_fence, position + mermaid_fence.size()))
        ++fenced_block_delimiters;
    EXPECT_EQ(fenced_block_delimiters, 2U * (2U + path_observations.size()))
        << "The oracle, layout diagram, and every traversal route require paired triple-backtick fences.";
    EXPECT_NE(recovery_report.find("flowchart LR"), std::string::npos);
    EXPECT_NE(recovery_report.find("XXX.field_0x20"), std::string::npos);
    EXPECT_NE(recovery_report.find("XXX.field_0x24"), std::string::npos);
    EXPECT_NE(recovery_report.find("Pointer target for 0x28: recovered:family-entity:variant:1."),
              std::string::npos);
    EXPECT_NE(recovery_report.find("Camera.samples[i]"), std::string::npos);
    EXPECT_NE(recovery_report.find("Interprocedural discriminator contexts"), std::string::npos);
    EXPECT_NE(recovery_report.find("0x40 + RDX_index (register:0x10:4) * 4"), std::string::npos);
    EXPECT_NE(recovery_report.find("fifth_argument_method / O"), std::string::npos);
    EXPECT_NE(recovery_report.find("Implicit recursion with an explicit zero-counter exit"), std::string::npos);
    EXPECT_NE(recovery_report.find("MATCH"), std::string::npos);
    EXPECT_NE(recovery_report.find(mermaid_fence + "mermaid"), std::string::npos);
    verify_class_recovery_report("InterproceduralClassRecovery", recovery_report);

    // A deliberately small evidence budget verifies partial spans and a structured warning at the recovery boundary.
    auto limited_policy = recovery_policy;
    limited_policy.maximum_evidence = 1U;
    telemetry::DiagnosticCaptureScope diagnostic_capture;
    const auto limited_result = analyzer.recover(candidates, limited_policy);
    ASSERT_TRUE(limited_result);
    EXPECT_TRUE(limited_result->incomplete);
    EXPECT_TRUE(std::ranges::find(limited_result->incomplete_reasons, "class_recovery_evidence_budget") !=
                limited_result->incomplete_reasons.end());
    const auto partial_log = std::ranges::find_if(diagnostic_capture.logs(), [](const auto& record) {
        return record.component == "global_dfg" &&
               record.message == "Class recovery retained an incomplete evidence boundary";
    });
    ASSERT_NE(partial_log, diagnostic_capture.logs().end());
    EXPECT_TRUE(std::ranges::any_of(partial_log->fields, [](const auto& field) {
        return field.key == "recode.global_dfg.recovery.reason_count";
    }));
    const auto successful_recovery_span = std::ranges::find_if(span_capture.spans(), [](const auto& span) {
        return span.name == "global_dfg.class_recovery.run" && span.outcome == "ok";
    });
    const auto partial_recovery_span = std::ranges::find_if(span_capture.spans(), [](const auto& span) {
        return span.name == "global_dfg.class_recovery.run" && span.outcome == "partial";
    });
    ASSERT_NE(successful_recovery_span, span_capture.spans().end());
    ASSERT_NE(partial_recovery_span, span_capture.spans().end());
    EXPECT_TRUE(std::ranges::any_of(successful_recovery_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recovery.type_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) > 0;
    }));
    EXPECT_TRUE(std::ranges::any_of(partial_recovery_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recovery.incomplete" &&
               std::holds_alternative<bool>(attribute.value) && std::get<bool>(attribute.value);
    }));
    EXPECT_TRUE(std::ranges::any_of(span_capture.spans(), [](const auto& span) {
        return span.name == "global_dfg.class_recovery.candidate";
    }));
    // Field-collection spans expose bounded evidence counts separately from discriminator-query work.
    const auto field_collection_span = std::ranges::find_if(span_capture.spans(), [](const auto& span) {
        return span.name == "global_dfg.class_recovery.field_candidate";
    });
    ASSERT_NE(field_collection_span, span_capture.spans().end());
    EXPECT_TRUE(std::ranges::any_of(field_collection_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recovery.collected_evidence_count" &&
               std::holds_alternative<std::int64_t>(attribute.value);
    }));
    EXPECT_TRUE(std::ranges::any_of(span_capture.spans(), [](const auto& span) {
        return span.name == "global_dfg.class_recovery.aggregate";
    }));
    const auto constructor_merge_span = std::ranges::find_if(span_capture.spans(), [](const auto& span) {
        return span.name == "global_dfg.class_recovery.aggregate" && span.outcome == "ok";
    });
    ASSERT_NE(constructor_merge_span, span_capture.spans().end());
    EXPECT_TRUE(std::ranges::any_of(constructor_merge_span->attributes, [](const auto& attribute) {
        return attribute.key == "recode.global_dfg.recovery.constructor_linked_nested_target_count" &&
               std::holds_alternative<std::int64_t>(attribute.value) &&
               std::get<std::int64_t>(attribute.value) > 0;
    })) << "Aggregation telemetry must show that the shared XXX target was linked from constructor identity.";
}

/// Verifies that class recovery identifies all adjacent packed members from transparent range flow while preserving
/// the physical two-byte LOAD/STORE and refusing to label arithmetic support as an exact copy.
TEST(GlobalDfgClassRecovery, RecoversUnalignedPackedBitFieldsThroughTransparentValueFlow) {
    constexpr std::uint64_t packed_entry = 0x60000U;
    const auto receiver = storage("register", 0x08U, 8U);
    ClassRecoveryPackedFlagsLayoutOracle oracle{};
    EXPECT_EQ(class_layout_member_offset(oracle, oracle.reserved), 0);
    EXPECT_EQ(sizeof(oracle), 0x22U);
    // Confirm the host compiler's bitfield allocation order matches the little-endian bytes in the Low P-code fixture.
    oracle.enabled = 0x5U;
    oracle.mode = 0x35U;
    oracle.generation = 0x2dU;
    const auto oracle_bytes = std::bit_cast<std::array<std::uint8_t, sizeof(oracle)>>(oracle);
    const auto expected_word = static_cast<std::uint16_t>(0x5U | (0x35U << 3U) | (0x2dU << 10U));
    EXPECT_EQ(oracle_bytes[0x20U], static_cast<std::uint8_t>(expected_word & 0xffU));
    EXPECT_EQ(oracle_bytes[0x21U], static_cast<std::uint8_t>((expected_word >> 8U) & 0xffU));

    telemetry::SpanCaptureScope span_capture;
    auto input = build_packed_flags_method(packed_entry, receiver);
    ASSERT_FALSE(input.memory_big_endian.value_or(true));
    GlobalDataFlowService service;
    const auto built = service.build_function(input);
    ASSERT_TRUE(built) << (built ? "" : built.error().message);
    const auto& graph = **built;
    const auto packed_load = find_access(graph, 0x20, false);
    const auto packed_store = find_access(graph, 0x20, true);
    ASSERT_NE(packed_load, graph.memory_accesses.end());
    ASSERT_NE(packed_store, graph.memory_accesses.end());
    ASSERT_EQ(packed_load->size_bytes, 2U);
    ASSERT_EQ(packed_store->size_bytes, 2U);
    ASSERT_TRUE(packed_load->content_value);
    ASSERT_TRUE(packed_store->content_value);
    const GlobalDfgValueFlowOrigin loaded_container{graph.function, *packed_load->content_value,
                                                    graph.graph_version, {{0U, 16U}}};
    const auto forward = service.forward_value_flow(loaded_container);
    EXPECT_TRUE(forward.incomplete);
    EXPECT_EQ(forward.incomplete_reason, "unmodeled_dependency_relation")
        << "The update's merged STORE route is partial, but exact extraction alternatives remain usable.";

    GlobalDfgClassRecoveryPolicy policy;
    policy.maximum_value_flow_queries = 16U;
    GlobalDfgClassRecoveryAnalyzer analyzer{service};
    const std::array candidates{recovery_candidate("family-packed-flags", input, receiver, 0x22,
                                                    graph.graph_version)};
    const auto recovered_result = analyzer.recover(candidates, policy);
    ASSERT_TRUE(recovered_result) << (recovered_result ? "" : recovered_result.error().message);
    const auto& recovered = *recovered_result;
    std::ostringstream recovery_reasons;
    for (const auto& reason : recovered.bit_field_incomplete_reasons)
        recovery_reasons << reason << ' ';
    EXPECT_FALSE(recovered.incomplete)
        << "A partial packed-field query must not invalidate complete byte-layout evidence.";
    EXPECT_TRUE(recovered.bit_field_analysis_incomplete)
        << "The unsupported recomposed STORE relation limits bit-field completeness only.";
    EXPECT_NE(std::ranges::find(recovered.bit_field_incomplete_reasons,
                                "packed_value_flow:unmodeled_dependency_relation"),
              recovered.bit_field_incomplete_reasons.end()) << recovery_reasons.str();
    EXPECT_EQ(recovered.value_flow_query_count, 4U)
        << "One LOAD query and one backward STORE query for each recovered packed range are expected.";
    const auto* layout = recovered_type(recovered, "recovered:family-packed-flags");
    ASSERT_NE(layout, nullptr);
    std::ostringstream recovered_ranges;
    for (const auto& field : layout->bit_fields)
        recovered_ranges << bit_range_text(field.bit_range) << ' ';
    ASSERT_EQ(layout->bit_fields.size(), 3U) << recovered_ranges.str()
        << "The independent read sites must recover every logical member inside one 16-bit storage unit.";
    const auto* enabled = recovered_bit_field(*layout, 0x20, 2U, 0U, 3U);
    const auto* mode = recovered_bit_field(*layout, 0x20, 2U, 3U, 10U);
    const auto* generation = recovered_bit_field(*layout, 0x20, 2U, 10U, 16U);
    ASSERT_NE(enabled, nullptr) << "The low three bits form the first field.";
    ASSERT_NE(mode, nullptr) << "The seven-bit field starts at bit 3 and crosses the byte boundary.";
    ASSERT_NE(generation, nullptr) << "The upper six bits form a separately observed packed field.";
    EXPECT_EQ(enabled->read_count, 1U);
    EXPECT_EQ(mode->read_count, 1U);
    EXPECT_EQ(generation->read_count, 1U);
    EXPECT_EQ(enabled->write_count, 1U);
    EXPECT_EQ(mode->write_count, 1U)
        << "The full-width STORE covers this bit range, even though the report does not claim a narrow STORE.";
    EXPECT_EQ(generation->write_count, 1U);
    EXPECT_TRUE(std::ranges::all_of(layout->bit_fields, [](const auto& field) {
        return field.bit_range.begin_bit < field.bit_range.end_bit && field.bit_range.end_bit <= 16U;
    })) << "Recovered ranges must stay within the physical 16-bit container.";
    EXPECT_EQ(enabled->bit_range, (GlobalDfgBitRange{0U, 3U}));
    EXPECT_EQ(mode->bit_range, (GlobalDfgBitRange{3U, 10U}));
    EXPECT_EQ(generation->bit_range, (GlobalDfgBitRange{10U, 16U}));

    const auto has_exact_range = [&](GlobalDfgBitRange source, GlobalDfgBitRange destination) {
        return std::ranges::any_of(forward.transitions, [&](const auto& transition) {
            if (transition.precision != GlobalDfgValueFlowPrecision::exact_mapping ||
                transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency)
                return false;
            return std::ranges::find(transition.source_ranges, source) != transition.source_ranges.end() &&
                   std::ranges::find(transition.destination_ranges, destination) !=
                       transition.destination_ranges.end();
        });
    };
    EXPECT_TRUE(has_exact_range({0U, 3U}, {0U, 3U}));
    EXPECT_TRUE(has_exact_range({10U, 16U}, {0U, 6U}));
    const auto shift_definition = std::ranges::find_if(graph.operations, [&](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::int_right &&
               operation.low_pcode.inputs.size() == 2U && operation.low_pcode.inputs[1].space.name() == "const" &&
               operation.low_pcode.inputs[1].offset == 3U;
    });
    ASSERT_NE(shift_definition, graph.operations.end());
    ASSERT_TRUE(shift_definition->output);
    EXPECT_TRUE(std::ranges::any_of(forward.transitions, [&](const auto& transition) {
        return transition.operation == PcodeOpcode::int_right && transition.source &&
               transition.source->id == *packed_load->content_value &&
               transition.destination.id == *shift_definition->output &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{3U, 16U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 13U}} &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
               transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition;
    })) << "The selected seven-bit range composes the shift map with the following mask map.";
    const auto generation_shift_definition = std::ranges::find_if(graph.operations, [&](const auto& operation) {
        return operation.low_pcode.opcode == PcodeOpcode::int_right &&
               operation.low_pcode.inputs.size() == 2U && operation.low_pcode.inputs[1].space.name() == "const" &&
               operation.low_pcode.inputs[1].offset == 10U;
    });
    ASSERT_NE(generation_shift_definition, graph.operations.end());
    ASSERT_TRUE(generation_shift_definition->output);
    EXPECT_TRUE(std::ranges::any_of(forward.transitions, [&](const auto& transition) {
        return transition.operation == PcodeOpcode::int_right && transition.source &&
               transition.source->id == *packed_load->content_value &&
               transition.destination.id == *generation_shift_definition->output &&
               transition.source_ranges == std::vector<GlobalDfgBitRange>{{10U, 16U}} &&
               transition.destination_ranges == std::vector<GlobalDfgBitRange>{{0U, 6U}} &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
               transition.semantics == GlobalDfgValueFlowSemantics::extraction_or_composition;
    })) << "The high packed field is proven from source bits [10,16) by its exact right-shift map.";
    const auto backward_update = service.backward_value_flow(
        GlobalDfgValueFlowOrigin{graph.function, *packed_store->content_value, graph.graph_version, {{3U, 10U}}});
    EXPECT_TRUE(std::ranges::any_of(backward_update.frontiers, [](const auto& frontier) {
        return frontier.ranges == std::vector<GlobalDfgBitRange>{{3U, 10U}};
    })) << "The unresolved packed STORE remainder must keep the selected seven-bit field range.";
    EXPECT_FALSE(std::ranges::any_of(backward_update.frontiers, [](const auto& frontier) {
        return frontier.ranges.empty();
    })) << "The report must not invent a range-free endpoint for the selected field.";
    EXPECT_TRUE(std::ranges::any_of(backward_update.transitions, [](const auto& transition) {
        return transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency &&
               transition.precision == GlobalDfgValueFlowPrecision::conservative_support;
    })) << "The incremented mode reaches the packed output as computed support, not bitwise equality.";
    EXPECT_FALSE(std::ranges::any_of(backward_update.transitions, [](const auto& transition) {
        return transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency &&
               transition.precision == GlobalDfgValueFlowPrecision::exact_mapping;
    }));
    const auto backward_generation = service.backward_value_flow(
        GlobalDfgValueFlowOrigin{graph.function, *packed_store->content_value, graph.graph_version, {{10U, 16U}}});
    EXPECT_TRUE(std::ranges::any_of(backward_generation.frontiers, [](const auto& frontier) {
        return frontier.ranges == std::vector<GlobalDfgBitRange>{{10U, 16U}};
    })) << "The upper-field frontier must retain its distinct six-bit selection.";
    EXPECT_TRUE(std::ranges::any_of(backward_generation.transitions, [](const auto& transition) {
        return transition.semantics == GlobalDfgValueFlowSemantics::computed_dependency &&
               transition.precision == GlobalDfgValueFlowPrecision::conservative_support &&
               transition.operation == PcodeOpcode::int_add;
    })) << "The generation update is a computed dependency too, never an exact bitwise copy.";

    const auto load_evidence = std::ranges::find_if(recovered.bit_field_evidence, [&](const auto& evidence) {
        return evidence.memory_access == packed_load->id && !evidence.is_write &&
               evidence.bit_range == GlobalDfgBitRange{3U, 10U};
    });
    ASSERT_NE(load_evidence, recovered.bit_field_evidence.end());
    EXPECT_FALSE(load_evidence->value_flow_route.empty());
    EXPECT_TRUE(std::ranges::all_of(load_evidence->value_flow_route, [](const auto& transition) {
        return transition.precision == GlobalDfgValueFlowPrecision::exact_mapping &&
               transition.semantics != GlobalDfgValueFlowSemantics::computed_dependency;
    })) << "Only exact range routes may support a recovered field boundary.";
    const auto enabled_evidence = std::ranges::find_if(recovered.bit_field_evidence, [&](const auto& evidence) {
        return evidence.memory_access == packed_load->id && !evidence.is_write &&
               evidence.bit_range == GlobalDfgBitRange{0U, 3U};
    });
    ASSERT_NE(enabled_evidence, recovered.bit_field_evidence.end());
    EXPECT_EQ(enabled_evidence->value_flow_route.size(), 2U)
        << "The low field route is only LOAD-to-mask-to-return, with no unrelated operation/value ID collisions.";
    std::set<PcodeOpcode> enabled_route_operations;
    for (const auto& transition : enabled_evidence->value_flow_route)
        enabled_route_operations.insert(transition.operation);
    EXPECT_EQ(enabled_route_operations, (std::set<PcodeOpcode>{PcodeOpcode::copy, PcodeOpcode::int_and}));
    EXPECT_TRUE(std::ranges::any_of(span_capture.spans(), [](const auto& span) {
        return span.name == "global_dfg.class_recovery.bit_range_query" &&
               std::ranges::any_of(span.attributes, [](const auto& attribute) {
                   return attribute.key == "recode.global_dfg.recovery.packed_field_count" &&
                          std::holds_alternative<std::int64_t>(attribute.value) &&
                          std::get<std::int64_t>(attribute.value) == 3;
               });
    })) << "The analyzer records the returned packed-field count on its dedicated query span.";

    const std::map<std::pair<std::uint32_t, std::uint32_t>, std::string> oracle_names{
        {{0U, 3U}, "enabled"}, {{3U, 10U}, "mode"}, {{10U, 16U}, "generation"}};
    const std::string oracle_source =
        "struct PackedFlags {\n"
        "    unsigned short enabled : 3;\n"
        "    unsigned short mode : 7;\n"
        "    unsigned short generation : 6;\n"
        "};\n\n"
        "struct PackedFlagsOwner {\n"
        "    unsigned char reserved_prefix[0x20];\n"
        "    PackedFlags flags; // one 16-bit storage unit\n"
        "};";
    auto class_report = render_packed_bitfield_recovery_report(*layout, recovered, oracle_source,
                                                               oracle_names, graph);
    EXPECT_NE(class_report.find("| 0x20 | 2 bytes | `field_bits_0_3` | `[0,3)` | 1 | 1 | enabled | MATCH |"),
              std::string::npos);
    EXPECT_NE(class_report.find("| 0x20 | 2 bytes | `field_bits_3_10` | `[3,10)` | 1 | 1 | mode | MATCH |"),
              std::string::npos);
    EXPECT_NE(class_report.find("| 0x20 | 2 bytes | `field_bits_10_16` | `[10,16)` | 1 | 1 | generation | MATCH |"),
              std::string::npos);
    EXPECT_NE(class_report.find("INT_RIGHT"), std::string::npos);
    EXPECT_NE(class_report.find("exact mapping"), std::string::npos);
    EXPECT_NE(class_report.find("Container STORE coverage"), std::string::npos);
    EXPECT_NE(class_report.find("computed dependency"), std::string::npos)
        << "The store route must make the updated seven-bit field's computed path visible.";
    EXPECT_NE(class_report.find("conservative support"), std::string::npos);
    EXPECT_NE(class_report.find("-.->|computed dependency"), std::string::npos)
        << "Conservative arithmetic must be rendered as a dotted Mermaid edge.";
    EXPECT_EQ(class_report.find("Parse error"), std::string::npos);
    verify_class_recovery_report("PackedStructBitFieldClassRecovery", class_report);

    report::verify_function_report(
        service, "PackedStructBitFieldClassRecoveryGlobalDfg",
        "One 16-bit packed container is loaded from object offset 0x20, split into three adjacent fields of "
        "three, seven, and six bits, updated through mask/shift/composition operations, and stored back as a full "
        "two-byte value. Transparent value-flow routes expose exact extraction and computed update semantics.",
        {report::GlobalDfgReportFunction{input, *built, {{"register:0x8:8", "RCX"}},
                                          source_sketch(input.function.name)}},
        {"The memory fact is a two-byte LOAD/STORE at object offset 0x20; the analyzer does not invent narrow byte accesses.",
         "The low field occupies loaded bits [0,3); the following field occupies unaligned bits [3,10).",
         "The upper generation field occupies bits [10,16), so the three recovered fields partition the full word.",
         "Computed increment dependencies for mode and generation remain conservative and are never labeled exact copies."},
        false, {}, {}, {}, true,
        {loaded_container,
         GlobalDfgValueFlowOrigin{graph.function, *packed_store->content_value, graph.graph_version, {{3U, 10U}}},
         GlobalDfgValueFlowOrigin{graph.function, *packed_store->content_value, graph.graph_version, {{10U, 16U}}}},
        report::GlobalDfgReportRoots{std::filesystem::path{RECODE_SIMPLE_CLASS_RECOVERY_REPORT_PATH},
                                     std::filesystem::path{RECODE_SIMPLE_CLASS_RECOVERY_GOLDEN_REPORT_PATH}});
}

} // namespace recode::services::global_dfg::tests
