// Module purpose: This module creates deterministic, streaming-friendly event fixtures for storage measurements. It
// keeps scale and address-space patterns reproducible without checking generated binaries into the repository.
export module recode.tests.storage_scaling.fixture;

import std;
import recode.core;
import recode.core.events;

export namespace recode::tests::storage_scaling {

/// Generates stable project events with configurable seed identity and realistic multi-space listing data.
/// The generator is stateless after construction, so callers can request bounded batches without allocating the
/// complete synthetic workload.
class StorageScaleFixture final {
public:
    /// Binds fixture events to one isolated project and deterministic byte seed.
    /// @param project Project identity written into every generated event.
    /// @param seed Seed mixed into instruction bytes and cold reference targets; equal seeds reproduce equal payloads.
    StorageScaleFixture(core::ProjectId project, std::uint64_t seed) : project_(std::move(project)), seed_(seed) {}

    /// Creates one deterministic instruction snapshot with four address-space families and a hot/cold call pattern.
    /// @param index Zero-based logical instruction number; the value participates in stable entity identity.
    /// @return Versioned listing event whose payload and idempotency key are stable for this project and seed.
    [[nodiscard]] core::events::EventDraft listing_event(std::uint64_t index) const {
        const auto space = address_space(index);
        const auto address = address_for(index);
        core::Instruction instruction;
        instruction.key = core::InstructionKey{
            core::EntityId{"scale-instruction-" + std::to_string(index)}, address};
        instruction.length = 1U;
        instruction.bytes = core::Bytes{std::vector<std::uint8_t>{byte_for(index)}};
        instruction.mnemonic = is_call(index) ? "call" : "mov";
        instruction.assembly = is_call(index) ? "call " + hex_address(call_target(index).offset) : "mov rax, rbx";
        instruction.instruction_mask = {0xffU};
        instruction.architecture = "x86-64";
        instruction.provenance = "storage_scale_fixture";
        instruction.flow.kind = is_call(index) ? core::FlowKind::call : core::FlowKind::none;
        instruction.flow.has_fallthrough = true;
        if (is_call(index))
            instruction.flow.target = call_target(index);
        return core::events::listing_state_changed(project_, instruction,
                                                    core::CorrelationId{"storage-scale-seed-" + std::to_string(seed_)});
    }

    /// Creates one deterministic compact function snapshot for the optional function-scale workload.
    /// @param index Zero-based logical function number; the value participates in stable function identity.
    /// @return Versioned function event with one body range and instruction membership.
    [[nodiscard]] core::events::EventDraft function_event(std::uint64_t index) const {
        const auto space = address_space(index + function_space_offset_);
        const auto entry = core::Address{space, function_base(index, space)};
        core::FunctionSnapshot function;
        function.key = core::FunctionKey{core::EntityId{"scale-function-" + std::to_string(index)}, entry};
        function.name = "scale_function_" + std::to_string(index);
        function.namespace_name = "storage_scale_fixture";
        function.body.add(core::AddressRange{entry, core::Address{space, entry.offset + 1U}});
        function.instruction_starts.push_back(entry.offset);
        function.source = "storage_scale_fixture";
        function.analysis_status = "complete";
        return core::events::function_state_changed(
            project_, function, core::CorrelationId{"storage-scale-seed-" + std::to_string(seed_)},
            "storage_scale_fixture");
    }

    /// Maps an instruction index to a stable address in one of four distinct address spaces.
    /// @param index Zero-based logical instruction number.
    /// @return Address whose space cycles across `ram` and three overlay spaces.
    [[nodiscard]] static core::Address address_for(std::uint64_t index) {
        const auto space = address_space(index);
        const auto ordinal = index / address_space_count_;
        return core::Address{space, address_space_base(index) + ordinal * instruction_stride_};
    }

    /// Maps a call instruction to either a shared hot target or a deterministic cold target in its own space.
    /// @param index Zero-based logical instruction number; only call indices have meaningful targets.
    /// @return Target address used to form the workload's inbound-reference distribution.
    [[nodiscard]] core::Address call_target(std::uint64_t index) const {
        const auto space = address_space(index);
        const auto base = address_space_base(index);
        const auto call_ordinal = index / call_period_;
        const auto target_offset = call_ordinal % hot_target_period_ == 0U
                                       ? base + hot_target_offset_
                                       : base + cold_target_offset_ + (mix(seed_ ^ call_ordinal) % cold_target_slots_) *
                                                                    instruction_stride_;
        return core::Address{space, target_offset};
    }

    /// Reports whether an instruction index contributes a direct call reference.
    /// @param index Zero-based logical instruction number.
    /// @return True for the fixed call stride used by the reproducible XREF distribution.
    [[nodiscard]] static bool is_call(std::uint64_t index) noexcept {
        return index % call_period_ == 0U;
    }

