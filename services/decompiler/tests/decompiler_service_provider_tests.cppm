// Module purpose: This test module verifies that project, memory, and decoder contracts are adapted into the native
// decompiler without losing ABI storage order or call-target identity. It also checks that each production service
// request shares one revision-pinned project query across metadata providers, preventing per-lookup snapshot churn.
module;

#include <gtest/gtest.h>

export module recode.service.decompiler.tests.provider;

import std;
import recode.core;
import recode.core.contracts.memory_provider;
import recode.core.contracts.pcode_decoder;
import recode.observability.telemetry;
import recode.runtime.event_store.log;
import recode.runtime.event_bus;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.projection;
import recode.runtime.storage.listing.instruction_chunk;
import recode.runtime.storage.listing.instruction_chunk_publisher;
import recode.runtime.storage.objects.store;
import recode.service.decompiler;

namespace recode::services::decompiler::tests {

namespace telemetry = recode::observability::telemetry;
namespace event_store = recode::runtime::event_store;
namespace storage = recode::runtime::storage;
namespace listing_storage = recode::runtime::storage::listing;
namespace storage_objects = recode::runtime::storage::objects;

/// Supplies unused provider contracts so service setup can reach a deliberately invalid architecture snapshot.
class SetupFailurePcodeDecoder final : public core::contracts::IPCodeDecoder {
public:
    /// Returns one stable identity for the fixture decoder.
    [[nodiscard]] core::Result<std::string> configuration_fingerprint() const override {
        return std::string{"setup-failure-decoder-v1"};
    }

    /// Rejects instruction decoding because the architecture constructor must fail before this contract is consulted.
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode(const core::contracts::DecodeRequest& request) const override {
        static_cast<void>(request);
        return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                 "Setup-failure decoder must not be called"));
    }

    /// Returns an empty batch because decoding is outside this synchronous setup test.
    [[nodiscard]] core::Result<core::contracts::DecodeBatchResult>
    decode_batch(const core::contracts::DecodeBatchRequest& request,
                 core::contracts::OperationContext context) const override {
        static_cast<void>(request);
        static_cast<void>(context);
        return core::contracts::DecodeBatchResult{};
    }
};

/// Supplies a mapped-memory contract that remains unused until native architecture initialization succeeds.
class SetupFailureMemoryProvider final : public core::contracts::IMemoryProvider {
public:
    /// Returns a resource error to make any premature read visible to the owning test.
    [[nodiscard]] core::Result<core::Bytes> read(core::Address address, std::size_t size) const override {
        static_cast<void>(address);
        static_cast<void>(size);
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Setup-failure memory must not be read"));
    }

    /// Returns no mapped region because architecture initialization stops before memory discovery.
    [[nodiscard]] std::optional<core::MemoryRegion> region_at(core::Address address) const override {
        static_cast<void>(address);
        return std::nullopt;
    }

    /// Returns an empty map because no native load image should be constructed for this failure.
    [[nodiscard]] std::vector<core::MemoryRegion> regions() const override {
        return {};
    }
};

/// Supplies test code bytes while recording decoder requests that cross the gap between owned body ranges.
class DisjointBodyMemoryProvider final : public core::contracts::IMemoryProvider {
public:
    /// Returns bytes only for the two one-byte body ranges used by the regression fixture.
    [[nodiscard]] core::Result<core::Bytes> read(core::Address address, std::size_t size) const override {
        if (address.space.name() != "ram" || size == 0U || address.offset < 0x1000U || address.offset > 0x1002U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Disjoint-body fixture read escaped its bounded image"));
        std::vector<std::uint8_t> bytes(size, 0xC3U);
        return core::Bytes{std::move(bytes)};
    }

    /// The tiny fixture has no section metadata beyond direct bounded reads.
    [[nodiscard]] std::optional<core::MemoryRegion> region_at(core::Address address) const override {
        static_cast<void>(address);
        return std::nullopt;
    }

    /// Returns no mapped ranges; the test exercises provider decoding rather than PE section discovery.
    [[nodiscard]] std::vector<core::MemoryRegion> regions() const override { return {}; }
};

/// Decodes RET only at the two declared body starts and records every queried code address.
class DisjointBodyPcodeDecoder final : public core::contracts::IPCodeDecoder {
public:
    /// Returns a stable fixture identity for request-cache construction.
    [[nodiscard]] core::Result<std::string> configuration_fingerprint() const override {
        return std::string{"disjoint-body-decoder-v1"};
    }

    /// Supplies one RET instruction at each declared body range and rejects the intervening gap.
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode(const core::contracts::DecodeRequest& request) const override {
        requested_addresses.push_back(request.address.offset);
        if (request.address.space.name() != "ram" ||
            (request.address.offset != 0x1000U && request.address.offset != 0x1002U))
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Decoder was asked to cross a disjoint body gap"));
        core::DecodedInstruction decoded;
        decoded.address = request.address.offset;
        decoded.length = 1U;
        decoded.bytes = {0xC3U};
        decoded.mnemonic = "RET";
        decoded.assembly = "RET";
        decoded.is_x86 = true;
        decoded.pcode.push_back(core::PcodeOp{
            core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
        return decoded;
    }

    /// The fixture uses only synchronous single-instruction requests.
    [[nodiscard]] core::Result<core::contracts::DecodeBatchResult>
    decode_batch(const core::contracts::DecodeBatchRequest& request,
                 core::contracts::OperationContext context) const override {
        static_cast<void>(request);
        static_cast<void>(context);
        return core::contracts::DecodeBatchResult{};
    }

    /// Decoder entry points are synchronous in this test, so no additional locking is required.
    mutable std::vector<std::uint64_t> requested_addresses;
};

/// Supplies one short root instruction followed by RET for adjacent-function fallthrough regressions.
class AdjacentFallthroughMemoryProvider final : public core::contracts::IMemoryProvider {
public:
    explicit AdjacentFallthroughMemoryProvider(std::size_t root_length = 1U) : root_length_(root_length) {}

    [[nodiscard]] core::Result<core::Bytes> read(core::Address address, std::size_t size) const override {
        if (address.space.name() != "ram" || address.offset < entry || address.offset > entry + root_length_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Adjacent-fallthrough fixture read escaped its image"));
        const std::size_t offset = static_cast<std::size_t>(address.offset - entry);
        std::vector<std::uint8_t> bytes(size, 0x90U);
        for (std::size_t index = 0U; index < size && offset + index <= root_length_; ++index) {
            const std::size_t current = offset + index;
            if (current == root_length_)
                bytes[index] = 0xC3U; // RET
            else if (root_length_ == 1U)
                bytes[index] = 0x90U; // one-byte NOP
            else if (current == 0U)
                bytes[index] = 0x66U; // two-byte NOP prefix
            else
                bytes[index] = 0x90U;
        }
        return core::Bytes{std::move(bytes)};
    }

    [[nodiscard]] std::optional<core::MemoryRegion> region_at(core::Address address) const override {
        static_cast<void>(address);
        return std::nullopt;
    }

    [[nodiscard]] std::vector<core::MemoryRegion> regions() const override { return {}; }

    static constexpr std::uint64_t entry = 0x2000U;

private:
    std::size_t root_length_;
};

/// Decodes a short NOP followed by RET so service recovery can extend into an adjacent function entry.
class AdjacentFallthroughPcodeDecoder final : public core::contracts::IPCodeDecoder {
public:
    explicit AdjacentFallthroughPcodeDecoder(std::size_t root_length = 1U) : root_length_(root_length) {}

    [[nodiscard]] core::Result<std::string> configuration_fingerprint() const override {
        return std::string{"adjacent-fallthrough-decoder-v1"};
    }

    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode(const core::contracts::DecodeRequest& request) const override {
        if (request.address.space.name() != "ram")
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Adjacent-fallthrough fixture expects RAM code"));
        core::DecodedInstruction decoded;
        decoded.address = request.address.offset;
        decoded.is_x86 = true;
        if (request.address.offset == AdjacentFallthroughMemoryProvider::entry) {
            decoded.length = root_length_;
            decoded.bytes = root_length_ == 1U ? std::vector<std::uint8_t>{0x90U}
                                               : std::vector<std::uint8_t>{0x66U, 0x90U};
            decoded.mnemonic = "NOP";
            decoded.assembly = "NOP";
            return decoded;
        }
        if (request.address.offset == AdjacentFallthroughMemoryProvider::entry + root_length_) {
            decoded.length = 1U;
            decoded.bytes = {0xC3U};
            decoded.mnemonic = "RET";
            decoded.assembly = "RET";
            decoded.flow.kind = core::FlowKind::return_op;
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
            return decoded;
        }
        return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                 "Adjacent-fallthrough fixture decoded outside its two instructions"));
    }

    [[nodiscard]] core::Result<core::contracts::DecodeBatchResult>
    decode_batch(const core::contracts::DecodeBatchRequest& request,
                 core::contracts::OperationContext context) const override {
        static_cast<void>(request);
        static_cast<void>(context);
        return core::contracts::DecodeBatchResult{};
    }

private:
    std::size_t root_length_;
};

/// Decodes a four-instruction stack-exchange wrapper without relying on persisted instruction rows.
class SmallIndirectTailPcodeDecoder final : public core::contracts::IPCodeDecoder {
public:
    [[nodiscard]] core::Result<std::string> configuration_fingerprint() const override {
        return std::string{"small-indirect-tail-decoder-v1"};
    }

    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode(const core::contracts::DecodeRequest& request) const override {
        if (request.address.space.name() != "ram")
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Small-tail fixture expects RAM code"));
        core::DecodedInstruction decoded;
        decoded.address = request.address.offset;
        decoded.is_x86 = true;
        switch (request.address.offset) {
        case AdjacentFallthroughMemoryProvider::entry:
            decoded.length = 7U;
            decoded.mnemonic = "LEA RBP,[0x140ceb808]";
            break;
        case AdjacentFallthroughMemoryProvider::entry + 7U:
            decoded.length = 4U;
            decoded.mnemonic = "XCHG qword ptr [RSP],RBP";
            break;
        case AdjacentFallthroughMemoryProvider::entry + 11U:
            decoded.length = 5U;
            decoded.mnemonic = "LEA RSP,[RSP + 0x8]";
            break;
        case AdjacentFallthroughMemoryProvider::entry + 16U:
            decoded.length = 4U;
            decoded.mnemonic = "JMP qword ptr [RSP + -0x8]";
            break;
        default:
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Small-tail fixture decoded outside its wrapper"));
        }
        decoded.bytes.assign(decoded.length, 0x90U);
        decoded.assembly = decoded.mnemonic;
        if (decoded.mnemonic.starts_with("JMP"))
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::branch_ind, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
        return decoded;
    }

    [[nodiscard]] core::Result<core::contracts::DecodeBatchResult>
    decode_batch(const core::contracts::DecodeBatchRequest& request,
                 core::contracts::OperationContext context) const override {
        static_cast<void>(request);
        static_cast<void>(context);
        return core::contracts::DecodeBatchResult{};
    }
};

/// Supplies conditional and direct roots plus bounded out-of-body blocks for missing-halt recovery.
class ConditionalBlockRecoveryMemoryProvider final : public core::contracts::IMemoryProvider {
public:
    [[nodiscard]] core::Result<core::Bytes> read(core::Address address, std::size_t size) const override {
        const bool in_conditional_root = address.offset >= root_entry && address.offset <= root_entry + 2U;
        const bool in_conditional_target = address.offset >= branch_target && address.offset <= branch_target + 1U;
        const bool in_direct_root = address.offset >= direct_root_entry && address.offset <= direct_root_entry + 4U;
        const bool in_wide_direct_root = address.offset >= wide_direct_root_entry &&
                                         address.offset <= wide_direct_root_entry + 21U;
        const bool in_direct_target =
            address.offset >= direct_branch_target && address.offset <= direct_branch_target + 3U;
        const bool in_exact_root = address.offset >= exact_root_entry && address.offset <= exact_root_entry + 2U;
        const bool in_exact_target = address.offset == exact_branch_target;
        const bool in_cfg_root = address.offset >= cfg_root_entry && address.offset <= cfg_root_entry + 2U;
        const bool in_cfg_branch = address.offset >= cfg_branch_target && address.offset <= cfg_branch_target + 1U;
        const bool in_cfg_jump = address.offset >= cfg_branch_target + 2U && address.offset <= cfg_branch_target + 6U;
        const bool in_cfg_returns = address.offset == cfg_branch_target + 0x10U ||
                                    address.offset == cfg_branch_target + 0x20U;
        const bool in_unresolved_cfg_root = address.offset >= unresolved_cfg_root_entry &&
                                             address.offset <= unresolved_cfg_root_entry + 2U;
        const bool in_unresolved_cfg_target = address.offset >= unresolved_cfg_target &&
                                              address.offset <= unresolved_cfg_target + 1U;
        const bool in_large_cfg_root = address.offset >= large_cfg_root_entry &&
                                        address.offset <= large_cfg_root_entry + 4U;
        const bool in_large_cfg_chain = address.offset >= large_cfg_branch_target &&
                                        address.offset <= large_cfg_branch_target + large_cfg_branch_count * 6U;
        const bool in_large_cfg_return = address.offset == large_cfg_return_target;
        if (address.space.name() != "ram" ||
            !(in_conditional_root || in_conditional_target || in_direct_root || in_wide_direct_root ||
              in_direct_target || in_exact_root ||
              in_exact_target || in_cfg_root || in_cfg_branch || in_cfg_jump || in_cfg_returns ||
              in_unresolved_cfg_root || in_unresolved_cfg_target || in_large_cfg_root || in_large_cfg_chain ||
              in_large_cfg_return))
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Conditional-block fixture read escaped its image"));
        std::vector<std::uint8_t> bytes(size, 0x90U);
        for (std::size_t index = 0U; index < size; ++index) {
            const std::uint64_t current = address.offset + index;
            if (current == root_entry)
                bytes[index] = 0x74U; // JZ short
            else if (current == root_entry + 1U)
                bytes[index] = 0x7EU;
            else if (current == root_entry + 2U || current == branch_target + 1U)
                bytes[index] = 0xC3U; // RET
            else if (current == direct_root_entry)
                bytes[index] = 0xE9U; // JMP rel32
            else if (current == direct_root_entry + 1U)
                bytes[index] = 0xFBU; // rel32 low byte for the backward target at 0x2F00
            else if (current == direct_root_entry + 2U)
                bytes[index] = 0xFCU;
            else if (current == direct_root_entry + 3U || current == direct_root_entry + 4U)
                bytes[index] = 0xFFU;
            else if (current == wide_direct_root_entry + 17U)
                bytes[index] = 0xE9U; // Terminal JMP at the end of a non-short root.
            else if (current >= wide_direct_root_entry + 18U && current <= wide_direct_root_entry + 21U) {
                static constexpr std::array<std::uint8_t, 4U> displacement{0xEAU, 0x01U, 0x00U, 0x00U};
                bytes[index] = displacement[static_cast<std::size_t>(current - wide_direct_root_entry - 18U)];
            }
            else if (current == direct_branch_target)
                bytes[index] = 0x74U; // JZ short
            else if (current == direct_branch_target + 1U)
                bytes[index] = 0x01U; // target the RET after the fallthrough NOP
            else if (current == direct_branch_target + 3U)
                bytes[index] = 0xC3U; // RET
            else if (current == exact_root_entry)
                bytes[index] = 0x74U; // JZ short
            else if (current == exact_root_entry + 1U)
                bytes[index] = 0xFEU; // target 0x3500
            else if (current == exact_root_entry + 2U || current == exact_branch_target)
                bytes[index] = 0xC3U; // RET
            else if (current == cfg_root_entry)
                bytes[index] = 0x74U; // JZ short
            else if (current == cfg_root_entry + 1U)
                bytes[index] = 0xFEU; // target 0x3700
            else if (current == cfg_root_entry + 2U || current == cfg_branch_target + 0x10U ||
                     current == cfg_branch_target + 0x20U)
                bytes[index] = 0xC3U; // RET
            else if (current == cfg_branch_target)
                bytes[index] = 0x74U; // JZ to a separate return block
            else if (current == cfg_branch_target + 1U)
                bytes[index] = 0x0EU;
            else if (current == cfg_branch_target + 2U)
                bytes[index] = 0xE9U; // JMP rel32 in the conditional fallthrough block
            else if (current == cfg_branch_target + 3U)
                bytes[index] = 0x19U;
            else if (current >= cfg_branch_target + 4U && current <= cfg_branch_target + 6U)
                bytes[index] = 0U;
            else if (current == unresolved_cfg_root_entry)
                bytes[index] = 0x74U; // JZ short
            else if (current == unresolved_cfg_root_entry + 1U)
                bytes[index] = 0xFEU; // target 0x3900
            else if (current == unresolved_cfg_root_entry + 2U)
                bytes[index] = 0xC3U; // RET
            else if (current == unresolved_cfg_target)
                bytes[index] = 0xFFU; // JMP RAX: recovery must remain incomplete
            else if (current == unresolved_cfg_target + 1U)
                bytes[index] = 0xE0U;
            else if (current == large_cfg_root_entry)
                bytes[index] = 0xE9U; // JMP rel32 into a shared out-of-body CFG
            else if (current == large_cfg_root_entry + 1U)
                bytes[index] = 0xFBU;
            else if (current == large_cfg_branch_target + large_cfg_branch_count * 6U ||
                     current == large_cfg_return_target)
                bytes[index] = 0xC3U; // RET
            else if (current >= large_cfg_branch_target && current < large_cfg_branch_target +
                                                               large_cfg_branch_count * 6U &&
                     (current - large_cfg_branch_target) % 6U == 0U)
                bytes[index] = 0x0FU; // JZ near; remaining bytes are supplied by the bounded fixture read
        }
        return core::Bytes{std::move(bytes)};
    }

    [[nodiscard]] std::optional<core::MemoryRegion> region_at(core::Address address) const override {
        static_cast<void>(address);
        return std::nullopt;
    }

    [[nodiscard]] std::vector<core::MemoryRegion> regions() const override { return {}; }