    /// Counts generated calls without visiting every instruction index.
    /// @param instruction_count Number of generated instruction snapshots.
    /// @return Number of direct call edges expected from this fixture size.
    [[nodiscard]] static std::uint64_t expected_call_count(std::uint64_t instruction_count) noexcept {
        return instruction_count == 0U ? 0U : 1U + (instruction_count - 1U) / call_period_;
    }

    /// Counts edges to the shared hot target from the deterministic call schedule.
    /// @param instruction_count Number of generated instruction snapshots.
    /// @return Number of direct references expected at the hot target.
    [[nodiscard]] static std::uint64_t expected_hot_reference_count(std::uint64_t instruction_count) noexcept {
        const auto calls = expected_call_count(instruction_count);
        return calls == 0U ? 0U : 1U + (calls - 1U) / hot_target_period_;
    }

private:
    /// Mixes a seed and ordinal using SplitMix64 so fixture bytes and cold targets are stable across standard libraries.
    /// @param value Seed/ordinal combination to mix.
    /// @return Deterministic 64-bit pseudo-random value.
    [[nodiscard]] static constexpr std::uint64_t mix(std::uint64_t value) noexcept {
        value += 0x9e3779b97f4a7c15ULL;
        value = (value ^ (value >> 30U)) * 0xbf58476d1ce4e5b9ULL;
        value = (value ^ (value >> 27U)) * 0x94d049bb133111ebULL;
        return value ^ (value >> 31U);
    }

    /// Selects a valid 64-bit address-space name by cycling over the fixture's fixed four-space catalog.
    /// @param index Logical item number used for round-robin address-space assignment.
    /// @return Value-owned address-space identity for this item's region.
    [[nodiscard]] static core::AddressSpaceId address_space(std::uint64_t index) {
        switch (index % address_space_count_) {
            case 0U:
                return core::AddressSpaceId{"ram"};
            case 1U:
                return core::AddressSpaceId{"overlay.one"};
            case 2U:
                return core::AddressSpaceId{"overlay.two"};
            default:
                return core::AddressSpaceId{"overlay.three"};
        }
    }

    /// Returns the base offset associated with one item’s deterministic address-space assignment.
    /// @param index Logical item number whose address space selects the corresponding base.
    /// @return Non-overflowing base offset for supported 10M-item fixture scales.
    [[nodiscard]] static std::uint64_t address_space_base(std::uint64_t index) noexcept {
        constexpr std::array<std::uint64_t, address_space_count_> bases{
            0x0000000140000000ULL, 0x0000000240000000ULL, 0x0000000340000000ULL, 0x0000000440000000ULL};
        return bases[index % address_space_count_];
    }

    /// Computes a separate address range for function entries so listing and function indexes remain distinguishable.
    /// @param index Zero-based logical function number.
    /// @param space Function address space selected by the function index.
    /// @return Stable function entry offset for supported 200k-function fixtures.
    [[nodiscard]] static std::uint64_t function_base(std::uint64_t index, const core::AddressSpaceId& space) noexcept {
        static_cast<void>(space);
        return 0x0000000100000000ULL + index * 16U;
    }

    /// Generates one byte from the fixture seed and listing index.
    /// @param index Zero-based logical instruction number.
    /// @return Deterministic low byte stored in the instruction snapshot.
    [[nodiscard]] std::uint8_t byte_for(std::uint64_t index) const noexcept {
        return static_cast<std::uint8_t>(mix(seed_ ^ index));
    }

    /// Formats an address for deterministic synthetic assembly text.
    /// @param address Unsigned target offset to render.
    /// @return Lowercase hexadecimal text with a `0x` prefix.
    [[nodiscard]] static std::string hex_address(std::uint64_t address) {
        std::ostringstream output;
        output << "0x" << std::hex << std::nouppercase << address;
        return output.str();
    }

    /// Project identity shared by every generated draft.
    core::ProjectId project_;
    /// Seed mixed into generated bytes and cold reference targets.
    std::uint64_t seed_{};

    /// Number of address spaces in the fixed synthetic distribution.
    static constexpr std::uint64_t address_space_count_{4U};
    /// Number of instruction indices between direct calls.
    static constexpr std::uint64_t call_period_{8U};
    /// Number of call ordinals between shared hot-target references.
    static constexpr std::uint64_t hot_target_period_{4U};
    /// Number of deterministic cold target slots shared by the fixture.
    static constexpr std::uint64_t cold_target_slots_{4096U};
    /// Byte-distance between adjacent synthetic instruction addresses.
    static constexpr std::uint64_t instruction_stride_{2U};
    /// Offset of a shared in-range target from each address-space base.
    static constexpr std::uint64_t hot_target_offset_{0x100U};
    /// Offset separating cold target addresses from the generated instruction region.
    static constexpr std::uint64_t cold_target_offset_{0x20000000U};
    /// Offset used to choose function address-space families independently from listing indices.
    static constexpr std::uint64_t function_space_offset_{1U};
};

} // namespace recode::tests::storage_scaling