    static constexpr std::uint64_t root_entry = 0x3000U;
    static constexpr std::uint64_t branch_target = 0x3100U;
    static constexpr std::uint64_t direct_root_entry = 0x3200U;
    static constexpr std::uint64_t direct_branch_target = 0x2F00U;
    static constexpr std::uint64_t wide_direct_root_entry = 0x2D00U;
    static constexpr std::uint64_t exact_root_entry = 0x3400U;
    static constexpr std::uint64_t exact_branch_target = 0x3500U;
    static constexpr std::uint64_t cfg_root_entry = 0x3600U;
    static constexpr std::uint64_t cfg_branch_target = 0x3700U;
    static constexpr std::uint64_t unresolved_cfg_root_entry = 0x3800U;
    static constexpr std::uint64_t unresolved_cfg_target = 0x3900U;
    static constexpr std::uint64_t large_cfg_root_entry = 0x3A00U;
    static constexpr std::uint64_t large_cfg_branch_target = 0x3B00U;
    static constexpr std::uint64_t large_cfg_branch_count = 70U;
    static constexpr std::uint64_t large_cfg_return_target = large_cfg_branch_target + 0x200U;
};

/// Decodes conditional/interior and short direct edges to bounded blocks, including an internal branch target.
class ConditionalBlockRecoveryPcodeDecoder final : public core::contracts::IPCodeDecoder {
public:
    [[nodiscard]] core::Result<std::string> configuration_fingerprint() const override {
        return std::string{"conditional-block-recovery-decoder-v1"};
    }

    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode(const core::contracts::DecodeRequest& request) const override {
        if (request.address.space.name() != "ram")
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Conditional-block fixture expects RAM code"));
        core::DecodedInstruction decoded;
        decoded.address = request.address.offset;
        decoded.is_x86 = true;
        if (request.address.offset == ConditionalBlockRecoveryMemoryProvider::root_entry) {
            decoded.length = 2U;
            decoded.bytes = {0x74U, 0x7EU};
            decoded.mnemonic = "JZ 0x3100";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::conditional_branch;
            decoded.flow.target = core::StorageLocation{
                "ram", ConditionalBlockRecoveryMemoryProvider::branch_target, 8U};
            const core::StorageLocation condition{"unique", 0x9000U, 1U};
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::int_equal, condition,
                {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 0U, 4U}}});
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::cbranch, std::nullopt,
                {core::StorageLocation{"ram", ConditionalBlockRecoveryMemoryProvider::branch_target, 8U},
                 condition}});
            return decoded;
        }
        if (request.address.offset == ConditionalBlockRecoveryMemoryProvider::cfg_root_entry) {
            decoded.length = 2U;
            decoded.bytes = {0x74U, 0xFEU};
            decoded.mnemonic = "JZ 0x3700";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::conditional_branch;
            decoded.flow.target = core::StorageLocation{
                "ram", ConditionalBlockRecoveryMemoryProvider::cfg_branch_target, 8U};
            const core::StorageLocation condition{"unique", 0x9003U, 1U};
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::int_equal, condition,
                {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 0U, 4U}}});
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::cbranch, std::nullopt,
                {core::StorageLocation{"ram", ConditionalBlockRecoveryMemoryProvider::cfg_branch_target, 8U},
                 condition}});
            return decoded;
        }
        if (request.address.offset == ConditionalBlockRecoveryMemoryProvider::unresolved_cfg_root_entry) {
            decoded.length = 2U;
            decoded.bytes = {0x74U, 0xFEU};
            decoded.mnemonic = "JZ 0x3900";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::conditional_branch;
            decoded.flow.target = core::StorageLocation{
                "ram", ConditionalBlockRecoveryMemoryProvider::unresolved_cfg_target, 8U};
            const core::StorageLocation condition{"unique", 0x9005U, 1U};
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::int_equal, condition,
                {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 0U, 4U}}});
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::cbranch, std::nullopt,
                {core::StorageLocation{"ram", ConditionalBlockRecoveryMemoryProvider::unresolved_cfg_target, 8U},
                 condition}});
            return decoded;
        }
        if (request.address.offset == ConditionalBlockRecoveryMemoryProvider::large_cfg_root_entry) {
            decoded.length = 5U;
            decoded.bytes = {0xE9U, 0xFBU, 0x00U, 0x00U, 0x00U};
            decoded.mnemonic = "JMP large shared body";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::branch;
            decoded.flow.target = core::StorageLocation{
                "ram", ConditionalBlockRecoveryMemoryProvider::large_cfg_branch_target, 8U};
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::branch, std::nullopt,
                {core::StorageLocation{"ram", ConditionalBlockRecoveryMemoryProvider::large_cfg_branch_target, 8U}}});
            return decoded;
        }
        const auto large_cfg_branch_end = ConditionalBlockRecoveryMemoryProvider::large_cfg_branch_target +
                                          ConditionalBlockRecoveryMemoryProvider::large_cfg_branch_count * 6U;
        if (request.address.offset >= ConditionalBlockRecoveryMemoryProvider::large_cfg_branch_target &&
            request.address.offset < large_cfg_branch_end &&
            (request.address.offset - ConditionalBlockRecoveryMemoryProvider::large_cfg_branch_target) % 6U == 0U) {
            decoded.length = 6U;
            const auto displacement = static_cast<std::uint32_t>(
                ConditionalBlockRecoveryMemoryProvider::large_cfg_return_target -
                (request.address.offset + decoded.length));
            decoded.bytes = {0x0FU, 0x84U, static_cast<std::uint8_t>(displacement & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 8U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 16U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 24U) & 0xFFU)};
            decoded.mnemonic = "JZ large shared exit";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::conditional_branch;
            decoded.flow.target = core::StorageLocation{
                "ram", ConditionalBlockRecoveryMemoryProvider::large_cfg_return_target, 8U};
            const core::StorageLocation condition{
                "unique", 0xA000U + request.address.offset -
                              ConditionalBlockRecoveryMemoryProvider::large_cfg_branch_target,
                1U};
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::int_equal, condition,
                {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 0U, 4U}}});
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::cbranch, std::nullopt,
                {core::StorageLocation{"ram", ConditionalBlockRecoveryMemoryProvider::large_cfg_return_target, 8U},
                 condition}});
            return decoded;
        }
        if (request.address.offset == large_cfg_branch_end ||
            request.address.offset == ConditionalBlockRecoveryMemoryProvider::large_cfg_return_target) {
            decoded.length = 1U;
            decoded.bytes = {0xC3U};
            decoded.mnemonic = "RET";
            decoded.assembly = "RET";
            decoded.flow.kind = core::FlowKind::return_op;
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
            return decoded;
        }
        if (request.address.offset == ConditionalBlockRecoveryMemoryProvider::direct_root_entry) {
            decoded.length = 5U;
            decoded.bytes = {0xE9U, 0xFBU, 0xFCU, 0xFFU, 0xFFU};
            decoded.mnemonic = "JMP 0x2F00";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::branch;
            decoded.flow.target = core::StorageLocation{
                "ram", ConditionalBlockRecoveryMemoryProvider::direct_branch_target, 8U};
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::branch, std::nullopt,
                {core::StorageLocation{"ram", ConditionalBlockRecoveryMemoryProvider::direct_branch_target, 8U}}});
            return decoded;
        }
        if (request.address.offset >= ConditionalBlockRecoveryMemoryProvider::wide_direct_root_entry &&
            request.address.offset < ConditionalBlockRecoveryMemoryProvider::wide_direct_root_entry + 17U) {
            decoded.length = 1U;
            decoded.bytes = {0x90U};
            decoded.mnemonic = "NOP";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.has_fallthrough = true;
            return decoded;
        }
        if (request.address.offset == ConditionalBlockRecoveryMemoryProvider::wide_direct_root_entry + 17U) {
            decoded.length = 5U;
            decoded.bytes = {0xE9U, 0xEAU, 0x01U, 0x00U, 0x00U};
            decoded.mnemonic = "JMP 0x2F00";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::branch;
            decoded.flow.target = core::StorageLocation{
                "ram", ConditionalBlockRecoveryMemoryProvider::direct_branch_target, 8U};
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::branch, std::nullopt,
                {core::StorageLocation{"ram", ConditionalBlockRecoveryMemoryProvider::direct_branch_target, 8U}}});
            return decoded;
        }
        if (request.address.offset == ConditionalBlockRecoveryMemoryProvider::exact_root_entry) {
            decoded.length = 2U;
            decoded.bytes = {0x74U, 0xFEU};
            decoded.mnemonic = "JZ 0x3500";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::conditional_branch;
            decoded.flow.target = core::StorageLocation{
                "ram", ConditionalBlockRecoveryMemoryProvider::exact_branch_target, 8U};
            const core::StorageLocation condition{"unique", 0x9002U, 1U};
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::int_equal, condition,
                {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 0U, 4U}}});
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::cbranch, std::nullopt,
                {core::StorageLocation{"ram", ConditionalBlockRecoveryMemoryProvider::exact_branch_target, 8U},
                 condition}});
            return decoded;
        }
        if (request.address.offset == ConditionalBlockRecoveryMemoryProvider::root_entry + 2U ||
            request.address.offset == ConditionalBlockRecoveryMemoryProvider::branch_target + 1U ||
            request.address.offset == ConditionalBlockRecoveryMemoryProvider::exact_root_entry + 2U ||
            request.address.offset == ConditionalBlockRecoveryMemoryProvider::exact_branch_target ||
            request.address.offset == ConditionalBlockRecoveryMemoryProvider::cfg_root_entry + 2U ||
            request.address.offset == ConditionalBlockRecoveryMemoryProvider::unresolved_cfg_root_entry + 2U ||
            request.address.offset == ConditionalBlockRecoveryMemoryProvider::cfg_branch_target + 0x10U ||
            request.address.offset == ConditionalBlockRecoveryMemoryProvider::cfg_branch_target + 0x20U) {
            decoded.length = 1U;
            decoded.bytes = {0xC3U};
            decoded.mnemonic = "RET";
            decoded.assembly = "RET";
            decoded.flow.kind = core::FlowKind::return_op;
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
            return decoded;
        }
        if (request.address.offset == ConditionalBlockRecoveryMemoryProvider::unresolved_cfg_target) {
            decoded.length = 2U;
            decoded.bytes = {0xFFU, 0xE0U};
            decoded.mnemonic = "JMP RAX";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::indirect_branch;
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::branch_ind, std::nullopt, {core::StorageLocation{"register", 0U, 8U}}});
            return decoded;
        }
        if (request.address.offset == ConditionalBlockRecoveryMemoryProvider::cfg_branch_target) {
            decoded.length = 2U;
            decoded.bytes = {0x74U, 0x0EU};
            decoded.mnemonic = "JZ 0x3710";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::conditional_branch;
            decoded.flow.target = core::StorageLocation{
                "ram", ConditionalBlockRecoveryMemoryProvider::cfg_branch_target + 0x10U, 8U};
            const core::StorageLocation condition{"unique", 0x9004U, 1U};
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::int_equal, condition,
                {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 0U, 4U}}});
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::cbranch, std::nullopt,
                {core::StorageLocation{"ram", ConditionalBlockRecoveryMemoryProvider::cfg_branch_target +
                                                  0x10U,
                                       8U},
                 condition}});
            return decoded;
        }
        if (request.address.offset == ConditionalBlockRecoveryMemoryProvider::cfg_branch_target + 2U) {
            decoded.length = 5U;
            decoded.bytes = {0xE9U, 0x19U, 0x00U, 0x00U, 0x00U};
            decoded.mnemonic = "JMP 0x3720";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::branch;
            decoded.flow.target = core::StorageLocation{
                "ram", ConditionalBlockRecoveryMemoryProvider::cfg_branch_target + 0x20U, 8U};
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::branch, std::nullopt,
                {core::StorageLocation{"ram", ConditionalBlockRecoveryMemoryProvider::cfg_branch_target +
                                                  0x20U,
                                       8U}}});
            return decoded;
        }
        if (request.address.offset == ConditionalBlockRecoveryMemoryProvider::branch_target) {
            decoded.length = 1U;
            decoded.bytes = {0x90U};
            decoded.mnemonic = "NOP";
            decoded.assembly = "NOP";
            return decoded;
        }
        if (request.address.offset == ConditionalBlockRecoveryMemoryProvider::direct_branch_target) {
            decoded.length = 2U;
            decoded.bytes = {0x74U, 0x01U};
            decoded.mnemonic = "JZ 0x3303";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::conditional_branch;
            decoded.flow.target = core::StorageLocation{
                "ram", ConditionalBlockRecoveryMemoryProvider::direct_branch_target + 3U, 8U};
            const core::StorageLocation condition{"unique", 0x9001U, 1U};
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::int_equal, condition,
                {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 0U, 4U}}});
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::cbranch, std::nullopt,
                {core::StorageLocation{"ram", ConditionalBlockRecoveryMemoryProvider::direct_branch_target + 3U,
                                       8U},
                 condition}});
            return decoded;
        }
        if (request.address.offset == ConditionalBlockRecoveryMemoryProvider::direct_branch_target + 2U) {
            decoded.length = 1U;
            decoded.bytes = {0x90U};
            decoded.mnemonic = "NOP";
            decoded.assembly = "NOP";
            return decoded;
        }
        if (request.address.offset == ConditionalBlockRecoveryMemoryProvider::direct_branch_target + 3U) {
            decoded.length = 1U;
            decoded.bytes = {0xC3U};
            decoded.mnemonic = "RET";
            decoded.assembly = "RET";
            decoded.flow.kind = core::FlowKind::return_op;
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
            return decoded;
        }
        return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                 "Conditional-block fixture decoded outside its three blocks"));
    }

    [[nodiscard]] core::Result<core::contracts::DecodeBatchResult>
    decode_batch(const core::contracts::DecodeBatchRequest& request,
                 core::contracts::OperationContext context) const override {
        static_cast<void>(request);
        static_cast<void>(context);
        return core::contracts::DecodeBatchResult{};
    }
};

/// Verifies the service passes discontiguous ownership ranges to the native root before sequential decode begins.
TEST(DecompilerServiceProvider, RootDecodeSkipsLargeGapsBetweenBodyRanges) {
    auto memory = std::make_shared<DisjointBodyMemoryProvider>();
    auto decoder = std::make_shared<DisjointBodyPcodeDecoder>();
    core::contracts::DecompileRequest request;
    request.function.key.entity = core::EntityId{"disjoint-body-root"};
    request.function.key.entry = core::Address{core::AddressSpaceId{"ram"}, 0x1000U};
    request.function.name = "disjoint_body_root";
    request.function.body.add(core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x1000U},
                                                 core::Address{core::AddressSpaceId{"ram"}, 0x1000U}});
    request.function.body.add(core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x1002U},
                                                 core::Address{core::AddressSpaceId{"ram"}, 0x1002U}});
    request.providers.memory = memory;
    request.providers.pcode = decoder;

    DecompilerService service({}, nullptr, memory);
    const auto result = service.decompile_now(request);

    ASSERT_TRUE(result.has_value())
        << (result.has_value() || result.error().message.empty() ? "decompilation failed" : result.error().message);
    EXPECT_FALSE(decoder->requested_addresses.empty());
    EXPECT_EQ(std::ranges::find(decoder->requested_addresses, 0x1001U), decoder->requested_addresses.end());
    EXPECT_NE(std::ranges::find(decoder->requested_addresses, 0x1000U), decoder->requested_addresses.end());
    EXPECT_NE(std::ranges::find(decoder->requested_addresses, 0x1002U), decoder->requested_addresses.end());
}

/// Detects either native warning form when a small body may have truncated sequential flow.
TEST(DecompilerServiceProvider, ShortFallthroughRecoveryRecognizesOutOfBoundsWithoutHalt) {
    for (const auto source : {std::string_view{"/* WARNING: Function flows out of bounds */"},
                              std::string_view{"/* WARNING: Function flow out of bounds: r0x10 flows to r0x11 */"}}) {
        const auto status = detail::inspect_short_fallthrough_output(source);
        EXPECT_TRUE(status.needs_recovery);
        EXPECT_FALSE(status.has_missing_halt);
        EXPECT_TRUE(status.has_out_of_bounds_warning);
    }

    const auto missing_halt = detail::inspect_short_fallthrough_output("halt_missing();");
    EXPECT_TRUE(missing_halt.needs_recovery);
    EXPECT_TRUE(missing_halt.has_missing_halt);
    EXPECT_FALSE(missing_halt.has_out_of_bounds_warning);

    const auto complete = detail::inspect_short_fallthrough_output("return;");
    EXPECT_FALSE(complete.needs_recovery);
    EXPECT_FALSE(complete.has_missing_halt);
    EXPECT_FALSE(complete.has_out_of_bounds_warning);
}

/// Keeps a complete exact adjacent CFG body when short-root recovery reaches a branch before a return.
TEST(DecompilerServiceProvider, AdjacentFallthroughRecoveryIncludesExactReturningBodyAcrossBranches) {
    const core::AddressSpaceId ram{"ram"};
    constexpr std::uint64_t root_entry = 0x2000U;
    constexpr std::uint64_t adjacent_entry = root_entry + 1U;
    core::FunctionSnapshot root;
    root.key.entry = core::Address{ram, root_entry};
    root.body.add(core::AddressRange{root.key.entry, root.key.entry});

    core::FunctionSnapshot adjacent;
    adjacent.key.entry = core::Address{ram, adjacent_entry};
    adjacent.body.add(core::AddressRange{adjacent.key.entry, core::Address{ram, adjacent_entry + 10U}});
    adjacent.instruction_starts = {adjacent_entry, adjacent_entry + 2U, adjacent_entry + 4U,
                                  adjacent_entry + 9U, adjacent_entry + 10U};

    const auto make_instruction = [&](std::uint64_t address, std::uint32_t length, std::string mnemonic) {
        core::Instruction instruction;
        instruction.key.address = core::Address{ram, address};
        instruction.length = length;
        instruction.mnemonic = std::move(mnemonic);
        return instruction;
    };
    std::vector<core::Instruction> instructions;
    instructions.push_back(make_instruction(adjacent_entry, 2U, "TEST ECX,ECX"));
    auto conditional = make_instruction(adjacent_entry + 2U, 2U, "JZ 0x200b");
    conditional.flow.kind = core::FlowKind::conditional_branch;
    conditional.flow.target = core::Address{ram, adjacent_entry + 10U};
    instructions.push_back(std::move(conditional));
    instructions.push_back(make_instruction(adjacent_entry + 4U, 5U, "MOV EAX,1"));
    auto fallthrough_return = make_instruction(adjacent_entry + 9U, 1U, "RET");
    fallthrough_return.flow.kind = core::FlowKind::return_op;
    instructions.push_back(std::move(fallthrough_return));
    auto branch_return = make_instruction(adjacent_entry + 10U, 1U, "RET");
    branch_return.flow.kind = core::FlowKind::return_op;
    instructions.push_back(std::move(branch_return));

    const auto scope = inspect_adjacent_fallthrough_recovery_scope(
        root, adjacent, instructions, adjacent_entry);
    ASSERT_TRUE(scope.has_value());
    EXPECT_EQ(scope->end_exclusive, adjacent_entry + 11U);
    EXPECT_EQ(scope->instruction_starts, adjacent.instruction_starts);

    const auto memory_scope = decode_adjacent_fallthrough_recovery_scope(
        root, adjacent, adjacent_entry, [&](std::uint64_t address) -> std::optional<core::Instruction> {
            const auto found = std::ranges::find(instructions, address, [](const auto& instruction) {
                return instruction.key.address.offset;
            });
            return found == instructions.end() ? std::nullopt : std::optional<core::Instruction>{*found};
        });
    ASSERT_TRUE(memory_scope.has_value());
    EXPECT_EQ(memory_scope->end_exclusive, adjacent_entry + 11U);
    EXPECT_EQ(memory_scope->instruction_starts, adjacent.instruction_starts);

    bool memory_fallback_used{};
    const auto pressure_recovery = recover_adjacent_fallthrough_scope(
        root, adjacent, adjacent_entry,
        [](const core::FunctionSnapshot&) -> core::Result<std::shared_ptr<const std::vector<core::Instruction>>> {
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Synthetic listing-cache pressure"));
        },
        [&](std::uint64_t address) -> std::optional<core::Instruction> {
            const auto found = std::ranges::find(instructions, address, [](const auto& instruction) {
                return instruction.key.address.offset;
            });
            return found == instructions.end() ? std::nullopt : std::optional<core::Instruction>{*found};
        },
        memory_fallback_used);
    ASSERT_TRUE(pressure_recovery.has_value());
    EXPECT_TRUE(memory_fallback_used);
    EXPECT_EQ(pressure_recovery->instruction_starts, adjacent.instruction_starts);

    memory_fallback_used = false;
    EXPECT_FALSE(recover_adjacent_fallthrough_scope(
        root, adjacent, adjacent_entry,
        [](const core::FunctionSnapshot&) -> core::Result<std::shared_ptr<const std::vector<core::Instruction>>> {
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Synthetic non-cache listing failure"));
        },
        [&](std::uint64_t address) -> std::optional<core::Instruction> {
            const auto found = std::ranges::find(instructions, address, [](const auto& instruction) {
                return instruction.key.address.offset;
            });
            return found == instructions.end() ? std::nullopt : std::optional<core::Instruction>{*found};
        },
        memory_fallback_used));
    EXPECT_FALSE(memory_fallback_used);

    auto non_returning_adjacent = adjacent;
    non_returning_adjacent.no_return = true;
    EXPECT_FALSE(inspect_adjacent_fallthrough_recovery_scope(
        root, non_returning_adjacent, instructions, adjacent_entry));
    EXPECT_FALSE(decode_adjacent_fallthrough_recovery_scope(
        root, non_returning_adjacent, adjacent_entry, [&](std::uint64_t address) {
            const auto found = std::ranges::find(instructions, address, [](const auto& instruction) {
                return instruction.key.address.offset;
            });
            return found == instructions.end() ? std::optional<core::Instruction>{}
                                               : std::optional<core::Instruction>{*found};
        }));

    auto incomplete_instructions = instructions;
    incomplete_instructions.pop_back();
    EXPECT_FALSE(inspect_adjacent_fallthrough_recovery_scope(
        root, adjacent, incomplete_instructions, adjacent_entry));
}

/// Recovers Ghidra-style fallthrough when a short root enters the next persisted function at its exact start.
TEST(DecompilerServiceProvider, ShortFallthroughIntoAdjacentFunctionDoesNotEmitMissingHalt) {
    struct TemporaryDirectory final {
        std::filesystem::path path;
        ~TemporaryDirectory() {
            std::error_code error;
            std::filesystem::remove_all(path, error);
        }
    };
    for (const std::size_t root_length : {1U, 2U}) {
        TemporaryDirectory temporary_directory{
            std::filesystem::temp_directory_path() /
            ("recode-decompiler-adjacent-fallthrough-" +
             std::to_string(root_length) + "-" +
             std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))};
        std::filesystem::create_directories(temporary_directory.path);
        const std::string id_suffix = std::to_string(root_length);
        const core::ProjectId project_id{"decompiler-adjacent-fallthrough-" + id_suffix};
        auto event_log = event_store::AppendOnlyLog::open(temporary_directory.path / "events.log");
        ASSERT_TRUE(event_log);
        storage::SqliteConnectionOptions connection_options;
        connection_options.memory_database = true;
        auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
            "decompiler-adjacent-fallthrough-" + id_suffix, connection_options, nullptr, *event_log);
        ASSERT_TRUE(projection_store->open(project_id));
        auto query = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(project_id, projection_store);
        auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
        auto coordinator = recode::runtime::projections::ProjectionCoordinator{
            *event_log, query, projection_store, bus};

        const core::AddressSpaceId ram{"ram"};
        constexpr std::uint64_t entry = AdjacentFallthroughMemoryProvider::entry;
        const std::uint64_t adjacent_entry = entry + root_length;
        const core::CorrelationId correlation{"adjacent-fallthrough-publication-" + id_suffix};
        core::FunctionSnapshot root;
        root.key = core::FunctionKey{core::EntityId{"adjacent-fallthrough-root-" + id_suffix},
                                     core::Address{ram, entry}};
        root.name = "adjacent_fallthrough_root";
        root.source = "fixture";
        root.analysis_status = "ready";
        root.body.add(core::AddressRange{root.key.entry, core::Address{ram, adjacent_entry - 1U}});
        root.instruction_starts = {entry};

        core::FunctionSnapshot adjacent;
        adjacent.key = core::FunctionKey{core::EntityId{"adjacent-fallthrough-next-" + id_suffix},
                                         core::Address{ram, adjacent_entry}};
        adjacent.name = "adjacent_fallthrough_next";
        adjacent.source = "fixture";
        adjacent.analysis_status = "ready";
        adjacent.body.add(core::AddressRange{adjacent.key.entry, adjacent.key.entry});
        adjacent.instruction_starts = {adjacent_entry};

        core::Instruction root_instruction;
        root_instruction.key = core::InstructionKey{core::EntityId{"adjacent-fallthrough-nop-" + id_suffix},
                                                     root.key.entry};
        root_instruction.length = static_cast<std::uint32_t>(root_length);
        root_instruction.bytes = root_length == 1U ? core::Bytes{std::vector<std::uint8_t>{0x90U}}
                                                   : core::Bytes{std::vector<std::uint8_t>{0x66U, 0x90U}};
        root_instruction.mnemonic = "NOP";
        root_instruction.assembly = "NOP";
        root_instruction.architecture = "x86";

        core::Instruction adjacent_instruction;
        adjacent_instruction.key = core::InstructionKey{
            core::EntityId{"adjacent-fallthrough-ret-" + id_suffix}, adjacent.key.entry};
        adjacent_instruction.length = 1U;
        adjacent_instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0xC3U}};
        adjacent_instruction.mnemonic = "RET";
        adjacent_instruction.assembly = "RET";
        adjacent_instruction.architecture = "x86";
        adjacent_instruction.flow.kind = core::FlowKind::return_op;
        adjacent_instruction.flow.has_fallthrough = false;
        adjacent_instruction.flow.terminal = true;

        std::vector<core::events::EventDraft> drafts;
        drafts.push_back(core::events::function_state_changed(project_id, root, correlation));
        drafts.push_back(core::events::function_state_changed(project_id, adjacent, correlation));
        drafts.push_back(core::events::listing_state_changed(project_id, root_instruction, correlation));
        drafts.push_back(core::events::listing_state_changed(project_id, adjacent_instruction, correlation));
        const auto committed = coordinator.commit(project_id, drafts);
        ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);
        const auto persisted_adjacent = query->function_at(core::Address{ram, adjacent_entry});
        ASSERT_TRUE(persisted_adjacent);
        ASSERT_EQ(persisted_adjacent->key.entry.offset, adjacent_entry);
        ASSERT_EQ(persisted_adjacent->body.ranges().size(), 1U);

        auto memory = std::make_shared<AdjacentFallthroughMemoryProvider>(root_length);
        core::contracts::DecompileRequest request;
        request.function = root;
        request.providers.memory = memory;
        request.providers.pcode = std::make_shared<AdjacentFallthroughPcodeDecoder>(root_length);
        request.providers.project = query;

        DecompilerService service({}, query, memory);

        const auto result = service.decompile_now(request);

        ASSERT_TRUE(result.has_value())
            << (result.has_value() || result.error().message.empty() ? "decompilation failed" : result.error().message);
        ASSERT_EQ(result->raw_instructions.size(), 1U);
        EXPECT_EQ(result->raw_instructions.front().flow.kind, core::FlowKind::none);
        EXPECT_TRUE(result->raw_instructions.front().flow.has_fallthrough);
        EXPECT_EQ(result->status, core::DecompilationStatus::complete);
        EXPECT_EQ(result->c_source.find("halt_missing()"), std::string::npos) << result->c_source;
        EXPECT_EQ(result->c_source.find("Function flows out of bounds"), std::string::npos) << result->c_source;
        EXPECT_NE(result->c_source.find("return;"), std::string::npos) << result->c_source;
    }
}

/// Allows only exact one-byte migrated overlaps to borrow one small contiguous adjacent function body.
TEST(DecompilerServiceProvider, BoundsMigratedOverlappingEntryBodyExpansion) {
    const core::AddressSpaceId ram{"ram"};
    constexpr std::uint64_t entry = 0x4000U;
    core::FunctionSnapshot root;
    root.key.entry = core::Address{ram, entry};
    root.analysis_status = "migrated";
    root.body.add(core::AddressRange{root.key.entry, root.key.entry});

    core::FunctionSnapshot adjacent;
    adjacent.key.entry = core::Address{ram, entry + 1U};
    adjacent.body.add(core::AddressRange{adjacent.key.entry, core::Address{ram, entry + 0x100U}});
    EXPECT_EQ(migrated_overlapping_entry_body_end(root, adjacent, 5U, entry + 0x200U),
              std::optional<std::uint64_t>{entry + 0x101U});

    EXPECT_FALSE(migrated_overlapping_entry_body_end(root, adjacent, 1U, entry + 0x200U));
    EXPECT_FALSE(migrated_overlapping_entry_body_end(root, adjacent, 16U, entry + 0x200U));
    EXPECT_FALSE(migrated_overlapping_entry_body_end(root, adjacent, 5U, entry + 0x80U));

    auto non_migrated_root = root;
    non_migrated_root.analysis_status = "ready";
    EXPECT_FALSE(migrated_overlapping_entry_body_end(non_migrated_root, adjacent, 5U, entry + 0x200U));

    auto non_adjacent = adjacent;
    non_adjacent.key.entry.offset += 1U;
    non_adjacent.body = {};
    non_adjacent.body.add(core::AddressRange{non_adjacent.key.entry,
                                             core::Address{ram, entry + 0x100U}});
    EXPECT_FALSE(migrated_overlapping_entry_body_end(root, non_adjacent, 5U, entry + 0x200U));

    auto oversized = adjacent;
    oversized.body = {};
    oversized.body.add(core::AddressRange{oversized.key.entry,
                                          core::Address{ram, entry + 4096U}});
    EXPECT_FALSE(migrated_overlapping_entry_body_end(root, oversized, 5U, entry + 8192U));

    auto discontiguous = adjacent;
    discontiguous.body = {};
    discontiguous.body.add(core::AddressRange{discontiguous.key.entry,
                                              core::Address{ram, entry + 0x20U}});
    discontiguous.body.add(core::AddressRange{core::Address{ram, entry + 0x30U},
                                              core::Address{ram, entry + 0x40U}});
    EXPECT_FALSE(migrated_overlapping_entry_body_end(root, discontiguous, 5U, entry + 0x200U));
}

/// Recovers conditional/interior, conditional/exact-function, and short-direct out-of-body branches.
TEST(DecompilerServiceProvider, ConditionalAndDirectOutOfBodyBranchesDoNotEmitMissingHalt) {
    struct TemporaryDirectory final {
        std::filesystem::path path;
        ~TemporaryDirectory() {
            std::error_code error;
            std::filesystem::remove_all(path, error);
        }
    };
    TemporaryDirectory temporary_directory{
        std::filesystem::temp_directory_path() /
        ("recode-decompiler-conditional-block-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))};
    std::filesystem::create_directories(temporary_directory.path);
    const core::ProjectId project_id{"decompiler-conditional-block"};
    auto object_store = storage_objects::ObjectStore::open(temporary_directory.path / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    auto event_log = event_store::AppendOnlyLog::open(temporary_directory.path / "events.log");
    ASSERT_TRUE(event_log);
    storage::SqliteConnectionOptions connection_options;
    connection_options.memory_database = true;
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        "decompiler-conditional-block", connection_options, *object_store, *event_log);
    ASSERT_TRUE(projection_store->open(project_id));
    auto query = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(
        project_id, projection_store, *object_store);
    auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
    auto coordinator = recode::runtime::projections::ProjectionCoordinator{
        *event_log, query, projection_store, bus};

    const core::AddressSpaceId ram{"ram"};
    constexpr std::uint64_t entry = ConditionalBlockRecoveryMemoryProvider::root_entry;
    constexpr std::uint64_t branch_target = ConditionalBlockRecoveryMemoryProvider::branch_target;
    constexpr std::uint64_t direct_entry = ConditionalBlockRecoveryMemoryProvider::direct_root_entry;
    constexpr std::uint64_t direct_branch_target = ConditionalBlockRecoveryMemoryProvider::direct_branch_target;
    constexpr std::uint64_t exact_entry = ConditionalBlockRecoveryMemoryProvider::exact_root_entry;
    constexpr std::uint64_t exact_branch_target = ConditionalBlockRecoveryMemoryProvider::exact_branch_target;
    constexpr std::uint64_t cfg_entry = ConditionalBlockRecoveryMemoryProvider::cfg_root_entry;
    constexpr std::uint64_t cfg_branch_target = ConditionalBlockRecoveryMemoryProvider::cfg_branch_target;
    constexpr std::uint64_t unresolved_cfg_entry =
        ConditionalBlockRecoveryMemoryProvider::unresolved_cfg_root_entry;
    constexpr std::uint64_t unresolved_cfg_target = ConditionalBlockRecoveryMemoryProvider::unresolved_cfg_target;
    constexpr std::uint64_t large_cfg_entry = ConditionalBlockRecoveryMemoryProvider::large_cfg_root_entry;
    constexpr std::uint64_t large_cfg_target = ConditionalBlockRecoveryMemoryProvider::large_cfg_branch_target;
    constexpr std::uint64_t large_cfg_return = ConditionalBlockRecoveryMemoryProvider::large_cfg_return_target;
    const core::CorrelationId correlation{"conditional-block-publication"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"conditional-block-root"}, core::Address{ram, entry}};
    root.name = "conditional_block_root";
    root.source = "fixture";
    root.analysis_status = "ready";
    root.body.add(core::AddressRange{root.key.entry, core::Address{ram, entry + 2U}});
    root.instruction_starts = {entry, entry + 2U};

    core::FunctionSnapshot direct_root;
    direct_root.key = core::FunctionKey{core::EntityId{"direct-branch-root"}, core::Address{ram, direct_entry}};
    direct_root.name = "direct_branch_root";
    direct_root.source = "fixture";
    direct_root.analysis_status = "ready";
    direct_root.body.add(core::AddressRange{direct_root.key.entry, core::Address{ram, direct_entry + 4U}});
    direct_root.instruction_starts = {direct_entry};

    core::FunctionSnapshot wide_direct_root;
    wide_direct_root.key = core::FunctionKey{
        core::EntityId{"wide-terminal-direct-branch-root"},
        core::Address{ram, ConditionalBlockRecoveryMemoryProvider::wide_direct_root_entry}};
    wide_direct_root.name = "wide_terminal_direct_branch_root";
    wide_direct_root.source = "fixture";
    wide_direct_root.analysis_status = "ready";
    wide_direct_root.body.add(core::AddressRange{
        wide_direct_root.key.entry,
        core::Address{ram, ConditionalBlockRecoveryMemoryProvider::wide_direct_root_entry + 21U}});
    for (std::uint64_t offset = 0U; offset <= 17U; ++offset)
        wide_direct_root.instruction_starts.push_back(
            ConditionalBlockRecoveryMemoryProvider::wide_direct_root_entry + offset);

    core::FunctionSnapshot exact_root;
    exact_root.key = core::FunctionKey{core::EntityId{"exact-branch-root"}, core::Address{ram, exact_entry}};
    exact_root.name = "exact_branch_root";
    exact_root.source = "fixture";
    exact_root.analysis_status = "ready";
    exact_root.body.add(core::AddressRange{exact_root.key.entry, core::Address{ram, exact_entry + 2U}});
    exact_root.instruction_starts = {exact_entry, exact_entry + 2U};

    core::FunctionSnapshot cfg_root;
    cfg_root.key = core::FunctionKey{core::EntityId{"multi-block-cfg-root"}, core::Address{ram, cfg_entry}};
    cfg_root.name = "multi_block_cfg_root";
    cfg_root.source = "fixture";
    cfg_root.analysis_status = "ready";
    cfg_root.body.add(core::AddressRange{cfg_root.key.entry, core::Address{ram, cfg_entry + 2U}});
    cfg_root.instruction_starts = {cfg_entry, cfg_entry + 2U};

    core::FunctionSnapshot unresolved_cfg_root;
    unresolved_cfg_root.key =
        core::FunctionKey{core::EntityId{"unresolved-cfg-root"}, core::Address{ram, unresolved_cfg_entry}};
    unresolved_cfg_root.name = "unresolved_cfg_root";
    unresolved_cfg_root.source = "fixture";
    unresolved_cfg_root.analysis_status = "ready";
    unresolved_cfg_root.body.add(
        core::AddressRange{unresolved_cfg_root.key.entry, core::Address{ram, unresolved_cfg_entry + 2U}});
    unresolved_cfg_root.instruction_starts = {unresolved_cfg_entry, unresolved_cfg_entry + 2U};

    core::FunctionSnapshot large_cfg_root;
    large_cfg_root.key = core::FunctionKey{core::EntityId{"large-shared-cfg-root"}, core::Address{ram, large_cfg_entry}};
    large_cfg_root.name = "large_shared_cfg_root";
    large_cfg_root.source = "fixture";
    large_cfg_root.analysis_status = "ready";
    large_cfg_root.body.add(
        core::AddressRange{large_cfg_root.key.entry, core::Address{ram, large_cfg_entry + 4U}});
    large_cfg_root.instruction_starts = {large_cfg_entry};

    core::FunctionSnapshot large_cfg_owner;
    large_cfg_owner.key = core::FunctionKey{core::EntityId{"large-shared-cfg-owner"},
                                            core::Address{ram, large_cfg_target - 16U}};
    large_cfg_owner.name = "large_shared_cfg_owner";
    large_cfg_owner.source = "fixture";
    large_cfg_owner.analysis_status = "ready";
    large_cfg_owner.body.add(
        core::AddressRange{large_cfg_owner.key.entry, core::Address{ram, large_cfg_return}});

    core::FunctionSnapshot exact_target;
    exact_target.key = core::FunctionKey{core::EntityId{"exact-branch-target"},
                                         core::Address{ram, exact_branch_target}};
    exact_target.name = "exact_branch_target";
    exact_target.source = "fixture";
    exact_target.analysis_status = "ready";
    exact_target.body.add(core::AddressRange{exact_target.key.entry, exact_target.key.entry});
    exact_target.instruction_starts = {exact_branch_target};

    core::FunctionSnapshot containing_function;
    containing_function.key = core::FunctionKey{core::EntityId{"conditional-block-owner"},
                                                 core::Address{ram, branch_target - 16U}};
    containing_function.name = "conditional_block_owner";
    containing_function.source = "fixture";
    containing_function.analysis_status = "ready";
    containing_function.body.add(core::AddressRange{containing_function.key.entry,
                                                     core::Address{ram, branch_target + 1U}});

    core::Instruction conditional_jump;
    conditional_jump.key = core::InstructionKey{core::EntityId{"conditional-block-jump"}, root.key.entry};
    conditional_jump.length = 2U;
    conditional_jump.bytes = core::Bytes{std::vector<std::uint8_t>{0x74U, 0x7EU}};
    conditional_jump.mnemonic = "JZ 0x3100";
    conditional_jump.assembly = conditional_jump.mnemonic;
    conditional_jump.architecture = "x86";
    conditional_jump.flow.kind = core::FlowKind::conditional_branch;
    conditional_jump.flow.target = core::Address{ram, branch_target};

    core::Instruction fallthrough_return;
    fallthrough_return.key = core::InstructionKey{core::EntityId{"conditional-block-root-ret"},
                                                   core::Address{ram, entry + 2U}};
    fallthrough_return.length = 1U;
    fallthrough_return.bytes = core::Bytes{std::vector<std::uint8_t>{0xC3U}};
    fallthrough_return.mnemonic = "RET";
    fallthrough_return.assembly = "RET";
    fallthrough_return.architecture = "x86";
    fallthrough_return.flow.kind = core::FlowKind::return_op;
    fallthrough_return.flow.has_fallthrough = false;
    fallthrough_return.flow.terminal = true;

    core::Instruction direct_jump;
    direct_jump.key = core::InstructionKey{core::EntityId{"direct-branch-jump"}, direct_root.key.entry};
    direct_jump.length = 5U;
    direct_jump.bytes = core::Bytes{std::vector<std::uint8_t>{0xE9U, 0xFBU, 0xFCU, 0xFFU, 0xFFU}};
    direct_jump.mnemonic = "JMP 0x2F00";
    direct_jump.assembly = direct_jump.mnemonic;
    direct_jump.architecture = "x86";
    direct_jump.flow.kind = core::FlowKind::branch;
    direct_jump.flow.target = core::Address{ram, direct_branch_target};
    direct_jump.flow.has_fallthrough = false;
    direct_jump.flow.terminal = true;

    core::Instruction exact_jump;
    exact_jump.key = core::InstructionKey{core::EntityId{"exact-branch-jump"}, exact_root.key.entry};
    exact_jump.length = 2U;
    exact_jump.bytes = core::Bytes{std::vector<std::uint8_t>{0x74U, 0xFEU}};
    exact_jump.mnemonic = "JZ 0x3500";
    exact_jump.assembly = exact_jump.mnemonic;
    exact_jump.architecture = "x86";
    exact_jump.flow.kind = core::FlowKind::conditional_branch;
    exact_jump.flow.target = core::Address{ram, exact_branch_target};

    core::Instruction exact_root_return;
    exact_root_return.key = core::InstructionKey{core::EntityId{"exact-branch-root-ret"},
                                                 core::Address{ram, exact_entry + 2U}};
    exact_root_return.length = 1U;
    exact_root_return.bytes = core::Bytes{std::vector<std::uint8_t>{0xC3U}};
    exact_root_return.mnemonic = "RET";
    exact_root_return.assembly = "RET";
    exact_root_return.architecture = "x86";
    exact_root_return.flow.kind = core::FlowKind::return_op;
    exact_root_return.flow.has_fallthrough = false;
    exact_root_return.flow.terminal = true;

    core::Instruction exact_target_return;
    exact_target_return.key = core::InstructionKey{core::EntityId{"exact-branch-target-ret"}, exact_target.key.entry};
    exact_target_return.length = 1U;
    exact_target_return.bytes = core::Bytes{std::vector<std::uint8_t>{0xC3U}};
    exact_target_return.mnemonic = "RET";
    exact_target_return.assembly = "RET";
    exact_target_return.architecture = "x86";
    exact_target_return.flow.kind = core::FlowKind::return_op;
    exact_target_return.flow.has_fallthrough = false;
    exact_target_return.flow.terminal = true;

    core::Instruction cfg_jump;
    cfg_jump.key = core::InstructionKey{core::EntityId{"multi-block-cfg-root-jump"}, cfg_root.key.entry};
    cfg_jump.length = 2U;
    cfg_jump.bytes = core::Bytes{std::vector<std::uint8_t>{0x74U, 0xFEU}};
    cfg_jump.mnemonic = "JZ 0x3700";
    cfg_jump.assembly = cfg_jump.mnemonic;
    cfg_jump.architecture = "x86";
    cfg_jump.flow.kind = core::FlowKind::conditional_branch;
    cfg_jump.flow.target = core::Address{ram, cfg_branch_target};

    core::Instruction cfg_root_return = fallthrough_return;
    cfg_root_return.key = core::InstructionKey{core::EntityId{"multi-block-cfg-root-ret"},
                                               core::Address{ram, cfg_entry + 2U}};

    core::Instruction unresolved_cfg_jump = cfg_jump;
    unresolved_cfg_jump.key =
        core::InstructionKey{core::EntityId{"unresolved-cfg-root-jump"}, unresolved_cfg_root.key.entry};
    unresolved_cfg_jump.bytes = core::Bytes{std::vector<std::uint8_t>{0x74U, 0xFEU}};
    unresolved_cfg_jump.mnemonic = "JZ 0x3900";
    unresolved_cfg_jump.assembly = unresolved_cfg_jump.mnemonic;
    unresolved_cfg_jump.flow.target = core::Address{ram, unresolved_cfg_target};

    core::Instruction unresolved_cfg_root_return = cfg_root_return;
    unresolved_cfg_root_return.key = core::InstructionKey{core::EntityId{"unresolved-cfg-root-ret"},
                                                          core::Address{ram, unresolved_cfg_entry + 2U}};

    core::Instruction large_cfg_jump;
    large_cfg_jump.key = core::InstructionKey{core::EntityId{"large-shared-cfg-root-jump"},
                                               large_cfg_root.key.entry};
    large_cfg_jump.length = 5U;
    large_cfg_jump.bytes = core::Bytes{std::vector<std::uint8_t>{0xE9U, 0xFBU, 0x00U, 0x00U, 0x00U}};
    large_cfg_jump.mnemonic = "JMP large shared body";
    large_cfg_jump.assembly = large_cfg_jump.mnemonic;
    large_cfg_jump.architecture = "x86";
    large_cfg_jump.flow.kind = core::FlowKind::branch;
    large_cfg_jump.flow.target = core::Address{ram, large_cfg_target};
    large_cfg_jump.flow.has_fallthrough = false;
    large_cfg_jump.flow.terminal = true;

    constexpr std::uint64_t listing_scope_size = listing_storage::instruction_chunk_scope_size;
    const std::uint64_t listing_scope_start = entry - entry % listing_scope_size;
    const listing_storage::InstructionChunkHeader listing_header{
        ram, "conditional-block-image", listing_scope_start, listing_scope_start + listing_scope_size - 1U,
        "fixture-decoder", "conditional-block-root", std::string(64U, 'a'),
        "conditional-block-decoder-v1-" + std::string(64U, 'b')};
    std::vector<core::Instruction> root_instructions{conditional_jump, fallthrough_return, direct_jump, exact_jump,
                                                     exact_root_return, exact_target_return, cfg_jump, cfg_root_return,
                                                     unresolved_cfg_jump, unresolved_cfg_root_return, large_cfg_jump};
    for (std::uint64_t offset = 0U; offset < 17U; ++offset) {
        core::Instruction nop;
        nop.key = core::InstructionKey{
            core::EntityId{"wide-terminal-direct-branch-nop-" + std::to_string(offset)},
            core::Address{ram, ConditionalBlockRecoveryMemoryProvider::wide_direct_root_entry + offset}};
        nop.length = 1U;
        nop.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
        nop.mnemonic = "NOP";
        nop.assembly = nop.mnemonic;
        nop.architecture = "x86";
        root_instructions.push_back(std::move(nop));
    }
    core::Instruction wide_direct_jump = direct_jump;
    wide_direct_jump.key = core::InstructionKey{
        core::EntityId{"wide-terminal-direct-branch-jump"},
        core::Address{ram, ConditionalBlockRecoveryMemoryProvider::wide_direct_root_entry + 17U}};
    wide_direct_jump.bytes = core::Bytes{std::vector<std::uint8_t>{0xE9U, 0xEAU, 0x01U, 0x00U, 0x00U}};
    wide_direct_jump.mnemonic = "JMP 0x2F00";
    wide_direct_jump.assembly = wide_direct_jump.mnemonic;
    root_instructions.push_back(std::move(wide_direct_jump));
    auto listing_chunk = listing_storage::publish_instruction_chunk(
        **object_store, project_id, listing_header, root_instructions,
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(listing_chunk) << (listing_chunk ? "" : listing_chunk.error().message);
    std::vector<core::events::EventDraft> drafts;
    drafts.push_back(core::events::function_state_changed(project_id, root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, containing_function, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, direct_root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, wide_direct_root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, exact_root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, exact_target, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, cfg_root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, unresolved_cfg_root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, large_cfg_root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, large_cfg_owner, correlation));
    drafts.push_back(std::move(*listing_chunk));
    const auto committed = coordinator.commit(project_id, drafts);
    ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);
    const auto target_owner = query->function_containing(core::Address{ram, branch_target});
    ASSERT_TRUE(target_owner);
    EXPECT_EQ(target_owner->key.entry.offset, branch_target - 16U);
    const auto persisted_jump = query->instruction_at(root.key.entry);
    ASSERT_TRUE(persisted_jump);
    EXPECT_EQ(persisted_jump->flow.kind, core::FlowKind::conditional_branch);
    ASSERT_TRUE(persisted_jump->flow.target);
    EXPECT_EQ(persisted_jump->flow.target->offset, branch_target);

    auto memory = std::make_shared<ConditionalBlockRecoveryMemoryProvider>();
    core::contracts::DecompileRequest request;
    request.function = root;
    request.providers.memory = memory;
    request.providers.pcode = std::make_shared<ConditionalBlockRecoveryPcodeDecoder>();
    request.providers.project = query;
    DecompilerService service({}, query, memory);

    const auto result = service.decompile_now(request);

    ASSERT_TRUE(result.has_value())
        << (result.has_value() || result.error().message.empty() ? "decompilation failed" : result.error().message);
    EXPECT_EQ(result->status, core::DecompilationStatus::complete);
    EXPECT_EQ(result->c_source.find("halt_missing()"), std::string::npos) << result->c_source;
    EXPECT_NE(result->c_source.find("return;"), std::string::npos) << result->c_source;

    core::contracts::DecompileRequest direct_request;
    direct_request.function = direct_root;
    direct_request.providers.memory = memory;
    direct_request.providers.pcode = std::make_shared<ConditionalBlockRecoveryPcodeDecoder>();
    direct_request.providers.project = query;
    const auto direct_result = service.decompile_now(direct_request);
    ASSERT_TRUE(direct_result.has_value())
        << (direct_result.has_value() || direct_result.error().message.empty() ? "decompilation failed"
                                                                               : direct_result.error().message);
    ASSERT_EQ(direct_result->raw_instructions.size(), 1U);
    EXPECT_EQ(direct_result->raw_instructions.front().flow.kind, core::FlowKind::branch);
    EXPECT_EQ(direct_result->raw_instructions.front().flow.target->offset, direct_branch_target);
    EXPECT_EQ(direct_result->status, core::DecompilationStatus::complete);
    EXPECT_EQ(direct_result->c_source.find("halt_missing()"), std::string::npos) << direct_result->c_source;
    EXPECT_NE(direct_result->c_source.find("return;"), std::string::npos) << direct_result->c_source;

    core::contracts::DecompileRequest wide_direct_request;
    wide_direct_request.function = wide_direct_root;
    wide_direct_request.providers.memory = memory;
    wide_direct_request.providers.pcode = std::make_shared<ConditionalBlockRecoveryPcodeDecoder>();
    wide_direct_request.providers.project = query;
    const auto wide_direct_result = service.decompile_now(wide_direct_request);
    ASSERT_TRUE(wide_direct_result.has_value())
        << (wide_direct_result.has_value() || wide_direct_result.error().message.empty()
                ? "wide terminal direct-branch decompilation failed"
                : wide_direct_result.error().message);
    EXPECT_EQ(wide_direct_result->raw_instructions.size(), 18U);
    EXPECT_EQ(wide_direct_result->status, core::DecompilationStatus::complete);
    EXPECT_EQ(wide_direct_result->c_source.find("halt_missing()"), std::string::npos)
        << wide_direct_result->c_source;
    EXPECT_NE(wide_direct_result->c_source.find("return;"), std::string::npos)
        << wide_direct_result->c_source;

    core::contracts::DecompileRequest exact_request;
    exact_request.function = exact_root;
    exact_request.providers.memory = memory;
    exact_request.providers.pcode = std::make_shared<ConditionalBlockRecoveryPcodeDecoder>();
    exact_request.providers.project = query;
    const auto exact_result = service.decompile_now(exact_request);
    ASSERT_TRUE(exact_result.has_value())
        << (exact_result.has_value() || exact_result.error().message.empty() ? "decompilation failed"
                                                                             : exact_result.error().message);
    ASSERT_EQ(exact_result->raw_instructions.size(), 2U);
    EXPECT_EQ(exact_result->raw_instructions.front().flow.kind, core::FlowKind::conditional_branch);
    ASSERT_TRUE(exact_result->raw_instructions.front().flow.target);
    EXPECT_EQ(exact_result->raw_instructions.front().flow.target->offset, exact_branch_target);
    EXPECT_EQ(exact_result->status, core::DecompilationStatus::complete);
    EXPECT_EQ(exact_result->c_source.find("halt_missing()"), std::string::npos) << exact_result->c_source;
    EXPECT_NE(exact_result->c_source.find("return;"), std::string::npos) << exact_result->c_source;

    core::contracts::DecompileRequest cfg_request;
    cfg_request.function = cfg_root;
    cfg_request.providers.memory = memory;
    cfg_request.providers.pcode = std::make_shared<ConditionalBlockRecoveryPcodeDecoder>();
    cfg_request.providers.project = query;
    const auto cfg_result = service.decompile_now(cfg_request);
    ASSERT_TRUE(cfg_result.has_value())
        << (cfg_result.has_value() || cfg_result.error().message.empty() ? "decompilation failed"
                                                                         : cfg_result.error().message);
    EXPECT_EQ(cfg_result->status, core::DecompilationStatus::complete);
    EXPECT_EQ(cfg_result->c_source.find("halt_missing()"), std::string::npos) << cfg_result->c_source;
    EXPECT_NE(cfg_result->c_source.find("return;"), std::string::npos) << cfg_result->c_source;

    core::contracts::DecompileRequest unresolved_cfg_request;
    unresolved_cfg_request.function = unresolved_cfg_root;
    unresolved_cfg_request.providers.memory = memory;
    unresolved_cfg_request.providers.pcode = std::make_shared<ConditionalBlockRecoveryPcodeDecoder>();
    unresolved_cfg_request.providers.project = query;
    const auto unresolved_cfg_result = service.decompile_now(unresolved_cfg_request);
    ASSERT_TRUE(unresolved_cfg_result.has_value())
        << (unresolved_cfg_result.has_value() || unresolved_cfg_result.error().message.empty()
                ? "decompilation failed"
                : unresolved_cfg_result.error().message);
    EXPECT_NE(unresolved_cfg_result->c_source.find("halt_missing()"), std::string::npos)
        << unresolved_cfg_result->c_source;

    core::contracts::DecompileRequest large_cfg_request;
    large_cfg_request.function = large_cfg_root;
    large_cfg_request.providers.memory = memory;
    large_cfg_request.providers.pcode = std::make_shared<ConditionalBlockRecoveryPcodeDecoder>();
    large_cfg_request.providers.project = query;
    const auto large_cfg_result = service.decompile_now(large_cfg_request);
    ASSERT_TRUE(large_cfg_result.has_value())
        << (large_cfg_result.has_value() || large_cfg_result.error().message.empty()
                ? "large shared CFG decompilation failed"
                : large_cfg_result.error().message);
    EXPECT_EQ(large_cfg_result->status, core::DecompilationStatus::complete);
    EXPECT_EQ(large_cfg_result->c_source.find("halt_missing()"), std::string::npos)
        << large_cfg_result->c_source;
    EXPECT_EQ(large_cfg_result->c_source.find("Function flows out of bounds"), std::string::npos)
        << large_cfg_result->c_source;
    EXPECT_NE(large_cfg_result->c_source.find("return"), std::string::npos)
        << large_cfg_result->c_source;
}

/// Verifies one decompiler operation reuses its pinned project revision and separates provider setup from architecture selection.
TEST(DecompilerServiceProvider, PinsOneProjectQueryForAllRequestProviders) {
    telemetry::SpanCaptureScope spans;
    struct TemporaryDirectory final {
        std::filesystem::path path;
        ~TemporaryDirectory() {
            std::error_code error;
            std::filesystem::remove_all(path, error);
        }
    };
    TemporaryDirectory temporary_directory{
        std::filesystem::temp_directory_path() /
        ("recode-decompiler-provider-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))};
    std::filesystem::create_directories(temporary_directory.path);
    const core::ProjectId project_id{"decompiler-pinned-query"};
    auto event_log = event_store::AppendOnlyLog::open(temporary_directory.path / "events.log");
    ASSERT_TRUE(event_log);
    storage::SqliteConnectionOptions connection_options;
    connection_options.memory_database = true;
    auto reference_store = std::make_shared<storage::SqliteProjectionStore>(
        "decompiler-provider-test", connection_options, nullptr, *event_log);
    ASSERT_TRUE(reference_store->open(project_id));
    auto query = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(project_id, reference_store);
    auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
    auto coordinator = recode::runtime::projections::ProjectionCoordinator{
        *event_log, query, reference_store, bus};
    core::contracts::DecompileRequest request;
    request.function.key.entity = core::EntityId{"decompiler-pinned-function"};
    request.function.key.entry = core::Address{core::AddressSpaceId{"ram"}, 0x1000U};
    request.function.name = "empty_pinned_function";
    request.providers.pcode = std::make_shared<SetupFailurePcodeDecoder>();
    request.providers.memory = std::make_shared<SetupFailureMemoryProvider>();
    request.providers.project = query;
    DecompilerService service({}, query, request.providers.memory);

    // Empty body exits after the symbol and type providers run, avoiding unrelated native decode setup.
    const auto result = service.decompile_now(request);

    ASSERT_FALSE(result.has_value())
        << (result.has_value() && !result->diagnostics.empty() ? result->diagnostics.front().message
                                                                : result.has_value() ? "fallback without diagnostic"
                                                                                     : result.error().message);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::invalid_argument);

    // A function publication advances the global projection revision but leaves the type-family watermark intact.
    // The shared type cache should survive it, while the pinned SQLite reader from the first request is released.
    core::FunctionSnapshot unrelated_function;
    unrelated_function.key = core::FunctionKey{core::EntityId{"unrelated-function"},
                                                core::Address{core::AddressSpaceId{"ram"}, 0x2000U}};
    unrelated_function.name = "unrelated_function";
    unrelated_function.source = "test";
    unrelated_function.analysis_status = "ready";
    const std::array unrelated_event{core::events::function_state_changed(
        project_id, unrelated_function, core::CorrelationId{"unrelated-function-publication"})};
    const auto committed = coordinator.commit(project_id, unrelated_event);
    ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);

    const auto repeated_result = service.decompile_now(request);
    ASSERT_FALSE(repeated_result.has_value());
    EXPECT_EQ(repeated_result.error().code, core::DiagnosticCode::invalid_argument);

    const auto projection_snapshot_count = std::ranges::count_if(spans.spans(), [](const auto& span) {
        return span.name == "projection.query_snapshot";
    });
    EXPECT_EQ(projection_snapshot_count, 2U);
    const auto architecture_span =
        std::ranges::find(spans.spans(), "decompiler.architecture.prepare", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(architecture_span, spans.spans().end());
    const auto architecture_result =
        std::ranges::find(architecture_span->attributes, "recode.result", &telemetry::Field::key);
    ASSERT_NE(architecture_result, architecture_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&architecture_result->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&architecture_result->value), "default_selected");
    const auto project_context_span =
        std::ranges::find(spans.spans(), "decompiler.project_context.prepare", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(project_context_span, spans.spans().end());
    const auto project_context_result =
        std::ranges::find(project_context_span->attributes, "recode.result", &telemetry::Field::key);
    ASSERT_NE(project_context_result, project_context_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&project_context_result->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&project_context_result->value), "providers_ready");
    const auto type_page_scan_count = std::ranges::count_if(spans.spans(), [](const auto& span) {
        if (span.name != "storage.sqlite_entity_query.page")
            return false;
        const auto enumeration = std::ranges::find(span.attributes, "recode.project.model_enumeration.kind",
                                                   &telemetry::Field::key);
        const auto* kind = enumeration == span.attributes.end() ? nullptr
                                                                 : std::get_if<std::int64_t>(&enumeration->value);
        return kind != nullptr && *kind ==
                                     static_cast<std::int64_t>(
                                         core::contracts::ProjectModelEnumerationKind::data_types);
    });
    EXPECT_EQ(type_page_scan_count, 0U);
    const auto maximum_type_size_count = std::ranges::count_if(spans.spans(), [](const auto& span) {
        return span.name == "storage.sqlite_entity_query.maximum_data_type_size";
    });
    EXPECT_EQ(maximum_type_size_count, 1U);
    std::vector<std::string> type_snapshot_results;
    for (const auto& span : spans.spans()) {
        if (span.name != "decompiler.provider.types.snapshot")
            continue;
        const auto result_field = std::ranges::find(span.attributes, "recode.result", &telemetry::Field::key);
        if (result_field != span.attributes.end())
            if (const auto* value = std::get_if<std::string>(&result_field->value))
                type_snapshot_results.push_back(*value);
    }
    ASSERT_EQ(type_snapshot_results.size(), 2U);
    EXPECT_EQ(type_snapshot_results[0], "resolver_ready");
    EXPECT_EQ(type_snapshot_results[1], "cache_hit");
    EXPECT_EQ(spans.truncated_span_count(), 0U);
}

/// Falls back to a failed listing when invalid provider architecture metadata aborts native initialization.
TEST(DecompilerServiceProvider, ArchitectureInitializationFailureHasFallbackOutcomeAndError) {
    telemetry::DiagnosticCaptureScope diagnostics;
    telemetry::SpanCaptureScope spans;
    struct TemporaryDirectory final {
        std::filesystem::path path;
        ~TemporaryDirectory() {
            std::error_code error;
            std::filesystem::remove_all(path, error);
        }
    };
    TemporaryDirectory temporary_directory{
        std::filesystem::temp_directory_path() /
        ("recode-decompiler-listing-fallback-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))};
    std::filesystem::create_directories(temporary_directory.path);
    const core::ProjectId project_id{"decompiler-listing-fallback"};
    const core::CorrelationId correlation{"decompiler-listing-fallback-correlation"};
    auto event_log = event_store::AppendOnlyLog::open(temporary_directory.path / "events.log");
    ASSERT_TRUE(event_log);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        temporary_directory.path / "projection.sqlite", storage::SqliteConnectionOptions{}, nullptr, *event_log);
    ASSERT_TRUE(projection_store->open(project_id));
    auto query = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(project_id, projection_store);
    auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
    auto coordinator = recode::runtime::projections::ProjectionCoordinator{
        *event_log, query, projection_store, bus};
    std::vector<core::events::EventDraft> drafts;
    for (const auto& [offset, assembly] :
         std::array<std::pair<std::uint64_t, std::string_view>, 3>{{{0x2000U, "in_body_a"},
                                                                    {0x2002U, "in_body_b"},
                                                                    {0x3000U, "outside_body"}}}) {
        core::Instruction instruction;
        instruction.key = core::InstructionKey{
            core::EntityId{"fallback-instruction-" + std::to_string(offset)},
            core::Address{core::AddressSpaceId{"ram"}, offset}};
        instruction.length = 1U;
        instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
        instruction.mnemonic = "NOP";
        instruction.assembly = std::string{assembly};
        instruction.provenance = "fallback-test";
        drafts.push_back(core::events::listing_state_changed(project_id, instruction, correlation));
    }
    const auto committed = coordinator.commit(project_id, drafts);
    ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);

    core::contracts::DecompileRequest request;
    request.function.key.entity = core::EntityId{"invalid-provider-architecture"};
    request.function.key.entry = core::Address{core::AddressSpaceId{"ram"}, 0x2000U};
    request.function.name = "invalid_provider_architecture";
    request.function.body.add(core::AddressRange{request.function.key.entry,
                                                   core::Address{core::AddressSpaceId{"ram"}, 0x2002U}});
    request.providers.pcode = std::make_shared<SetupFailurePcodeDecoder>();
    request.providers.memory = std::make_shared<SetupFailureMemoryProvider>();
    request.providers.project = query;
    auto architecture = std::make_shared<core::ArchitectureDescription>();
    architecture->pointer_size = 0;
    architecture->registers.push_back(
        core::RegisterDescriptor{"RSP", core::StorageLocation{"register", 0, 8}});
    request.providers.architecture = std::move(architecture);
    DecompilerService service({}, nullptr, nullptr);

    const auto result = service.decompile_now(request);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->status, core::DecompilationStatus::failed);
    EXPECT_FALSE(result->c_source.empty());
    ASSERT_EQ(result->raw_instructions.size(), 2U);
    EXPECT_NE(result->c_source.find("in_body_a"), std::string::npos);
    EXPECT_NE(result->c_source.find("in_body_b"), std::string::npos);
    EXPECT_EQ(result->c_source.find("outside_body"), std::string::npos);
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const auto& span) {
                  return span.name == "projection.listing.compatibility_materialize";
              }),
              0U);
    const auto error_count = std::ranges::count_if(diagnostics.logs(), [](const auto& log) {
        return log.component == "decompiler" && log.severity == telemetry::Severity::error &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   const auto* code = std::get_if<std::string>(&field.value);
                   return field.key == "recode.diagnostic.code" && code != nullptr &&
                          *code == "native_decompilation_failed_with_fallback";
               });
    });
    EXPECT_EQ(error_count, 1);
    const auto request_span = std::ranges::find(spans.spans(), "decompiler.request", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(request_span, spans.spans().end());
    EXPECT_EQ(request_span->outcome, "partial");
    const auto result_category =
        std::ranges::find(request_span->attributes, "recode.result", &telemetry::Field::key);
    ASSERT_NE(result_category, request_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&result_category->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&result_category->value), "fallback");
    const auto initialize_span =
        std::ranges::find(spans.spans(), "decompiler.architecture.initialize", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(initialize_span, spans.spans().end());
    EXPECT_EQ(initialize_span->outcome, "error");
}

/// Reports a missing memory provider as one typed ERROR and marks the owning synchronous request span as failed.
TEST(DecompilerServiceProvider, MissingMemoryProviderHasSingleRequiredErrorAndFailedSpan) {
    telemetry::DiagnosticCaptureScope diagnostics;
    telemetry::SpanCaptureScope spans;
    core::contracts::DecompileRequest request;
    request.function.key.entity = core::EntityId{"missing-memory-provider"};
    request.function.key.entry = core::Address{core::AddressSpaceId{"ram"}, 0x1000U};
    request.function.name = "missing_memory_provider";
    DecompilerService service({}, nullptr, nullptr);

    const auto result = service.decompile_now(request);

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, core::DiagnosticCode::resource_unavailable);
    EXPECT_EQ(result.error().message, "Decompiler requires an IMemoryProvider contract");
    const auto error_count = std::ranges::count_if(diagnostics.logs(), [](const auto& log) {
        return log.component == "decompiler" && log.severity == telemetry::Severity::error &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   const auto* code = std::get_if<std::string>(&field.value);
                   return field.key == "recode.diagnostic.code" && code != nullptr &&
                          *code == "memory_provider_unavailable";
               });
    });
    EXPECT_EQ(error_count, 1);
    const auto request_span = std::ranges::find(spans.spans(), "decompiler.request", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(request_span, spans.spans().end());
    EXPECT_EQ(request_span->outcome, "error");
}

/// Prefers primary user names, retains secondary semantic names, and accepts named exports marked as defaults.
TEST(DecompilerServiceSymbolProvider, PreservesPrimaryNamedProjectDataSymbols) {
    const core::AddressSpaceId ram{"ram"};
    const core::Address global_address{ram, 0x140017ab4U};
    const core::Address secondary_address{ram, global_address.offset + 8U};

    core::Symbol pdb_global;
    pdb_global.id = core::EntityId{"pdb-engine-state"};
    pdb_global.address = global_address;
    pdb_global.name = "engine_state";
    pdb_global.kind = core::SymbolKind::data;
    pdb_global.primary = false;
    pdb_global.source = core::SymbolSource::pdb;
    pdb_global.source_priority = 3;

    core::Symbol user_global = pdb_global;
    user_global.id = core::EntityId{"user-engine-state"};
    user_global.name = "renamed_engine_state";
    user_global.primary = true;
    user_global.source = core::SymbolSource::user;
    user_global.source_priority = 4;

    core::Symbol generated_default = pdb_global;
    generated_default.id = core::EntityId{"default-engine-state"};
    generated_default.name = "DAT_140017ab4";
    generated_default.source = core::SymbolSource::default_name;
    generated_default.source_priority = 1;

    core::Symbol non_primary = pdb_global;
    non_primary.id = core::EntityId{"secondary-engine-state"};
    non_primary.name = "secondary_engine_state";
    non_primary.primary = false;
    non_primary.source_priority = 3;

    core::Symbol secondary_fallback = pdb_global;
    secondary_fallback.id = core::EntityId{"secondary-fallback-global"};
    secondary_fallback.address = secondary_address;
    secondary_fallback.name = "secondary_fallback_global";

    core::Symbol secondary_default = secondary_fallback;
    secondary_default.id = core::EntityId{"default-fallback-global"};
    secondary_default.name = "DAT_140017abc";
    secondary_default.primary = true;
    secondary_default.source = core::SymbolSource::default_name;
    secondary_default.source_priority = 1;

    core::Symbol named_export = pdb_global;
    named_export.id = core::EntityId{"export-26"};
    named_export.address = core::Address{ram, global_address.offset + 0x10U};
    named_export.name = "engine_state_export";
    named_export.primary = true;
    named_export.source = core::SymbolSource::default_name;
    named_export.source_priority = 1;

    core::Symbol function_symbol = pdb_global;
    function_symbol.id = core::EntityId{"function-at-global-address"};
    function_symbol.name = "unrelated_function";
    function_symbol.kind = core::SymbolKind::function;
    function_symbol.source_priority = 5;

    core::Symbol foreign_space = pdb_global;
    foreign_space.id = core::EntityId{"foreign-engine-state"};
    foreign_space.address = core::Address{core::AddressSpaceId{"overlay"}, global_address.offset};
    foreign_space.name = "foreign_engine_state";
    foreign_space.source_priority = 5;

    core::DataObject data_object;
    data_object.id = core::EntityId{"engine-state-storage"};
    data_object.range = core::AddressRange{global_address, core::Address{ram, global_address.offset + 3U}};
    core::DataObject secondary_data_object;
    secondary_data_object.id = core::EntityId{"secondary-global-storage"};
    secondary_data_object.range = core::AddressRange{secondary_address,
                                                    core::Address{ram, secondary_address.offset + 3U}};
    const std::array symbols{pdb_global, user_global, generated_default, non_primary, secondary_fallback,
                             secondary_default, named_export, function_symbol, foreign_space};
    const std::array data_objects{data_object, secondary_data_object};
    const ProjectTypeSnapshot data_types{};

    const auto descriptions = project_data_symbol_descriptions(symbols, data_types, nullptr, data_objects, ram);

    ASSERT_EQ(descriptions.size(), 3U);
    EXPECT_EQ(descriptions.front().address, global_address.offset);
    EXPECT_EQ(descriptions.front().space, "ram");
    EXPECT_EQ(descriptions.front().kind, recode::decompiler::SymbolKind::data);
    EXPECT_EQ(descriptions.front().name, "renamed_engine_state");
    EXPECT_EQ(descriptions.front().size, 4U);
    EXPECT_TRUE(descriptions.front().type_name.empty());
    EXPECT_EQ(descriptions[1].address, secondary_address.offset);
    EXPECT_EQ(descriptions[1].name, "secondary_fallback_global");
    EXPECT_EQ(descriptions[2].address, named_export.address->offset);
    EXPECT_EQ(descriptions[2].name, "engine_state_export");
}

/// Keeps offcut globals available while excluding unrelated globals from one native request's symbol installation.
TEST(DecompilerServiceSymbolProvider, ScopesProjectGlobalsToOverlappingPcodeAccesses) {
    const core::AddressSpaceId ram{"ram"};
    auto catalog = std::make_shared<ProjectSymbolCatalogSnapshot>();
    catalog->named_data_symbols = {
        recode::decompiler::SymbolDescription{.address = 0x1000U,
                                             .name = "engine_state",
                                             .kind = recode::decompiler::SymbolKind::data,
                                             .size = 8U,
                                             .space = "ram"},
        recode::decompiler::SymbolDescription{.address = 0x1000U,
                                             .name = "overlay_state",
                                             .kind = recode::decompiler::SymbolKind::data,
                                             .size = 8U,
                                             .space = "overlay"},
        recode::decompiler::SymbolDescription{.address = 0x2000U,
                                             .name = "unrelated_state",
                                             .kind = recode::decompiler::SymbolKind::data,
                                             .size = 4U,
                                             .space = "ram"},
    };
    catalog->named_data_symbol_prefix_max_end = {0x1007U, 0x1007U, 0x2003U};
    core::Symbol child_function;
    child_function.id = core::EntityId{"access-scoped-child-function"};
    child_function.address = core::Address{ram, 0x3000U};
    child_function.name = "engine_child";
    child_function.namespace_name = "engine";
    child_function.kind = core::SymbolKind::function;
    catalog->symbols.push_back(child_function);
    catalog->named_function_symbol_indices_by_address.push_back(0U);
    auto query = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(
        core::ProjectId{"access-scoped-symbols"});
    core::FunctionSnapshot root;
    root.key.entity = core::EntityId{"access-scoped-symbols-root"};
    root.key.entry = core::Address{ram, 0x3000U};
    std::string exception_stage;
    QueryImportedTailCallProvider provider{query, catalog, nullptr, ram, root, exception_stage};
    const std::array offcut_access{recode::decompiler::DataAccessDescription{"ram", 0x1006U, 0x1006U}};

    const auto selected = provider.symbols_for_data_accesses(offcut_access);
    ASSERT_EQ(selected.size(), 1U);
    EXPECT_EQ(selected.front().name, "engine_state");
    EXPECT_EQ(provider.symbols().size(), 3U);

    // The pointer base can survive only as a const-space input after address arithmetic, not as a RAM varnode.
    const std::array unresolved_address_candidate{
        recode::decompiler::DataAccessDescription{"", 0x1000U, 0x1000U, true}};
    const auto unresolved_selected = provider.symbols_for_data_accesses(unresolved_address_candidate);
    ASSERT_EQ(unresolved_selected.size(), 1U);
    EXPECT_EQ(unresolved_selected.front().name, "engine_state");

    // Child bodies are not represented by the root's direct-callee edge list; the revision index supplies their names.
    const auto child_symbol = provider.symbol_at(0x3000U);
    ASSERT_TRUE(child_symbol);
    EXPECT_EQ(child_symbol->name, "engine_child");
    EXPECT_EQ(child_symbol->namespace_name, "engine");

    const std::array one_past_access{recode::decompiler::DataAccessDescription{"ram", 0x1008U, 0x1008U}};
    EXPECT_TRUE(provider.symbols_for_data_accesses(one_past_access).empty());
}

/// Preserves all ABI inputs represented by a root signature and records a separate miss without a project query.
TEST(DecompilerServicePrototypeProvider, PreservesRootSignatureStorageAndBehaviorFlags) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"prototype-provider-root"}, core::Address{code_space, 0x1000U}};
    root.name = "aggregate_call";
    root.no_return = true;

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"Pair"};
    signature.return_storage = {core::StorageLocation{"register", 0x10U, 8U},
                                core::StorageLocation{"register", 0U, 8U}};
    signature.calling_convention = core::CallingConvention{"windows-x64", "x64-test"};
    signature.no_return = true;
    signature.inline_hint = true;
    signature.variadic = true;

    core::FunctionParameter split_parameter;
    split_parameter.name = "split_value";
    split_parameter.type = core::DataTypeId{"Pair"};
    split_parameter.storage = {core::StorageLocation{"register", 0x20U, 8U}, core::StorageLocation{"stack", 0x28U, 8U}};
    split_parameter.ordinal = 0U;
    signature.parameters.push_back(split_parameter);

    core::FunctionParameter scalar_parameter;
    scalar_parameter.name = "count";
    scalar_parameter.type = core::DataTypeId{"uint32_t"};
    scalar_parameter.storage = {core::StorageLocation{"register", 0x30U, 4U}};
    scalar_parameter.ordinal = 1U;
    scalar_parameter.indirect = true;
    signature.parameters.push_back(scalar_parameter);
    root.signature = signature;

    QueryPrototypeProvider provider{nullptr, code_space, root};
    const auto projected = provider.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->calling_convention, "windows-x64");
    EXPECT_EQ(projected->return_type, "Pair");
    EXPECT_FALSE(projected->return_storage);
    EXPECT_EQ(projected->return_storage_pieces,
              (std::vector<recode::decompiler::Storage>{{"register", 0x10U, 8U}, {"register", 0U, 8U}}));
    ASSERT_EQ(projected->parameters.size(), 2U);
    EXPECT_EQ(projected->parameters[0].storage_pieces,
              (std::vector<recode::decompiler::Storage>{{"register", 0x20U, 8U}, {"stack", 0x28U, 8U}}));
    EXPECT_EQ(projected->parameters[1].storage, (recode::decompiler::Storage{"register", 0x30U, 4U}));
    EXPECT_TRUE(projected->parameters[1].indirect_storage);
    EXPECT_TRUE(projected->no_return);
    EXPECT_TRUE(projected->inline_function);
    EXPECT_TRUE(projected->variadic);

    EXPECT_FALSE(provider.prototype_at(0x2000U));
    const auto captured = provider.captured_prototype_assumptions();
    ASSERT_TRUE(captured);
    ASSERT_EQ(captured->size(), 2U);
    EXPECT_EQ((*captured)[0].function_address, root.key.entry);
    ASSERT_TRUE((*captured)[0].prototype);
    EXPECT_EQ((*captured)[0].prototype->parameters[0].storage_pieces, signature.parameters[0].storage);
    EXPECT_FALSE((*captured)[1].prototype);
    EXPECT_EQ((*captured)[1].function_address.offset, 0x2000U);
}

/// Inherits the exact callee ABI for a single direct JMP thunk, while keeping explicit user prototypes authoritative.
TEST(DecompilerServicePrototypeProvider, ForwardsExactSingleInstructionDirectTailPrototype) {
    struct TemporaryDirectory final {
        std::filesystem::path path;
        ~TemporaryDirectory() {
            std::error_code error;
            std::filesystem::remove_all(path, error);
        }
    };
    const std::string suffix =
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    TemporaryDirectory temporary_directory{
        std::filesystem::temp_directory_path() / ("decompiler-tail-prototype-" + suffix)};
    std::filesystem::create_directories(temporary_directory.path);

    const core::ProjectId project_id{"decompiler-tail-prototype-" + suffix};
    const core::CorrelationId correlation{"decompiler-tail-prototype-correlation-" + suffix};
    auto object_store = storage_objects::ObjectStore::open(temporary_directory.path / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    auto event_log = event_store::AppendOnlyLog::open(temporary_directory.path / "events.log");
    ASSERT_TRUE(event_log);
    storage::SqliteConnectionOptions connection_options;
    connection_options.memory_database = true;
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        "decompiler-tail-prototype-" + suffix, connection_options, *object_store, *event_log);
    ASSERT_TRUE(projection_store->open(project_id));
    auto query = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(
        project_id, projection_store, *object_store);
    auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
    auto coordinator = recode::runtime::projections::ProjectionCoordinator{
        *event_log, query, projection_store, bus};

    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"direct-tail-root"},
                                 core::Address{code_space, ConditionalBlockRecoveryMemoryProvider::direct_root_entry}};
    root.name = "direct_tail_root";
    root.source = "fixture";
    root.analysis_status = "ready";
    root.body.add(core::AddressRange{root.key.entry,
                                     core::Address{code_space, root.key.entry.offset + 4U}});
    root.instruction_starts = {root.key.entry.offset};
    core::FunctionSignature root_signature;
    root_signature.return_type = core::DataTypeId{"type.void"};
    root_signature.source = "analysis";
    root.signature = root_signature;

    core::FunctionSnapshot target;
    target.key = core::FunctionKey{core::EntityId{"direct-tail-target"},
                                   core::Address{code_space,
                                                 ConditionalBlockRecoveryMemoryProvider::direct_branch_target}};
    target.name = "direct_tail_target";
    target.source = "fixture";
    target.analysis_status = "ready";
    target.body.add(core::AddressRange{target.key.entry, target.key.entry});
    core::FunctionSignature target_signature;
    target_signature.return_type = core::DataTypeId{"type.void"};
    target_signature.source = "analysis";
    target_signature.parameters.push_back(core::FunctionParameter{
        .name = "param_1", .type = core::DataTypeId{"type.int8"}, .ordinal = 0U});
    core::FunctionSnapshot ordinary_callee;
    ordinary_callee.key = core::FunctionKey{core::EntityId{"ordinary-callee"}, core::Address{code_space, 0x5000U}};
    ordinary_callee.name = "ordinary_callee";
    ordinary_callee.source = "fixture";
    ordinary_callee.analysis_status = "ready";
    ordinary_callee.body.add(core::AddressRange{ordinary_callee.key.entry, ordinary_callee.key.entry});
    core::FunctionSignature ordinary_callee_signature;
    ordinary_callee_signature.return_type = core::DataTypeId{"type.void"};
    ordinary_callee_signature.source = "generated_source";
    for (std::size_t index = 0; index < 6U; ++index) {
        ordinary_callee_signature.parameters.push_back(core::FunctionParameter{
            .name = "arg_" + std::to_string(index),
            .type = core::DataTypeId{index < 2U ? "type.int8" : "type.float4"},
            .ordinal = static_cast<std::uint32_t>(index),
        });
    }
    core::Instruction tail_jump;
    tail_jump.key = core::InstructionKey{core::EntityId{"direct-tail-jump"}, root.key.entry};
    tail_jump.length = 5U;
    tail_jump.bytes = core::Bytes{std::vector<std::uint8_t>{0xE9U, 0xFBU, 0xFCU, 0xFFU, 0xFFU}};
    tail_jump.mnemonic = "JMP";
    tail_jump.assembly = "JMP 0x2F00";
    tail_jump.architecture = "x86:LE:64:default";
    // This migrated listing retains the exact JMP mnemonic and encoded bytes but omits its FlowKind and target.
    // The request-local p-code decoder must prove the direct destination before its ABI can be inherited.
    tail_jump.flow.kind = core::FlowKind::none;
    tail_jump.flow.has_fallthrough = false;
    tail_jump.flow.terminal = true;

    constexpr std::uint64_t listing_scope_size = listing_storage::instruction_chunk_scope_size;
    const std::uint64_t listing_scope_start =
        root.key.entry.offset - root.key.entry.offset % listing_scope_size;
    const listing_storage::InstructionChunkHeader listing_header{
        code_space, "direct-tail-image", listing_scope_start, listing_scope_start + listing_scope_size - 1U,
        "fixture-decoder", "direct-tail-root", std::string(64U, 'a'),
        "direct-tail-decoder-v1-" + std::string(64U, 'b')};
    const std::array instructions{tail_jump};
    auto listing_chunk = listing_storage::publish_instruction_chunk(
        **object_store, project_id, listing_header, instructions,
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(listing_chunk) << (listing_chunk ? "" : listing_chunk.error().message);
    std::vector<core::events::EventDraft> drafts;
    drafts.push_back(core::events::function_state_changed(project_id, root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, target, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, ordinary_callee, correlation));
    drafts.push_back(std::move(*listing_chunk));
    const auto committed = coordinator.commit(project_id, drafts);
    ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);
    const auto persisted_target = query->function_at(target.key.entry);
    ASSERT_TRUE(persisted_target);
    EXPECT_FALSE(persisted_target->signature);
    const auto persisted_ordinary_callee = query->function_at(ordinary_callee.key.entry);
    ASSERT_TRUE(persisted_ordinary_callee);
    EXPECT_FALSE(persisted_ordinary_callee->signature);
    const auto persisted_jump = query->instruction_at(root.key.entry);
    ASSERT_TRUE(persisted_jump);
    EXPECT_EQ(persisted_jump->flow.kind, core::FlowKind::none);
    EXPECT_FALSE(persisted_jump->flow.target);

    auto instruction_cache = std::make_shared<QueryInstructionSnapshotCache>(query);
    const auto cached_root_instructions = instruction_cache->instructions_for(root);
    ASSERT_TRUE(cached_root_instructions)
        << (cached_root_instructions ? "" : cached_root_instructions.error().message);
    ASSERT_EQ((*cached_root_instructions)->size(), 1U);
    EXPECT_EQ((*cached_root_instructions)->front().key.address, root.key.entry);
    EXPECT_EQ((*cached_root_instructions)->front().length, 5U);
    auto decoder = std::make_shared<ConditionalBlockRecoveryPcodeDecoder>();
    auto memory = std::make_shared<ConditionalBlockRecoveryMemoryProvider>();
    auto pcode = std::make_shared<ContractPcodeProvider>(decoder, memory, query, instruction_cache, code_space);
    std::size_t direct_tail_signature_recovery_count{};
    std::size_t ordinary_callee_signature_recovery_count{};
    const auto recover_signature = [&](const core::FunctionSnapshot& function,
                                       std::shared_ptr<const core::contracts::IProjectQuery> project_query) {
        EXPECT_EQ(project_query.get(), query.get());
        if (function.key.entity.value() == "direct-tail-target") {
            ++direct_tail_signature_recovery_count;
            return std::optional<core::FunctionSignature>{target_signature};
        }
        if (function.key.entity.value() == "ordinary-callee") {
            ++ordinary_callee_signature_recovery_count;
            return std::optional<core::FunctionSignature>{ordinary_callee_signature};
        }
        ADD_FAILURE() << "Unexpected signature recovery for " << function.key.entity.value();
        return std::optional<core::FunctionSignature>{};
    };
    QueryPrototypeProvider inferred{query, code_space, root, {}, recode::decompiler::make_x86_64_architecture(),
                                    {}, false, pcode, instruction_cache, recover_signature};
    const auto forwarded = inferred.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(forwarded);
    EXPECT_TRUE(inferred.forwarded_direct_tail_prototype());
    EXPECT_EQ(direct_tail_signature_recovery_count, 1U);
    ASSERT_EQ(forwarded->parameters.size(), 1U);
    EXPECT_EQ(forwarded->parameters.front().name, "param_1");
    EXPECT_EQ(forwarded->parameters.front().type_name, "type.int8");
    const auto forwarded_target = inferred.prototype_at(target.key.entry.offset);
    ASSERT_TRUE(forwarded_target);
    ASSERT_EQ(forwarded_target->parameters.size(), 1U);
    EXPECT_EQ(forwarded_target->parameters.front().name, "param_1");
    EXPECT_EQ(forwarded_target->parameters.front().type_name, "type.int8");

    const auto recovered_ordinary_callee = inferred.prototype_at(ordinary_callee.key.entry.offset);
    ASSERT_TRUE(recovered_ordinary_callee);
    ASSERT_EQ(recovered_ordinary_callee->parameters.size(), 6U);
    EXPECT_EQ(recovered_ordinary_callee->parameters[0].type_name, "type.int8");
    EXPECT_EQ(recovered_ordinary_callee->parameters[5].type_name, "type.float4");
    const auto cached_ordinary_callee = inferred.prototype_at(ordinary_callee.key.entry.offset);
    ASSERT_TRUE(cached_ordinary_callee);
    EXPECT_EQ(ordinary_callee_signature_recovery_count, 1U);

    root_signature.source = "user";
    root.signature = root_signature;
    QueryPrototypeProvider explicit_user{query, code_space, root, {}, recode::decompiler::make_x86_64_architecture(),
                                         {}, false, {}, instruction_cache};
    const auto retained = explicit_user.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(retained);
    EXPECT_FALSE(explicit_user.forwarded_direct_tail_prototype());
    EXPECT_TRUE(retained->parameters.empty());
}

/// Reconstructs the GZF receiver when a namespaced `__thiscall` signature has no ordinary saved parameters.
TEST(DecompilerServicePrototypeProvider, SynthesizesMissingNamespacedThisPointerBeforeExplicitParameters) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"missing-this-prototype"}, core::Address{code_space, 0x1000U}};
    root.name = "Object";
    root.namespace_name = "engine::Object";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"void_t"};
    signature.calling_convention = core::CallingConvention{"__thiscall", "windows"};
    signature.parameters.push_back(core::FunctionParameter{
        .name = "value", .type = core::DataTypeId{"int32"}, .ordinal = 0U});
    root.signature = signature;

    QueryPrototypeProvider provider{nullptr, code_space, root};
    const auto projected = provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(projected);
    ASSERT_EQ(projected->parameters.size(), 2U);
    EXPECT_EQ(projected->parameters[0].name, "this");
    EXPECT_EQ(projected->parameters[0].type_name, "engine::Object *");
    EXPECT_TRUE(projected->parameters[0].this_pointer);
    EXPECT_EQ(projected->parameters[1].name, "value");
    EXPECT_FALSE(projected->parameters[1].this_pointer);
}

/// Associates the Ghidra Windows CFG fixup only with the exact named dispatcher function in an enabled request.
TEST(DecompilerServicePrototypeProvider, AppliesGuardDispatchFixupToExactWindowsTarget) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"guard-dispatch-root"}, core::Address{code_space, 0x1000U}};
    root.name = "_guard_dispatch_icall";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"void_t"};
    signature.calling_convention = core::CallingConvention{"__cdecl", "windows"};
    root.signature = signature;

    const auto architecture = recode::decompiler::make_x86_64_architecture();
    QueryPrototypeProvider enabled{nullptr, code_space, root, {}, architecture, {}, true};
    const auto target_prototype = enabled.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(target_prototype);
    EXPECT_EQ(target_prototype->call_fixup, std::optional<std::string>{"guard_dispatch_icall"});

    root.name = "_guard_dispatch_icall_nop";
    QueryPrototypeProvider noop_enabled{nullptr, code_space, root, {}, architecture, {}, true};
    const auto noop_prototype = noop_enabled.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(noop_prototype);
    EXPECT_EQ(noop_prototype->call_fixup, std::optional<std::string>{"guard_dispatch_icall"});

    root.name = "guard_dispatch_lookalike";
    QueryPrototypeProvider lookalike{nullptr, code_space, root, {}, architecture, {}, true};
    const auto lookalike_prototype = lookalike.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(lookalike_prototype);
    EXPECT_FALSE(lookalike_prototype->call_fixup);

    root.name = "_guard_dispatch_icall";
    QueryPrototypeProvider disabled{nullptr, code_space, root, {}, architecture, {}, false};
    const auto disabled_prototype = disabled.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(disabled_prototype);
    EXPECT_FALSE(disabled_prototype->call_fixup);
}

/// Resolves the CFG call-fixup identity from an exact code function symbol when its function snapshot is default-named.
TEST(DecompilerServicePrototypeProvider, FindsGuardDispatchEntryByExactFunctionSymbol) {
    const core::AddressSpaceId code_space{"ram"};
    const core::AddressSpaceId foreign_space{"other"};
    core::Symbol exact_target;
    exact_target.address = core::Address{code_space, 0xB3E0U};
    exact_target.name = "_guard_dispatch_icall";
    exact_target.kind = core::SymbolKind::function;
    core::Symbol wrong_name = exact_target;
    wrong_name.address = core::Address{code_space, 0xB400U};
    wrong_name.name = "guard_dispatch_lookalike";
    core::Symbol exact_noop_target = exact_target;
    exact_noop_target.address = core::Address{code_space, 0xB400U};
    exact_noop_target.name = "_guard_dispatch_icall_nop";
    core::Symbol wrong_kind = exact_target;
    wrong_kind.address = core::Address{code_space, 0xB420U};
    wrong_kind.kind = core::SymbolKind::data;
    core::Symbol wrong_space = exact_target;
    wrong_space.address = core::Address{foreign_space, 0xB3E0U};
    const std::array symbols{exact_target, exact_noop_target, wrong_name, wrong_kind, wrong_space};

    const auto entries = guard_dispatch_function_entries(symbols, code_space);

    EXPECT_EQ(entries, (std::set<std::uint64_t>{0xB3E0U, 0xB400U}));
}

/// Keeps call-fixup metadata available without a signature and leaves forwarded arguments unconstrained.
TEST(DecompilerServicePrototypeProvider, BuildsVariadicFixupOnlyPrototypeForMissingDispatcherSnapshot) {
    const auto prototype = make_guard_dispatch_fixup_only_prototype(true, true);
    ASSERT_TRUE(prototype);
    EXPECT_EQ(prototype->call_fixup, std::optional<std::string>{"guard_dispatch_icall"});
    EXPECT_TRUE(prototype->variadic);
    EXPECT_TRUE(prototype->parameters.empty());

    EXPECT_FALSE(make_guard_dispatch_fixup_only_prototype(false, true));
    EXPECT_FALSE(make_guard_dispatch_fixup_only_prototype(true, false));
}

/// Builds the x86-64 Windows `call [RAX]` payload and rejects incomplete or mismatched processor contracts.
TEST(DecompilerServicePrototypeProvider, BuildsGuardDispatchPcodeOnlyForWindowsX64Rax) {
    core::ArchitectureDescription source_architecture;
    source_architecture.language_id = "x86:LE:64:default";
    source_architecture.compiler_spec_id = "windows";
    source_architecture.pointer_size = 8U;
    auto native_architecture = recode::decompiler::make_x86_64_architecture();

    const auto fixup = make_guard_dispatch_call_fixup(&source_architecture, native_architecture);
    ASSERT_TRUE(fixup);
    EXPECT_EQ(fixup->name, "guard_dispatch_icall");
    ASSERT_EQ(fixup->operations.size(), 1U);
    EXPECT_EQ(fixup->operations.front().opcode, std::to_underlying(core::PcodeOpcode::call_ind));
    ASSERT_EQ(fixup->operations.front().inputs.size(), 1U);
    const auto rax = std::ranges::find(native_architecture.registers, "RAX",
                                       &recode::decompiler::RegisterDescription::name);
    ASSERT_NE(rax, native_architecture.registers.end());
    EXPECT_EQ(fixup->operations.front().inputs.front().storage, rax->location);

    source_architecture.compiler_spec_id = "gcc";
    EXPECT_FALSE(make_guard_dispatch_call_fixup(&source_architecture, native_architecture));
    source_architecture.compiler_spec_id = "windows";
    source_architecture.language_id = "x86:LE:32:default";
    EXPECT_FALSE(make_guard_dispatch_call_fixup(&source_architecture, native_architecture));
    source_architecture.language_id = "x86:LE:64:default";
    native_architecture.registers.erase(
        std::ranges::find(native_architecture.registers, "RAX", &recode::decompiler::RegisterDescription::name));
    EXPECT_FALSE(make_guard_dispatch_call_fixup(&source_architecture, native_architecture));
}

/// Recovers scalar float register slots from the Windows x64 positional ABI when the PDB signature omits storage.
TEST(DecompilerServicePrototypeProvider, InfersWindowsX64FloatParameterStorage) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::string_view float_id{"type.test.float"};
    constexpr std::string_view integer_id{"type.test.uint32"};
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor float_type;
    float_type.id = float_id;
    float_type.name = "float";
    float_type.kind = core::DataTypeKind::floating_point;
    float_type.size = 4U;
    types->by_id.emplace(float_type.id, float_type);
    core::DataTypeDescriptor integer_type;
    integer_type.id = integer_id;
    integer_type.name = "uint32_t";
    integer_type.kind = core::DataTypeKind::unsigned_integer;
    integer_type.size = 4U;
    types->by_id.emplace(integer_type.id, integer_type);

    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"windows-float-prototype"}, core::Address{code_space, 0x3000U}};
    root.name = "combine_float";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{std::string{float_id}};
    signature.calling_convention = core::CallingConvention{"__cdecl", "windows"};
    signature.parameters = {
        core::FunctionParameter{"left", core::DataTypeId{std::string{float_id}}, {}, 0U},
        core::FunctionParameter{"right", core::DataTypeId{std::string{float_id}}, {}, 1U},
        core::FunctionParameter{"count", core::DataTypeId{std::string{integer_id}}, {}, 2U},
    };
    root.signature = signature;

    QueryPrototypeProvider provider{nullptr, code_space, root, {}, recode::decompiler::make_x86_64_architecture(),
                                    types};
    const auto projected = provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(projected);
    ASSERT_EQ(projected->parameters.size(), 3U);
    EXPECT_EQ(projected->parameters[0].storage, (recode::decompiler::Storage{"register", 0x1200U, 4U}));
    EXPECT_EQ(projected->parameters[1].storage, (recode::decompiler::Storage{"register", 0x1240U, 4U}));
    EXPECT_FALSE(projected->parameters[2].storage);
    EXPECT_EQ(provider.inferred_float_parameter_storage_count(), 2U);
}

/// Uses the native scalar floating identity so PDB spellings do not introduce redundant casts in arithmetic output.
TEST(DecompilerServiceTypeProvider, MapsFloatingTypesToNativeScalarIdentity) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor float_type;
    float_type.id = "type.test.source_float";
    float_type.name = "float";
    float_type.kind = core::DataTypeKind::floating_point;
    float_type.size = 4U;
    types->by_id.emplace(float_type.id, float_type);

    QueryTypeProvider provider{types, {}};
    const auto projected = provider.type_named(float_type.id);

    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->name, "float4");
    EXPECT_EQ(projected->kind, recode::decompiler::TypeKind::floating_point);
    EXPECT_EQ(projected->size, 4U);
}

/// Resolves a synthesized qualified receiver pointer through the shared type snapshot without a stored pointer row.
TEST(DecompilerServiceTypeProvider, ResolvesSyntheticQualifiedReceiverPointer) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor object_type;
    object_type.id = "type.test.engine_object";
    object_type.name = "Object";
    object_type.namespace_name = "engine";
    object_type.kind = core::DataTypeKind::structure;
    object_type.size = 16U;
    object_type.alignment = 8U;
    types->by_id.emplace(object_type.id, object_type);
    types->id_by_name.emplace("engine::Object", object_type.id);

    QueryTypeProvider provider{types, {}, 8U};
    const auto projected = provider.type_named("engine::Object *");

    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->name, "engine::Object *");
    EXPECT_EQ(projected->kind, recode::decompiler::TypeKind::pointer);
    EXPECT_EQ(projected->size, 8U);
    EXPECT_EQ(projected->element_type, "engine::Object");
}

/// Prevents flattened PDB union alternatives from invalidating prototypes that merely point at the containing type.
TEST(DecompilerServiceTypeProvider, KeepsOverlappingPdbAggregateOpaqueForNativeLayout) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor context_type;
    context_type.id = "type.test.context";
    context_type.name = "_CONTEXT";
    context_type.kind = core::DataTypeKind::structure;
    context_type.size = 32U;
    context_type.alignment = 8U;
    context_type.source_archive = "PDB Universal";
    context_type.fields = {{"context.legacy", "Legacy", "type.uint8", 0U, 16U},
                           {"context.vector", "Vector", "type.uint8", 0U, 16U},
                           {"context.tail", "Tail", "type.uint8", 16U, 8U}};
    types->by_id.emplace(context_type.id, context_type);

    QueryTypeProvider provider{types, {}};
    const auto projected = provider.type_named(context_type.id);

    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->name, "_CONTEXT");
    EXPECT_EQ(projected->kind, recode::decompiler::TypeKind::structure);
    EXPECT_EQ(projected->size, 32U);
    EXPECT_TRUE(projected->explicit_layout);
    EXPECT_TRUE(projected->fields.empty());
    EXPECT_TRUE(projected->bitfields.empty());
}

/// Retains declared CodeView field offsets and aggregate size for a PDB structure with reduced tail alignment.
TEST(DecompilerServiceTypeProvider, PreservesPdbStructureOffsetsAndDeclaredSize) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor record;
    record.id = "type.test.pdb_tail_record";
    record.name = "PdbTailRecord";
    record.kind = core::DataTypeKind::structure;
    record.size = 12U;
    record.alignment = 4U;
    record.source_archive = "PDB Universal";
    record.fields = {{"type.test.pdb_tail_record.field.wide", "wide_value", "type.int8", 0U, 8U},
                     {"type.test.pdb_tail_record.field.tail", "tail_value", "type.int4", 8U, 4U}};
    types->by_id.emplace(record.id, record);

    QueryTypeProvider provider{types, {}};
    const auto projected = provider.type_named(record.id);

    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->size, 12U);
    EXPECT_EQ(projected->alignment, 4U);
    EXPECT_TRUE(projected->explicit_layout);
    ASSERT_EQ(projected->fields.size(), 2U);
    EXPECT_EQ(projected->fields[1].offset, 8U);
}

/// Preserves fixed Windows API argument and return contracts for IAT calls without project function snapshots.
TEST(DecompilerServicePrototypeProvider, BuildsFixedWindowsApiPrototypesForImportedCalls) {
    const auto load_string = imported_windows_api_prototype("LoadStringW");
    ASSERT_TRUE(load_string);
    EXPECT_EQ(load_string->return_type, "type.int4");
    ASSERT_EQ(load_string->parameters.size(), 4U);
    EXPECT_EQ(load_string->parameters[3].name, "cchBufferMax");
    EXPECT_EQ(load_string->parameters[3].type_name, "type.int4");

    const auto get_filetime = imported_windows_api_prototype("GetSystemTimeAsFileTime");
    ASSERT_TRUE(get_filetime);
    EXPECT_EQ(get_filetime->return_type, "type.void");
    ASSERT_EQ(get_filetime->parameters.size(), 1U);
    EXPECT_EQ(get_filetime->parameters.front().name, "lpSystemTimeAsFileTime");

    const auto local_alloc = imported_windows_api_prototype("LocalAlloc");
    ASSERT_TRUE(local_alloc);
    EXPECT_EQ(local_alloc->return_type, "type.pdb.primitive.void_pointer");
    ASSERT_EQ(local_alloc->parameters.size(), 2U);
    EXPECT_EQ(local_alloc->parameters[1].name, "uBytes");
    EXPECT_EQ(local_alloc->parameters[1].type_name, "type.uint8");

    const auto virtual_unwind = imported_windows_api_prototype("RtlVirtualUnwind");
    ASSERT_TRUE(virtual_unwind);
    ASSERT_EQ(virtual_unwind->parameters.size(), 8U);
    EXPECT_EQ(virtual_unwind->parameters[7].name, "ContextPointers");

    const auto write_file = imported_windows_api_prototype("WriteFile");
    ASSERT_TRUE(write_file);
    ASSERT_EQ(write_file->parameters.size(), 5U);
    EXPECT_EQ(write_file->parameters[4].name, "lpOverlapped");
    EXPECT_EQ(imported_windows_api_prototype("CloseHandle")->parameters.size(), 1U);
    const auto multi_byte = imported_windows_api_prototype("MultiByteToWideChar");
    ASSERT_TRUE(multi_byte);
    ASSERT_EQ(multi_byte->parameters.size(), 6U);
    EXPECT_EQ(multi_byte->parameters[5].name, "cchWideChar");
    const auto wide_byte = imported_windows_api_prototype("WideCharToMultiByte");
    ASSERT_TRUE(wide_byte);
    ASSERT_EQ(wide_byte->parameters.size(), 8U);
    EXPECT_EQ(wide_byte->parameters[7].name, "lpUsedDefaultChar");
    EXPECT_FALSE(imported_windows_api_prototype("UnknownImport"));
}

/// Keeps import recovery restricted to an unconditional indirect jump through an exact imported IAT slot.
TEST(DecompilerServicePrototypeProvider, IdentifiesOnlyExactImportedIndirectTailJumps) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t call_site = 0x140003C8CU;
    constexpr std::uint64_t iat_slot = 0x14000C0D8U;

    core::DecodedInstruction jump;
    jump.address = call_site;
    // Durable listing snapshots can omit both fields even though provider decoding still yields exact BRANCHIND.
    jump.flow.kind = core::FlowKind::none;
    jump.pcode.push_back(core::PcodeOp{core::PcodeOpcode::branch_ind, std::nullopt,
                                       {core::StorageLocation{"ram", iat_slot, 8U}}});

    core::Symbol import;
    import.address = core::Address{code_space, iat_slot};
    import.name = "FlsGetValue";
    import.kind = core::SymbolKind::external;
    import.source = core::SymbolSource::import;

    const std::array<core::DecodedInstruction, 1> instructions{jump};
    const std::array<core::Symbol, 1> imports{import};
    const auto targets = identify_imported_tail_calls(instructions, imports, code_space);
    ASSERT_EQ(targets.size(), 1U);
    EXPECT_EQ(targets.front().call_address, call_site);
    ASSERT_TRUE(targets.front().imported_symbol.address);
    EXPECT_EQ(targets.front().imported_symbol.address->offset, iat_slot);
    EXPECT_EQ(targets.front().imported_symbol.name, "FlsGetValue");

    // Real project listings store the full assembly operands in mnemonic, so only the first token identifies JMP.
    auto formatted_jump = jump;
    formatted_jump.mnemonic = "JMP qword ptr [0x14000C0D8]";
    formatted_jump.flow.kind = core::FlowKind::indirect_branch;
    const auto formatted_targets = identify_imported_tail_calls(std::array{formatted_jump}, imports, code_space);
    ASSERT_EQ(formatted_targets.size(), 1U);
    EXPECT_EQ(formatted_targets.front().imported_symbol.name, "FlsGetValue");

    auto non_import = import;
    non_import.source = core::SymbolSource::analysis;
    EXPECT_TRUE(identify_imported_tail_calls(instructions, std::array{non_import}, code_space).empty());

    auto indirect_call = jump;
    indirect_call.mnemonic = "CALL";
    indirect_call.flow.kind = core::FlowKind::indirect_call;
    indirect_call.pcode.front().opcode = core::PcodeOpcode::call_ind;
    EXPECT_TRUE(identify_imported_tail_calls(std::array{indirect_call}, imports, code_space).empty());

    auto conditional_jump = jump;
    conditional_jump.mnemonic = "JNE";
    conditional_jump.flow.kind = core::FlowKind::conditional_branch;
    conditional_jump.pcode.front().opcode = core::PcodeOpcode::cbranch;
    EXPECT_TRUE(identify_imported_tail_calls(std::array{conditional_jump}, imports, code_space).empty());

    auto other_space_jump = jump;
    other_space_jump.pcode.front().inputs.front().space = core::AddressSpaceId{"other"};
    EXPECT_TRUE(identify_imported_tail_calls(std::array{other_space_jump}, imports, code_space).empty());
}

/// Identifies imported BRANCHIND calls inside larger functions without borrowing their enclosing function signature.
TEST(DecompilerServicePrototypeProvider, IdentifiesImportedBranchCallsInMultiInstructionBodies) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t call_site = 0x140004F25U;
    constexpr std::uint64_t iat_slot = 0x14000C130U;

    core::Instruction jump;
    jump.key.address = core::Address{code_space, call_site};
    jump.mnemonic = "JMP qword ptr [0x14000C130]";
    jump.flow.kind = core::FlowKind::indirect_branch;
    const std::array<const core::Instruction*, 1> instructions{&jump};

    core::DecodedInstruction decoded_jump;
    decoded_jump.address = call_site;
    decoded_jump.mnemonic = jump.mnemonic;
    decoded_jump.flow.kind = core::FlowKind::indirect_branch;
    decoded_jump.pcode.push_back(core::PcodeOp{core::PcodeOpcode::branch_ind, std::nullopt,
                                               {core::StorageLocation{code_space, iat_slot, 8U}}});

    core::Symbol import;
    import.address = core::Address{code_space, iat_slot};
    import.name = "MultiByteToWideChar";
    import.kind = core::SymbolKind::external;
    import.source = core::SymbolSource::import;
    const std::array<core::Symbol, 1> imports{import};

    // Persisted listings may not retain p-code, so exercise the same explicit decode callback used by the provider.
    const auto decode = [&](const core::Instruction& instruction) -> const core::DecodedInstruction* {
        EXPECT_EQ(instruction.key.address.offset, call_site);
        return &decoded_jump;
    };
    const auto targets = identify_imported_branch_calls(instructions, imports, code_space, decode);
    ASSERT_EQ(targets.size(), 1U);
    EXPECT_EQ(targets.front().call_address, call_site);
    EXPECT_EQ(targets.front().imported_symbol.name, "MultiByteToWideChar");

    auto computed_target = decoded_jump;
    computed_target.pcode.front().inputs.front().space = core::AddressSpaceId{"unique"};
    const auto decode_computed_target = [&](const core::Instruction&) { return &computed_target; };
    EXPECT_TRUE(identify_imported_branch_calls(instructions, imports, code_space, decode_computed_target).empty());

    auto conditional_jump = decoded_jump;
    conditional_jump.flow.kind = core::FlowKind::conditional_branch;
    const auto decode_conditional_jump = [&](const core::Instruction&) { return &conditional_jump; };
    EXPECT_TRUE(identify_imported_branch_calls(instructions, imports, code_space, decode_conditional_jump).empty());
}

/// Names a CALLIND only when its pointer is copied from an exact imported slot and honors its persisted no-return edge.
TEST(DecompilerServicePrototypeProvider, IdentifiesImportedIndirectCallsAndNoReturnReferences) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t call_site = 0x14000189AU;
    constexpr std::uint64_t iat_slot = 0x14000C028U;
    const core::StorageLocation target_value{"unique", 0x75000U, 8U};

    core::DecodedInstruction call;
    call.address = call_site;
    call.mnemonic = "CALL";
    call.flow.kind = core::FlowKind::indirect_call;
    call.pcode.push_back(core::PcodeOp{core::PcodeOpcode::copy, target_value,
                                       {core::StorageLocation{code_space, iat_slot, 8U}}});
    call.pcode.push_back(core::PcodeOp{core::PcodeOpcode::call_ind, std::nullopt, {target_value}});

    core::Symbol import;
    import.address = core::Address{code_space, iat_slot};
    import.name = "ExitProcess";
    import.kind = core::SymbolKind::external;
    import.source = core::SymbolSource::import;

    const std::array<core::Symbol, 1> imports{import};
    const auto target = identify_imported_indirect_call(call, imports, code_space);
    ASSERT_TRUE(target);
    EXPECT_EQ(target->call_address, call_site);
    ASSERT_TRUE(target->imported_symbol.address);
    EXPECT_EQ(target->imported_symbol.address->offset, iat_slot);
    EXPECT_EQ(target->imported_symbol.name, "ExitProcess");

    core::Reference no_return_reference;
    no_return_reference.source = core::Address{code_space, call_site};
    no_return_reference.target = core::Address{code_space, iat_slot};
    no_return_reference.kind = core::ReferenceKind::computed_call;
    no_return_reference.flow_override =
        core::FlowOverride{core::Address{code_space, call_site}, "call_return", core::Address{code_space, iat_slot}};
    const std::array<core::Reference, 1> no_return_references{no_return_reference};
    EXPECT_TRUE(imported_call_is_non_returning(no_return_references, call_site, iat_slot, code_space, false,
                                               std::nullopt));

    auto returning_reference = no_return_reference;
    returning_reference.flow_override.reset();
    EXPECT_FALSE(imported_call_is_non_returning(std::array{returning_reference}, call_site, iat_slot, code_space, false,
                                                std::nullopt));
    auto wrong_target_reference = no_return_reference;
    wrong_target_reference.target = core::Address{code_space, iat_slot + 8U};
    EXPECT_FALSE(imported_call_is_non_returning(std::array{wrong_target_reference}, call_site, iat_slot, code_space,
                                                false, std::nullopt));
    EXPECT_TRUE(imported_call_is_non_returning(std::span<const core::Reference>{}, call_site, iat_slot, code_space, true,
                                               call_site));
    EXPECT_FALSE(imported_call_is_non_returning(std::span<const core::Reference>{}, call_site, iat_slot, code_space, true,
                                                call_site + 1U));
    EXPECT_FALSE(imported_call_is_non_returning(std::span<const core::Reference>{}, call_site, iat_slot, code_space, false,
                                                call_site));

    auto non_import = import;
    non_import.source = core::SymbolSource::analysis;
    EXPECT_FALSE(identify_imported_indirect_call(call, std::array{non_import}, code_space));
    auto register_indirect_call = call;
    register_indirect_call.pcode.front().inputs.front().space = core::AddressSpaceId{"register"};
    EXPECT_FALSE(identify_imported_indirect_call(register_indirect_call, imports, code_space));
}

/// Uses exact function-entry evidence when flow kind is missing while rejecting indirect and unresolved targets.
TEST(DecompilerServiceSymbolProvider, NamesDirectCalleesWithoutAcceptingIndirectOrUnresolvedTargets) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t named_target = 0x140001290U;
    constexpr std::uint64_t unnamed_target = 0x1400012A0U;
    constexpr std::uint64_t unrelated_space_target = 0x1400012B0U;

    core::FunctionSnapshot named_function;
    named_function.key.entry = core::Address{code_space, named_target};
    named_function.name = "invoke_callback";
    named_function.namespace_name = "engine";
    core::FunctionSnapshot unnamed_function;
    unnamed_function.key.entry = core::Address{code_space, unnamed_target};

    std::array<core::Instruction, 6> instructions{};
    instructions[0].flow.kind = core::FlowKind::none;
    instructions[0].flow.target = named_function.key.entry;
    instructions[1].flow.kind = core::FlowKind::conditional_call;
    instructions[1].flow.target = named_function.key.entry;
    instructions[2].flow.kind = core::FlowKind::indirect_call;
    instructions[2].flow.target = named_function.key.entry;
    instructions[3].flow.kind = core::FlowKind::call;
    instructions[3].flow.target = core::Address{core::AddressSpaceId{"other"}, unrelated_space_target};
    instructions[4].flow.kind = core::FlowKind::call;
    instructions[4].flow.target = unnamed_function.key.entry;
    instructions[5].mnemonic = "JMP";
    instructions[5].flow.kind = core::FlowKind::indirect_branch;
    std::array<const core::Instruction*, 6> instruction_pointers{};
    for (std::size_t index = 0; index < instructions.size(); ++index)
        instruction_pointers[index] = std::addressof(instructions[index]);

    std::size_t lookup_count{};
    const auto symbols = direct_callee_symbol_descriptions(
        std::span<const core::Instruction* const>{instruction_pointers}, code_space,
        [&](core::Address target) -> std::optional<core::FunctionSnapshot> {
            ++lookup_count;
            if (target.offset == named_target)
                return named_function;
            if (target.offset == unnamed_target)
                return unnamed_function;
            return std::nullopt;
        },
        [](const core::Instruction&) -> const core::DecodedInstruction* { return nullptr; },
        [](core::Address) -> std::optional<recode::decompiler::SymbolDescription> { return std::nullopt; });

    // The same callee can be reached by several instructions; query its indexed function row once.
    EXPECT_EQ(lookup_count, 2U);
    ASSERT_EQ(symbols.size(), 1U);
    EXPECT_EQ(symbols.front().address, named_target);
    EXPECT_EQ(symbols.front().name, "invoke_callback");
    EXPECT_EQ(symbols.front().namespace_name, "engine");
    EXPECT_EQ(symbols.front().space, "ram");
    EXPECT_EQ(symbols.front().kind, recode::decompiler::SymbolKind::function);
}

/// Loads target bodies only for control-flow edges; direct-call ABI data comes from symbol/prototype providers.
TEST(DecompilerServiceFunctionProvider, DiscoversControlFlowBodiesWithoutLoadingDirectCalleeBodies) {
    core::Instruction instruction;
    instruction.flow.target = core::Address{core::AddressSpaceId{"ram"}, 0x140001290U};

    instruction.flow.kind = core::FlowKind::call;
    instruction.mnemonic = "CALL";
    EXPECT_FALSE(is_function_body_transfer_candidate(instruction));

    instruction.flow.kind = core::FlowKind::conditional_call;
    instruction.mnemonic = "CALLCC";
    EXPECT_FALSE(is_function_body_transfer_candidate(instruction));

    instruction.flow.kind = core::FlowKind::none;
    instruction.mnemonic = "CALL qword ptr [rax]";
    EXPECT_FALSE(is_function_body_transfer_candidate(instruction));

    instruction.flow.kind = core::FlowKind::branch;
    instruction.mnemonic = "JMP";
    EXPECT_TRUE(is_function_body_transfer_candidate(instruction));

    instruction.flow.kind = core::FlowKind::conditional_branch;
    instruction.mnemonic = "JZ";
    EXPECT_TRUE(is_function_body_transfer_candidate(instruction));

    instruction.flow.kind = core::FlowKind::indirect_branch;
    instruction.mnemonic = "JMP qword ptr [rax]";
    EXPECT_TRUE(is_function_body_transfer_candidate(instruction));

    instruction.flow.kind = core::FlowKind::indirect_call;
    instruction.mnemonic = "CALL qword ptr [rax]";
    EXPECT_FALSE(is_function_body_transfer_candidate(instruction));
}

/// Recovers a direct call symbol from Sleigh P-code when the persisted listing flow omitted its target.
TEST(DecompilerServiceSymbolProvider, NamesDirectCalleesFromDecodedCallPcodeWhenListingTargetIsMissing) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t instruction_address = 0x140001C98U;
    constexpr std::uint64_t named_target = 0x140001290U;

    core::FunctionSnapshot named_function;
    named_function.key.entry = core::Address{code_space, named_target};
    named_function.name = "invoke_callback";

    core::Instruction call_instruction;
    call_instruction.key.address = core::Address{code_space, instruction_address};
    call_instruction.mnemonic = "CALL";
    call_instruction.flow.kind = core::FlowKind::none;
    std::array<const core::Instruction*, 1> instruction_pointers{std::addressof(call_instruction)};

    core::DecodedInstruction decoded_call;
    decoded_call.address = instruction_address;
    decoded_call.mnemonic = "CALL";
    decoded_call.pcode.push_back(core::PcodeOp{
        core::PcodeOpcode::call, std::nullopt, {core::StorageLocation{"const", named_target, 8U}}});

    std::size_t decoded_instruction_count{};
    const auto symbols = direct_callee_symbol_descriptions(
        std::span<const core::Instruction* const>{instruction_pointers}, code_space,
        [&](core::Address target) -> std::optional<core::FunctionSnapshot> {
            return target == named_function.key.entry ? std::optional{named_function} : std::nullopt;
        },
        [&](const core::Instruction& instruction) -> const core::DecodedInstruction* {
            ++decoded_instruction_count;
            return instruction.key.address.offset == instruction_address ? std::addressof(decoded_call) : nullptr;
        },
        [](core::Address) -> std::optional<recode::decompiler::SymbolDescription> { return std::nullopt; });

    EXPECT_EQ(decoded_instruction_count, 1U);
    ASSERT_EQ(symbols.size(), 1U);
    EXPECT_EQ(symbols.front().address, named_target);
    EXPECT_EQ(symbols.front().name, "invoke_callback");
}

/// Names a direct tail transfer from the pinned symbol snapshot when its target has no named function row.
TEST(DecompilerServiceSymbolProvider, NamesDirectTargetsFromExactProjectFunctionSymbols) {
    const core::AddressSpaceId code_space{"ram"};
    const core::AddressSpaceId foreign_space{"other"};
    constexpr std::uint64_t dispatcher_entry = 0x14000B3E0U;
    core::Instruction tail_jump;
    tail_jump.key.address = core::Address{code_space, 0x140003C7CU};
    tail_jump.mnemonic = "JMP";
    tail_jump.flow.kind = core::FlowKind::branch;
    tail_jump.flow.target = core::Address{code_space, dispatcher_entry};
    const std::array<const core::Instruction*, 1> instruction_pointers{std::addressof(tail_jump)};
    core::Symbol dispatcher;
    dispatcher.address = core::Address{code_space, dispatcher_entry};
    dispatcher.name = "_guard_dispatch_icall";
    dispatcher.kind = core::SymbolKind::function;
    dispatcher.primary = true;
    core::Symbol foreign_dispatcher = dispatcher;
    foreign_dispatcher.address = core::Address{foreign_space, dispatcher_entry};
    core::Symbol data_alias = dispatcher;
    data_alias.kind = core::SymbolKind::data;
    const std::array project_symbols{dispatcher, foreign_dispatcher, data_alias};

    const auto symbols = direct_callee_symbol_descriptions(
        instruction_pointers, code_space,
        [](core::Address) -> std::optional<core::FunctionSnapshot> { return std::nullopt; },
        [](const core::Instruction&) -> const core::DecodedInstruction* { return nullptr; },
        [&](core::Address target) { return project_function_symbol_description(project_symbols, target); });

    ASSERT_EQ(symbols.size(), 1U);
    EXPECT_EQ(symbols.front().address, dispatcher_entry);
    EXPECT_EQ(symbols.front().name, "_guard_dispatch_icall");
    EXPECT_EQ(symbols.front().space, "ram");
    EXPECT_EQ(symbols.front().kind, recode::decompiler::SymbolKind::function);
}

/// Recovers a direct JMP target from Sleigh BRANCH p-code and durable identity when listing flow is incomplete.
TEST(DecompilerServiceSymbolProvider, NamesDirectTailTargetsFromRawFunctionIdentity) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t dispatcher_entry = 0x14000B3E0U;
    core::FunctionSnapshot raw_dispatcher;
    raw_dispatcher.key.entry = core::Address{code_space, dispatcher_entry};
    raw_dispatcher.name = "_guard_dispatch_icall";
    core::Instruction tail_jump;
    tail_jump.key.address = core::Address{code_space, 0x140003C7CU};
    tail_jump.mnemonic = "JMP";
    tail_jump.flow.kind = core::FlowKind::branch;
    const std::array<const core::Instruction*, 1> instruction_pointers{std::addressof(tail_jump)};
    core::DecodedInstruction decoded_jump;
    decoded_jump.address = tail_jump.key.address.offset;
    decoded_jump.mnemonic = "JMP";
    decoded_jump.pcode.push_back(
        core::PcodeOp{core::PcodeOpcode::branch, std::nullopt,
                      {core::StorageLocation{code_space.name(), dispatcher_entry, 8U}}});
    std::size_t decode_count{};

    const auto symbols = direct_callee_symbol_descriptions(
        instruction_pointers, code_space,
        [](core::Address) -> std::optional<core::FunctionSnapshot> { return std::nullopt; },
        [&](const core::Instruction& instruction) -> const core::DecodedInstruction* {
            ++decode_count;
            return instruction.key.address == tail_jump.key.address ? std::addressof(decoded_jump) : nullptr;
        },
        [&](core::Address target) {
            return project_function_identity_symbol_description(std::optional{raw_dispatcher}, target);
        });

    EXPECT_EQ(decode_count, 1U);
    ASSERT_EQ(symbols.size(), 1U);
    EXPECT_EQ(symbols.front().address, dispatcher_entry);
    EXPECT_EQ(symbols.front().name, "_guard_dispatch_icall");
    EXPECT_EQ(symbols.front().space, "ram");
    EXPECT_EQ(symbols.front().kind, recode::decompiler::SymbolKind::function);
}

/// Keeps conditional jumps out of call-return rewriting even when a conditional target is another function entry.
TEST(DecompilerServiceFlowProvider, RewritesOnlyUnconditionalDirectBranchesAsTailCalls) {
    EXPECT_TRUE(can_apply_direct_tail_call_override(core::FlowKind::branch));

    // A conditional target may coincide with a known function, but the fallthrough path means it remains Jcc.
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::conditional_branch));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::conditional_call));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::call));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::indirect_branch));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::indirect_call));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::return_op));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::none));
}

/// Restricts the CFG dispatcher call conversion to the named no-op target and an indirect unconditional JMP.
TEST(DecompilerServiceFlowProvider, RecognizesOnlyExactGuardDispatchNoopTransfers) {
    core::FunctionSnapshot target;
    target.name = "_guard_dispatch_icall_nop";
    core::Instruction transfer;
    transfer.mnemonic = "JMP qword ptr [0x14000C1E8]";
    transfer.flow.kind = core::FlowKind::indirect_branch;

    EXPECT_TRUE(is_guard_dispatch_noop_transfer(transfer, target));

    target.name = "guard_dispatch_lookalike";
    EXPECT_FALSE(is_guard_dispatch_noop_transfer(transfer, target));
    target.name = "_guard_dispatch_icall_nop";
    transfer.flow.kind = core::FlowKind::branch;
    EXPECT_FALSE(is_guard_dispatch_noop_transfer(transfer, target));
    transfer.flow.kind = core::FlowKind::indirect_branch;
    transfer.mnemonic = "CALL qword ptr [0x14000C1E8]";
    EXPECT_FALSE(is_guard_dispatch_noop_transfer(transfer, target));
}

/// Keeps small, straight-line indirect tail transfers call-shaped without borrowing a target function body.
TEST(DecompilerServiceFlowProvider, RecognizesBoundedStraightLineIndirectTailTransfers) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t entry = 0x1400012C0U;
    core::FunctionSnapshot root;
    root.key.entry = core::Address{code_space, entry};

    std::vector<core::Instruction> wrapper;
    const std::array<std::string_view, 8U> mnemonics{
        "MOV RAX,qword ptr [RCX + 0x10]", "MOV ECX,dword ptr [RAX]", "MOV qword ptr [RSP + -0x8],RBP",
        "LEA RSP,[RSP + -0x8]",         "LEA RBP,[0x1401c7040]",     "XCHG qword ptr [RSP],RBP",
        "LEA RSP,[RSP + 0x8]",          "JMP qword ptr [RSP + -0x8]"};
    const std::array<std::uint8_t, 8U> lengths{4U, 2U, 5U, 5U, 7U, 4U, 5U, 4U};
    std::uint64_t next_address = entry;
    for (std::size_t index = 0U; index < mnemonics.size(); ++index) {
        core::Instruction instruction;
        instruction.key.address = core::Address{code_space, next_address};
        instruction.mnemonic = mnemonics[index];
        instruction.length = lengths[index];
        if (index + 1U == mnemonics.size())
            instruction.flow.kind = core::FlowKind::indirect_branch;
        next_address += instruction.length;
        wrapper.push_back(std::move(instruction));
    }
    root.body.add(core::AddressRange{root.key.entry, core::Address{code_space, next_address - 1U}});
    EXPECT_TRUE(is_small_terminal_indirect_tail_transfer(root, wrapper, wrapper.back()));

    // GTA5 contains four-instruction wrappers that exchange the embedded target with the return address and
    // tail-jump through the stack. The complete body is 20 bytes; treating its single computed target as a
    // jump-table arm makes the native expansion append the callee body to this wrapper.
    core::FunctionSnapshot stack_exchange_wrapper;
    stack_exchange_wrapper.key.entry = core::Address{code_space, entry};
    const std::array<std::string_view, 4U> stack_exchange_mnemonics{
        "LEA RBP,[0x140ceb808]", "XCHG qword ptr [RSP],RBP", "LEA RSP,[RSP + 0x8]",
        "JMP qword ptr [RSP + -0x8]"};
    const std::array<std::uint8_t, 4U> stack_exchange_lengths{7U, 4U, 5U, 4U};
    std::vector<core::Instruction> stack_exchange_instructions;
    std::uint64_t stack_exchange_address = entry;
    for (std::size_t index = 0U; index < stack_exchange_mnemonics.size(); ++index) {
        core::Instruction instruction;
        instruction.key.address = core::Address{code_space, stack_exchange_address};
        instruction.mnemonic = stack_exchange_mnemonics[index];
        instruction.length = stack_exchange_lengths[index];
        if (index + 1U == stack_exchange_mnemonics.size())
            instruction.flow.kind = core::FlowKind::indirect_branch;
        stack_exchange_address += instruction.length;
        stack_exchange_instructions.push_back(std::move(instruction));
    }
    stack_exchange_wrapper.body.add(core::AddressRange{
        stack_exchange_wrapper.key.entry, core::Address{code_space, stack_exchange_address - 1U}});
    EXPECT_TRUE(is_small_terminal_indirect_tail_transfer(stack_exchange_wrapper, stack_exchange_instructions,
                                                         stack_exchange_instructions.back()));

    // Chunk-backed Listing keeps the mnemonic and operands in separate fields; the classifier must inspect the
    // operand text instead of assuming the opcode string contains the memory expression.
    auto separated_listing_fields = stack_exchange_instructions;
    separated_listing_fields.back().mnemonic = "JMP";
    separated_listing_fields.back().assembly = "qword ptr [RSP + -0x8]";
    EXPECT_TRUE(is_small_terminal_indirect_tail_transfer(stack_exchange_wrapper, separated_listing_fields,
                                                         separated_listing_fields.back()));

    auto branched_prefix = wrapper;
    branched_prefix.front().flow.kind = core::FlowKind::conditional_branch;
    EXPECT_FALSE(is_small_terminal_indirect_tail_transfer(root, branched_prefix, branched_prefix.back()));

    core::FunctionSnapshot oversized_root;
    oversized_root.key.entry = root.key.entry;
    oversized_root.body.add(core::AddressRange{oversized_root.key.entry,
                                               core::Address{code_space, entry + 80U}});
    EXPECT_FALSE(is_small_terminal_indirect_tail_transfer(oversized_root, wrapper, wrapper.back()));

    core::FunctionSnapshot virtual_stub;
    virtual_stub.key.entry = core::Address{code_space, entry};
    std::vector<core::Instruction> virtual_call(3U);
    const std::array<std::string_view, 3U> virtual_mnemonics{
        "MOV RAX,qword ptr [0x141d570b0]", "LEA RCX,[0x141d570b0]", "JMP qword ptr [RAX + 0x10]"};
    next_address = entry;
    for (std::size_t index = 0U; index < virtual_call.size(); ++index) {
        virtual_call[index].key.address = core::Address{code_space, next_address};
        virtual_call[index].mnemonic = virtual_mnemonics[index];
        virtual_call[index].length = 6U;
        if (index + 1U == virtual_call.size())
            virtual_call[index].flow.kind = core::FlowKind::indirect_branch;
        next_address += virtual_call[index].length;
    }
    virtual_stub.body.add(core::AddressRange{virtual_stub.key.entry,
                                             core::Address{code_space, next_address - 1U}});
    EXPECT_TRUE(is_small_terminal_indirect_tail_transfer(virtual_stub, virtual_call, virtual_call.back()));
}

/// Applies the same bounded indirect-tail call correction to exact child functions reached during root expansion.
TEST(DecompilerServiceFlowProvider, AppliesSmallIndirectTailOverrideToRecoveredChildFunction) {
    struct TemporaryDirectory final {
        std::filesystem::path path;
        ~TemporaryDirectory() {
            std::error_code error;
            std::filesystem::remove_all(path, error);
        }
    };
    TemporaryDirectory temporary_directory{
        std::filesystem::temp_directory_path() /
        ("recode-decompiler-child-indirect-tail-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))};
    std::filesystem::create_directories(temporary_directory.path);
    const core::ProjectId project_id{"decompiler-child-indirect-tail"};
    auto object_store = storage_objects::ObjectStore::open(temporary_directory.path / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    auto event_log = event_store::AppendOnlyLog::open(temporary_directory.path / "events.log");
    ASSERT_TRUE(event_log);
    storage::SqliteConnectionOptions connection_options;
    connection_options.memory_database = true;
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        "decompiler-child-indirect-tail", connection_options, *object_store, *event_log);
    ASSERT_TRUE(projection_store->open(project_id));
    auto query = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(
        project_id, projection_store, *object_store);
    auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
    auto coordinator = recode::runtime::projections::ProjectionCoordinator{
        *event_log, query, projection_store, bus};

    const core::AddressSpaceId ram{"ram"};
    constexpr std::uint64_t root_entry = 0x1000U;
    constexpr std::uint64_t child_entry = 0x1020U;
    constexpr std::uint64_t branch_address = child_entry + 7U;
    const core::CorrelationId correlation{"child-indirect-tail-publication"};
    core::FunctionSnapshot request_root;
    request_root.key = core::FunctionKey{core::EntityId{"child-indirect-tail-root"},
                                         core::Address{ram, root_entry}};
    request_root.name = "child_indirect_tail_root";
    request_root.source = "fixture";
    request_root.analysis_status = "ready";
    request_root.body.add(core::AddressRange{request_root.key.entry,
                                             core::Address{ram, root_entry + 2U}});

    core::FunctionSnapshot child;
    child.key = core::FunctionKey{core::EntityId{"child-indirect-tail-function"},
                                  core::Address{ram, child_entry}};
    child.name = "child_indirect_tail_function";
    child.source = "fixture";
    child.analysis_status = "ready";
    child.body.add(core::AddressRange{child.key.entry, core::Address{ram, child_entry + 12U}});
    child.instruction_starts = {child_entry, child_entry + 4U, branch_address};

    core::FunctionSnapshot overlapping_owner;
    overlapping_owner.key = core::FunctionKey{core::EntityId{"aaa-overlapping-owner"},
                                               core::Address{ram, child_entry - 0x10U}};
    overlapping_owner.name = "overlapping_owner";
    overlapping_owner.source = "fixture";
    overlapping_owner.analysis_status = "ready";
    overlapping_owner.body.add(core::AddressRange{overlapping_owner.key.entry,
                                                  core::Address{ram, child_entry + 0x80U}});

    const auto make_instruction = [&](std::string id, std::uint64_t address, std::uint8_t length,
                                      std::string mnemonic, core::FlowKind flow_kind) {
        core::Instruction instruction;
        instruction.key = core::InstructionKey{core::EntityId{std::move(id)}, core::Address{ram, address}};
        instruction.length = length;
        instruction.bytes = core::Bytes{std::vector<std::uint8_t>(length, 0x90U)};
        instruction.mnemonic = std::move(mnemonic);
        instruction.assembly = instruction.mnemonic;
        instruction.architecture = "x86";
        instruction.flow.kind = flow_kind;
        return instruction;
    };
    std::vector<core::Instruction> instructions;
    instructions.push_back(make_instruction("child-tail-lock", child_entry, 4U, "LOCK", core::FlowKind::none));
    instructions.push_back(make_instruction("child-tail-unlock", child_entry + 4U, 3U, "UNLOCK",
                                             core::FlowKind::none));
    instructions.push_back(make_instruction("child-tail-jump", branch_address, 6U,
                                             "JMP qword ptr [RSP + -0x8]", core::FlowKind::indirect_branch));
    constexpr std::uint64_t listing_scope_size = listing_storage::instruction_chunk_scope_size;
    const std::uint64_t listing_scope_start = root_entry - root_entry % listing_scope_size;
    const listing_storage::InstructionChunkHeader listing_header{
        ram, "child-tail-image", listing_scope_start, listing_scope_start + listing_scope_size - 1U,
        "fixture-decoder", "child-tail-producer", std::string(64U, 'a'),
        "child-tail-decoder-v1-" + std::string(64U, 'b')};
    auto listing_draft = listing_storage::publish_instruction_chunk(
        **object_store, project_id, listing_header, instructions,
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(listing_draft) << (listing_draft ? "" : listing_draft.error().message);
    std::vector<core::events::EventDraft> drafts;
    drafts.push_back(core::events::function_state_changed(project_id, request_root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, overlapping_owner, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, child, correlation));
    drafts.push_back(std::move(*listing_draft));
    const auto committed = coordinator.commit(project_id, drafts);
    ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);

    const auto first_owner = query->function_containing(core::Address{ram, branch_address});
    ASSERT_TRUE(first_owner);
    EXPECT_EQ(first_owner->key.entity.value(), overlapping_owner.key.entity.value());
    const auto most_specific_owner = most_specific_recovered_block_owner(query, core::Address{ram, branch_address});
    ASSERT_TRUE(most_specific_owner);
    EXPECT_EQ(most_specific_owner->function.key.entry, child.key.entry);
    EXPECT_EQ(most_specific_owner->range.start, child.key.entry);

    auto instruction_cache = std::make_shared<QueryInstructionSnapshotCache>(query);
    QueryFlowProvider provider{query, ram, request_root, {}, instruction_cache};
    provider.include_recovered_child_function(most_specific_owner->function);
    provider.include_recovered_child_function(most_specific_owner->function);
    const auto flow = provider.flow_at(root_entry);

    ASSERT_TRUE(flow);
    ASSERT_EQ(flow->flow_overrides.size(), 1U);
    EXPECT_EQ(flow->flow_overrides.front().address, branch_address);
    EXPECT_EQ(flow->flow_overrides.front().type, "callreturn");
    EXPECT_TRUE(flow->indirect_call_targets.empty());
    EXPECT_EQ(provider.statistics().small_terminal_indirect_tail_callreturn_count, 1U);
    EXPECT_EQ(provider.statistics().recovered_child_callreturn_override_count, 1U);
}

/// Keeps the complete small-body facts from one fallback scan so an imported wrapper remains a call edge.
TEST(DecompilerServiceFlowProvider, FallbackScanRetainsSmallBodyForIndirectTailClassification) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t entry = AdjacentFallthroughMemoryProvider::entry;
    core::FunctionSnapshot root;
    root.key.entry = core::Address{code_space, entry};
    root.analysis_status = "migrated";
    root.body.add(core::AddressRange{root.key.entry, core::Address{code_space, entry + 19U}});

    auto memory = std::make_shared<AdjacentFallthroughMemoryProvider>(32U);
    auto decoder = std::make_shared<SmallIndirectTailPcodeDecoder>();
    auto pcode = std::make_shared<ContractPcodeProvider>(decoder, memory, nullptr, nullptr, code_space);
    const auto scan = decode_function_transfer_candidates(root, pcode);

    ASSERT_TRUE(scan.complete);
    ASSERT_EQ(scan.decoded_instruction_count, 4U);
    ASSERT_EQ(scan.candidates.size(), 1U);
    ASSERT_EQ(scan.small_body_instructions.size(), 4U);
    EXPECT_EQ(scan.small_body_instructions.back().flow.kind, core::FlowKind::indirect_branch);
    EXPECT_TRUE(is_small_terminal_indirect_tail_transfer(root, scan.small_body_instructions,
                                                         scan.candidates.front()));
}

/// Uses fallback-decoded flow metadata when persisted listing rows omit the terminal BRANCHIND classification.
TEST(DecompilerServiceFlowProvider, UsesFallbackFlowForListedSmallIndirectTailWrapper) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t entry = AdjacentFallthroughMemoryProvider::entry;
    core::FunctionSnapshot root;
    root.key.entry = core::Address{code_space, entry};
    root.analysis_status = "migrated";
    root.body.add(core::AddressRange{root.key.entry, core::Address{code_space, entry + 19U}});

    auto memory = std::make_shared<AdjacentFallthroughMemoryProvider>(32U);
    auto decoder = std::make_shared<SmallIndirectTailPcodeDecoder>();
    auto pcode = std::make_shared<ContractPcodeProvider>(decoder, memory, nullptr, nullptr, code_space);
    const auto scan = decode_function_transfer_candidates(root, pcode);
    ASSERT_TRUE(scan.complete);
    ASSERT_EQ(scan.small_body_instructions.size(), 4U);
    ASSERT_EQ(scan.candidates.size(), 1U);

    auto listed_body = scan.small_body_instructions;
    listed_body.back().flow.kind = core::FlowKind::none;
    const auto& listed_branch = listed_body.back();
    EXPECT_FALSE(is_small_terminal_indirect_tail_transfer(root, listed_body, listed_branch));
    EXPECT_TRUE(is_small_terminal_indirect_tail_transfer_with_fallback(
        root, listed_body, scan.small_body_instructions, listed_branch));

    // A migrated instruction row can preserve an unconditional-jump label while losing its computed target. The
    // bounded decoder may repair that specific memory-indirect form when its P-code proves BRANCHIND.
    auto unresolved_memory_jump = listed_body;
    unresolved_memory_jump.back().flow.kind = core::FlowKind::branch;
    unresolved_memory_jump.back().flow.target.reset();
    EXPECT_TRUE(is_small_terminal_indirect_tail_transfer_with_fallback(
        root, unresolved_memory_jump, scan.small_body_instructions, unresolved_memory_jump.back()));

    // A direct jump with an exact destination is authoritative even if a fallback decoder could classify its bytes.
    auto resolved_direct_jump = listed_body;
    resolved_direct_jump.back().flow.kind = core::FlowKind::branch;
    resolved_direct_jump.back().flow.target = core::Address{code_space, entry + 0x100U};
    EXPECT_FALSE(is_small_terminal_indirect_tail_transfer_with_fallback(
        root, resolved_direct_jump, scan.small_body_instructions, resolved_direct_jump.back()));

    // Recover only an absent classification; an explicit conditional flow record must remain authoritative.
    auto conflicting_listing_body = listed_body;
    conflicting_listing_body.back().flow.kind = core::FlowKind::conditional_branch;
    EXPECT_FALSE(is_small_terminal_indirect_tail_transfer_with_fallback(
        root, conflicting_listing_body, scan.small_body_instructions, conflicting_listing_body.back()));
}

/// Allows CALL_RETURN only when every exact computed-jump edge names a compatible returning function outside the root.
TEST(DecompilerServiceFlowProvider, RequiresCompleteCompatibleIndirectTailTargets) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t root_entry = 0x140001290U;
    constexpr std::uint64_t branch_address = 0x1400012A2U;
    const std::array<std::uint64_t, 3> target_addresses{0x1400010E0U, 0x1400010F0U, 0x140001100U};

    core::FunctionSnapshot root;
    root.key.entry = core::Address{code_space, root_entry};
    root.body.add(core::AddressRange{core::Address{code_space, root_entry},
                                     core::Address{code_space, branch_address}});
    root.signature = core::FunctionSignature{};
    root.signature->return_type = core::DataTypeId{"type.test.uint"};

    core::Instruction branch;
    branch.key.address = core::Address{code_space, branch_address};
    branch.mnemonic = "JMP RAX";
    branch.flow.kind = core::FlowKind::indirect_branch;

    std::vector<core::Reference> references;
    std::vector<core::FunctionSnapshot> target_functions;
    for (const std::uint64_t target_address : target_addresses) {
        core::Reference reference;
        reference.source = branch.key.address;
        reference.target = core::Address{code_space, target_address};
        reference.kind = core::ReferenceKind::computed_jump;
        references.push_back(std::move(reference));

        core::FunctionSnapshot target;
        target.key.entry = core::Address{code_space, target_address};
        target.body.add(core::AddressRange{target.key.entry,
                                           core::Address{code_space, target_address + 2U}});
        target.signature = core::FunctionSignature{};
        target.signature->return_type = root.signature->return_type;
        target_functions.push_back(std::move(target));
    }

    EXPECT_TRUE(has_compatible_indirect_tail_targets(root, branch, references, target_functions, code_space));

    // An analyzer that missed any destination must not turn only a subset into a call-return edge.
    target_functions.pop_back();
    EXPECT_FALSE(has_compatible_indirect_tail_targets(root, branch, references, target_functions, code_space));
    target_functions.push_back(core::FunctionSnapshot{});
    target_functions.back().key.entry = core::Address{code_space, target_addresses.back()};
    target_functions.back().body.add(core::AddressRange{target_functions.back().key.entry,
                                                        core::Address{code_space, target_addresses.back() + 2U}});
    target_functions.back().signature = core::FunctionSignature{};
    target_functions.back().signature->return_type = core::DataTypeId{"type.test.pointer"};
    EXPECT_FALSE(has_compatible_indirect_tail_targets(root, branch, references, target_functions, code_space));

    // A branch that remains inside its function is a local switch edge, not a tail transfer.
    auto local_branch_references = references;
    local_branch_references.front().target = root.key.entry;
    EXPECT_FALSE(has_compatible_indirect_tail_targets(root, branch, local_branch_references, target_functions,
                                                      code_space));

    auto non_returning_root = root;
    non_returning_root.no_return = true;
    EXPECT_FALSE(has_compatible_indirect_tail_targets(non_returning_root, branch, references, target_functions,
                                                      code_space));
    auto non_indirect_branch = branch;
    non_indirect_branch.flow.kind = core::FlowKind::branch;
    EXPECT_FALSE(has_compatible_indirect_tail_targets(root, non_indirect_branch, references, target_functions,
                                                      code_space));
}

/// Recovers an exact bounded function-pointer table only when its mask and loaded pointer reach one indirect jump.
TEST(DecompilerServiceFlowProvider, IdentifiesMaskedIndexedFunctionPointerTables) {
    constexpr std::uint64_t table_base = 0x140013A00U;
    constexpr std::uint64_t branch_address = 0x1400012A2U;
    const core::StorageLocation table_base_register{"register", 0x08U, 8U};
    const core::StorageLocation selector_register{"register", 0x00U, 4U};
    const core::StorageLocation scaled_selector{"unique", 0x100U, 8U};
    const core::StorageLocation indexed_address{"unique", 0x108U, 8U};
    const core::StorageLocation loaded_target{"unique", 0x110U, 8U};

    core::DecodedInstruction table_base_instruction;
    table_base_instruction.address = 0x140001292U;
    table_base_instruction.mnemonic = "LEA";
    table_base_instruction.assembly = "LEA RCX,[callback_table]";
    table_base_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::copy, table_base_register,
                                                         {core::StorageLocation{"const", table_base, 8U}}});

    core::DecodedInstruction selector_mask_instruction;
    selector_mask_instruction.address = 0x140001299U;
    selector_mask_instruction.mnemonic = "AND EAX,0x3";
    selector_mask_instruction.pcode.push_back(core::PcodeOp{
        core::PcodeOpcode::int_and, selector_register,
        {selector_register, core::StorageLocation{"const", 3U, 4U}}});

    core::DecodedInstruction indexed_load_instruction;
    indexed_load_instruction.address = 0x14000129CU;
    indexed_load_instruction.mnemonic = "MOV RAX,[RCX+RAX*8]";
    indexed_load_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::int_mult, scaled_selector,
                                                           {selector_register, core::StorageLocation{"const", 8U, 8U}}});
    indexed_load_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::int_add, indexed_address,
                                                           {table_base_register, scaled_selector}});
    indexed_load_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::load, loaded_target, {indexed_address},
                                                           core::AddressSpaceId{"ram"}});
    indexed_load_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::copy,
                                                           core::StorageLocation{"register", 0x00U, 8U},
                                                           {loaded_target}});

    core::DecodedInstruction indirect_jump;
    indirect_jump.address = branch_address;
    indirect_jump.mnemonic = "JMP RAX";
    indirect_jump.pcode.push_back(core::PcodeOp{core::PcodeOpcode::branch_ind, std::nullopt,
                                                {core::StorageLocation{"register", 0x00U, 8U}}});

    const std::array instructions{table_base_instruction, selector_mask_instruction, indexed_load_instruction,
                                  indirect_jump};
    const auto table = identify_indexed_function_pointer_table(instructions);

    ASSERT_TRUE(table);
    EXPECT_EQ(table->base_address, table_base);
    EXPECT_EQ(table->entry_count, 4U);
    EXPECT_EQ(table->branch_address, branch_address);
    EXPECT_EQ(table->branch_mnemonic, "JMP RAX");

    auto unrelated_mask = selector_mask_instruction;
    unrelated_mask.pcode.front().output = core::StorageLocation{"register", 0x20U, 4U};
    const std::array missing_selector_dependency{table_base_instruction, unrelated_mask, indexed_load_instruction,
                                                 indirect_jump};
    EXPECT_FALSE(identify_indexed_function_pointer_table(missing_selector_dependency));

    // Stored low-p-code snapshots can omit flow metadata, but an ordinary BRANCH is still not an indirect jump.
    auto ordinary_branch = indirect_jump;
    ordinary_branch.pcode.front().opcode = core::PcodeOpcode::branch;
    const std::array direct_branch{table_base_instruction, selector_mask_instruction, indexed_load_instruction,
                                   ordinary_branch};
    EXPECT_FALSE(identify_indexed_function_pointer_table(direct_branch));
}

/// Keeps statically addressed indirect-branch operands dynamic so read-only folding cannot turn pointer cells into constants.
TEST(DecompilerServiceMemoryProvider, IdentifiesIndirectBranchStorageSlots) {
    const core::AddressSpaceId code_space{"ram"};
    core::Instruction first_jump;
    first_jump.flow.kind = core::FlowKind::indirect_branch;
    first_jump.flow.indirect_target = core::StorageLocation{"ram", 0x14000C1E8U, 8U};
    core::Instruction duplicate_jump;
    duplicate_jump.flow.kind = core::FlowKind::indirect_branch;
    duplicate_jump.flow.indirect_target = core::StorageLocation{"ram", 0x14000C170U, 8U};
    core::Instruction repeated_jump;
    repeated_jump.flow.kind = core::FlowKind::indirect_branch;
    repeated_jump.flow.indirect_target = core::StorageLocation{"ram", 0x14000C1E8U, 8U};
    core::Instruction direct_branch;
    direct_branch.flow.kind = core::FlowKind::branch;
    direct_branch.flow.indirect_target = core::StorageLocation{"ram", 0x14000C100U, 8U};
    core::Instruction register_jump;
    register_jump.flow.kind = core::FlowKind::indirect_branch;
    register_jump.flow.indirect_target = core::StorageLocation{"register", 0x80U, 8U};
    core::Instruction unresolved_jump;
    unresolved_jump.flow.kind = core::FlowKind::indirect_branch;
    core::Instruction pcode_only_jump;
    pcode_only_jump.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::branch_ind, std::nullopt, {core::StorageLocation{"ram", 0x14000C1A0U, 8U}}});
    core::Instruction persisted_jump;
    persisted_jump.flow.kind = core::FlowKind::indirect_branch;
    core::DecodedInstruction decoded_jump;
    decoded_jump.flow.kind = core::FlowKind::indirect_branch;
    decoded_jump.flow.target = core::StorageLocation{"ram", 0x14000C1B0U, 8U};
    decoded_jump.pcode.push_back(
        core::PcodeOp{core::PcodeOpcode::branch_ind, std::nullopt, {core::StorageLocation{"ram", 0x14000C1B0U, 8U}}});
    const auto redecoded_jump = core::materialize_decoded_instruction(
        decoded_jump, core::Address{code_space, 0x140008A4FU});

    const std::array instructions{first_jump, duplicate_jump, repeated_jump, direct_branch, register_jump,
                                  unresolved_jump, pcode_only_jump, persisted_jump, redecoded_jump};
    EXPECT_EQ(identify_indirect_branch_storage_slots(instructions, code_space),
              (std::vector<std::uint64_t>{0x14000C170U, 0x14000C1A0U, 0x14000C1B0U, 0x14000C1E8U}));
}

} // namespace recode::services::decompiler::tests
