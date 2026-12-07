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
import recode.decompiler;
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

/// Supplies one bounded image window containing a root, nested unowned tail stubs, a recovered helper, and an epilogue.
/// The window is deliberately tiny so native range recovery cannot accidentally scan unrelated project data.
class TailStubChainMemoryProvider final : public core::contracts::IMemoryProvider {
public:
    /// Root function entry whose single in-body jump enters an unowned setup stub.
    static constexpr std::uint64_t root_entry = 0x5000U;
    /// Unowned compiler-generated block that forwards control to the indirect-call helper.
    static constexpr std::uint64_t stub_entry = 0x5100U;
    /// Exact child function entry whose discontiguous body performs an indirect call and leaves through a tail stub.
    static constexpr std::uint64_t helper_entry = 0x5200U;
    /// Offcut instruction range owned by the helper but separated from its entry body.
    static constexpr std::uint64_t helper_offcut_entry = 0x5280U;
    /// Second unowned compiler-generated block between the setup stub and the exact helper function.
    static constexpr std::uint64_t nested_stub_entry = 0x5150U;
    /// Exact function entry used as the helper's shared return/cleanup continuation.
    static constexpr std::uint64_t epilogue_entry = 0x5400U;
    /// Unowned RET continuation reached by a conditional edge inside the exact helper's offcut body range.
    static constexpr std::uint64_t nested_continuation_entry = 0x5250U;
    /// Root whose conditional edge enters the exact helper and exercises nested continuation recovery.
    static constexpr std::uint64_t nested_continuation_root_entry = 0x5230U;
    /// Root whose exact child contains a non-terminal JMP to another local function.
    static constexpr std::uint64_t nested_direct_call_root_entry = 0x5500U;
    /// Unowned conditional block between the root and exact nested child.
    static constexpr std::uint64_t nested_direct_call_stub_entry = 0x5520U;
    /// Discontiguous exact child whose offcut block ends in a local direct tail call.
    static constexpr std::uint64_t nested_direct_call_child_entry = 0x5580U;
    /// Offcut block within the nested direct-call child, with instructions after its tail-call block.
    static constexpr std::uint64_t nested_direct_call_child_offcut_entry = 0x55A0U;
    /// Exact local callee reached from the child's non-terminal tail-call block.
    static constexpr std::uint64_t nested_direct_call_callee_entry = 0x5680U;
    /// Unowned conditional continuation that makes the root's first decompilation report a missing edge.
    static constexpr std::uint64_t nested_direct_call_continuation_entry = 0x55C0U;
    /// Second root whose terminal direct branch reaches the compiler stack-relay fixture.
    static constexpr std::uint64_t stack_relay_root_entry = 0x5300U;
    /// Unowned terminal trampoline with the verified `LEA RSP,+8; JMP [RSP-8]` sequence.
    static constexpr std::uint64_t stack_relay_stub_entry = 0x5350U;
    /// Large root with an out-of-body JMP in a non-terminal body block.
    static constexpr std::uint64_t owned_boundary_root_entry = 0x5700U;
    /// In-body return reached by the root's conditional edge.
    static constexpr std::uint64_t owned_boundary_root_return_entry = owned_boundary_root_entry + 24U;
    /// Canonical entry of the first owner of the recovered code fragment.
    static constexpr std::uint64_t owned_boundary_first_owner_entry = 0x5720U;
    /// Canonical entry of the second owner reached by fragment fallthrough.
    static constexpr std::uint64_t owned_boundary_second_owner_entry = 0x5740U;
    /// First owner's offcut fragment starts with a direct call.
    static constexpr std::uint64_t owned_boundary_first_fragment_entry = 0x5800U;
    /// Second owner's offcut fragment ends in a direct tail call.
    static constexpr std::uint64_t owned_boundary_second_fragment_entry = 0x5805U;
    /// Local target called from the first recovered fragment.
    static constexpr std::uint64_t owned_boundary_first_callee_entry = 0x5820U;
    /// Local target tail-called from the second recovered fragment.
    static constexpr std::uint64_t owned_boundary_second_callee_entry = 0x5830U;
    /// Root used to verify the cross-edge candidate attempt budget.
    static constexpr std::uint64_t branch_budget_root_entry = 0x5900U;
    /// Number of distinct unresolved conditional targets in the attempt-budget fixture.
    static constexpr std::size_t branch_budget_candidate_count = 17U;
    /// First unresolved target; targets advance by 16 bytes to stay disjoint.
    static constexpr std::uint64_t branch_budget_target_base = 0x5A00U;
    /// Migrated root with a truncated UNKNOWN listing row and a complete direct JMP in the byte-backed decoder.
    static constexpr std::uint64_t migrated_partial_root_entry = 0x5B20U;
    /// Migrated root whose persisted listing has an exact terminal stack relay and an empty instruction-start index.
    static constexpr std::uint64_t migrated_stack_relay_root_entry = 0x5C20U;

    /// Returns bytes only inside the small address window that contains this fixture's discontiguous code ranges.
    /// @param address First address requested; it must be in the RAM code space and inside the fixture window.
    /// @param size Number of bytes requested; zero-length and out-of-range reads are rejected.
    /// @return Synthetic NOP-filled bytes for an allowed range, or a resource error for any other read.
    [[nodiscard]] core::Result<core::Bytes> read(core::Address address, std::size_t size) const override {
        constexpr std::uint64_t maximum_instruction_lookahead = 15U;
        constexpr std::uint64_t final_mapped_byte =
            migrated_stack_relay_root_entry + 5U + maximum_instruction_lookahead;
        if (address.space.name() != "ram" || size == 0U || address.offset > final_mapped_byte ||
            size - 1U > final_mapped_byte - address.offset)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Tail-stub fixture read escaped its bounded image"));
        const auto last = address.offset + static_cast<std::uint64_t>(size - 1U);
        const bool in_fixture_window = address.offset >= root_entry && last <= final_mapped_byte;
        if (!in_fixture_window)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Tail-stub fixture read escaped its bounded code window"));
        return core::Bytes{std::vector<std::uint8_t>(size, 0x90U)};
    }

    /// Returns no mapped region because the fixture uses explicit body ownership and bounded reads only.
    /// @param address Address whose optional mapped-region metadata was requested.
    /// @return No region; fixture instructions are served directly by read().
    [[nodiscard]] std::optional<core::MemoryRegion> region_at(core::Address address) const override {
        static_cast<void>(address);
        return std::nullopt;
    }

    /// Returns no global region list so the test cannot trigger broad image enumeration.
    /// @return An empty region collection.
    [[nodiscard]] std::vector<core::MemoryRegion> regions() const override { return {}; }
};

/// Decodes a nested tail chain while preserving its exact direct and indirect control-flow edges.
class TailStubChainPcodeDecoder final : public core::contracts::IPCodeDecoder {
public:
    /// Returns a stable decoder identity so persisted fixture instructions cannot alias production decoders.
    /// @return A versioned fingerprint unique to this synthetic tail-stub instruction set.
    [[nodiscard]] core::Result<std::string> configuration_fingerprint() const override {
        return std::string{"tail-stub-chain-decoder-v1"};
    }

    /// Decodes one root, stub, helper, offcut, or epilogue instruction and preserves each branch target for recovery.
    /// @param request Decode address and architecture request; only the four fixture ranges are accepted.
    /// @return The requested decoded instruction, or an unsupported error for any unexpected address.
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode(const core::contracts::DecodeRequest& request) const override {
        if (request.address.space.name() != "ram")
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Tail-stub decoder expects RAM code"));
        core::DecodedInstruction decoded;
        decoded.address = request.address.offset;
        decoded.is_x86 = true;
        if (request.address.offset == TailStubChainMemoryProvider::root_entry ||
            request.address.offset == TailStubChainMemoryProvider::stub_entry ||
            request.address.offset == TailStubChainMemoryProvider::stack_relay_root_entry ||
            request.address.offset == TailStubChainMemoryProvider::migrated_partial_root_entry) {
            const bool is_root = request.address.offset == TailStubChainMemoryProvider::root_entry;
            const bool is_stack_relay_root =
                request.address.offset == TailStubChainMemoryProvider::stack_relay_root_entry;
            const bool is_migrated_partial_root =
                request.address.offset == TailStubChainMemoryProvider::migrated_partial_root_entry;
            const auto target = is_root ? TailStubChainMemoryProvider::stub_entry
                               : is_stack_relay_root ? TailStubChainMemoryProvider::stack_relay_stub_entry
                               : is_migrated_partial_root ? TailStubChainMemoryProvider::helper_entry
                                                     : TailStubChainMemoryProvider::nested_stub_entry;
            const auto displacement = static_cast<std::uint32_t>(target - (request.address.offset + 5U));
            decoded.length = 5U;
            decoded.bytes = {0xE9U, static_cast<std::uint8_t>(displacement & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 8U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 16U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 24U) & 0xFFU)};
            decoded.mnemonic = is_stack_relay_root ? "JMP stack-relay stub"
                               : is_root           ? "JMP tail setup stub"
                               : is_migrated_partial_root ? "JMP exact migrated child"
                                                         : "JMP indirect-call helper";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::branch;
            decoded.flow.target = core::StorageLocation{"ram", target, 8U};
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::branch, std::nullopt, {core::StorageLocation{"ram", target, 8U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::stack_relay_stub_entry) {
            decoded.length = 5U;
            decoded.bytes = {0x48U, 0x8DU, 0x64U, 0x24U, 0x08U};
            decoded.mnemonic = "LEA RSP,[RSP + 0x8]";
            decoded.assembly = decoded.mnemonic;
            const core::StorageLocation stack_pointer{"register", 0x20U, 8U};
            const core::StorageLocation temporary{"unique", 0xA100U, 8U};
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::int_add, temporary,
                {core::StorageLocation{"const", 8U, 8U}, stack_pointer}});
            decoded.pcode.push_back(core::PcodeOp{core::PcodeOpcode::copy, stack_pointer, {temporary}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::migrated_stack_relay_root_entry) {
            decoded.length = 5U;
            decoded.bytes = {0x48U, 0x8DU, 0x64U, 0x24U, 0x08U};
            decoded.mnemonic = "LEA RSP,[RSP + 0x8]";
            decoded.assembly = decoded.mnemonic;
            const core::StorageLocation stack_pointer{"register", 0x20U, 8U};
            const core::StorageLocation temporary{"unique", 0xA105U, 8U};
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::int_add, temporary,
                {core::StorageLocation{"const", 8U, 8U}, stack_pointer}});
            decoded.pcode.push_back(core::PcodeOp{core::PcodeOpcode::copy, stack_pointer, {temporary}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::migrated_stack_relay_root_entry + 5U) {
            decoded.length = 4U;
            decoded.bytes = {0xFFU, 0x64U, 0x24U, 0xF8U};
            decoded.mnemonic = "JMP qword ptr [RSP - 0x8]";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::indirect_branch;
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::branch_ind, std::nullopt, {core::StorageLocation{"register", 0U, 8U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::stack_relay_stub_entry + 5U) {
            decoded.length = 4U;
            decoded.bytes = {0xFFU, 0x64U, 0x24U, 0xF8U};
            decoded.mnemonic = "JMP qword ptr [RSP - 0x8]";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::indirect_branch;
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::branch_ind, std::nullopt, {core::StorageLocation{"register", 0U, 8U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::nested_continuation_root_entry) {
            constexpr std::uint64_t target = TailStubChainMemoryProvider::helper_entry;
            const auto displacement = static_cast<std::int8_t>(
                static_cast<std::int64_t>(target) - static_cast<std::int64_t>(request.address.offset + 2U));
            decoded.length = 2U;
            decoded.bytes = {0x74U, static_cast<std::uint8_t>(displacement)};
            decoded.mnemonic = "JZ exact continuation helper";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::conditional_branch;
            decoded.flow.target = core::StorageLocation{"ram", target, 8U};
            decoded.flow.has_fallthrough = true;
            const core::StorageLocation condition{"unique", 0xA103U, 1U};
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::int_equal, condition,
                {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 0U, 4U}}});
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::cbranch, std::nullopt,
                {core::StorageLocation{"ram", target, 8U}, condition}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::nested_direct_call_root_entry) {
            constexpr std::uint64_t target = TailStubChainMemoryProvider::nested_direct_call_stub_entry;
            const auto displacement = static_cast<std::int8_t>(
                static_cast<std::int64_t>(target) - static_cast<std::int64_t>(request.address.offset + 2U));
            decoded.length = 2U;
            decoded.bytes = {0x74U, static_cast<std::uint8_t>(displacement)};
            decoded.mnemonic = "JZ unowned stub for exact child";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::conditional_branch;
            decoded.flow.target = core::StorageLocation{"ram", target, 8U};
            decoded.flow.has_fallthrough = true;
            const core::StorageLocation condition{"unique", 0xA104U, 1U};
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::int_equal, condition,
                {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 0U, 4U}}});
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::cbranch, std::nullopt,
                {core::StorageLocation{"ram", target, 8U}, condition}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::nested_direct_call_stub_entry) {
            constexpr std::uint64_t target = TailStubChainMemoryProvider::nested_direct_call_child_entry;
            const auto displacement = static_cast<std::int8_t>(
                static_cast<std::int64_t>(target) - static_cast<std::int64_t>(request.address.offset + 2U));
            decoded.length = 2U;
            decoded.bytes = {0x74U, static_cast<std::uint8_t>(displacement)};
            decoded.mnemonic = "JZ exact nested child";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::conditional_branch;
            decoded.flow.target = core::StorageLocation{"ram", target, 8U};
            decoded.flow.has_fallthrough = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::cbranch, std::nullopt,
                {core::StorageLocation{"ram", target, 8U}, core::StorageLocation{"unique", 0xA106U, 1U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::nested_direct_call_child_entry) {
            constexpr std::uint64_t target = TailStubChainMemoryProvider::nested_direct_call_child_offcut_entry;
            const auto displacement = static_cast<std::uint32_t>(target - (request.address.offset + 5U));
            decoded.length = 5U;
            decoded.bytes = {0xE9U, static_cast<std::uint8_t>(displacement & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 8U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 16U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 24U) & 0xFFU)};
            decoded.mnemonic = "JMP nested direct-call offcut";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::branch;
            decoded.flow.target = core::StorageLocation{"ram", target, 8U};
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::branch, std::nullopt, {core::StorageLocation{"ram", target, 8U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::owned_boundary_root_entry) {
            constexpr std::uint64_t target = TailStubChainMemoryProvider::owned_boundary_root_return_entry;
            const auto displacement = static_cast<std::int8_t>(
                static_cast<std::int64_t>(target) - static_cast<std::int64_t>(request.address.offset + 2U));
            decoded.length = 2U;
            decoded.bytes = {0x74U, static_cast<std::uint8_t>(displacement)};
            decoded.mnemonic = "JZ in-body return";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::conditional_branch;
            decoded.flow.target = core::StorageLocation{"ram", target, 8U};
            decoded.flow.has_fallthrough = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::int_equal, core::StorageLocation{"unique", 0xA107U, 1U},
                {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 0U, 4U}}});
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::cbranch, std::nullopt,
                {core::StorageLocation{"ram", target, 8U}, core::StorageLocation{"unique", 0xA107U, 1U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::owned_boundary_root_entry + 2U) {
            constexpr std::uint64_t target = TailStubChainMemoryProvider::owned_boundary_first_fragment_entry;
            const auto displacement = static_cast<std::uint32_t>(target - (request.address.offset + 5U));
            decoded.length = 5U;
            decoded.bytes = {0xE9U, static_cast<std::uint8_t>(displacement & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 8U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 16U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 24U) & 0xFFU)};
            decoded.mnemonic = "JMP first owned offcut";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::branch;
            decoded.flow.target = core::StorageLocation{"ram", target, 8U};
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::branch, std::nullopt, {core::StorageLocation{"ram", target, 8U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::owned_boundary_first_fragment_entry) {
            constexpr std::uint64_t target = TailStubChainMemoryProvider::owned_boundary_first_callee_entry;
            const auto displacement = static_cast<std::uint32_t>(target - (request.address.offset + 5U));
            decoded.length = 5U;
            decoded.bytes = {0xE8U, static_cast<std::uint8_t>(displacement & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 8U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 16U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 24U) & 0xFFU)};
            decoded.mnemonic = "CALL first owned-boundary callee";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::call;
            decoded.flow.target = core::StorageLocation{"ram", target, 8U};
            decoded.flow.has_fallthrough = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::call, std::nullopt, {core::StorageLocation{"ram", target, 8U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::owned_boundary_second_fragment_entry) {
            constexpr std::uint64_t target = TailStubChainMemoryProvider::owned_boundary_second_callee_entry;
            const auto displacement = static_cast<std::uint32_t>(target - (request.address.offset + 5U));
            decoded.length = 5U;
            decoded.bytes = {0xE9U, static_cast<std::uint8_t>(displacement & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 8U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 16U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 24U) & 0xFFU)};
            decoded.mnemonic = "JMP second owned-boundary callee";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::branch;
            decoded.flow.target = core::StorageLocation{"ram", target, 8U};
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::branch, std::nullopt, {core::StorageLocation{"ram", target, 8U}}});
            return decoded;
        }
        if (request.address.offset >= TailStubChainMemoryProvider::branch_budget_root_entry &&
            request.address.offset < TailStubChainMemoryProvider::branch_budget_root_entry +
                                         TailStubChainMemoryProvider::branch_budget_candidate_count * 6U &&
            (request.address.offset - TailStubChainMemoryProvider::branch_budget_root_entry) % 6U == 0U) {
            const auto index = static_cast<std::size_t>(
                (request.address.offset - TailStubChainMemoryProvider::branch_budget_root_entry) / 6U);
            const std::uint64_t target = TailStubChainMemoryProvider::branch_budget_target_base + index * 0x10U;
            const auto displacement = static_cast<std::uint32_t>(target - (request.address.offset + 6U));
            decoded.length = 6U;
            decoded.bytes = {0x0FU, 0x84U, static_cast<std::uint8_t>(displacement & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 8U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 16U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 24U) & 0xFFU)};
            decoded.mnemonic = "JZ unresolved cross-edge budget target";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::conditional_branch;
            decoded.flow.target = core::StorageLocation{"ram", target, 8U};
            decoded.flow.has_fallthrough = true;
            const auto condition = core::StorageLocation{"unique", 0xB000U + index, 1U};
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::int_equal, condition,
                {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 0U, 4U}}});
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::cbranch, std::nullopt,
                {core::StorageLocation{"ram", target, 8U}, condition}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::nested_direct_call_root_entry + 2U ||
            request.address.offset == TailStubChainMemoryProvider::nested_direct_call_stub_entry + 2U ||
            request.address.offset == TailStubChainMemoryProvider::owned_boundary_root_return_entry ||
            request.address.offset == TailStubChainMemoryProvider::owned_boundary_first_owner_entry ||
            request.address.offset == TailStubChainMemoryProvider::owned_boundary_second_owner_entry ||
            request.address.offset == TailStubChainMemoryProvider::owned_boundary_first_callee_entry ||
            request.address.offset == TailStubChainMemoryProvider::owned_boundary_second_callee_entry ||
            request.address.offset == TailStubChainMemoryProvider::branch_budget_root_entry +
                                          TailStubChainMemoryProvider::branch_budget_candidate_count * 6U ||
            request.address.offset == TailStubChainMemoryProvider::nested_direct_call_child_offcut_entry + 9U ||
            request.address.offset == TailStubChainMemoryProvider::nested_direct_call_callee_entry ||
            request.address.offset == TailStubChainMemoryProvider::nested_direct_call_continuation_entry) {
            decoded.length = 1U;
            decoded.bytes = {0xC3U};
            decoded.mnemonic = "RET nested direct-call fixture";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::return_op;
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::nested_direct_call_child_offcut_entry) {
            constexpr std::uint64_t target =
                TailStubChainMemoryProvider::nested_direct_call_continuation_entry;
            const auto displacement = static_cast<std::int8_t>(
                static_cast<std::int64_t>(target) - static_cast<std::int64_t>(request.address.offset + 2U));
            decoded.length = 2U;
            decoded.bytes = {0x74U, static_cast<std::uint8_t>(displacement)};
            decoded.mnemonic = "JZ unowned nested continuation";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::conditional_branch;
            decoded.flow.target = core::StorageLocation{"ram", target, 8U};
            decoded.flow.has_fallthrough = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::cbranch, std::nullopt,
                {core::StorageLocation{"ram", target, 8U}, core::StorageLocation{"unique", 0xA105U, 1U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::nested_direct_call_child_offcut_entry + 2U ||
            request.address.offset == TailStubChainMemoryProvider::nested_direct_call_child_offcut_entry + 8U) {
            decoded.length = 1U;
            decoded.bytes = {0x90U};
            decoded.mnemonic = "NOP nested direct-call fixture";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.has_fallthrough = true;
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::nested_direct_call_child_offcut_entry + 3U) {
            constexpr std::uint64_t target = TailStubChainMemoryProvider::nested_direct_call_callee_entry;
            const auto displacement = static_cast<std::uint32_t>(target - (request.address.offset + 5U));
            decoded.length = 5U;
            decoded.bytes = {0xE9U, static_cast<std::uint8_t>(displacement & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 8U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 16U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 24U) & 0xFFU)};
            decoded.mnemonic = "JMP exact nested local callee";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::branch;
            decoded.flow.target = core::StorageLocation{"ram", target, 8U};
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::branch, std::nullopt, {core::StorageLocation{"ram", target, 8U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::helper_entry) {
            decoded.length = 3U;
            decoded.bytes = {0xFFU, 0x50U, 0xA0U};
            decoded.mnemonic = "CALL qword ptr [RAX + 0xA0]";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::indirect_call;
            decoded.flow.has_fallthrough = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::call_ind, std::nullopt, {core::StorageLocation{"register", 0U, 8U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::helper_entry + 3U) {
            decoded.length = 1U;
            decoded.bytes = {0x90U};
            decoded.mnemonic = "NOP";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.has_fallthrough = true;
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::helper_entry + 4U) {
            constexpr std::uint64_t target = TailStubChainMemoryProvider::epilogue_entry;
            const auto displacement = static_cast<std::uint32_t>(target - (request.address.offset + 5U));
            decoded.length = 5U;
            decoded.bytes = {0xE9U, static_cast<std::uint8_t>(displacement & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 8U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 16U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 24U) & 0xFFU)};
            decoded.mnemonic = "JMP shared epilogue";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::branch;
            decoded.flow.target = core::StorageLocation{"ram", target, 8U};
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::branch, std::nullopt, {core::StorageLocation{"ram", target, 8U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::helper_offcut_entry) {
            constexpr std::uint64_t target = TailStubChainMemoryProvider::nested_continuation_entry;
            decoded.length = 2U;
            decoded.bytes = {0x74U, 0xCEU};
            decoded.mnemonic = "JZ helper continuation";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::conditional_branch;
            decoded.flow.target = core::StorageLocation{"ram", target, 8U};
            decoded.flow.has_fallthrough = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::cbranch, std::nullopt,
                {core::StorageLocation{"ram", target, 8U}, core::StorageLocation{"unique", 0xA102U, 1U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::nested_continuation_entry) {
            decoded.length = 1U;
            decoded.bytes = {0xC3U};
            decoded.mnemonic = "RET nested continuation";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::return_op;
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::nested_continuation_root_entry + 2U) {
            decoded.length = 1U;
            decoded.bytes = {0xC3U};
            decoded.mnemonic = "RET nested continuation root";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::return_op;
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::nested_stub_entry) {
            constexpr std::uint64_t target = TailStubChainMemoryProvider::helper_entry;
            const auto displacement = static_cast<std::uint32_t>(target - (request.address.offset + 5U));
            decoded.length = 5U;
            decoded.bytes = {0xE9U, static_cast<std::uint8_t>(displacement & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 8U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 16U) & 0xFFU),
                             static_cast<std::uint8_t>((displacement >> 24U) & 0xFFU)};
            decoded.mnemonic = "JMP exact indirect-call helper";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::branch;
            decoded.flow.target = core::StorageLocation{"ram", target, 8U};
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::branch, std::nullopt, {core::StorageLocation{"ram", target, 8U}}});
            return decoded;
        }
        if (request.address.offset == TailStubChainMemoryProvider::epilogue_entry) {
            decoded.length = 1U;
            decoded.bytes = {0xC3U};
            decoded.mnemonic = "RET";
            decoded.assembly = decoded.mnemonic;
            decoded.flow.kind = core::FlowKind::return_op;
            decoded.flow.has_fallthrough = false;
            decoded.flow.terminal = true;
            decoded.pcode.push_back(core::PcodeOp{
                core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
            return decoded;
        }
        return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                 "Tail-stub decoder escaped the four fixture code ranges"));
    }

    /// Returns an empty batch because this regression exercises the single-instruction recovery contract.
    /// @param request Batch decode request, which is intentionally not used by this fixture.
    /// @param context Operation context, which is intentionally not used by this fixture.
    /// @return An empty batch result.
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

/// Publishes a clearly labeled compile-only source body when an imported local function has no body ranges.
TEST(DecompilerServiceProvider, BodylessFunctionProducesCompileOnlySourceFallback) {
    core::contracts::DecompileRequest request;
    request.function.key.entity = core::EntityId{"bodyless-function"};
    request.function.key.entry = core::Address{core::AddressSpaceId{"ram"}, 0x8000U};
    request.function.name = "bodyless_function";
    request.read_revision = core::Revision{7U};

    DecompilerService service({}, nullptr, nullptr);
    const auto result = service.decompile_now(request);

    ASSERT_TRUE(result.has_value())
        << (result.has_value() || result.error().message.empty() ? "decompilation failed" : result.error().message);
    EXPECT_EQ(result->status, core::DecompilationStatus::complete);
    EXPECT_EQ(result->function.entity, request.function.key.entity);
    EXPECT_EQ(result->read_revision, request.read_revision);
    EXPECT_TRUE(result->raw_instructions.empty());
    EXPECT_NE(result->c_source.find("Compile-only fallback"), std::string::npos) << result->c_source;
    EXPECT_NE(result->c_source.find("void bodyless_function(void)"), std::string::npos) << result->c_source;
    ASSERT_EQ(result->diagnostics.size(), 1U);
    EXPECT_EQ(result->diagnostics.front().code, core::DiagnosticCode::unsupported);
}

/// Keeps readonly vector constants eligible for stack-array recovery without folding unrelated dispatch tables.
TEST(DecompilerServiceMemoryProvider, SelectsReadonlyVectorCopiedIntoStackStorage) {
    auto architecture = recode::decompiler::make_x86_64_architecture();
    const auto stack_pointer = std::ranges::find(architecture.registers, "RSP", &recode::decompiler::RegisterDescription::name);
    const auto data_pointer = std::ranges::find(architecture.registers, "RDX", &recode::decompiler::RegisterDescription::name);
    ASSERT_NE(stack_pointer, architecture.registers.end());
    ASSERT_NE(data_pointer, architecture.registers.end());

    const core::StorageLocation vector_value{"register", 0x200U, 16U};
    const core::StorageLocation unrelated_value{"register", 0x220U, 8U};
    const core::StorageLocation stack_address{"unique", 0x100U, 8U};
    std::vector<core::Instruction> instructions(3U);
    instructions[0].pcode.operations.push_back(
        core::PcodeOp{core::PcodeOpcode::copy, vector_value, {core::StorageLocation{"ram", 0x4000U, 16U}}});
    instructions[1].pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::int_add, stack_address,
        {stack_pointer->location, core::StorageLocation{"const", 0xFFFFFFFFFFFFFFC0ULL, 8U}}});
    instructions[1].pcode.operations.push_back(
        core::PcodeOp{core::PcodeOpcode::store, std::nullopt, {stack_address, vector_value},
                      core::AddressSpaceId{"ram"}});
    instructions[2].pcode.operations.push_back(
        core::PcodeOp{core::PcodeOpcode::copy, unrelated_value, {core::StorageLocation{"ram", 0x5000U, 8U}}});
    instructions[2].pcode.operations.push_back(
        core::PcodeOp{core::PcodeOpcode::store, std::nullopt, {data_pointer->location, unrelated_value},
                      core::AddressSpaceId{"ram"}});

    const std::array readonly_ranges{recode::decompiler::MemoryRangeDescription{"ram", 0x4000U, 16U},
                                     recode::decompiler::MemoryRangeDescription{"ram", 0x5000U, 8U}};
    recode::services::decompiler::detail::ReadonlyStackInitializerScanStatistics statistics;
    const auto selected = recode::services::decompiler::detail::readonly_stack_initializer_ranges(
        instructions, readonly_ranges, architecture, &statistics);

    ASSERT_EQ(selected.size(), 1U);
    EXPECT_EQ(selected.front().space, "ram");
    EXPECT_EQ(selected.front().first, 0x4000U);
    EXPECT_EQ(selected.front().size, 16U);
    EXPECT_EQ(statistics.memory_source_count, 2U);
    EXPECT_EQ(statistics.immutable_source_count, 2U);
    EXPECT_EQ(statistics.stack_store_count, 1U);
    EXPECT_EQ(statistics.initialized_stack_store_count, 1U);
}

/// Selects only immutable RAM operands that feed floating-point operations for numeric constant propagation.
TEST(DecompilerServiceMemoryProvider, SelectsReadonlyFloatOperandsWithoutEnablingBroadPropagation) {
    std::vector<core::Instruction> instructions(2U);
    instructions[0].pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::float_mult, core::StorageLocation{"unique", 0x10U, 4U},
        {core::StorageLocation{"register", 0x1200U, 4U}, core::StorageLocation{"ram", 0x4000U, 4U}}});
    instructions[1].pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::float_add, core::StorageLocation{"unique", 0x20U, 4U},
        {core::StorageLocation{"ram", 0x4004U, 4U}, core::StorageLocation{"register", 0x1240U, 4U}}});
    instructions[1].pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::int_mult, core::StorageLocation{"unique", 0x30U, 4U},
        {core::StorageLocation{"ram", 0x4008U, 4U}, core::StorageLocation{"register", 0x08U, 4U}}});
    const std::array readonly_ranges{recode::decompiler::MemoryRangeDescription{"ram", 0x4000U, 12U}};
    recode::services::decompiler::detail::ReadonlyFloatOperandScanStatistics statistics;

    const auto selected = recode::services::decompiler::detail::readonly_float_operand_ranges(
        instructions, readonly_ranges, "ram", &statistics);

    ASSERT_EQ(selected.size(), 2U);
    EXPECT_EQ(selected[0].space, "ram");
    EXPECT_EQ(selected[0].first, 0x4000U);
    EXPECT_EQ(selected[0].size, 4U);
    EXPECT_EQ(selected[1].space, "ram");
    EXPECT_EQ(selected[1].first, 0x4004U);
    EXPECT_EQ(selected[1].size, 4U);
    EXPECT_EQ(statistics.floating_operation_count, 2U);
    EXPECT_EQ(statistics.memory_operand_count, 2U);
    EXPECT_EQ(statistics.immutable_operand_count, 2U);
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

/// Selects recovered semantics when a short retry clears out-of-bounds output even if formatting is shorter.
TEST(DecompilerServiceProvider, ShortFallthroughRetryWinsWhenItClearsOutOfBoundsWarning) {
    const auto original = detail::inspect_short_fallthrough_output(
        "/* WARNING: Function flows out of bounds */\nvoid f(void) {}\n");
    const auto recovered = detail::inspect_short_fallthrough_output(
        "void f(void) {\n  if (condition) child();\n  return;\n}\n");
    ASSERT_TRUE(original.needs_recovery);
    EXPECT_FALSE(recovered.needs_recovery);
    EXPECT_TRUE(detail::should_use_short_fallthrough_candidate(original, recovered, 267U, 90U));

    const auto still_incomplete = detail::inspect_short_fallthrough_output(
        "/* WARNING: Function flows out of bounds */\nvoid f(void) {}\n");
    EXPECT_FALSE(detail::should_use_short_fallthrough_candidate(original, still_incomplete, 267U, 80U));

    const auto no_retry_needed = detail::inspect_short_fallthrough_output("void f(void) { return; }\n");
    EXPECT_FALSE(detail::should_use_short_fallthrough_candidate(no_retry_needed, recovered, 20U, 200U));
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
        // These fixtures have unknown-width returns; dropping the preserved RAX value would change behavior.
        EXPECT_NE(result->c_source.find("return "), std::string::npos) << result->c_source;
    }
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
    EXPECT_NE(result->c_source.find("return "), std::string::npos) << result->c_source;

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
    EXPECT_NE(direct_result->c_source.find("return "), std::string::npos) << direct_result->c_source;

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
    EXPECT_NE(wide_direct_result->c_source.find("return "), std::string::npos)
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
    EXPECT_NE(exact_result->c_source.find("return "), std::string::npos) << exact_result->c_source;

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
    EXPECT_NE(cfg_result->c_source.find("return "), std::string::npos) << cfg_result->c_source;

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

/// Preserves an exact helper call reached through two unowned forwarding stubs.
/// The helper owns an indirect call and discontiguous body, but the parent must keep the child boundary instead of inlining it.
TEST(DecompilerServiceProvider, PreservesExactChildCallAcrossTailStubs) {
    telemetry::SpanCaptureScope spans;
    /// Owns the temporary event/projection files used to publish the exact function and instruction snapshots.
    struct TemporaryDirectory final {
        /// Filesystem root removed after the projection-backed regression test completes.
        std::filesystem::path path;

        /// Releases disposable SQLite, event-log, and object-store files created by this test.
        ~TemporaryDirectory() {
            std::error_code error;
            std::filesystem::remove_all(path, error);
        }
    };
    TemporaryDirectory temporary_directory{
        std::filesystem::temp_directory_path() /
        ("recode-decompiler-tail-stub-chain-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))};
    std::filesystem::create_directories(temporary_directory.path);
    const core::ProjectId project_id{"decompiler-tail-stub-chain"};
    auto object_store = storage_objects::ObjectStore::open(temporary_directory.path / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    auto event_log = event_store::AppendOnlyLog::open(temporary_directory.path / "events.log");
    ASSERT_TRUE(event_log);
    storage::SqliteConnectionOptions connection_options;
    connection_options.memory_database = true;
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        "decompiler-tail-stub-chain", connection_options, *object_store, *event_log);
    ASSERT_TRUE(projection_store->open(project_id));
    auto query = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(
        project_id, projection_store, *object_store);
    auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
    auto coordinator = recode::runtime::projections::ProjectionCoordinator{
        *event_log, query, projection_store, bus};

    const core::AddressSpaceId ram{"ram"};
    constexpr std::uint64_t root_entry = TailStubChainMemoryProvider::root_entry;
    constexpr std::uint64_t stub_entry = TailStubChainMemoryProvider::stub_entry;
    constexpr std::uint64_t helper_entry = TailStubChainMemoryProvider::helper_entry;
    constexpr std::uint64_t epilogue_entry = TailStubChainMemoryProvider::epilogue_entry;
    constexpr std::uint64_t stack_relay_root_entry = TailStubChainMemoryProvider::stack_relay_root_entry;
    constexpr std::uint64_t stack_relay_stub_entry = TailStubChainMemoryProvider::stack_relay_stub_entry;
    constexpr std::uint64_t nested_continuation_root_entry =
        TailStubChainMemoryProvider::nested_continuation_root_entry;
    constexpr std::uint64_t nested_direct_call_root_entry =
        TailStubChainMemoryProvider::nested_direct_call_root_entry;
    constexpr std::uint64_t nested_direct_call_stub_entry =
        TailStubChainMemoryProvider::nested_direct_call_stub_entry;
    constexpr std::uint64_t nested_direct_call_child_entry =
        TailStubChainMemoryProvider::nested_direct_call_child_entry;
    constexpr std::uint64_t nested_direct_call_child_offcut_entry =
        TailStubChainMemoryProvider::nested_direct_call_child_offcut_entry;
    constexpr std::uint64_t nested_direct_call_callee_entry =
        TailStubChainMemoryProvider::nested_direct_call_callee_entry;
    constexpr std::uint64_t nested_direct_call_continuation_entry =
        TailStubChainMemoryProvider::nested_direct_call_continuation_entry;
    const core::CorrelationId correlation{"tail-stub-shared-epilogue-publication"};

    /// Builds a ready local function with an explicit body and bounded decoded instruction starts.
    /// @param entity_id Stable projection identity for the synthetic function.
    /// @param name Symbol name used by direct-call recovery when the function is referenced.
    /// @param entry Function entry address in the fixture's RAM image.
    /// @param end Inclusive final byte owned by the function body.
    /// @param instruction_starts Instruction addresses persisted for the bounded body.
    /// @return A local, ready function snapshot matching the supplied ownership metadata.
    const auto make_function = [&](std::string entity_id, std::string name, std::uint64_t entry,
                                   std::uint64_t end, std::vector<std::uint64_t> instruction_starts) {
        core::FunctionSnapshot function;
        function.key = core::FunctionKey{core::EntityId{std::move(entity_id)}, core::Address{ram, entry}};
        function.name = std::move(name);
        function.source = "fixture";
        function.analysis_status = "ready";
        function.body.add(core::AddressRange{function.key.entry, core::Address{ram, end}});
        function.instruction_starts = std::move(instruction_starts);
        return function;
    };
    const auto root = make_function("tail-stub-root", "tail_stub_root", root_entry, root_entry + 4U,
                                    {root_entry});
    auto migrated_partial_root = make_function(
        "tail-stub-migrated-partial-root", "tail_stub_migrated_partial_root",
        TailStubChainMemoryProvider::migrated_partial_root_entry,
        TailStubChainMemoryProvider::migrated_partial_root_entry + 4U, {});
    migrated_partial_root.analysis_status = "analyzed";
    auto migrated_stack_relay_root = make_function(
        "tail-stub-migrated-stack-relay-root", "tail_stub_migrated_stack_relay_root",
        TailStubChainMemoryProvider::migrated_stack_relay_root_entry,
        TailStubChainMemoryProvider::migrated_stack_relay_root_entry + 8U, {});
    migrated_stack_relay_root.analysis_status = "analyzed";
    const auto stack_relay_root = make_function("tail-stub-stack-relay-root", "tail_stub_stack_relay_root",
                                                stack_relay_root_entry, stack_relay_root_entry + 4U,
                                                {stack_relay_root_entry});
    const auto nested_continuation_root = make_function(
        "tail-stub-nested-continuation-root", "tail_stub_nested_continuation_root",
        nested_continuation_root_entry, nested_continuation_root_entry + 2U,
        {nested_continuation_root_entry, nested_continuation_root_entry + 2U});
    const auto nested_direct_call_root = make_function(
        "tail-stub-nested-direct-call-root", "tail_stub_nested_direct_call_root",
        nested_direct_call_root_entry, nested_direct_call_root_entry + 2U,
        {nested_direct_call_root_entry, nested_direct_call_root_entry + 2U});
    auto nested_direct_call_child = make_function(
        "tail-stub-nested-direct-call-child", "tail_stub_nested_direct_call_child",
        nested_direct_call_child_entry, nested_direct_call_child_entry + 4U,
        {nested_direct_call_child_entry, nested_direct_call_child_offcut_entry,
         nested_direct_call_child_offcut_entry + 2U, nested_direct_call_child_offcut_entry + 3U,
         nested_direct_call_child_offcut_entry + 8U, nested_direct_call_child_offcut_entry + 9U});
    nested_direct_call_child.body.add(core::AddressRange{
        core::Address{ram, nested_direct_call_child_offcut_entry},
        core::Address{ram, nested_direct_call_child_offcut_entry + 9U}});
    const auto nested_direct_call_callee = make_function(
        "tail-stub-nested-direct-call-callee", "tail_stub_nested_direct_callee",
        nested_direct_call_callee_entry, nested_direct_call_callee_entry,
        {nested_direct_call_callee_entry});
    const auto owned_boundary_root = make_function(
        "tail-stub-owned-boundary-root", "tail_stub_owned_boundary_root",
        TailStubChainMemoryProvider::owned_boundary_root_entry,
        TailStubChainMemoryProvider::owned_boundary_root_return_entry,
        {TailStubChainMemoryProvider::owned_boundary_root_entry,
         TailStubChainMemoryProvider::owned_boundary_root_entry + 2U,
         TailStubChainMemoryProvider::owned_boundary_root_return_entry});
    auto owned_boundary_first_owner = make_function(
        "tail-stub-owned-boundary-first-owner", "tail_stub_owned_boundary_first_owner",
        TailStubChainMemoryProvider::owned_boundary_first_owner_entry,
        TailStubChainMemoryProvider::owned_boundary_first_owner_entry,
        {TailStubChainMemoryProvider::owned_boundary_first_owner_entry,
         TailStubChainMemoryProvider::owned_boundary_first_fragment_entry});
    owned_boundary_first_owner.body.add(core::AddressRange{
        core::Address{ram, TailStubChainMemoryProvider::owned_boundary_first_fragment_entry},
        core::Address{ram, TailStubChainMemoryProvider::owned_boundary_first_fragment_entry + 4U}});
    auto owned_boundary_second_owner = make_function(
        "tail-stub-owned-boundary-second-owner", "tail_stub_owned_boundary_second_owner",
        TailStubChainMemoryProvider::owned_boundary_second_owner_entry,
        TailStubChainMemoryProvider::owned_boundary_second_owner_entry,
        {TailStubChainMemoryProvider::owned_boundary_second_owner_entry,
         TailStubChainMemoryProvider::owned_boundary_second_fragment_entry});
    owned_boundary_second_owner.body.add(core::AddressRange{
        core::Address{ram, TailStubChainMemoryProvider::owned_boundary_second_fragment_entry},
        core::Address{ram, TailStubChainMemoryProvider::owned_boundary_second_fragment_entry + 4U}});
    const auto owned_boundary_first_callee = make_function(
        "tail-stub-owned-boundary-first-callee", "tail_stub_owned_boundary_first_callee",
        TailStubChainMemoryProvider::owned_boundary_first_callee_entry,
        TailStubChainMemoryProvider::owned_boundary_first_callee_entry,
        {TailStubChainMemoryProvider::owned_boundary_first_callee_entry});
    const auto owned_boundary_second_callee = make_function(
        "tail-stub-owned-boundary-second-callee", "tail_stub_owned_boundary_second_callee",
        TailStubChainMemoryProvider::owned_boundary_second_callee_entry,
        TailStubChainMemoryProvider::owned_boundary_second_callee_entry,
        {TailStubChainMemoryProvider::owned_boundary_second_callee_entry});
    std::vector<std::uint64_t> branch_budget_instruction_starts;
    branch_budget_instruction_starts.reserve(TailStubChainMemoryProvider::branch_budget_candidate_count + 1U);
    for (std::size_t index = 0U; index < TailStubChainMemoryProvider::branch_budget_candidate_count; ++index)
        branch_budget_instruction_starts.push_back(
            TailStubChainMemoryProvider::branch_budget_root_entry + index * 6U);
    const std::uint64_t branch_budget_return_entry =
        TailStubChainMemoryProvider::branch_budget_root_entry +
        TailStubChainMemoryProvider::branch_budget_candidate_count * 6U;
    branch_budget_instruction_starts.push_back(branch_budget_return_entry);
    const auto branch_budget_root = make_function(
        "tail-stub-branch-budget-root", "tail_stub_branch_budget_root",
        TailStubChainMemoryProvider::branch_budget_root_entry, branch_budget_return_entry,
        std::move(branch_budget_instruction_starts));
    auto helper = make_function("tail-stub-helper", "tail_stub_indirect_helper", helper_entry,
                                helper_entry + 8U,
                                {helper_entry, helper_entry + 3U, helper_entry + 4U,
                                 TailStubChainMemoryProvider::helper_offcut_entry});
    // The helper's second body island models a Ghidra offcut range whose branch continues outside the helper.
    helper.body.add(core::AddressRange{
        core::Address{ram, TailStubChainMemoryProvider::helper_offcut_entry},
        core::Address{ram, TailStubChainMemoryProvider::helper_offcut_entry + 1U}});
    const auto epilogue = make_function("tail-stub-epilogue", "tail_stub_shared_epilogue", epilogue_entry,
                                        epilogue_entry, {epilogue_entry});

    /// Builds a persisted listing record whose bytes and flow metadata match the custom instruction decoder.
    /// @param entity_id Stable instruction identity for this listing row.
    /// @param address Instruction start address.
    /// @param bytes Exact synthetic instruction encoding returned by the fixture decoder.
    /// @param mnemonic Assembly mnemonic retained for listing diagnostics.
    /// @param flow_kind Control-flow category used by the indexed body and dependency queries.
    /// @param target Optional direct branch target; absent for the indirect call, NOP, and return.
    /// @return A project instruction snapshot ready for instruction-chunk publication.
    const auto make_instruction = [&](std::string entity_id, std::uint64_t address,
                                      std::vector<std::uint8_t> bytes, std::string mnemonic,
                                      core::FlowKind flow_kind, std::optional<std::uint64_t> target) {
        core::Instruction instruction;
        instruction.key = core::InstructionKey{core::EntityId{std::move(entity_id)}, core::Address{ram, address}};
        instruction.length = static_cast<std::uint32_t>(bytes.size());
        instruction.bytes = core::Bytes{std::move(bytes)};
        instruction.mnemonic = std::move(mnemonic);
        instruction.assembly = instruction.mnemonic;
        instruction.architecture = "x86";
        instruction.flow.kind = flow_kind;
        if (target) {
            instruction.flow.target = core::Address{ram, *target};
            instruction.flow.has_fallthrough = false;
            instruction.flow.terminal = true;
        }
        return instruction;
    };
    std::vector<core::Instruction> instructions;
    auto root_jump = make_instruction("tail-stub-root-jump", root_entry, {0xE9U, 0xFBU, 0U, 0U, 0U},
                                      "JMP tail setup stub", core::FlowKind::branch, stub_entry);
    root_jump.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::branch, std::nullopt, {core::StorageLocation{"ram", stub_entry, 8U}}});
    instructions.push_back(std::move(root_jump));

    const auto migrated_partial_displacement = static_cast<std::uint32_t>(
        TailStubChainMemoryProvider::helper_entry -
        (TailStubChainMemoryProvider::migrated_partial_root_entry + 5U));
    instructions.push_back(make_instruction(
        "tail-stub-migrated-partial-root-truncated-jump",
        TailStubChainMemoryProvider::migrated_partial_root_entry,
        {0xE9U, static_cast<std::uint8_t>(migrated_partial_displacement & 0xFFU)},
        "UNKNOWN", core::FlowKind::none, std::nullopt));

    instructions.push_back(make_instruction(
        "tail-stub-migrated-stack-relay-root-stack-restore",
        TailStubChainMemoryProvider::migrated_stack_relay_root_entry,
        {0x48U, 0x8DU, 0x64U, 0x24U, 0x08U}, "LEA RSP,[RSP + 0x8]", core::FlowKind::none, std::nullopt));
    auto migrated_stack_relay_jump = make_instruction(
        "tail-stub-migrated-stack-relay-root-jump",
        TailStubChainMemoryProvider::migrated_stack_relay_root_entry + 5U,
        {0xFFU, 0x64U, 0x24U, 0xF8U}, "JMP qword ptr [RSP - 0x8]", core::FlowKind::indirect_branch,
        std::nullopt);
    migrated_stack_relay_jump.flow.has_fallthrough = false;
    migrated_stack_relay_jump.flow.terminal = true;
    migrated_stack_relay_jump.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::branch_ind, std::nullopt, {core::StorageLocation{"register", 0U, 8U}}});
    instructions.push_back(std::move(migrated_stack_relay_jump));

    const auto stack_relay_displacement =
        static_cast<std::uint32_t>(stack_relay_stub_entry - (stack_relay_root_entry + 5U));
    auto stack_relay_root_jump = make_instruction(
        "tail-stub-stack-relay-root-jump", stack_relay_root_entry,
        {0xE9U, static_cast<std::uint8_t>(stack_relay_displacement & 0xFFU),
         static_cast<std::uint8_t>((stack_relay_displacement >> 8U) & 0xFFU),
         static_cast<std::uint8_t>((stack_relay_displacement >> 16U) & 0xFFU),
         static_cast<std::uint8_t>((stack_relay_displacement >> 24U) & 0xFFU)},
        "JMP stack-relay stub", core::FlowKind::branch, stack_relay_stub_entry);
    stack_relay_root_jump.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::branch, std::nullopt,
        {core::StorageLocation{"ram", stack_relay_stub_entry, 8U}}});
    instructions.push_back(std::move(stack_relay_root_jump));

    const auto nested_helper_displacement = static_cast<std::int8_t>(
        static_cast<std::int64_t>(helper_entry) - static_cast<std::int64_t>(nested_continuation_root_entry + 2U));
    auto nested_root_branch = make_instruction(
        "tail-stub-nested-continuation-root-jump", nested_continuation_root_entry,
        {0x74U, static_cast<std::uint8_t>(nested_helper_displacement)},
        "JZ exact continuation helper", core::FlowKind::conditional_branch, helper_entry);
    nested_root_branch.flow.has_fallthrough = true;
    nested_root_branch.flow.terminal = false;
    const core::StorageLocation nested_root_condition{"unique", 0xA103U, 1U};
    nested_root_branch.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::int_equal, nested_root_condition,
        {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 0U, 4U}}});
    nested_root_branch.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::cbranch, std::nullopt,
        {core::StorageLocation{"ram", helper_entry, 8U}, nested_root_condition}});
    instructions.push_back(std::move(nested_root_branch));
    auto nested_root_return = make_instruction(
        "tail-stub-nested-continuation-root-ret", nested_continuation_root_entry + 2U,
        {0xC3U}, "RET nested continuation root", core::FlowKind::return_op, std::nullopt);
    nested_root_return.flow.has_fallthrough = false;
    nested_root_return.flow.terminal = true;
    nested_root_return.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
    instructions.push_back(std::move(nested_root_return));

    const auto nested_direct_call_displacement = static_cast<std::int8_t>(
        static_cast<std::int64_t>(nested_direct_call_stub_entry) -
        static_cast<std::int64_t>(nested_direct_call_root_entry + 2U));
    auto nested_direct_call_root_branch = make_instruction(
        "tail-stub-nested-direct-call-root-branch", nested_direct_call_root_entry,
        {0x74U, static_cast<std::uint8_t>(nested_direct_call_displacement)},
        "JZ unowned stub for exact child", core::FlowKind::conditional_branch,
        nested_direct_call_stub_entry);
    nested_direct_call_root_branch.flow.has_fallthrough = true;
    nested_direct_call_root_branch.flow.terminal = false;
    const core::StorageLocation nested_direct_call_condition{"unique", 0xA104U, 1U};
    nested_direct_call_root_branch.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::int_equal, nested_direct_call_condition,
        {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 0U, 4U}}});
    nested_direct_call_root_branch.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::cbranch, std::nullopt,
        {core::StorageLocation{"ram", nested_direct_call_stub_entry, 8U}, nested_direct_call_condition}});
    instructions.push_back(std::move(nested_direct_call_root_branch));
    auto nested_direct_call_root_return = make_instruction(
        "tail-stub-nested-direct-call-root-ret", nested_direct_call_root_entry + 2U,
        {0xC3U}, "RET nested direct-call root", core::FlowKind::return_op, std::nullopt);
    nested_direct_call_root_return.flow.has_fallthrough = false;
    nested_direct_call_root_return.flow.terminal = true;
    nested_direct_call_root_return.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
    instructions.push_back(std::move(nested_direct_call_root_return));
    const auto nested_child_offcut_displacement = static_cast<std::uint32_t>(
        nested_direct_call_child_offcut_entry - (nested_direct_call_child_entry + 5U));
    auto nested_direct_call_child_entry_jump = make_instruction(
        "tail-stub-nested-direct-call-child-entry-jump", nested_direct_call_child_entry,
        {0xE9U, static_cast<std::uint8_t>(nested_child_offcut_displacement & 0xFFU),
         static_cast<std::uint8_t>((nested_child_offcut_displacement >> 8U) & 0xFFU),
         static_cast<std::uint8_t>((nested_child_offcut_displacement >> 16U) & 0xFFU),
         static_cast<std::uint8_t>((nested_child_offcut_displacement >> 24U) & 0xFFU)},
        "JMP nested direct-call offcut", core::FlowKind::branch, nested_direct_call_child_offcut_entry);
    nested_direct_call_child_entry_jump.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::branch, std::nullopt,
        {core::StorageLocation{"ram", nested_direct_call_child_offcut_entry, 8U}}});
    instructions.push_back(std::move(nested_direct_call_child_entry_jump));
    const auto nested_continuation_displacement = static_cast<std::int8_t>(
        static_cast<std::int64_t>(nested_direct_call_continuation_entry) -
        static_cast<std::int64_t>(nested_direct_call_child_offcut_entry + 2U));
    auto nested_direct_call_child_conditional = make_instruction(
        "tail-stub-nested-direct-call-child-conditional", nested_direct_call_child_offcut_entry,
        {0x74U, static_cast<std::uint8_t>(nested_continuation_displacement)},
        "JZ unowned nested continuation", core::FlowKind::conditional_branch,
        nested_direct_call_continuation_entry);
    nested_direct_call_child_conditional.flow.has_fallthrough = true;
    nested_direct_call_child_conditional.flow.terminal = false;
    nested_direct_call_child_conditional.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::cbranch, std::nullopt,
        {core::StorageLocation{"ram", nested_direct_call_continuation_entry, 8U},
         core::StorageLocation{"unique", 0xA105U, 1U}}});
    instructions.push_back(std::move(nested_direct_call_child_conditional));
    instructions.push_back(make_instruction(
        "tail-stub-nested-direct-call-child-nop-before-jump", nested_direct_call_child_offcut_entry + 2U,
        {0x90U}, "NOP nested direct-call block", core::FlowKind::none, std::nullopt));
    const auto nested_callee_displacement = static_cast<std::uint32_t>(
        nested_direct_call_callee_entry - (nested_direct_call_child_offcut_entry + 3U + 5U));
    auto nested_direct_call_child_jump = make_instruction(
        "tail-stub-nested-direct-call-child-jump", nested_direct_call_child_offcut_entry + 3U,
        {0xE9U, static_cast<std::uint8_t>(nested_callee_displacement & 0xFFU),
         static_cast<std::uint8_t>((nested_callee_displacement >> 8U) & 0xFFU),
         static_cast<std::uint8_t>((nested_callee_displacement >> 16U) & 0xFFU),
         static_cast<std::uint8_t>((nested_callee_displacement >> 24U) & 0xFFU)},
        "JMP exact nested local callee", core::FlowKind::branch, nested_direct_call_callee_entry);
    nested_direct_call_child_jump.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::branch, std::nullopt,
        {core::StorageLocation{"ram", nested_direct_call_callee_entry, 8U}}});
    instructions.push_back(std::move(nested_direct_call_child_jump));
    instructions.push_back(make_instruction(
        "tail-stub-nested-direct-call-child-nop-after-jump", nested_direct_call_child_offcut_entry + 8U,
        {0x90U}, "NOP after nested direct-call block", core::FlowKind::none, std::nullopt));
    auto nested_direct_call_child_offcut_return = make_instruction(
        "tail-stub-nested-direct-call-child-offcut-ret", nested_direct_call_child_offcut_entry + 9U,
        {0xC3U}, "RET nested direct-call offcut", core::FlowKind::return_op, std::nullopt);
    nested_direct_call_child_offcut_return.flow.has_fallthrough = false;
    nested_direct_call_child_offcut_return.flow.terminal = true;
    nested_direct_call_child_offcut_return.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
    instructions.push_back(std::move(nested_direct_call_child_offcut_return));
    auto nested_direct_call_callee_return = make_instruction(
        "tail-stub-nested-direct-call-callee-ret", nested_direct_call_callee_entry,
        {0xC3U}, "RET nested direct-call callee", core::FlowKind::return_op, std::nullopt);
    nested_direct_call_callee_return.flow.has_fallthrough = false;
    nested_direct_call_callee_return.flow.terminal = true;
    nested_direct_call_callee_return.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
    instructions.push_back(std::move(nested_direct_call_callee_return));

    const auto owned_boundary_root_displacement = static_cast<std::int8_t>(
        static_cast<std::int64_t>(TailStubChainMemoryProvider::owned_boundary_root_return_entry) -
        static_cast<std::int64_t>(TailStubChainMemoryProvider::owned_boundary_root_entry + 2U));
    auto owned_boundary_root_condition = make_instruction(
        "tail-stub-owned-boundary-root-condition",
        TailStubChainMemoryProvider::owned_boundary_root_entry,
        {0x74U, static_cast<std::uint8_t>(owned_boundary_root_displacement)},
        "JZ in-body owned-boundary return", core::FlowKind::conditional_branch,
        TailStubChainMemoryProvider::owned_boundary_root_return_entry);
    owned_boundary_root_condition.flow.has_fallthrough = true;
    owned_boundary_root_condition.flow.terminal = false;
    owned_boundary_root_condition.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::int_equal, core::StorageLocation{"unique", 0xA107U, 1U},
        {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 0U, 4U}}});
    owned_boundary_root_condition.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::cbranch, std::nullopt,
        {core::StorageLocation{"ram", TailStubChainMemoryProvider::owned_boundary_root_return_entry, 8U},
         core::StorageLocation{"unique", 0xA107U, 1U}}});
    instructions.push_back(std::move(owned_boundary_root_condition));
    const auto owned_boundary_root_jump_displacement = static_cast<std::uint32_t>(
        TailStubChainMemoryProvider::owned_boundary_first_fragment_entry -
        (TailStubChainMemoryProvider::owned_boundary_root_entry + 2U + 5U));
    auto owned_boundary_root_jump = make_instruction(
        "tail-stub-owned-boundary-root-jump", TailStubChainMemoryProvider::owned_boundary_root_entry + 2U,
        {0xE9U, static_cast<std::uint8_t>(owned_boundary_root_jump_displacement & 0xFFU),
         static_cast<std::uint8_t>((owned_boundary_root_jump_displacement >> 8U) & 0xFFU),
         static_cast<std::uint8_t>((owned_boundary_root_jump_displacement >> 16U) & 0xFFU),
         static_cast<std::uint8_t>((owned_boundary_root_jump_displacement >> 24U) & 0xFFU)},
        "JMP first owned offcut", core::FlowKind::branch,
        TailStubChainMemoryProvider::owned_boundary_first_fragment_entry);
    owned_boundary_root_jump.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::branch, std::nullopt,
        {core::StorageLocation{"ram", TailStubChainMemoryProvider::owned_boundary_first_fragment_entry, 8U}}});
    instructions.push_back(std::move(owned_boundary_root_jump));
    auto owned_boundary_root_return = make_instruction(
        "tail-stub-owned-boundary-root-ret",
        TailStubChainMemoryProvider::owned_boundary_root_return_entry,
        {0xC3U}, "RET owned-boundary root", core::FlowKind::return_op, std::nullopt);
    owned_boundary_root_return.flow.has_fallthrough = false;
    owned_boundary_root_return.flow.terminal = true;
    owned_boundary_root_return.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
    instructions.push_back(std::move(owned_boundary_root_return));
    for (const auto [entity_id, address] : {
             std::pair{"tail-stub-owned-boundary-first-owner-ret",
                       TailStubChainMemoryProvider::owned_boundary_first_owner_entry},
             std::pair{"tail-stub-owned-boundary-second-owner-ret",
                       TailStubChainMemoryProvider::owned_boundary_second_owner_entry},
             std::pair{"tail-stub-owned-boundary-first-callee-ret",
                       TailStubChainMemoryProvider::owned_boundary_first_callee_entry},
             std::pair{"tail-stub-owned-boundary-second-callee-ret",
                       TailStubChainMemoryProvider::owned_boundary_second_callee_entry}}) {
        auto instruction = make_instruction(std::string{entity_id}, address, {0xC3U},
                                            "RET owned-boundary fixture", core::FlowKind::return_op,
                                            std::nullopt);
        instruction.flow.has_fallthrough = false;
        instruction.flow.terminal = true;
        instruction.pcode.operations.push_back(core::PcodeOp{
            core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
        instructions.push_back(std::move(instruction));
    }
    const auto owned_boundary_first_call_displacement = static_cast<std::uint32_t>(
        TailStubChainMemoryProvider::owned_boundary_first_callee_entry -
        (TailStubChainMemoryProvider::owned_boundary_first_fragment_entry + 5U));
    auto owned_boundary_first_call = make_instruction(
        "tail-stub-owned-boundary-first-call",
        TailStubChainMemoryProvider::owned_boundary_first_fragment_entry,
        {0xE8U, static_cast<std::uint8_t>(owned_boundary_first_call_displacement & 0xFFU),
         static_cast<std::uint8_t>((owned_boundary_first_call_displacement >> 8U) & 0xFFU),
         static_cast<std::uint8_t>((owned_boundary_first_call_displacement >> 16U) & 0xFFU),
         static_cast<std::uint8_t>((owned_boundary_first_call_displacement >> 24U) & 0xFFU)},
        "CALL first owned-boundary callee", core::FlowKind::call,
        TailStubChainMemoryProvider::owned_boundary_first_callee_entry);
    owned_boundary_first_call.flow.has_fallthrough = true;
    owned_boundary_first_call.flow.terminal = false;
    owned_boundary_first_call.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::call, std::nullopt,
        {core::StorageLocation{"ram", TailStubChainMemoryProvider::owned_boundary_first_callee_entry, 8U}}});
    instructions.push_back(std::move(owned_boundary_first_call));
    const auto owned_boundary_second_jump_displacement = static_cast<std::uint32_t>(
        TailStubChainMemoryProvider::owned_boundary_second_callee_entry -
        (TailStubChainMemoryProvider::owned_boundary_second_fragment_entry + 5U));
    auto owned_boundary_second_jump = make_instruction(
        "tail-stub-owned-boundary-second-jump",
        TailStubChainMemoryProvider::owned_boundary_second_fragment_entry,
        {0xE9U, static_cast<std::uint8_t>(owned_boundary_second_jump_displacement & 0xFFU),
         static_cast<std::uint8_t>((owned_boundary_second_jump_displacement >> 8U) & 0xFFU),
         static_cast<std::uint8_t>((owned_boundary_second_jump_displacement >> 16U) & 0xFFU),
         static_cast<std::uint8_t>((owned_boundary_second_jump_displacement >> 24U) & 0xFFU)},
        "JMP second owned-boundary callee", core::FlowKind::branch,
        TailStubChainMemoryProvider::owned_boundary_second_callee_entry);
    owned_boundary_second_jump.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::branch, std::nullopt,
        {core::StorageLocation{"ram", TailStubChainMemoryProvider::owned_boundary_second_callee_entry, 8U}}});
    instructions.push_back(std::move(owned_boundary_second_jump));

    for (std::size_t index = 0U; index < TailStubChainMemoryProvider::branch_budget_candidate_count; ++index) {
        const std::uint64_t address =
            TailStubChainMemoryProvider::branch_budget_root_entry + index * 6U;
        const std::uint64_t target = TailStubChainMemoryProvider::branch_budget_target_base + index * 0x10U;
        const auto displacement = static_cast<std::uint32_t>(target - (address + 6U));
        auto conditional = make_instruction(
            "tail-stub-branch-budget-condition-" + std::to_string(index), address,
            {0x0FU, 0x84U, static_cast<std::uint8_t>(displacement & 0xFFU),
             static_cast<std::uint8_t>((displacement >> 8U) & 0xFFU),
             static_cast<std::uint8_t>((displacement >> 16U) & 0xFFU),
             static_cast<std::uint8_t>((displacement >> 24U) & 0xFFU)},
            "JZ unresolved cross-edge budget target", core::FlowKind::conditional_branch, target);
        conditional.flow.has_fallthrough = true;
        conditional.flow.terminal = false;
        const core::StorageLocation condition{"unique", 0xB000U + index, 1U};
        conditional.pcode.operations.push_back(core::PcodeOp{
            core::PcodeOpcode::int_equal, condition,
            {core::StorageLocation{"register", 0U, 4U}, core::StorageLocation{"const", 0U, 4U}}});
        conditional.pcode.operations.push_back(core::PcodeOp{
            core::PcodeOpcode::cbranch, std::nullopt,
            {core::StorageLocation{"ram", target, 8U}, condition}});
        instructions.push_back(std::move(conditional));
    }
    auto branch_budget_return = make_instruction(
        "tail-stub-branch-budget-ret", branch_budget_return_entry, {0xC3U},
        "RET branch-budget root", core::FlowKind::return_op, std::nullopt);
    branch_budget_return.flow.has_fallthrough = false;
    branch_budget_return.flow.terminal = true;
    branch_budget_return.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
    instructions.push_back(std::move(branch_budget_return));

    auto helper_call = make_instruction("tail-stub-indirect-call", helper_entry, {0xFFU, 0x50U, 0xA0U},
                                        "CALL qword ptr [RAX + 0xA0]", core::FlowKind::indirect_call, std::nullopt);
    helper_call.flow.has_fallthrough = true;
    helper_call.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::call_ind, std::nullopt, {core::StorageLocation{"register", 0U, 8U}}});
    instructions.push_back(std::move(helper_call));
    instructions.push_back(make_instruction("tail-stub-helper-nop", helper_entry + 3U, {0x90U}, "NOP",
                                            core::FlowKind::none, std::nullopt));
    auto helper_jump = make_instruction("tail-stub-shared-epilogue-jump", helper_entry + 4U,
                                        {0xE9U, 0xF7U, 0x01U, 0U, 0U}, "JMP shared epilogue",
                                        core::FlowKind::branch, epilogue_entry);
    helper_jump.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::branch, std::nullopt, {core::StorageLocation{"ram", epilogue_entry, 8U}}});
    instructions.push_back(std::move(helper_jump));
    auto nested_conditional = make_instruction("tail-stub-helper-offcut-conditional",
                                               TailStubChainMemoryProvider::helper_offcut_entry, {0x74U, 0xCEU},
                                               "JZ helper continuation", core::FlowKind::conditional_branch,
                                               TailStubChainMemoryProvider::nested_continuation_entry);
    nested_conditional.flow.has_fallthrough = true;
    nested_conditional.flow.terminal = false;
    nested_conditional.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::cbranch, std::nullopt,
        {core::StorageLocation{"ram", TailStubChainMemoryProvider::nested_continuation_entry, 8U},
         core::StorageLocation{"unique", 0xA102U, 1U}}});
    instructions.push_back(std::move(nested_conditional));
    auto nested_continuation = make_instruction("tail-stub-nested-continuation-ret",
                                                TailStubChainMemoryProvider::nested_continuation_entry, {0xC3U},
                                                "RET nested continuation", core::FlowKind::return_op,
                                                std::nullopt);
    nested_continuation.flow.has_fallthrough = false;
    nested_continuation.flow.terminal = true;
    nested_continuation.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
    instructions.push_back(std::move(nested_continuation));
    auto nested_stub_jump = make_instruction("tail-stub-nested-jump",
                                             TailStubChainMemoryProvider::nested_stub_entry,
                                             {0xE9U, 0xABU, 0U, 0U, 0U}, "JMP exact indirect-call helper",
                                             core::FlowKind::branch, helper_entry);
    nested_stub_jump.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::branch, std::nullopt, {core::StorageLocation{"ram", helper_entry, 8U}}});
    instructions.push_back(std::move(nested_stub_jump));
    auto epilogue_return = make_instruction("tail-stub-epilogue-ret", epilogue_entry, {0xC3U}, "RET",
                                            core::FlowKind::return_op, std::nullopt);
    epilogue_return.flow.has_fallthrough = false;
    epilogue_return.flow.terminal = true;
    epilogue_return.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
    instructions.push_back(std::move(epilogue_return));

    constexpr std::uint64_t listing_scope_size = listing_storage::instruction_chunk_scope_size;
    const std::uint64_t listing_scope_start = root_entry - root_entry % listing_scope_size;
    const listing_storage::InstructionChunkHeader listing_header{
        ram, "tail-stub-chain-image", listing_scope_start, listing_scope_start + listing_scope_size - 1U,
        "fixture-decoder", "tail-stub-chain", std::string(64U, 'a'),
        "tail-stub-chain-decoder-v1-" + std::string(64U, 'b')};
    auto listing_chunk = listing_storage::publish_instruction_chunk(
        **object_store, project_id, listing_header, instructions,
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(listing_chunk) << (listing_chunk ? "" : listing_chunk.error().message);
    std::vector<core::events::EventDraft> drafts;
    drafts.push_back(core::events::function_state_changed(project_id, root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, migrated_partial_root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, migrated_stack_relay_root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, stack_relay_root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, nested_continuation_root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, nested_direct_call_root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, nested_direct_call_child, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, nested_direct_call_callee, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, owned_boundary_root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, owned_boundary_first_owner, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, owned_boundary_second_owner, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, owned_boundary_first_callee, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, owned_boundary_second_callee, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, branch_budget_root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, helper, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, epilogue, correlation));
    drafts.push_back(std::move(*listing_chunk));
    const auto committed = coordinator.commit(project_id, drafts);
    ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);
    const auto projected_helper = query->function_at(core::Address{ram, helper_entry});
    ASSERT_TRUE(projected_helper.has_value());
    ASSERT_EQ(projected_helper->body.ranges().size(), 2U);
    const auto helper_listing = query->instructions_in(projected_helper->body);
    ASSERT_EQ(helper_listing.size(), 4U);
    const auto projected_nested_direct_child = query->function_at(core::Address{ram, nested_direct_call_child_entry});
    ASSERT_TRUE(projected_nested_direct_child.has_value());
    const auto nested_direct_child_listing = query->instructions_in(projected_nested_direct_child->body);
    const auto nested_direct_child_jump = std::ranges::find_if(
        nested_direct_child_listing, [&](const core::Instruction& instruction) {
            return instruction.key.address.offset == nested_direct_call_child_offcut_entry + 3U;
        });
    ASSERT_NE(nested_direct_child_jump, nested_direct_child_listing.end());
    ASSERT_EQ(nested_direct_child_jump->flow.kind, core::FlowKind::branch);
    ASSERT_TRUE(nested_direct_child_jump->flow.target.has_value());
    EXPECT_EQ(nested_direct_child_jump->flow.target->offset, nested_direct_call_callee_entry);
    const auto projected_owned_boundary_first_fragment =
        query->function_candidates_containing(
            core::Address{ram, TailStubChainMemoryProvider::owned_boundary_first_fragment_entry});
    ASSERT_TRUE(projected_owned_boundary_first_fragment.has_value());
    ASSERT_EQ(projected_owned_boundary_first_fragment->size(), 1U);
    EXPECT_EQ(projected_owned_boundary_first_fragment->front().key.entry.offset,
              TailStubChainMemoryProvider::owned_boundary_first_owner_entry);

    auto memory = std::make_shared<TailStubChainMemoryProvider>();
    core::contracts::DecompileRequest request;
    request.function = root;
    request.providers.memory = memory;
    request.providers.pcode = std::make_shared<TailStubChainPcodeDecoder>();
    request.providers.project = query;
    DecompilerService service({}, query, memory);
    const auto result = service.decompile_now(request);

    ASSERT_TRUE(result.has_value())
        << (result.has_value() || result.error().message.empty() ? "tail-stub chain decompilation failed"
                                                                  : result.error().message);
    ASSERT_EQ(result->status, core::DecompilationStatus::complete)
        << (result->diagnostics.empty() ? "no decompiler diagnostics" : result->diagnostics.front().message)
        << result->c_source;
    const auto cross_edge_span =
        std::ranges::find(spans.spans(), "decompiler.cross_edge.recovery", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(cross_edge_span, spans.spans().end());
    const auto direct_tail_call_sites = std::ranges::find(
        cross_edge_span->attributes, "recode.decompiler.direct_tail_call_site_count", &telemetry::Field::key);
    // Keep the bounded stage counters in the assertion output so a rejected edge identifies its recovery decision.
    std::string captured_attribute_keys;
    for (const auto& attribute : cross_edge_span->attributes) {
        if (!captured_attribute_keys.empty())
            captured_attribute_keys += ", ";
        captured_attribute_keys += attribute.key;
        if (const auto* value = std::get_if<std::int64_t>(&attribute.value))
            captured_attribute_keys += "=" + std::to_string(*value);
    }
    ASSERT_NE(direct_tail_call_sites, cross_edge_span->attributes.end()) << captured_attribute_keys;
    const auto* direct_tail_call_count = std::get_if<std::int64_t>(&direct_tail_call_sites->value);
    ASSERT_NE(direct_tail_call_count, nullptr);
    EXPECT_EQ(*direct_tail_call_count, 1) << captured_attribute_keys;
    const bool named_helper_call = result->c_source.find("tail_stub_indirect_helper") != std::string::npos ||
                                   result->c_source.find("func_0x00005200") != std::string::npos;
    EXPECT_TRUE(named_helper_call) << result->c_source;
    EXPECT_EQ(result->c_source.find("(*in_RAX)()"), std::string::npos) << result->c_source;
    EXPECT_NE(result->c_source.find("return"), std::string::npos) << result->c_source;
    EXPECT_EQ(result->c_source.find("halt_missing()"), std::string::npos) << result->c_source;

    // Migrated listing snapshots can retain a non-empty but truncated UNKNOWN instruction row. The exact bounded
    // fallback decode must still install the root's CALL_RETURN before native flow follows into the child body.
    request.function = migrated_partial_root;
    const auto migrated_partial_result = service.decompile_now(request);
    ASSERT_TRUE(migrated_partial_result.has_value())
        << (migrated_partial_result.has_value() || migrated_partial_result.error().message.empty()
                ? "migrated partial-listing root decompilation failed"
                : migrated_partial_result.error().message);
    ASSERT_EQ(migrated_partial_result->status, core::DecompilationStatus::complete)
        << (migrated_partial_result->diagnostics.empty() ? "no migrated partial-listing diagnostics"
                                                         : migrated_partial_result->diagnostics.front().message)
        << migrated_partial_result->c_source;
    EXPECT_NE(migrated_partial_result->c_source.find("tail_stub_indirect_helper"), std::string::npos)
        << migrated_partial_result->c_source;
    EXPECT_NE(migrated_partial_result->c_source.find("return"), std::string::npos)
        << migrated_partial_result->c_source;
    EXPECT_EQ(migrated_partial_result->c_source.find("halt_missing()"), std::string::npos)
        << migrated_partial_result->c_source;

    // Even when the migrated-root byte scan supplies fallback transfers, exact persisted stack-relay bytes must
    // still install the returning-call override before the fallback branch scan can classify the indirect JMP.
    request.function = migrated_stack_relay_root;
    const auto migrated_stack_relay_result = service.decompile_now(request);
    ASSERT_TRUE(migrated_stack_relay_result.has_value())
        << (migrated_stack_relay_result.has_value() || migrated_stack_relay_result.error().message.empty()
                ? "migrated stack-relay decompilation failed"
                : migrated_stack_relay_result.error().message);
    ASSERT_EQ(migrated_stack_relay_result->status, core::DecompilationStatus::complete)
        << (migrated_stack_relay_result->diagnostics.empty() ? "no migrated stack-relay diagnostics"
                                                            : migrated_stack_relay_result->diagnostics.front().message)
        << migrated_stack_relay_result->c_source;
    EXPECT_EQ(migrated_stack_relay_result->c_source.find("halt_missing()"), std::string::npos)
        << migrated_stack_relay_result->c_source;

    // An exact conditional child can itself branch to an out-of-body continuation. The bounded nested scan must
    // recover that edge before the root's temporary CFG is committed.
    request.function = nested_continuation_root;
    const auto nested_continuation_result = service.decompile_now(request);
    ASSERT_TRUE(nested_continuation_result.has_value())
        << (nested_continuation_result.has_value() || nested_continuation_result.error().message.empty()
                ? "nested conditional continuation decompilation failed"
                : nested_continuation_result.error().message);
    ASSERT_EQ(nested_continuation_result->status, core::DecompilationStatus::complete)
        << (nested_continuation_result->diagnostics.empty() ? "no nested continuation diagnostics"
                                                            : nested_continuation_result->diagnostics.front().message)
        << nested_continuation_result->c_source;
    EXPECT_EQ(nested_continuation_result->c_source.find("halt_missing()"), std::string::npos)
        << nested_continuation_result->c_source;
    const auto nested_continuation_span = std::ranges::find_if(
        spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
            if (span.name != "decompiler.cross_edge.recovery")
                return false;
            const auto entry = std::ranges::find(span.attributes, "recode.function.entry_address",
                                                 &telemetry::Field::key);
            const auto* value = entry == span.attributes.end() ? nullptr : std::get_if<std::int64_t>(&entry->value);
            return value != nullptr && *value == static_cast<std::int64_t>(nested_continuation_root_entry);
        });
    ASSERT_NE(nested_continuation_span, spans.spans().end());
    const auto nested_scan_count = std::ranges::find(
        nested_continuation_span->attributes, "recode.decompiler.nested_function_scan_count", &telemetry::Field::key);
    ASSERT_NE(nested_scan_count, nested_continuation_span->attributes.end());
    const auto* nested_scan_count_value = std::get_if<std::int64_t>(&nested_scan_count->value);
    ASSERT_NE(nested_scan_count_value, nullptr);
    EXPECT_GE(*nested_scan_count_value, 1);
    const auto nested_target_count = std::ranges::find(
        nested_continuation_span->attributes, "recode.decompiler.nested_function_target_count",
        &telemetry::Field::key);
    ASSERT_NE(nested_target_count, nested_continuation_span->attributes.end());
    const auto* nested_target_count_value = std::get_if<std::int64_t>(&nested_target_count->value);
    ASSERT_NE(nested_target_count_value, nullptr);
    EXPECT_EQ(*nested_target_count_value, 1);

    // A discontiguous exact child can contain an unconditional JMP to a local callee before later instructions in
    // the same body range. It still has tail-call semantics and must not become an unresolved cross-edge halt.
    request.function = nested_direct_call_root;
    const auto nested_direct_call_result = service.decompile_now(request);
    ASSERT_TRUE(nested_direct_call_result.has_value())
        << (nested_direct_call_result.has_value() || nested_direct_call_result.error().message.empty()
                ? "nested non-terminal direct-call decompilation failed"
                : nested_direct_call_result.error().message);
    ASSERT_EQ(nested_direct_call_result->status, core::DecompilationStatus::complete)
        << (nested_direct_call_result->diagnostics.empty() ? "no nested direct-call diagnostics"
                                                           : nested_direct_call_result->diagnostics.front().message)
        << nested_direct_call_result->c_source;
    EXPECT_EQ(nested_direct_call_result->c_source.find("halt_missing()"), std::string::npos)
        << nested_direct_call_result->c_source;
    const bool named_nested_callee =
        nested_direct_call_result->c_source.find("tail_stub_nested_direct_callee") != std::string::npos ||
        nested_direct_call_result->c_source.find("func_0x00005680") != std::string::npos;
    EXPECT_TRUE(named_nested_callee) << nested_direct_call_result->c_source;
    const auto nested_direct_call_span = std::ranges::find_if(
        spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
            if (span.name != "decompiler.cross_edge.recovery")
                return false;
            const auto entry = std::ranges::find(span.attributes, "recode.function.entry_address",
                                                 &telemetry::Field::key);
            const auto* value = entry == span.attributes.end() ? nullptr : std::get_if<std::int64_t>(&entry->value);
            return value != nullptr && *value == static_cast<std::int64_t>(nested_direct_call_root_entry);
        });
    ASSERT_NE(nested_direct_call_span, spans.spans().end());
    const auto nested_direct_tail_sites = std::ranges::find(
        nested_direct_call_span->attributes, "recode.decompiler.direct_tail_call_site_count",
        &telemetry::Field::key);
    ASSERT_NE(nested_direct_tail_sites, nested_direct_call_span->attributes.end());
    const auto* nested_direct_tail_count = std::get_if<std::int64_t>(&nested_direct_tail_sites->value);
    ASSERT_NE(nested_direct_tail_count, nullptr);
    std::string nested_span_attributes;
    for (const auto& attribute : nested_direct_call_span->attributes) {
        if (!nested_span_attributes.empty())
            nested_span_attributes += ", ";
        nested_span_attributes += attribute.key;
        if (const auto* value = std::get_if<std::int64_t>(&attribute.value))
            nested_span_attributes += "=" + std::to_string(*value);
    }
    EXPECT_EQ(*nested_direct_tail_count, 1) << nested_span_attributes;

    // The exact compiler stack-relay encoding remains an indirect call after bounded out-of-body expansion.
    request.function = stack_relay_root;
    const auto stack_relay_result = service.decompile_now(request);
    ASSERT_TRUE(stack_relay_result.has_value())
        << (stack_relay_result.has_value() || stack_relay_result.error().message.empty()
                ? "stack-relay cross-edge decompilation failed"
                : stack_relay_result.error().message);
    ASSERT_EQ(stack_relay_result->status, core::DecompilationStatus::complete)
        << (stack_relay_result->diagnostics.empty() ? "no stack-relay diagnostics"
                                                    : stack_relay_result->diagnostics.front().message)
        << stack_relay_result->c_source;
    EXPECT_EQ(stack_relay_result->c_source.find("halt_missing()"), std::string::npos)
        << stack_relay_result->c_source;
    const auto stack_relay_span = std::ranges::find_if(
        spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
            if (span.name != "decompiler.cross_edge.recovery")
                return false;
            const auto entry = std::ranges::find(span.attributes, "recode.function.entry_address",
                                                 &telemetry::Field::key);
            const auto* value = entry == span.attributes.end() ? nullptr : std::get_if<std::int64_t>(&entry->value);
            return value != nullptr && *value == static_cast<std::int64_t>(stack_relay_root_entry);
        });
    ASSERT_NE(stack_relay_span, spans.spans().end());
    const auto stack_relay_call_count = std::ranges::find(
        stack_relay_span->attributes, "recode.decompiler.stack_relay_call_site_count", &telemetry::Field::key);
    ASSERT_NE(stack_relay_call_count, stack_relay_span->attributes.end());
    const auto* stack_relay_call_count_value = std::get_if<std::int64_t>(&stack_relay_call_count->value);
    ASSERT_NE(stack_relay_call_count_value, nullptr);
    EXPECT_EQ(*stack_relay_call_count_value, 1);

    // A root-owned direct JMP can leave a non-terminal block into one function fragment, whose fallthrough then
    // enters a second function fragment before making another exact tail call.
    request.function = owned_boundary_root;
    const auto owned_boundary_result = service.decompile_now(request);
    ASSERT_TRUE(owned_boundary_result.has_value())
        << (owned_boundary_result.has_value() || owned_boundary_result.error().message.empty()
                ? "owned-fragment boundary decompilation failed"
                : owned_boundary_result.error().message);
    ASSERT_EQ(owned_boundary_result->status, core::DecompilationStatus::complete)
        << (owned_boundary_result->diagnostics.empty() ? "no owned-fragment diagnostics"
                                                       : owned_boundary_result->diagnostics.front().message)
        << owned_boundary_result->c_source;
    EXPECT_EQ(owned_boundary_result->c_source.find("halt_missing()"), std::string::npos)
        << owned_boundary_result->c_source;
    EXPECT_NE(owned_boundary_result->c_source.find("tail_stub_owned_boundary_first_callee"), std::string::npos)
        << owned_boundary_result->c_source;
    const bool named_owned_boundary_second_callee =
        owned_boundary_result->c_source.find("tail_stub_owned_boundary_second_callee") != std::string::npos ||
        owned_boundary_result->c_source.find("func_0x00005830()") != std::string::npos;
    EXPECT_TRUE(named_owned_boundary_second_callee) << owned_boundary_result->c_source;
    const auto owned_boundary_span = std::ranges::find_if(
        spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
            if (span.name != "decompiler.cross_edge.recovery")
                return false;
            const auto entry = std::ranges::find(span.attributes, "recode.function.entry_address",
                                                 &telemetry::Field::key);
            const auto* value = entry == span.attributes.end() ? nullptr : std::get_if<std::int64_t>(&entry->value);
            return value != nullptr &&
                   *value == static_cast<std::int64_t>(TailStubChainMemoryProvider::owned_boundary_root_entry);
        });
    ASSERT_NE(owned_boundary_span, spans.spans().end());
    const auto owned_boundary_direct_tail_sites = std::ranges::find(
        owned_boundary_span->attributes, "recode.decompiler.direct_tail_call_site_count", &telemetry::Field::key);
    ASSERT_NE(owned_boundary_direct_tail_sites, owned_boundary_span->attributes.end());
    const auto* owned_boundary_direct_tail_count =
        std::get_if<std::int64_t>(&owned_boundary_direct_tail_sites->value);
    ASSERT_NE(owned_boundary_direct_tail_count, nullptr);
    std::string owned_boundary_span_attributes;
    for (const auto& attribute : owned_boundary_span->attributes) {
        if (!owned_boundary_span_attributes.empty())
            owned_boundary_span_attributes += ", ";
        owned_boundary_span_attributes += attribute.key;
        if (const auto* value = std::get_if<std::int64_t>(&attribute.value))
            owned_boundary_span_attributes += "=" + std::to_string(*value);
    }
    EXPECT_EQ(*owned_boundary_direct_tail_count, 1) << owned_boundary_span_attributes;

    // Failed target probes must consume the explicit attempt budget even when none of the targets can be decoded.
    request.function = branch_budget_root;
    const auto branch_budget_result = service.decompile_now(request);
    ASSERT_TRUE(branch_budget_result.has_value())
        << (branch_budget_result.has_value() || branch_budget_result.error().message.empty()
                ? "cross-edge attempt-budget decompilation failed"
                : branch_budget_result.error().message);
    const auto branch_budget_span = std::ranges::find_if(
        spans.spans(), [&](const telemetry::CapturedSpanRecord& span) {
            if (span.name != "decompiler.cross_edge.recovery")
                return false;
            const auto entry = std::ranges::find(span.attributes, "recode.function.entry_address",
                                                 &telemetry::Field::key);
            const auto* value = entry == span.attributes.end() ? nullptr : std::get_if<std::int64_t>(&entry->value);
            return value != nullptr &&
                   *value == static_cast<std::int64_t>(TailStubChainMemoryProvider::branch_budget_root_entry);
        });
    ASSERT_NE(branch_budget_span, spans.spans().end());
    const auto candidate_count_field = std::ranges::find(
        branch_budget_span->attributes, "recode.decompiler.root_candidate_count", &telemetry::Field::key);
    const auto attempted_count_field = std::ranges::find(
        branch_budget_span->attributes, "recode.decompiler.attempted_target_count", &telemetry::Field::key);
    ASSERT_NE(candidate_count_field, branch_budget_span->attributes.end());
    ASSERT_NE(attempted_count_field, branch_budget_span->attributes.end());
    const auto* candidate_count_value = std::get_if<std::int64_t>(&candidate_count_field->value);
    const auto* attempted_count_value = std::get_if<std::int64_t>(&attempted_count_field->value);
    ASSERT_NE(candidate_count_value, nullptr);
    ASSERT_NE(attempted_count_value, nullptr);
    EXPECT_EQ(*candidate_count_value, 17);
    EXPECT_EQ(*attempted_count_value, 16);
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
    request.function.name = "pinned_query_function";
    request.function.body.add(core::AddressRange{request.function.key.entry, request.function.key.entry});
    request.providers.pcode = std::make_shared<DisjointBodyPcodeDecoder>();
    request.providers.memory = std::make_shared<DisjointBodyMemoryProvider>();
    request.providers.project = query;
    DecompilerService service({}, query, request.providers.memory);

    // The one-byte RET reaches native analysis and opens a pinned project view for this request.
    const auto result = service.decompile_now(request);

    ASSERT_TRUE(result.has_value()) << (result ? "" : result.error().message);
    EXPECT_EQ(result->status, core::DecompilationStatus::complete);
    EXPECT_TRUE(result->diagnostics.empty());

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
    ASSERT_TRUE(repeated_result.has_value()) << (repeated_result ? "" : repeated_result.error().message);
    EXPECT_EQ(repeated_result->status, core::DecompilationStatus::complete);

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
    auto object_store = storage_objects::ObjectStore::open(temporary_directory.path / "objects");
    ASSERT_TRUE(object_store) << (object_store ? "" : object_store.error().message);
    auto event_log = event_store::AppendOnlyLog::open(temporary_directory.path / "events.log");
    ASSERT_TRUE(event_log);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        temporary_directory.path / "projection.sqlite", storage::SqliteConnectionOptions{}, *object_store, *event_log);
    ASSERT_TRUE(projection_store->open(project_id));
    auto query = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(
        project_id, projection_store, *object_store);
    auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
    auto coordinator = recode::runtime::projections::ProjectionCoordinator{
        *event_log, query, projection_store, bus};
    std::vector<core::Instruction> listing_instructions;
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
        listing_instructions.push_back(std::move(instruction));
    }
    const core::AddressSpaceId ram{"ram"};
    constexpr std::uint64_t listing_scope_size = listing_storage::instruction_chunk_scope_size;
    constexpr std::uint64_t first_listing_address = 0x2000U;
    const std::uint64_t listing_scope_start = first_listing_address - first_listing_address % listing_scope_size;
    const listing_storage::InstructionChunkHeader listing_header{
        ram, "fallback-image", listing_scope_start, listing_scope_start + listing_scope_size - 1U,
        "fixture-decoder", "architecture-initialization-fallback", std::string(64U, 'a'),
        "architecture-initialization-fallback-decoder-v1-" + std::string(64U, 'b')};
    auto listing_chunk = listing_storage::publish_instruction_chunk(
        **object_store, project_id, listing_header, listing_instructions,
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(listing_chunk) << (listing_chunk ? "" : listing_chunk.error().message);
    std::vector<core::events::EventDraft> drafts;
    drafts.push_back(std::move(*listing_chunk));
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
    request.function.body.add(core::AddressRange{request.function.key.entry, request.function.key.entry});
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
    EXPECT_FALSE(descriptions.front().type_is_authoritative);
    EXPECT_EQ(descriptions[1].address, secondary_address.offset);
    EXPECT_EQ(descriptions[1].name, "secondary_fallback_global");
    EXPECT_EQ(descriptions[2].address, named_export.address->offset);
    EXPECT_EQ(descriptions[2].name, "engine_state_export");
}

/// Treats an imported GZF LABEL as a native global only when an exact typed data object backs the address.
TEST(DecompilerServiceSymbolProvider, ResolvesTypedImportedLabelAsGlobalDataSymbol) {
    const core::AddressSpaceId ram{"ram"};
    const core::Address address{ram, 0x14000c348U};
    core::Symbol vtable_label;
    vtable_label.id = core::EntityId{"Symbols:2896"};
    vtable_label.address = address;
    vtable_label.name = "__7Ped_engine_6B";
    vtable_label.kind = core::SymbolKind::label;
    vtable_label.primary = true;
    vtable_label.source = core::SymbolSource::import;
    core::Symbol code_label = vtable_label;
    code_label.id = core::EntityId{"Symbols:2897"};
    code_label.address = core::Address{ram, address.offset + 16U};
    code_label.name = "Ped::update";

    core::DataTypeDescriptor vtable_type;
    vtable_type.id = "Ped-vtable-type";
    vtable_type.kind = core::DataTypeKind::array;
    vtable_type.element_type = "function-pointer";
    vtable_type.element_count = 2U;
    vtable_type.size = 16U;
    ProjectTypeSnapshot data_types;
    data_types.pointer_size = 8U;
    data_types.by_id.emplace(vtable_type.id, vtable_type);

    core::DataObject vtable_data;
    vtable_data.id = core::EntityId{"data:Ped-vtable"};
    vtable_data.range = core::AddressRange{address, core::Address{ram, address.offset + 15U}};
    vtable_data.type_state = core::FactState::present;
    vtable_data.type = core::DataTypeId{vtable_type.id};
    vtable_data.selection = core::CandidateSelectionState::selected;
    const std::array symbols{vtable_label, code_label};
    const std::array data_objects{vtable_data};

    const auto descriptions = project_data_symbol_descriptions(symbols, data_types, nullptr, data_objects, ram);

    ASSERT_EQ(descriptions.size(), 1U);
    EXPECT_EQ(descriptions.front().address, address.offset);
    EXPECT_EQ(descriptions.front().name, "__7Ped_engine_6B");
    EXPECT_EQ(descriptions.front().kind, recode::decompiler::SymbolKind::data);
    EXPECT_EQ(descriptions.front().type_name, vtable_type.id);
    EXPECT_EQ(descriptions.front().size, vtable_type.size);
    EXPECT_TRUE(descriptions.front().type_is_authoritative);
}

/// Keeps a referenced table's name and exposes a directly referenced selected string even without a symbol row.
TEST(DecompilerServiceSymbolProvider, ResolvesReferencedGlobalWhenPointerIsOnlyStored) {
    struct TemporaryDirectory final {
        std::filesystem::path path;
        ~TemporaryDirectory() {
            std::error_code error;
            std::filesystem::remove_all(path, error);
        }
    };
    TemporaryDirectory temporary_directory{
        std::filesystem::temp_directory_path() /
        ("recode-decompiler-reference-global-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))};
    std::filesystem::create_directories(temporary_directory.path);

    const core::ProjectId project_id{"decompiler-reference-global"};
    auto event_log = event_store::AppendOnlyLog::open(temporary_directory.path / "events.log");
    ASSERT_TRUE(event_log);
    storage::SqliteConnectionOptions connection_options;
    connection_options.memory_database = true;
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        "decompiler-reference-global", connection_options, nullptr, *event_log);
    ASSERT_TRUE(projection_store->open(project_id));
    auto query = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(project_id, projection_store);
    auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
    auto coordinator = recode::runtime::projections::ProjectionCoordinator{
        *event_log, query, projection_store, bus};

    const core::AddressSpaceId ram{"ram"};
    const core::Address instruction_address{ram, 0x140001ee5U};
    const core::Address string_instruction_address{ram, instruction_address.offset + 7U};
    const core::Address global_address{ram, 0x14000c348U};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"reference-global-root"},
                                 core::Address{ram, 0x140001ed0U}};
    root.name = "Ped_constructor";
    root.source = "test";
    root.analysis_status = "ready";
    root.body.add(core::AddressRange{root.key.entry, core::Address{ram, 0x140001ef0U}});
    root.instruction_starts = {instruction_address.offset, string_instruction_address.offset};

    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"reference-global-lea"}, instruction_address};
    instruction.length = 7U;
    instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x48U, 0x8dU, 0x05U, 0x00U, 0x00U, 0x00U, 0x00U}};
    instruction.mnemonic = "LEA";
    instruction.assembly = "LEA RAX,[vftable]";
    instruction.architecture = "x86-64";

    core::Instruction string_instruction = instruction;
    string_instruction.key = core::InstructionKey{core::EntityId{"reference-global-string-lea"},
                                                   string_instruction_address};
    string_instruction.assembly = "LEA RAX,[exception_message]";

    core::Symbol vtable;
    vtable.id = core::EntityId{"Symbols:2896"};
    vtable.address = global_address;
    vtable.name = "__7Ped_engine_6B";
    vtable.kind = core::SymbolKind::data;
    vtable.primary = true;
    vtable.source = core::SymbolSource::import;
    vtable.data_type = core::DataTypeId{"vtable-array"};

    core::DataTypeDescriptor vtable_type;
    vtable_type.id = vtable.data_type->value();
    vtable_type.kind = core::DataTypeKind::array;
    vtable_type.element_type = "function-pointer";
    vtable_type.element_count = 3U;
    vtable_type.size = 24U;

    const core::Address string_address{ram, global_address.offset + 16U};
    core::DataObject string_object;
    string_object.id = core::EntityId{"data:exception-message"};
    string_object.range = core::AddressRange{string_address, core::Address{ram, string_address.offset + 13U}};
    string_object.value_state = core::FactState::present;
    string_object.value = "bad exception";
    string_object.selection = core::CandidateSelectionState::selected;
    string_object.string_value = true;

    core::Reference reference;
    reference.id = core::EntityId{"reference:Ped-vtable"};
    reference.source = instruction_address;
    reference.target = global_address;
    reference.kind = core::ReferenceKind::data;
    reference.origin = core::ReferenceOrigin::analysis;
    reference.provenance = core::events::analyzer_reference_provenance("reference-global-root", "test-reference");
    reference.id = core::events::analyzer_reference_row_id("reference-global-root", "test-reference", reference);

    core::Reference string_reference = reference;
    string_reference.id = core::EntityId{"reference:exception-message"};
    string_reference.source = string_instruction_address;
    string_reference.target = string_address;
    string_reference.provenance = core::events::analyzer_reference_provenance("reference-global-root", "test-reference");
    string_reference.id = core::events::analyzer_reference_row_id(
        "reference-global-root", "test-reference", string_reference);

    const core::CorrelationId correlation{"reference-global-publication"};
    const std::array references{reference, string_reference};
    const auto reference_event = core::events::analyzer_reference_set_state_changed(
        project_id, "reference-global-root", "test-reference", "1", "fixture", references, correlation);
    ASSERT_TRUE(reference_event) << (reference_event ? "" : reference_event.error().message);
    std::vector<core::events::EventDraft> drafts{
        core::events::function_state_changed(project_id, root, correlation),
        core::events::listing_state_changed(project_id, instruction, correlation),
        core::events::listing_state_changed(project_id, string_instruction, correlation),
        core::events::symbol_state_changed(project_id, vtable, correlation),
        core::events::data_object_state_changed(project_id, string_object, correlation),
        *reference_event,
    };
    const auto committed = coordinator.commit(project_id, drafts);
    ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);

    const std::array reference_sources{instruction_address};
    const auto published_references = query->references_from_pages(reference_sources, 0U, 64U);
    ASSERT_TRUE(published_references) << (published_references ? "" : published_references.error().message);
    ASSERT_EQ(published_references->size(), 1U);
    ASSERT_EQ(published_references->front().references.size(), 1U);

    auto project_catalog = std::make_shared<ProjectSymbolCatalogSnapshot>();
    project_catalog->address_space = ram.name();
    std::string exception_stage;
    auto data_types = std::make_shared<ProjectTypeSnapshot>();
    data_types->pointer_size = 8U;
    data_types->by_id.emplace(vtable_type.id, vtable_type);
    QueryImportedTailCallProvider provider{
        query, project_catalog, nullptr, ram, root, exception_stage, {}, data_types, {}};
    const std::array unrelated_memory_access{
        recode::decompiler::DataAccessDescription{"ram", 0x1000U, 0x1000U}};

    const auto resolved_symbols = provider.symbols_for_data_accesses(unrelated_memory_access);

    ASSERT_EQ(resolved_symbols.size(), 2U);
    EXPECT_EQ(resolved_symbols.front().address, global_address.offset);
    EXPECT_EQ(resolved_symbols.front().name, "__7Ped_engine_6B");
    EXPECT_EQ(resolved_symbols.front().kind, recode::decompiler::SymbolKind::data);
    EXPECT_TRUE(resolved_symbols.front().referenced_data_target);
    EXPECT_EQ(resolved_symbols.front().array_extent_limit, 16U);
    const auto referenced_string = std::ranges::find_if(resolved_symbols, [&](const auto& symbol) {
        return symbol.address == string_address.offset;
    });
    ASSERT_NE(referenced_string, resolved_symbols.end());
    EXPECT_EQ(referenced_string->kind, recode::decompiler::SymbolKind::data);
    EXPECT_EQ(referenced_string->size, 14U);
    EXPECT_TRUE(referenced_string->string_data);
    EXPECT_TRUE(referenced_string->referenced_data_target);

    // A selected string at an observed address remains mapped even without an independent project symbol row.
    const std::array observed_string_address{
        recode::decompiler::DataAccessDescription{"", string_address.offset, string_address.offset, true}};
    const auto bounded_symbols = provider.symbols_for_data_accesses(observed_string_address);
    ASSERT_EQ(bounded_symbols.size(), 2U);
    const auto bounded_vtable = std::ranges::find_if(bounded_symbols, [&](const auto& symbol) {
        return symbol.address == global_address.offset;
    });
    ASSERT_NE(bounded_vtable, bounded_symbols.end());
    EXPECT_TRUE(bounded_vtable->referenced_data_target);
    EXPECT_EQ(bounded_vtable->size, 24U);
    EXPECT_EQ(bounded_vtable->array_extent_limit, 16U);
    const auto observed_string = std::ranges::find_if(bounded_symbols, [&](const auto& symbol) {
        return symbol.address == string_address.offset;
    });
    ASSERT_NE(observed_string, bounded_symbols.end());
    EXPECT_TRUE(observed_string->string_data);
}

/// Uses the full imported array extent when a typed global symbol describes only its first pointer element.
TEST(DecompilerServiceSymbolProvider, PreservesTypedImportedArrayGlobalExtent) {
    const core::AddressSpaceId ram{"ram"};
    const core::Address global_address{ram, 0x14001a000U};
    const core::DataTypeId pointer_type{"function-pointer"};
    const core::DataTypeId array_type{"function-pointer-array"};

    core::Symbol global;
    global.id = core::EntityId{"function-pointers"};
    global.address = global_address;
    global.name = "function_pointers";
    global.kind = core::SymbolKind::data;
    global.primary = true;
    global.source = core::SymbolSource::import;
    global.data_type = array_type;

    ProjectTypeSnapshot data_types;
    data_types.pointer_size = sizeof(std::uint64_t);
    core::DataTypeDescriptor pointer_descriptor;
    pointer_descriptor.id = pointer_type.value();
    pointer_descriptor.kind = core::DataTypeKind::pointer;
    pointer_descriptor.element_type = "void";
    core::DataTypeDescriptor array_descriptor;
    array_descriptor.id = array_type.value();
    array_descriptor.kind = core::DataTypeKind::array;
    array_descriptor.element_type = pointer_type.value();
    array_descriptor.element_count = 32U;
    data_types.by_id.emplace(pointer_type.value(), pointer_descriptor);
    data_types.by_id.emplace(array_type.value(), array_descriptor);
    const std::array symbols{global};
    const std::array<core::DataObject, 0U> data_objects{};
    const auto descriptions = project_data_symbol_descriptions(symbols, data_types, nullptr, data_objects, ram);

    ASSERT_EQ(descriptions.size(), 1U);
    EXPECT_EQ(descriptions.front().name, "function_pointers");
    EXPECT_EQ(descriptions.front().type_name, array_type.value());
    EXPECT_EQ(descriptions.front().size, 32U * sizeof(std::uint64_t));
    EXPECT_TRUE(descriptions.front().type_is_authoritative);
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
    QueryImportedTailCallProvider provider{
        query, catalog, nullptr, ram, root, exception_stage, {}, {},
        {recode::decompiler::MemoryRangeDescription{"ram", 0x1000U, 8U}}};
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

/// Recreates Ghidra's per-access DAT labels for otherwise untyped immutable data without querying project-wide symbols.
TEST(DecompilerServiceSymbolProvider, SynthesizesDefaultNamesForReadonlyAccessesOnly) {
    const core::AddressSpaceId ram{"ram"};
    auto catalog = std::make_shared<ProjectSymbolCatalogSnapshot>();
    auto query = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(
        core::ProjectId{"readonly-default-symbols"});
    core::FunctionSnapshot root;
    root.key.entity = core::EntityId{"readonly-default-symbols-root"};
    root.key.entry = core::Address{ram, 0x3000U};
    std::string exception_stage;
    auto types = std::make_shared<ProjectTypeSnapshot>();
    QueryImportedTailCallProvider provider{
        query, catalog, nullptr, ram, root, exception_stage, {}, types,
        {recode::decompiler::MemoryRangeDescription{"ram", 0x1000U, 0x100U}}};
    const std::array accesses{
        recode::decompiler::DataAccessDescription{"ram", 0x1010U, 0x101fU},
        recode::decompiler::DataAccessDescription{"ram", 0x1020U, 0x1023U},
        recode::decompiler::DataAccessDescription{"ram", 0x10f8U, 0x1103U},
        recode::decompiler::DataAccessDescription{"ram", 0x2000U, 0x2003U},
        recode::decompiler::DataAccessDescription{"", 0x1030U, 0x1030U, true},
    };

    const auto selected = provider.symbols_for_data_accesses(accesses);

    ASSERT_EQ(selected.size(), 2U);
    EXPECT_EQ(selected[0].name, "DAT_1010");
    EXPECT_EQ(selected[0].address, 0x1010U);
    EXPECT_EQ(selected[0].space, "ram");
    EXPECT_EQ(selected[0].kind, recode::decompiler::SymbolKind::data);
    EXPECT_EQ(selected[0].size, 0U);
    EXPECT_TRUE(selected[0].type_name.empty());
    EXPECT_FALSE(selected[0].read_only);
    EXPECT_EQ(selected[1].name, "DAT_1020");
    EXPECT_TRUE(provider.symbol_at(0x1010U));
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

/// Keeps GZF's missing-return sentinel open for native return and parameter inference.
TEST(DecompilerServicePrototypeProvider, InfersGzfDefaultReturnInsteadOfLockingVoid) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"gzf-default-return"}, core::Address{code_space, 0x1800U}};
    root.name = "gzf_default_return";
    root.source = "ghidra.gzf";

    QueryPrototypeProvider provider{nullptr, code_space, root};
    const auto inferred = provider.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(inferred);
    EXPECT_EQ(inferred->return_type, "type.undefined8");
    EXPECT_TRUE(inferred->infer_inputs);
    EXPECT_TRUE(inferred->parameters.empty());
    const auto assumptions = provider.captured_prototype_assumptions();
    ASSERT_TRUE(assumptions);
    ASSERT_EQ(assumptions->size(), 1U);
    ASSERT_TRUE((*assumptions)[0].prototype);
    EXPECT_EQ((*assumptions)[0].prototype->return_type, "type.undefined8");
    EXPECT_TRUE((*assumptions)[0].prototype->infer_inputs);
}

/// Leaves a root with no canonical signature open to parameter recovery after analysis changes its source label.
TEST(DecompilerServicePrototypeProvider, InfersMissingRootPrototypeRegardlessOfSnapshotOrigin) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"missing-analysis-prototype"}, core::Address{code_space, 0x1810U}};
    root.name = "missing_analysis_prototype";
    root.source = "analysis";

    QueryPrototypeProvider provider{nullptr, code_space, root};
    const auto inferred = provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(inferred);
    EXPECT_EQ(inferred->return_type, "type.undefined8");
    EXPECT_TRUE(inferred->infer_inputs);
    EXPECT_TRUE(inferred->parameters.empty());

    // A no-return fact describes control flow, not an empty input ABI. Native analysis must still be able to recover
    // registers forwarded through a terminal indirect call.
    root.no_return = true;
    QueryPrototypeProvider non_returning_provider{nullptr, code_space, root};
    const auto non_returning = non_returning_provider.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(non_returning);
    EXPECT_EQ(non_returning->return_type, "type.undefined8");
    EXPECT_TRUE(non_returning->no_return);
    EXPECT_TRUE(non_returning->infer_inputs);
    EXPECT_TRUE(non_returning->parameters.empty());
}

/// Leaves a generated prototype with undefined scalar inputs unlocked so native analysis can select GPR/XMM storage.
TEST(DecompilerServicePrototypeProvider, UnlocksGeneratedPrototypeWithUnclassifiedScalarParameters) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"generated-undefined-input-prototype"},
                                 core::Address{code_space, 0x1830U}};
    root.name = "generated_undefined_input_prototype";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.source = "generated_source";
    signature.parameters.push_back(core::FunctionParameter{
        .name = "buffer", .type = core::DataTypeId{"type.undefined4"}, .ordinal = 0U});
    root.signature = signature;

    QueryPrototypeProvider provider{nullptr, code_space, root};
    const auto projected = provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(projected);
    EXPECT_TRUE(projected->infer_inputs);
    ASSERT_EQ(projected->parameters.size(), 1U);
    EXPECT_EQ(projected->parameters.front().type_name, "type.undefined4");
}

/// Treats an imported empty signature with no ABI facts as provisional, while preserving explicit user prototypes.
TEST(DecompilerServicePrototypeProvider, UnlocksUnspecifiedImportedEmptySignature) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"gzf-empty-prototype"}, core::Address{code_space, 0x1820U}};
    root.name = "gzf_empty_prototype";
    root.source = "analysis";
    core::FunctionSignature imported_signature;
    imported_signature.return_type = core::DataTypeId{"type.undefined8"};
    imported_signature.source = "ghidra.gzf";
    root.signature = imported_signature;

    QueryPrototypeProvider imported_provider{nullptr, code_space, root};
    const auto inferred = imported_provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(inferred);
    EXPECT_EQ(inferred->calling_convention, "default");
    EXPECT_EQ(inferred->return_type, "type.undefined8");
    EXPECT_TRUE(inferred->infer_inputs);
    EXPECT_TRUE(inferred->parameters.empty());

    imported_signature.source = "user";
    root.signature = imported_signature;
    QueryPrototypeProvider user_provider{nullptr, code_space, root};
    const auto explicit_user = user_provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(explicit_user);
    EXPECT_FALSE(explicit_user->infer_inputs);
    EXPECT_TRUE(explicit_user->parameters.empty());
}

/// Recovers additional used registers when an imported non-empty prototype has no authoritative ABI convention.
TEST(DecompilerServicePrototypeProvider, UnlocksImportedPartialPrototypeWithUnknownCallingConvention) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"gzf-partial-prototype"}, core::Address{code_space, 0x1828U}};
    root.name = "gzf_partial_prototype";

    core::FunctionSignature imported_signature;
    imported_signature.return_type = core::DataTypeId{"type.void"};
    imported_signature.calling_convention.name = "unknown";
    imported_signature.source = "ghidra.gzf";
    imported_signature.parameters.push_back(core::FunctionParameter{
        .name = "param_1", .type = core::DataTypeId{"type.int4"}, .ordinal = 0U});
    root.signature = imported_signature;

    QueryPrototypeProvider imported_provider{nullptr, code_space, root};
    const auto imported = imported_provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(imported);
    EXPECT_TRUE(imported->infer_inputs);
    EXPECT_EQ(imported->return_type, "type.undefined8");
    ASSERT_EQ(imported->parameters.size(), 1U);
    EXPECT_EQ(imported->parameters.front().type_name, "type.int4");

    // Explicit user and PDB signatures remain fixed even if their convention label is absent.
    imported_signature.source = "user";
    root.signature = imported_signature;
    QueryPrototypeProvider user_provider{nullptr, code_space, root};
    const auto user = user_provider.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(user);
    EXPECT_FALSE(user->infer_inputs);
    EXPECT_EQ(user->return_type, "type.void");

    imported_signature.source = "pdb";
    root.signature = imported_signature;
    QueryPrototypeProvider pdb_provider{nullptr, code_space, root};
    const auto pdb = pdb_provider.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(pdb);
    EXPECT_FALSE(pdb->infer_inputs);
    EXPECT_EQ(pdb->return_type, "type.void");
}

TEST(DecompilerServicePrototypeProvider, InfersWeakVoidReturnIndependentlyOfFixedInputs) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = {core::EntityId{"weak-return"}, core::Address{code_space, 0x1828U}};
    root.name = "weak_return";
    core::FunctionSignature signature;
    signature.source = "ghidra.gzf";
    signature.return_type = core::DataTypeId{"void_t"};
    signature.calling_convention.name = "__cdecl";
    signature.parameters.push_back(core::FunctionParameter{
        .name = "value", .type = core::DataTypeId{"type.int4"}, .ordinal = 0U});
    root.signature = signature;
    QueryPrototypeProvider provider{nullptr, code_space, root};
    const auto inferred = provider.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(inferred);
    EXPECT_FALSE(inferred->infer_inputs);
    EXPECT_EQ(inferred->return_type, "type.undefined8");
    ASSERT_EQ(inferred->parameters.size(), 1U);

    root.signature->source = "user";
    QueryPrototypeProvider explicit_void{nullptr, code_space, root};
    const auto authoritative = explicit_void.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(authoritative);
    EXPECT_EQ(authoritative->return_type, "void_t");
}

/// Keeps a known non-empty imported thunk ABI fixed even when its saved convention label is unknown.
TEST(DecompilerServicePrototypeProvider, LocksImportedThunkPrototypeWithUnknownCallingConvention) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot thunk;
    thunk.key = core::FunctionKey{core::EntityId{"gzf-thunk"}, core::Address{code_space, 0x1830U}};
    thunk.name = "gzf_thunk";
    thunk.thunk_target = core::FunctionKey{
        core::EntityId{"gzf-thunk-target"}, core::Address{core::AddressSpaceId{"ghidra-external"}, 0x24U}};
    thunk.thunk_target_state = core::FactState::present;

    core::FunctionSignature imported_signature;
    imported_signature.return_type = core::DataTypeId{"type.void"};
    imported_signature.calling_convention.name = "unknown";
    imported_signature.source = "ghidra.gzf";
    for (std::uint32_t ordinal{}; ordinal < 6U; ++ordinal) {
        imported_signature.parameters.push_back(core::FunctionParameter{
            .name = "param_" + std::to_string(ordinal + 1U),
            .type = core::DataTypeId{"type.pointer"}, .ordinal = ordinal});
    }
    thunk.signature = imported_signature;

    QueryPrototypeProvider provider{nullptr, code_space, thunk};
    const auto prototype = provider.prototype_at(thunk.key.entry.offset);

    ASSERT_TRUE(prototype);
    EXPECT_FALSE(prototype->infer_inputs);
    ASSERT_EQ(prototype->parameters.size(), 6U);
    EXPECT_EQ(prototype->parameters[0].type_name, "type.pointer");
    EXPECT_EQ(prototype->parameters[5].type_name, "type.pointer");
}

/// Inherits the exact entry-JMP ABI despite detached unreachable tail blocks, while preserving user prototypes.
TEST(DecompilerServicePrototypeProvider, ForwardsEntryJumpPrototypeAcrossDetachedUnreachableBlocks) {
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
    root.body.add(core::AddressRange{core::Address{code_space, root.key.entry.offset + 0x1BU},
                                     core::Address{code_space, root.key.entry.offset + 0x1FU}});
    root.body.add(core::AddressRange{core::Address{code_space, root.key.entry.offset + 0x42U},
                                     core::Address{code_space, root.key.entry.offset + 0x46U}});
    root.instruction_starts = {root.key.entry.offset, root.key.entry.offset + 0x1BU,
                               root.key.entry.offset + 0x42U};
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
    target_signature.source = "generated_source";
    target_signature.parameters.push_back(core::FunctionParameter{
        .name = "param_1", .type = core::DataTypeId{"type.undefined8"}, .ordinal = 0U});
    target_signature.parameters.push_back(core::FunctionParameter{
        .name = "param_2", .type = core::DataTypeId{"type.int4"}, .ordinal = 1U});
    target_signature.parameters.push_back(core::FunctionParameter{
        .name = "param_3", .type = core::DataTypeId{"type.uint4"}, .ordinal = 2U});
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
    core::FunctionSnapshot zero_parameter_callee;
    zero_parameter_callee.key = core::FunctionKey{core::EntityId{"zero-parameter-callee"},
                                                  core::Address{code_space, 0x5100U}};
    zero_parameter_callee.name = "zero_parameter_callee";
    zero_parameter_callee.source = "fixture";
    zero_parameter_callee.analysis_status = "ready";
    zero_parameter_callee.body.add(core::AddressRange{zero_parameter_callee.key.entry,
                                                       zero_parameter_callee.key.entry});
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
    auto detached_jump_one = tail_jump;
    detached_jump_one.key = core::InstructionKey{
        core::EntityId{"direct-tail-detached-jump-one"},
        core::Address{code_space, root.key.entry.offset + 0x1BU}};
    detached_jump_one.mnemonic = "JMP";
    detached_jump_one.assembly = "JMP 0x5100";
    detached_jump_one.flow.kind = core::FlowKind::branch;
    detached_jump_one.flow.target = core::Address{code_space, 0x5100U};
    auto detached_jump_two = tail_jump;
    detached_jump_two.key = core::InstructionKey{
        core::EntityId{"direct-tail-detached-jump-two"},
        core::Address{code_space, root.key.entry.offset + 0x42U}};
    detached_jump_two.mnemonic = "JMP";
    detached_jump_two.assembly = "JMP 0x5200";
    detached_jump_two.flow.kind = core::FlowKind::branch;
    detached_jump_two.flow.target = core::Address{code_space, 0x5200U};

    constexpr std::uint64_t listing_scope_size = listing_storage::instruction_chunk_scope_size;
    const std::uint64_t listing_scope_start =
        root.key.entry.offset - root.key.entry.offset % listing_scope_size;
    const listing_storage::InstructionChunkHeader listing_header{
        code_space, "direct-tail-image", listing_scope_start, listing_scope_start + listing_scope_size - 1U,
        "fixture-decoder", "direct-tail-root", std::string(64U, 'a'),
        "direct-tail-decoder-v1-" + std::string(64U, 'b')};
    const std::array instructions{tail_jump, detached_jump_one, detached_jump_two};
    auto listing_chunk = listing_storage::publish_instruction_chunk(
        **object_store, project_id, listing_header, instructions,
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(listing_chunk) << (listing_chunk ? "" : listing_chunk.error().message);
    std::vector<core::events::EventDraft> drafts;
    drafts.push_back(core::events::function_state_changed(project_id, root, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, target, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, ordinary_callee, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, zero_parameter_callee, correlation));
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
    ASSERT_EQ((*cached_root_instructions)->size(), 3U);
    EXPECT_EQ((*cached_root_instructions)->front().key.address, root.key.entry);
    EXPECT_EQ((*cached_root_instructions)->front().length, 5U);
    auto decoder = std::make_shared<ConditionalBlockRecoveryPcodeDecoder>();
    auto memory = std::make_shared<ConditionalBlockRecoveryMemoryProvider>();
    auto pcode = std::make_shared<ContractPcodeProvider>(decoder, memory, query, instruction_cache, code_space);
    std::size_t direct_tail_signature_recovery_count{};
    std::size_t ordinary_callee_signature_recovery_count{};
    const auto recover_signature = [&](const core::FunctionSnapshot& function,
                                       std::shared_ptr<const core::contracts::IProjectQuery> project_query,
                                       std::uint64_t artifact_source_run_id_exclusive_ceiling) {
        EXPECT_EQ(project_query.get(), query.get());
        EXPECT_EQ(artifact_source_run_id_exclusive_ceiling, 57U);
        if (function.key.entity.value() == "direct-tail-target") {
            ++direct_tail_signature_recovery_count;
            return std::optional<core::FunctionSignature>{target_signature};
        }
        if (function.key.entity.value() == "ordinary-callee") {
            ++ordinary_callee_signature_recovery_count;
            return std::optional<core::FunctionSignature>{ordinary_callee_signature};
        }
        if (function.key.entity.value() == "zero-parameter-callee") {
            core::FunctionSignature signature;
            signature.return_type = core::DataTypeId{"type.void"};
            signature.source = "generated_source";
            return std::optional<core::FunctionSignature>{std::move(signature)};
        }
        ADD_FAILURE() << "Unexpected signature recovery for " << function.key.entity.value();
        return std::optional<core::FunctionSignature>{};
    };
    QueryPrototypeProvider inferred{query, code_space, root, {}, recode::decompiler::make_x86_64_architecture(),
                                    {}, false, pcode, instruction_cache, recover_signature, false, false, 57U};
    const std::array prototype_prefetch_entries{target.key.entry.offset, ordinary_callee.key.entry.offset,
                                                zero_parameter_callee.key.entry.offset};
    inferred.prefetch(prototype_prefetch_entries);
    const auto forwarded = inferred.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(forwarded);
    EXPECT_TRUE(inferred.forwarded_direct_tail_prototype());
    EXPECT_TRUE(forwarded->direct_tail_thunk);
    EXPECT_FALSE(forwarded->infer_inputs);
    EXPECT_EQ(direct_tail_signature_recovery_count, 1U);
    ASSERT_EQ(forwarded->parameters.size(), 3U);
    EXPECT_EQ(forwarded->parameters.front().name, "param_1");
    EXPECT_EQ(forwarded->parameters.front().type_name, "type.undefined8");
    EXPECT_EQ(forwarded->parameters[1].type_name, "type.int4");
    EXPECT_EQ(forwarded->parameters[2].type_name, "type.uint4");
    const auto forwarded_target = inferred.prototype_at(target.key.entry.offset);
    ASSERT_TRUE(forwarded_target);
    EXPECT_FALSE(forwarded_target->direct_tail_thunk);
    EXPECT_FALSE(forwarded_target->infer_inputs);
    ASSERT_EQ(forwarded_target->parameters.size(), 3U);
    EXPECT_EQ(forwarded_target->parameters.front().name, "param_1");
    EXPECT_EQ(forwarded_target->parameters.front().type_name, "type.undefined8");

    const auto recovered_ordinary_callee = inferred.prototype_at(ordinary_callee.key.entry.offset);
    ASSERT_TRUE(recovered_ordinary_callee);
    EXPECT_EQ(recovered_ordinary_callee->return_type, "type.undefined8");
    EXPECT_FALSE(recovered_ordinary_callee->infer_inputs);
    ASSERT_EQ(recovered_ordinary_callee->parameters.size(), 6U);
    EXPECT_EQ(recovered_ordinary_callee->parameters[0].type_name, "type.int8");
    EXPECT_EQ(recovered_ordinary_callee->parameters[5].type_name, "type.float4");
    const auto cached_ordinary_callee = inferred.prototype_at(ordinary_callee.key.entry.offset);
    ASSERT_TRUE(cached_ordinary_callee);
    EXPECT_EQ(ordinary_callee_signature_recovery_count, 1U);

    // The generated body has already classified this callee as zero-argument; treating arbitrary caller registers as
    // new inputs would break its C++ call contract, while the unknown return must remain available from live RAX.
    const auto recovered_zero_parameter_callee = inferred.prototype_at(zero_parameter_callee.key.entry.offset);
    ASSERT_TRUE(recovered_zero_parameter_callee);
    EXPECT_FALSE(recovered_zero_parameter_callee->infer_inputs);
    EXPECT_TRUE(recovered_zero_parameter_callee->parameters.empty());
    EXPECT_EQ(recovered_zero_parameter_callee->return_type, "type.undefined8");

    // A short straight-line wrapper sets an outgoing register before its terminal JMP. It shares the target's
    // result, but borrowing the target's three input slots would turn the wrapper's computed argument into a formal.
    auto prefixed_root = root;
    prefixed_root.key.entry.offset = root.key.entry.offset + 0x70U;
    prefixed_root.body = {};
    prefixed_root.body.add(core::AddressRange{prefixed_root.key.entry,
        core::Address{code_space, prefixed_root.key.entry.offset + 7U}});
    prefixed_root.instruction_starts = {prefixed_root.key.entry.offset, prefixed_root.key.entry.offset + 3U};
    prefixed_root.signature.reset();
    auto register_copy = tail_jump;
    register_copy.key = {core::EntityId{"direct-tail-prefix"}, prefixed_root.key.entry};
    register_copy.length = 3U;
    register_copy.bytes = core::Bytes{std::vector<std::uint8_t>{0x4CU, 0x8BU, 0x02U}};
    register_copy.mnemonic = "MOV";
    register_copy.assembly = "MOV R8, [RDX]";
    register_copy.flow = {};
    auto terminal_jump = tail_jump;
    terminal_jump.key = {core::EntityId{"direct-tail-prefixed-jump"},
                         core::Address{code_space, prefixed_root.key.entry.offset + 3U}};
    terminal_jump.flow.kind = core::FlowKind::branch;
    terminal_jump.flow.target = target.key.entry;
    const std::array prefixed_instructions{tail_jump, detached_jump_one, detached_jump_two, register_copy, terminal_jump};
    auto prefixed_chunk = listing_storage::publish_instruction_chunk(
        **object_store, project_id, listing_header, prefixed_instructions,
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(prefixed_chunk);
    const std::array prefixed_drafts{std::move(*prefixed_chunk)};
    ASSERT_TRUE(coordinator.commit(project_id, prefixed_drafts));
    target_signature.return_type = core::DataTypeId{"type.undefined4"};
    QueryPrototypeProvider prefixed{query, code_space, prefixed_root, {}, recode::decompiler::make_x86_64_architecture(),
                                     {}, false, pcode, {}, recover_signature, false, false, 57U};
    const auto forwarded_result = prefixed.prototype_at(prefixed_root.key.entry.offset);
    ASSERT_TRUE(forwarded_result);
    EXPECT_TRUE(forwarded_result->direct_tail_thunk);
    EXPECT_TRUE(forwarded_result->infer_inputs);
    EXPECT_TRUE(forwarded_result->parameters.empty());
    EXPECT_EQ(forwarded_result->return_type, "type.undefined4");

    // A provisional void return must not block result-only forwarding when input metadata exists.
    prefixed_root.signature = root_signature;
    prefixed_root.signature->parameters.push_back(core::FunctionParameter{
        .name = "wrapper_input", .type = core::DataTypeId{"type.int4"}, .ordinal = 0U});
    QueryPrototypeProvider partial{query, code_space, prefixed_root, {}, recode::decompiler::make_x86_64_architecture(),
                                    {}, false, pcode, {}, recover_signature, false, false, 57U};
    const auto partial_result = partial.prototype_at(prefixed_root.key.entry.offset);
    ASSERT_TRUE(partial_result);
    EXPECT_EQ(partial_result->return_type, "type.undefined4");
    ASSERT_EQ(partial_result->parameters.size(), 1U);
    EXPECT_EQ(partial_result->parameters.front().name, "wrapper_input");

    root_signature.source = "user";
    root.signature = root_signature;
    QueryPrototypeProvider explicit_user{query, code_space, root, {}, recode::decompiler::make_x86_64_architecture(),
                                         {}, false, {}, instruction_cache};
    const auto retained = explicit_user.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(retained);
    EXPECT_EQ(retained->return_type, "type.void");
    EXPECT_FALSE(explicit_user.forwarded_direct_tail_prototype());
    EXPECT_TRUE(retained->parameters.empty());
}

/// Keeps an unresolved lambda receiver opaque when namespace metadata does not identify a class datatype.
TEST(DecompilerServicePrototypeProvider, UsesVoidReceiverForUnresolvedNamespacedThisPointer) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"missing-this-prototype"}, core::Address{code_space, 0x1000U}};
    root.name = "operator__";
    root.namespace_name = "app::cleanup::closure";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"void_t"};
    signature.calling_convention = core::CallingConvention{"__thiscall", "windows"};
    signature.parameters.push_back(core::FunctionParameter{
        .name = "value", .type = core::DataTypeId{"int32"}, .ordinal = 0U});
    root.signature = signature;

    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor same_named_enum;
    same_named_enum.id = "type.closure";
    same_named_enum.name = "closure";
    same_named_enum.namespace_name = "app::cleanup";
    same_named_enum.kind = core::DataTypeKind::enumeration;
    same_named_enum.size = 4U;
    types->by_id.emplace(same_named_enum.id, same_named_enum);
    types->id_by_name.emplace(root.namespace_name, same_named_enum.id);

    QueryPrototypeProvider provider{nullptr, code_space, root, {}, recode::decompiler::make_x86_64_architecture(),
                                    types};
    const auto projected = provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(projected);
    ASSERT_EQ(projected->parameters.size(), 2U);
    EXPECT_EQ(projected->parameters[0].name, "this");
    EXPECT_EQ(projected->parameters[0].type_name, "void *");
    EXPECT_TRUE(projected->parameters[0].this_pointer);
    EXPECT_EQ(projected->parameters[1].name, "value");
    EXPECT_FALSE(projected->parameters[1].this_pointer);
}

/// Keeps the implicit receiver opaque when global-class metadata has no recovered receiver type row.
TEST(DecompilerServicePrototypeProvider, UsesVoidGlobalThisPointerWhenOnlyCallingConventionIsAvailable) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"global-class-this-prototype"}, core::Address{code_space, 0x1000U}};
    root.name = "get_raw_ptd";
    root.namespace_name = "__crt_cached_ptd_host";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.__acrt_ptd"};
    signature.calling_convention = core::CallingConvention{"__thiscall", "windows"};
    root.signature = signature;

    QueryPrototypeProvider provider{nullptr, code_space, root};
    const auto projected = provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(projected);
    ASSERT_EQ(projected->parameters.size(), 1U);
    EXPECT_EQ(projected->parameters.front().name, "this");
    EXPECT_EQ(projected->parameters.front().type_name, "void *");
    EXPECT_TRUE(projected->parameters.front().this_pointer);
}

/// Refines an explicit generic receiver using the unique class type already recovered for its namespace.
TEST(DecompilerServicePrototypeProvider, RefinesPersistedVoidThisPointerWithoutChangingParameterOrder) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"persisted-generic-this"}, core::Address{code_space, 0x1000U}};
    root.name = "get_raw_ptd";
    root.namespace_name = "crt::cached_ptd_host";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.calling_convention = core::CallingConvention{"__thiscall", "windows"};
    signature.parameters.push_back(core::FunctionParameter{
        .name = "this", .type = core::DataTypeId{"type.receiver-alias"}, .ordinal = 0U});
    signature.parameters.push_back(core::FunctionParameter{
        .name = "param_1", .type = core::DataTypeId{"type.int4"}, .ordinal = 1U});
    root.signature = signature;

    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.name = "void_t";
    void_type.kind = core::DataTypeKind::void_type;
    types->by_id.emplace(void_type.id, void_type);
    core::DataTypeDescriptor void_pointer;
    void_pointer.id = "type.void-pointer";
    void_pointer.name = "void_t_ptr";
    void_pointer.kind = core::DataTypeKind::pointer;
    void_pointer.element_type = void_type.id;
    void_pointer.size = 8U;
    types->by_id.emplace(void_pointer.id, void_pointer);
    core::DataTypeDescriptor receiver_alias;
    receiver_alias.id = "type.receiver-alias";
    receiver_alias.name = "receiver_alias";
    receiver_alias.kind = core::DataTypeKind::typedef_type;
    receiver_alias.element_type = void_pointer.id;
    types->by_id.emplace(receiver_alias.id, receiver_alias);
    core::DataTypeDescriptor receiver_class;
    receiver_class.id = "type.cached-ptd-host";
    receiver_class.name = "cached_ptd_host";
    receiver_class.namespace_name = "crt";
    receiver_class.kind = core::DataTypeKind::structure;
    receiver_class.size = 0x20U;
    receiver_class.alignment = 8U;
    types->by_id.emplace(receiver_class.id, receiver_class);
    types->id_by_name.emplace(root.namespace_name, receiver_class.id);

    QueryPrototypeProvider provider{nullptr, code_space, root, {}, recode::decompiler::make_x86_64_architecture(), types};
    const auto projected = provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(projected);
    ASSERT_EQ(projected->parameters.size(), 2U);
    EXPECT_EQ(projected->parameters[0].name, "this");
    EXPECT_EQ(projected->parameters[0].type_name, "crt::cached_ptd_host *");
    EXPECT_TRUE(projected->parameters[0].this_pointer);
    EXPECT_EQ(projected->parameters[1].name, "param_1");
    EXPECT_EQ(projected->parameters[1].type_name, "type.int4");
    EXPECT_FALSE(projected->parameters[1].this_pointer);
}

/// Retains an explicitly typed receiver instead of replacing it with the namespace-derived class pointer.
TEST(DecompilerServicePrototypeProvider, PreservesConcretePersistedThisPointerType) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"typed-persisted-this"}, core::Address{code_space, 0x1000U}};
    root.name = "method";
    root.namespace_name = "engine::Object";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.calling_convention = core::CallingConvention{"__thiscall", "windows"};
    signature.parameters.push_back(core::FunctionParameter{
        .name = "this", .type = core::DataTypeId{"type.explicit-receiver"}, .ordinal = 0U});
    root.signature = signature;

    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor concrete_receiver;
    concrete_receiver.id = "type.explicit-receiver";
    concrete_receiver.name = "ObjectPointer";
    concrete_receiver.kind = core::DataTypeKind::pointer;
    concrete_receiver.element_type = "type.explicit-object";
    concrete_receiver.size = 8U;
    types->by_id.emplace(concrete_receiver.id, concrete_receiver);
    core::DataTypeDescriptor receiver_class;
    receiver_class.id = "type.engine-object";
    receiver_class.name = "Object";
    receiver_class.namespace_name = "engine";
    receiver_class.kind = core::DataTypeKind::structure;
    receiver_class.size = 8U;
    types->by_id.emplace(receiver_class.id, receiver_class);
    types->id_by_name.emplace(root.namespace_name, receiver_class.id);

    QueryPrototypeProvider provider{nullptr, code_space, root, {}, recode::decompiler::make_x86_64_architecture(), types};
    const auto projected = provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(projected);
    ASSERT_EQ(projected->parameters.size(), 1U);
    EXPECT_EQ(projected->parameters.front().type_name, concrete_receiver.id);
    EXPECT_TRUE(projected->parameters.front().this_pointer);
}

/// Resolves an imported aggregate whose name was suffixed to avoid a collision with its owning namespace.
TEST(DecompilerServicePrototypeProvider, ResolvesCollisionRenamedSiblingAggregateForPersistedVoidThisPointer) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"collision-renamed-this"}, core::Address{code_space, 0x1000U}};
    root.name = "get_raw_ptd";
    root.namespace_name = "crt::cached_ptd_host";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.calling_convention = core::CallingConvention{"__thiscall", "windows"};
    signature.parameters.push_back(core::FunctionParameter{
        .name = "this_", .type = core::DataTypeId{"type.void-pointer"}, .ordinal = 0U});
    signature.parameters.push_back(core::FunctionParameter{
        .name = "param_1", .type = core::DataTypeId{"type.int4"}, .ordinal = 1U});
    root.signature = signature;

    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.name = "void_t";
    void_type.kind = core::DataTypeKind::void_type;
    types->by_id.emplace(void_type.id, void_type);
    core::DataTypeDescriptor void_pointer;
    void_pointer.id = "type.void-pointer";
    void_pointer.name = "void_t_ptr";
    void_pointer.kind = core::DataTypeKind::pointer;
    void_pointer.element_type = "type.void";
    void_pointer.size = 8U;
    types->by_id.emplace(void_pointer.id, void_pointer);
    core::DataTypeDescriptor receiver_class;
    receiver_class.id = "type.cached-ptd-host-collision";
    receiver_class.name = "cached_ptd_host_";
    receiver_class.namespace_name = "crt";
    receiver_class.kind = core::DataTypeKind::structure;
    receiver_class.size = 0x40U;
    receiver_class.alignment = 8U;
    types->by_id.emplace(receiver_class.id, receiver_class);
    types->id_by_name.emplace("crt::cached_ptd_host_", receiver_class.id);

    QueryPrototypeProvider provider{nullptr, code_space, root, {}, recode::decompiler::make_x86_64_architecture(), types};
    const auto projected = provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(projected);
    ASSERT_EQ(projected->parameters.size(), 2U);
    EXPECT_EQ(projected->parameters[0].name, "this_");
    EXPECT_EQ(projected->parameters[0].type_name, "crt::cached_ptd_host_ *");
    EXPECT_TRUE(projected->parameters[0].this_pointer);
    EXPECT_EQ(projected->parameters[1].name, "param_1");
    EXPECT_EQ(projected->parameters[1].type_name, "type.int4");
    EXPECT_FALSE(projected->parameters[1].this_pointer);
}

/// Synthesizes the exact collision-renamed aggregate receiver when an imported __thiscall row omits it.
TEST(DecompilerServicePrototypeProvider, SynthesizesCollisionRenamedAggregateReceiverForOmittedThisPointer) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"collision-renamed-synthetic-this"},
                                 core::Address{code_space, 0x1000U}};
    root.name = "get_raw_ptd";
    root.namespace_name = "crt::cached_ptd_host";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.calling_convention = core::CallingConvention{"__thiscall", "windows"};
    root.signature = signature;

    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor receiver_class;
    receiver_class.id = "type.cached-ptd-host-collision";
    receiver_class.name = "cached_ptd_host_";
    receiver_class.namespace_name = "crt";
    receiver_class.kind = core::DataTypeKind::structure;
    receiver_class.size = 0x40U;
    receiver_class.alignment = 8U;
    types->by_id.emplace(receiver_class.id, receiver_class);
    types->id_by_name.emplace("crt::cached_ptd_host_", receiver_class.id);

    QueryPrototypeProvider provider{nullptr, code_space, root, {}, recode::decompiler::make_x86_64_architecture(),
                                    types};
    const auto projected = provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(projected);
    ASSERT_EQ(projected->parameters.size(), 1U);
    EXPECT_EQ(projected->parameters.front().name, "this");
    EXPECT_EQ(projected->parameters.front().type_name, "crt::cached_ptd_host_ *");
    EXPECT_TRUE(projected->parameters.front().this_pointer);
}

/// Uses the stored ClassDataTypes qualified name when a projected method namespace maps to a Ghidra class datatype.
TEST(DecompilerServicePrototypeProvider, ResolvesClassDataTypesNamespaceForSynthesizedReceiver) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"class-datatypes-this-prototype"}, core::Address{code_space, 0x1000U}};
    root.name = "vfunction10";
    root.namespace_name = "rage::btAxisSweep3";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"void_t"};
    signature.calling_convention = core::CallingConvention{"__thiscall", "windows"};
    signature.parameters.push_back(core::FunctionParameter{
        .name = "param_1", .type = core::DataTypeId{"undefined8"}, .ordinal = 0U});
    root.signature = signature;

    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor class_type;
    class_type.id = "ghidra.type.btAxisSweep3";
    class_type.name = "btAxisSweep3";
    class_type.namespace_name = "ClassDataTypes::rage::btAxisSweep3";
    class_type.kind = core::DataTypeKind::structure;
    class_type.size = 8U;
    class_type.alignment = 8U;
    types->by_id.emplace(class_type.id, class_type);
    types->id_by_name.emplace("ClassDataTypes::rage::btAxisSweep3::btAxisSweep3", class_type.id);

    QueryPrototypeProvider provider{nullptr, code_space, root, {}, recode::decompiler::make_x86_64_architecture(), types};
    const auto projected = provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(projected);
    ASSERT_EQ(projected->parameters.size(), 2U);
    EXPECT_EQ(projected->parameters[0].name, "this");
    EXPECT_EQ(projected->parameters[0].type_name, "ClassDataTypes::rage::btAxisSweep3::btAxisSweep3 *");
    EXPECT_TRUE(projected->parameters[0].this_pointer);
    EXPECT_EQ(projected->parameters[1].name, "param_1");
}

/// Uses the recovered aggregate-pointer result when a constructor's owner namespace has no exact datatype spelling.
TEST(DecompilerServicePrototypeProvider, TypesConstructorReceiverFromAggregatePointerReturn) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"constructor-this-prototype"}, core::Address{code_space, 0x1000U}};
    root.name = "_LocaleUpdate";
    root.namespace_name = "_LocaleUpdate";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"ghidra.type.locale-update-pointer"};
    signature.calling_convention = core::CallingConvention{"__thiscall", "windows"};
    signature.parameters.push_back(core::FunctionParameter{
        .name = "param_1", .type = core::DataTypeId{"type.int4"}, .ordinal = 0U});
    root.signature = signature;

    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor aggregate;
    aggregate.id = "ghidra.type.locale-update";
    aggregate.name = "_LocaleUpdate_";
    aggregate.kind = core::DataTypeKind::structure;
    aggregate.size = 32U;
    aggregate.alignment = 8U;
    types->by_id.emplace(aggregate.id, aggregate);
    core::DataTypeDescriptor pointer;
    pointer.id = "ghidra.type.locale-update-pointer";
    pointer.name = "ghidra_type_locale_update_pointer";
    pointer.kind = core::DataTypeKind::pointer;
    pointer.element_type = aggregate.id;
    pointer.size = 8U;
    pointer.alignment = 8U;
    types->by_id.emplace(pointer.id, pointer);

    QueryPrototypeProvider provider{nullptr, code_space, root, {}, recode::decompiler::make_x86_64_architecture(),
                                    types};
    const auto projected = provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(projected);
    ASSERT_EQ(projected->parameters.size(), 2U);
    EXPECT_EQ(projected->parameters[0].name, "this");
    EXPECT_EQ(projected->parameters[0].type_name, "_LocaleUpdate_ *");
    EXPECT_TRUE(projected->parameters[0].this_pointer);
    EXPECT_EQ(projected->parameters[1].name, "param_1");
    EXPECT_EQ(projected->parameters[1].type_name, "type.int4");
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

/// Preserves the compiler contract after migration projects the runtime prefix as a namespace.
TEST(DecompilerServicePrototypeProvider, PreservesGuardDispatchFixupAfterNamespaceProjection) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"guard-projected"}, core::Address{code_space, 0x1234U}};
    root.name = "dispatch_icall";
    root.namespace_name = "guard";
    root.signature.emplace();
    root.signature->return_type = core::DataTypeId{"void_t"};
    const auto architecture = recode::decompiler::make_x86_64_architecture();

    const QueryPrototypeProvider projected{nullptr, code_space, root, {}, architecture, {}, true};
    const auto prototype = projected.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(prototype);
    EXPECT_EQ(prototype->call_fixup, std::optional<std::string>{"guard_dispatch_icall"});

    // A similarly named local function in a different namespace is an ordinary direct call.
    root.namespace_name = "app";
    const QueryPrototypeProvider unrelated{nullptr, code_space, root, {}, architecture, {}, true};
    const auto unrelated_prototype = unrelated.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(unrelated_prototype);
    EXPECT_FALSE(unrelated_prototype->call_fixup);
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

/// Builds the x86-64 Windows stack-probe payload from the verified RSP ABI register and rejects other targets.
TEST(DecompilerServicePrototypeProvider, BuildsAllocaProbePcodeOnlyForWindowsX64Rsp) {
    core::ArchitectureDescription source_architecture;
    source_architecture.language_id = "x86:LE:64:default";
    source_architecture.compiler_spec_id = "windows";
    source_architecture.pointer_size = 8U;
    auto native_architecture = recode::decompiler::make_x86_64_architecture();

    const auto fixup = make_windows_x64_alloca_probe_call_fixup(&source_architecture, native_architecture);
    ASSERT_TRUE(fixup);
    EXPECT_EQ(fixup->name, "alloca_probe");
    ASSERT_EQ(fixup->operations.size(), 1U);
    const auto& operation = fixup->operations.front();
    EXPECT_EQ(operation.opcode, std::to_underlying(core::PcodeOpcode::int_add));
    ASSERT_TRUE(operation.output);
    const auto rsp = std::ranges::find(native_architecture.registers, "RSP",
                                       &recode::decompiler::RegisterDescription::name);
    ASSERT_NE(rsp, native_architecture.registers.end());
    EXPECT_EQ(operation.output->storage, rsp->location);
    ASSERT_EQ(operation.inputs.size(), 2U);
    EXPECT_EQ(operation.inputs[0].storage, rsp->location);
    EXPECT_EQ(operation.inputs[1].storage, (recode::decompiler::Storage{"const", 8U, 8U}));

    source_architecture.compiler_spec_id = "gcc";
    EXPECT_FALSE(make_windows_x64_alloca_probe_call_fixup(&source_architecture, native_architecture));
    source_architecture.compiler_spec_id = "windows";
    source_architecture.language_id = "x86:LE:32:default";
    EXPECT_FALSE(make_windows_x64_alloca_probe_call_fixup(&source_architecture, native_architecture));
    source_architecture.language_id = "x86:LE:64:default";
    native_architecture.registers.erase(
        std::ranges::find(native_architecture.registers, "RSP", &recode::decompiler::RegisterDescription::name));
    EXPECT_FALSE(make_windows_x64_alloca_probe_call_fixup(&source_architecture, native_architecture));
}

/// Applies the stack-probe fixup only to the compiler-spec names and preserves the exact intrinsic-only ABI.
TEST(DecompilerServicePrototypeProvider, AppliesAllocaProbeFixupToExactWindowsTargets) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"alloca-probe-root"}, core::Address{code_space, 0x1A00U}};
    root.name = "__chkstk";
    const auto architecture = recode::decompiler::make_x86_64_architecture();

    QueryPrototypeProvider enabled{nullptr, code_space, root, {}, architecture, {}, false, {}, {}, {}, true};
    const auto target_prototype = enabled.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(target_prototype);
    EXPECT_EQ(target_prototype->call_fixup, std::optional<std::string>{"alloca_probe"});
    EXPECT_FALSE(target_prototype->infer_inputs);

    root.name = "__chkstk_lookalike";
    QueryPrototypeProvider lookalike{nullptr, code_space, root, {}, architecture, {}, false, {}, {}, {}, true};
    const auto lookalike_prototype = lookalike.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(lookalike_prototype);
    EXPECT_FALSE(lookalike_prototype->call_fixup);

    root.name = "__chkstk";
    QueryPrototypeProvider disabled{nullptr, code_space, root};
    const auto disabled_prototype = disabled.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(disabled_prototype);
    EXPECT_FALSE(disabled_prototype->call_fixup);

    const auto fixup_only = make_windows_x64_alloca_probe_fixup_only_prototype(true, true);
    ASSERT_TRUE(fixup_only);
    EXPECT_EQ(fixup_only->return_type, "type.void");
    EXPECT_EQ(fixup_only->call_fixup, std::optional<std::string>{"alloca_probe"});
    EXPECT_FALSE(make_windows_x64_alloca_probe_fixup_only_prototype(false, true));
    EXPECT_FALSE(make_windows_x64_alloca_probe_fixup_only_prototype(true, false));
}

/// Builds the exact Ghidra Windows x64 stack-cookie call-fixup and rejects non-Windows/32-bit contracts.
TEST(DecompilerServicePrototypeProvider, BuildsSecurityCookiePcodeOnlyForWindowsX64) {
    core::ArchitectureDescription source_architecture;
    source_architecture.language_id = "x86:LE:64:default";
    source_architecture.compiler_spec_id = "windows";
    source_architecture.pointer_size = 8U;
    const auto native_architecture = recode::decompiler::make_x86_64_architecture();

    const auto fixup =
        make_windows_x64_security_check_cookie_call_fixup(&source_architecture, native_architecture);
    ASSERT_TRUE(fixup);
    EXPECT_EQ(fixup->name, "security_check_cookie");
    ASSERT_EQ(fixup->operations.size(), 1U);
    const auto& operation = fixup->operations.front();
    EXPECT_EQ(operation.opcode, std::to_underlying(core::PcodeOpcode::copy));
    ASSERT_TRUE(operation.output);
    EXPECT_EQ(operation.output->storage, (recode::decompiler::Storage{"unique", 0xFFFFFFF0U, 4U}));
    ASSERT_EQ(operation.inputs.size(), 1U);
    EXPECT_EQ(operation.inputs.front().storage, (recode::decompiler::Storage{"const", 0U, 4U}));

    source_architecture.compiler_spec_id = "gcc";
    EXPECT_FALSE(make_windows_x64_security_check_cookie_call_fixup(&source_architecture, native_architecture));
    source_architecture.compiler_spec_id = "windows";
    source_architecture.language_id = "x86:LE:32:default";
    EXPECT_FALSE(make_windows_x64_security_check_cookie_call_fixup(&source_architecture, native_architecture));
}

/// Applies the cookie fixup only to its exact compiler-spec symbol and builds a safe prototype for symbol-only targets.
TEST(DecompilerServicePrototypeProvider, AppliesSecurityCookieFixupToExactWindowsTarget) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"security-cookie-root"}, core::Address{code_space, 0x1B00U}};
    root.name = "__security_check_cookie";
    const auto architecture = recode::decompiler::make_x86_64_architecture();

    QueryPrototypeProvider enabled{nullptr, code_space, root, {}, architecture, {}, false, {}, {}, {}, false, true};
    const auto target_prototype = enabled.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(target_prototype);
    EXPECT_EQ(target_prototype->return_type, "type.void");
    EXPECT_EQ(target_prototype->call_fixup, std::optional<std::string>{"security_check_cookie"});

    root.name = "__security_check_cookie_lookalike";
    QueryPrototypeProvider lookalike{nullptr, code_space, root, {}, architecture, {}, false, {}, {}, {}, false, true};
    const auto lookalike_prototype = lookalike.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(lookalike_prototype);
    EXPECT_FALSE(lookalike_prototype->call_fixup);

    root.name = "__security_check_cookie";
    QueryPrototypeProvider disabled{nullptr, code_space, root};
    const auto disabled_prototype = disabled.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(disabled_prototype);
    EXPECT_FALSE(disabled_prototype->call_fixup);

    const auto fixup_only = make_windows_x64_security_check_cookie_fixup_only_prototype(true, true);
    ASSERT_TRUE(fixup_only);
    EXPECT_EQ(fixup_only->return_type, "type.void");
    EXPECT_EQ(fixup_only->call_fixup, std::optional<std::string>{"security_check_cookie"});
    EXPECT_FALSE(make_windows_x64_security_check_cookie_fixup_only_prototype(false, true));
    EXPECT_FALSE(make_windows_x64_security_check_cookie_fixup_only_prototype(true, false));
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

TEST(DecompilerServiceTypeProvider, MapsArchiveDefaultDataReferencesToOneUnknownByte) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor pointer;
    pointer.id = "type.test.default_pointer";
    pointer.name = "DefaultPointer";
    pointer.kind = core::DataTypeKind::pointer;
    pointer.size = 8U;
    pointer.element_type = "ghidra.type.0";
    types->by_id.emplace(pointer.id, pointer);
    QueryTypeProvider provider{types, {}};

    const auto projected_pointer = provider.type_named(pointer.id);
    ASSERT_TRUE(projected_pointer);
    EXPECT_EQ(projected_pointer->name, "undefined1*");
    EXPECT_EQ(projected_pointer->size, 8U);
    const auto pointee = provider.type_named(projected_pointer->element_type);
    ASSERT_TRUE(pointee);
    EXPECT_EQ(pointee->name, "undefined1");
    EXPECT_EQ(pointee->kind, recode::decompiler::TypeKind::unknown);
    EXPECT_EQ(pointee->size, 1U);
    EXPECT_FALSE(provider.type_named("ghidra.type.1"));
}

/// Keeps distinct pointer descriptors at their declared storage width rather than flattening them to native `void*`.
TEST(DecompilerServiceTypeProvider, PreservesNonNativePointerStorageWidth) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor void_type;
    void_type.id = "type.test.opaque_void";
    void_type.name = "void_t";
    void_type.kind = core::DataTypeKind::void_type;

    core::DataTypeDescriptor encoded_address;
    encoded_address.id = "type.test.encoded_address";
    encoded_address.name = "EncodedAddress32";
    encoded_address.kind = core::DataTypeKind::pointer;
    encoded_address.size = 4U;
    encoded_address.element_type = void_type.id;

    core::DataTypeDescriptor target;
    target.id = "type.test.relative_target";
    target.name = "RelativeTarget";
    target.kind = core::DataTypeKind::structure;
    target.size = 12U;
    target.alignment = 4U;

    core::DataTypeDescriptor relative_pointer;
    relative_pointer.id = "type.test.relative_pointer";
    relative_pointer.name = "RelativeTarget32";
    relative_pointer.kind = core::DataTypeKind::pointer;
    relative_pointer.size = 4U;
    relative_pointer.element_type = target.id;

    for (const auto& type : {void_type, encoded_address, target, relative_pointer}) {
        types->id_by_name.emplace(type.name, type.id);
        types->by_id.emplace(type.id, type);
    }

    QueryTypeProvider provider{types, {}, 8U};
    const auto encoded_storage = provider.type_named(encoded_address.id);
    ASSERT_TRUE(encoded_storage);
    EXPECT_EQ(encoded_storage->name, "EncodedAddress32");
    EXPECT_EQ(encoded_storage->kind, recode::decompiler::TypeKind::pointer);
    EXPECT_EQ(encoded_storage->size, 4U);
    EXPECT_EQ(encoded_storage->element_type, void_type.id);

    const auto typed_relative_pointer = provider.type_named(relative_pointer.id);
    ASSERT_TRUE(typed_relative_pointer);
    EXPECT_EQ(typed_relative_pointer->name, "RelativeTarget32");
    EXPECT_EQ(typed_relative_pointer->kind, recode::decompiler::TypeKind::pointer);
    EXPECT_EQ(typed_relative_pointer->size, 4U);
    EXPECT_EQ(typed_relative_pointer->element_type, target.id);
}

/// Resolves and renders namespace spellings already hydrated from stable namespace identities.
TEST(DecompilerServiceTypeProvider, ResolvesAndRendersCurrentNamespaceIdentity) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor ped;
    ped.id = "type.test.engine_ped";
    ped.name = "Ped";
    ped.namespace_name = "eng";
    ped.kind = core::DataTypeKind::structure;
    ped.size = 8U;
    ped.alignment = 8U;
    types->by_id.emplace(ped.id, ped);
    types->id_by_name.emplace("eng::Ped", ped.id);

    QueryTypeProvider provider{types, {}};

    const auto projected = provider.type_named("eng::Ped");

    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->name, "eng::Ped");
    EXPECT_EQ(types->by_id.at(ped.id).namespace_name, "eng");
}

/// Preserves function-definition signatures instead of erasing callback types to integer-sized data.
TEST(DecompilerServiceTypeProvider, PreservesFunctionDefinitionSignature) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor object;
    object.id = "type.test.callback_object";
    object.name = "btAxisSweep3";
    object.namespace_name = "rage";
    object.kind = core::DataTypeKind::structure;
    object.size = 8U;
    object.alignment = 8U;

    core::DataTypeDescriptor object_pointer;
    object_pointer.id = "type.test.callback_object_pointer";
    object_pointer.name = "btAxisSweep3_ptr";
    object_pointer.kind = core::DataTypeKind::pointer;
    object_pointer.size = 8U;
    object_pointer.alignment = 8U;
    object_pointer.element_type = object.id;

    core::DataTypeDescriptor result;
    result.id = "type.test.callback_void";
    result.name = "void_t";
    result.kind = core::DataTypeKind::void_type;
    result.size = 1U;

    core::DataTypeDescriptor parameter_type;
    parameter_type.id = "type.test.callback_uint2";
    parameter_type.name = "uint2";
    parameter_type.kind = core::DataTypeKind::unsigned_integer;
    parameter_type.size = 2U;

    core::DataTypeDescriptor callback;
    callback.id = "type.test.callback_signature";
    callback.name = "btAxisSweep3_vfunction11";
    callback.namespace_name = "rage";
    callback.kind = core::DataTypeKind::function_definition;
    callback.size = 1U;
    core::DataTypeFunctionSignature signature;
    signature.return_type = result.id;
    signature.calling_convention = "__thiscall";
    signature.parameters = {{"type.test.callback_this", "this", object_pointer.id, 0U, {}, {}},
                            {"type.test.callback_param1", "param_1", parameter_type.id, 1U, {}, {}}};
    callback.function_signature = signature;

    for (const auto& type : {object, object_pointer, result, parameter_type, callback})
        types->by_id.emplace(type.id, type);

    QueryTypeProvider provider{types, {}};
    const auto projected = provider.type_named(callback.id);

    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->kind, recode::decompiler::TypeKind::function_definition);
    ASSERT_TRUE(projected->function_signature);
    EXPECT_EQ(projected->function_signature->return_type, "void_t");
    EXPECT_EQ(projected->function_signature->calling_convention, "__thiscall");
    ASSERT_EQ(projected->function_signature->parameters.size(), 2U);
    EXPECT_EQ(projected->function_signature->parameters[0].name, "this");
    EXPECT_EQ(projected->function_signature->parameters[0].type_name, "rage::btAxisSweep3*");
    EXPECT_EQ(projected->function_signature->parameters[1].name, "param_1");
    EXPECT_EQ(projected->function_signature->parameters[1].type_name, "uint2");
}

/// The Windows SDK's generic procedure pointer must not lock a resolved callback to zero arguments.
TEST(DecompilerServiceTypeProvider, KeepsWindowsGenericProcedureTypeUnprototyped) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor generic;
    generic.id = "type.test.opaque_windows_procedure";
    generic.name = "FARPROC";
    generic.namespace_name = "WinDef_h::functions";
    generic.kind = core::DataTypeKind::function_definition;
    generic.function_signature.emplace();
    generic.function_signature->return_type = "type.int8";
    auto ordinary = generic;
    ordinary.id = "type.test.zero_argument_procedure";
    ordinary.namespace_name = "application";
    types->by_id.emplace(generic.id, generic);
    types->by_id.emplace(ordinary.id, ordinary);

    const QueryTypeProvider provider{types, {}};
    const auto opaque = provider.type_named(generic.id);
    ASSERT_TRUE(opaque);
    EXPECT_EQ(opaque->kind, recode::decompiler::TypeKind::function_definition);
    EXPECT_FALSE(opaque->function_signature);
    const auto fixed = provider.type_named(ordinary.id);
    ASSERT_TRUE(fixed);
    ASSERT_TRUE(fixed->function_signature);
    EXPECT_TRUE(fixed->function_signature->parameters.empty());
}

/// Prefetches a signature's transitive type graph with bounded batches instead of one authoritative event read per type.
TEST(DecompilerServiceTypeProvider, PrefetchesNestedSignatureGraphAndRetainsRecentTypesWhenFull) {
    telemetry::SpanCaptureScope spans;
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
        std::filesystem::temp_directory_path() / ("decompiler-type-prefetch-" + suffix)};
    std::filesystem::create_directories(temporary_directory.path);

    const core::ProjectId project_id{"decompiler-type-prefetch-" + suffix};
    const core::CorrelationId correlation{"decompiler-type-prefetch-correlation-" + suffix};
    auto event_log = event_store::AppendOnlyLog::open(temporary_directory.path / "events.log");
    ASSERT_TRUE(event_log);
    storage::SqliteConnectionOptions connection_options;
    connection_options.memory_database = true;
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        "decompiler-type-prefetch-" + suffix, connection_options, nullptr, *event_log);
    ASSERT_TRUE(projection_store->open(project_id));
    auto query = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(
        project_id, projection_store);
    auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
    auto coordinator = recode::runtime::projections::ProjectionCoordinator{
        *event_log, query, projection_store, bus};

    core::DataTypeDescriptor scalar;
    scalar.id = "type.prefetch.scalar";
    scalar.name = "PrefetchScalar";
    scalar.kind = core::DataTypeKind::unsigned_integer;
    scalar.size = 8U;
    scalar.alignment = 8U;
    core::DataTypeDescriptor child;
    child.id = "type.prefetch.child";
    child.name = "PrefetchChild";
    child.namespace_name = "PrefetchNamespace";
    child.namespace_id = core::NamespaceId{"namespace-prefetch"};
    child.kind = core::DataTypeKind::structure;
    child.size = 8U;
    child.alignment = 8U;
    child.fields.push_back({"type.prefetch.child.scalar", "value", scalar.id, 0U, 8U});
    core::DataTypeDescriptor root;
    root.id = "type.prefetch.root";
    root.name = "PrefetchRoot";
    root.kind = core::DataTypeKind::structure;
    root.size = 16U;
    root.alignment = 8U;
    root.fields = {{"type.prefetch.root.child", "child", child.id, 0U, 8U},
                   {"type.prefetch.root.scalar", "scalar", scalar.id, 8U, 8U}};
    std::vector<core::events::EventDraft> drafts;
    drafts.push_back(core::events::namespace_created(
        project_id, child.namespace_id, child.namespace_name, correlation));
    drafts.push_back(core::events::type_state_changed(project_id, scalar, correlation));
    drafts.push_back(core::events::type_state_changed(project_id, child, correlation));
    drafts.push_back(core::events::type_state_changed(project_id, root, correlation));

    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root_function;
    root_function.key = core::FunctionKey{core::EntityId{"type-prefetch-root"},
                                          core::Address{code_space, 0x1000U}};
    root_function.name = "type_prefetch_root";
    core::FunctionSignature root_signature;
    root_signature.return_type = core::DataTypeId{root.id};
    root_function.signature = root_signature;
    core::FunctionSnapshot callee;
    callee.key = core::FunctionKey{core::EntityId{"type-prefetch-callee"},
                                   core::Address{code_space, 0x2000U}};
    callee.name = "type_prefetch_callee";
    core::FunctionSignature callee_signature;
    callee_signature.return_type = core::DataTypeId{root.id};
    callee_signature.parameters.push_back(
        core::FunctionParameter{"child", core::DataTypeId{child.id}, {}, 0U});
    callee.signature = callee_signature;
    drafts.push_back(core::events::function_state_changed(project_id, root_function, correlation));
    drafts.push_back(core::events::function_state_changed(project_id, callee, correlation));
    const auto committed = coordinator.commit(project_id, drafts);
    ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);

    const auto pinned_query = query->pinned_snapshot();
    ASSERT_NE(pinned_query, nullptr);
    auto types = std::make_shared<ProjectTypeSnapshot>();
    QueryPrototypeProvider provider{pinned_query, code_space, root_function, {},
                                    recode::decompiler::make_x86_64_architecture(), types};
    const std::array prototype_entries{callee.key.entry.offset};
    provider.prefetch(prototype_entries);

    ASSERT_TRUE(provider.prototype_at(callee.key.entry.offset));
    EXPECT_EQ(types->cached_type_count(), 3U);
    QueryTypeProvider type_provider{types, pinned_query, 8U};
    EXPECT_TRUE(type_provider.type_named(root.id));
    EXPECT_TRUE(type_provider.type_named(child.id));
    EXPECT_TRUE(type_provider.type_named(scalar.id));
    EXPECT_TRUE(type_provider.type_named("PrefetchRoot"));
    EXPECT_TRUE(type_provider.type_named("PrefetchNamespace::PrefetchChild"));
    EXPECT_TRUE(type_provider.type_named("PrefetchScalar"));
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const auto& span) {
                  return span.name == "storage.sqlite_entity_query.data_type_by_name";
              }),
              0U);
    const auto prefetch_span = std::ranges::find(spans.spans(), "decompiler.prototype.prefetch",
                                                 &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(prefetch_span, spans.spans().end());
    const auto loaded_type_count = std::ranges::find(
        prefetch_span->attributes, "recode.decompiler.prototype.prefetch.type_dependency_loaded_count",
        &telemetry::Field::key);
    ASSERT_NE(loaded_type_count, prefetch_span->attributes.end());
    ASSERT_NE(std::get_if<std::int64_t>(&loaded_type_count->value), nullptr);
    EXPECT_EQ(*std::get_if<std::int64_t>(&loaded_type_count->value), 3);
    auto root_only_types = std::make_shared<ProjectTypeSnapshot>();
    QueryPrototypeProvider root_only_provider{pinned_query, code_space, root_function, {},
                                              recode::decompiler::make_x86_64_architecture(), root_only_types};
    const std::array root_only_entries{root_function.key.entry.offset};
    root_only_provider.prefetch(root_only_entries);
    QueryTypeProvider root_only_type_provider{root_only_types, pinned_query, 8U};
    EXPECT_TRUE(root_only_type_provider.type_named(root.id));
    EXPECT_EQ(root_only_types->cached_type_count(), 3U);
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const auto& span) {
                  return span.name == "storage.sqlite_entity_query.data_types_by_identity";
              }),
              4U);
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const auto& span) {
                  return span.name == "event_store.read_event";
              }),
              0U);
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const auto& span) {
                  return span.name == "event_store.read_events";
              }),
              5U);

    auto saturated_types = std::make_shared<ProjectTypeSnapshot>();
    for (std::size_t index{}; index < 4096U; ++index) {
        core::DataTypeDescriptor descriptor;
        descriptor.id = "type.prefetch.capacity." + std::to_string(index);
        descriptor.name = "CapacityType" + std::to_string(index);
        descriptor.kind = core::DataTypeKind::unsigned_integer;
        descriptor.size = 1U;
        descriptor.alignment = 1U;
        saturated_types->by_id.emplace(descriptor.id, std::move(descriptor));
    }
    ASSERT_TRUE(saturated_types->type_by_id("type.prefetch.capacity.0", pinned_query.get()));
    ASSERT_TRUE(saturated_types->type_by_id("type.prefetch.capacity.1", pinned_query.get()));
    const auto event_read_count = [&spans] {
        return std::ranges::count_if(spans.spans(), [](const auto& span) {
            return span.name == "event_store.read_event";
        });
    };
    const auto before_lru_load = event_read_count();
    ASSERT_TRUE(saturated_types->type_by_id(root.id, pinned_query.get()));
    const auto after_lru_load = event_read_count();
    EXPECT_GT(after_lru_load, before_lru_load);
    EXPECT_FALSE(saturated_types->by_id.contains("type.prefetch.capacity.0"));
    EXPECT_TRUE(saturated_types->by_id.contains("type.prefetch.capacity.1"));
    EXPECT_TRUE(saturated_types->type_by_id(root.id, pinned_query.get()));
    EXPECT_EQ(event_read_count(), after_lru_load);
    EXPECT_EQ(saturated_types->cached_type_count(), 4096U);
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

/// Resolves a transient source pointer with no stored pointer row through its canonical primitive pointee.
TEST(DecompilerServiceTypeProvider, ResolvesSyntheticPrimitivePointerWithoutWhitespace) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor integer_type;
    integer_type.id = "type.int8";
    integer_type.name = "int8";
    integer_type.kind = core::DataTypeKind::signed_integer;
    integer_type.size = 8U;
    integer_type.alignment = 8U;
    types->by_id.emplace(integer_type.id, integer_type);
    types->id_by_name.emplace(integer_type.name, integer_type.id);

    QueryTypeProvider provider{types, {}, 8U};
    const auto projected = provider.type_named("int8*");

    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->name, "int8 *");
    EXPECT_EQ(projected->kind, recode::decompiler::TypeKind::pointer);
    EXPECT_EQ(projected->size, 8U);
    EXPECT_EQ(projected->element_type, "int8");
}

/// Omits unsupported overlapping alternatives while retaining independent fields at later byte offsets.
TEST(DecompilerServiceTypeProvider, KeepsNonOverlappingFieldsAfterPdbAggregateOverlay) {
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
    ASSERT_EQ(projected->fields.size(), 1U);
    EXPECT_EQ(projected->fields.front().name, "Tail");
    EXPECT_EQ(projected->fields.front().offset, 16U);
    EXPECT_TRUE(projected->bitfields.empty());
}

/// Keeps GZF fields such as nTryBlocks available after an overlapping initial union/bitfield region.
TEST(DecompilerServiceTypeProvider, RetainsGzfMembersFollowingAnUnrepresentableOverlay) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor function_info;
    function_info.id = "type.test.function_info";
    function_info.name = "_s_FuncInfo";
    function_info.kind = core::DataTypeKind::structure;
    function_info.size = 40U;
    function_info.alignment = 8U;
    function_info.source_archive = "ghidra.gzf";
    function_info.fields = {{"type.test.function_info.magic", "magicNumber", "type.uint4", 0U, 4U},
                            {"type.test.function_info.flags", "bbtFlags", "type.uint1", 3U, 1U},
                            {"type.test.function_info.max_state", "maxState", "type.uint4", 4U, 4U},
                            {"type.test.function_info.try_blocks", "nTryBlocks", "type.uint4", 12U, 4U},
                            {"type.test.function_info.try_map", "dispTryBlockMap", "type.int4", 16U, 4U}};
    types->by_id.emplace(function_info.id, function_info);

    QueryTypeProvider provider{types, {}};
    const auto projected = provider.type_named(function_info.id);

    ASSERT_TRUE(projected);
    ASSERT_EQ(projected->fields.size(), 3U);
    EXPECT_EQ(projected->fields[0].name, "maxState");
    EXPECT_EQ(projected->fields[0].offset, 4U);
    EXPECT_EQ(projected->fields[1].name, "nTryBlocks");
    EXPECT_EQ(projected->fields[1].offset, 12U);
    EXPECT_EQ(projected->fields[2].name, "dispTryBlockMap");
    EXPECT_EQ(projected->fields[2].offset, 16U);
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
    const auto mft_enum = imported_windows_api_prototype("MFTEnum");
    ASSERT_TRUE(mft_enum);
    EXPECT_EQ(mft_enum->return_type, "type.int4");
    ASSERT_EQ(mft_enum->parameters.size(), 7U);
    EXPECT_EQ(mft_enum->parameters[0].name, "guidCategory");
    EXPECT_EQ(mft_enum->parameters[0].type_name, "type.pdb.primitive.void_pointer");
    EXPECT_EQ(mft_enum->parameters[1].name, "Flags");
    EXPECT_EQ(mft_enum->parameters[1].type_name, "type.uint4");
    EXPECT_EQ(mft_enum->parameters[6].name, "pcMFTs");
    EXPECT_EQ(mft_enum->parameters[6].type_name, "type.pdb.primitive.void_pointer");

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

    const auto delete_critical_section = imported_windows_api_prototype("DeleteCriticalSection");
    ASSERT_TRUE(delete_critical_section);
    EXPECT_EQ(delete_critical_section->return_type, "type.void");
    ASSERT_EQ(delete_critical_section->parameters.size(), 1U);
    EXPECT_EQ(delete_critical_section->parameters.front().name, "lpCriticalSection");
    EXPECT_EQ(delete_critical_section->parameters.front().type_name, "type.pdb.primitive.void_pointer");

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

    const auto unwind_ex = imported_windows_api_prototype("RtlUnwindEx");
    ASSERT_TRUE(unwind_ex);
    EXPECT_EQ(unwind_ex->return_type, "type.void");
    ASSERT_EQ(unwind_ex->parameters.size(), 6U);
    EXPECT_EQ(unwind_ex->parameters[0].name, "TargetFrame");
    EXPECT_EQ(unwind_ex->parameters[1].name, "TargetIp");
    EXPECT_EQ(unwind_ex->parameters[2].name, "ExceptionRecord");
    EXPECT_EQ(unwind_ex->parameters[3].name, "ReturnValue");
    EXPECT_EQ(unwind_ex->parameters[4].name, "ContextRecord");
    EXPECT_EQ(unwind_ex->parameters[5].name, "HistoryTable");
    EXPECT_TRUE(std::ranges::all_of(unwind_ex->parameters, [](const auto& parameter) {
        return parameter.type_name == "type.pdb.primitive.void_pointer";
    }));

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
    EXPECT_FALSE(imported_windows_api_prototype("ordinal-151"));
    EXPECT_FALSE(imported_windows_api_prototype("ordinal-151", "KERNEL32.DLL"));
    const auto wsa_fd_is_set = imported_windows_api_prototype("ordinal-151", "WS2_32.dll");
    ASSERT_TRUE(wsa_fd_is_set);
    EXPECT_EQ(wsa_fd_is_set->return_type, "type.int4");
    ASSERT_EQ(wsa_fd_is_set->parameters.size(), 2U);
    EXPECT_EQ(wsa_fd_is_set->parameters[0].name, "s");
    EXPECT_EQ(wsa_fd_is_set->parameters[0].type_name, "type.uint8");
    EXPECT_EQ(wsa_fd_is_set->parameters[1].name, "set");
    EXPECT_EQ(wsa_fd_is_set->parameters[1].type_name, "type.pdb.primitive.void_pointer");
    EXPECT_EQ(imported_windows_api_display_name("ordinal-151", "WS2_32.dll"), "__WSAFDIsSet");
    EXPECT_EQ(imported_windows_api_display_name("ordinal-151", "KERNEL32.DLL"), "ordinal-151");
    EXPECT_EQ(imported_windows_api_display_name("ordinal-151", ""), "ordinal-151");
    EXPECT_FALSE(imported_windows_api_prototype("UnknownImport"));
}

/// Preserves the complete HRESULT and nine-argument ABI for the Windows COM security initializer.
TEST(DecompilerServicePrototypeProvider, BuildsCoInitializeSecurityPrototypeWithAllNineArguments) {
    const auto prototype = imported_windows_api_prototype("CoInitializeSecurity");

    ASSERT_TRUE(prototype);
    EXPECT_EQ(prototype->return_type, "type.int4");
    ASSERT_EQ(prototype->parameters.size(), 9U);
    const std::array<std::pair<std::string_view, std::string_view>, 9> expected{{
        {"pSecDesc", "type.pdb.primitive.void_pointer"},
        {"cAuthSvc", "type.int4"},
        {"asAuthSvc", "type.pdb.primitive.void_pointer"},
        {"pReserved1", "type.pdb.primitive.void_pointer"},
        {"dwAuthnLevel", "type.uint4"},
        {"dwImpLevel", "type.uint4"},
        {"pAuthList", "type.pdb.primitive.void_pointer"},
        {"dwCapabilities", "type.uint4"},
        {"pReserved3", "type.pdb.primitive.void_pointer"},
    }};
    for (std::size_t index = 0; index < expected.size(); ++index) {
        EXPECT_EQ(prototype->parameters[index].name, expected[index].first);
        EXPECT_EQ(prototype->parameters[index].type_name, expected[index].second);
    }
}

/// Preserves the imported API ABI for short Ghidra IAT thunks seen among the GTA V parity outliers.
TEST(DecompilerServicePrototypeProvider, BuildsPrototypesForObservedGhidraImportThunks) {
    struct ExpectedApi final {
        std::string_view name;
        std::string_view return_type;
        std::string_view parameter_types;
    };
    constexpr std::array expected_apis{
        ExpectedApi{"EnumProcessModules", "type.int4", "PPUP"},
        ExpectedApi{"GetFileVersionInfoA", "type.int4", "PUUP"},
        ExpectedApi{"GetFileVersionInfoW", "type.int4", "PUUP"},
        ExpectedApi{"GetModuleBaseNameA", "type.uint4", "PPPU"},
        ExpectedApi{"GetModuleFileNameExA", "type.uint4", "PPPU"},
        ExpectedApi{"GetModuleInformation", "type.int4", "PPPU"},
        ExpectedApi{"ImmGetCandidateListW", "type.uint4", "PUPU"},
        ExpectedApi{"ImmGetCompositionStringW", "type.int4", "PUPU"},
        ExpectedApi{"ImmGetConversionStatus", "type.int4", "PPP"},
        ExpectedApi{"ImmSetCompositionStringW", "type.int4", "PUPUPU"},
        ExpectedApi{"ImmSetConversionStatus", "type.int4", "PUU"},
        ExpectedApi{"MFCreateAttributes", "type.int4", "PU"},
        ExpectedApi{"MFCreateMediaType", "type.int4", "P"},
        ExpectedApi{"MFCreateMemoryBuffer", "type.int4", "UP"},
        ExpectedApi{"MFCreateSample", "type.int4", "P"},
        ExpectedApi{"MFInitAMMediaTypeFromMFMediaType", "type.int4", "PPP"},
        ExpectedApi{"SetEvent", "type.int4", "P"},
        ExpectedApi{"VerQueryValueA", "type.int4", "PPPP"},
        ExpectedApi{"VerQueryValueW", "type.int4", "PPPP"},
        ExpectedApi{"WinVerifyTrust", "type.int4", "PPP"},
        ExpectedApi{"WTHelperProvDataFromStateData", "type.pdb.primitive.void_pointer", "P"},
    };

    for (const auto& expected : expected_apis) {
        const auto prototype = imported_windows_api_prototype(expected.name);
        ASSERT_TRUE(prototype) << expected.name;
        EXPECT_EQ(prototype->return_type, expected.return_type) << expected.name;
        ASSERT_EQ(prototype->parameters.size(), expected.parameter_types.size()) << expected.name;
        for (std::size_t index = 0; index < expected.parameter_types.size(); ++index) {
            const auto expected_type = expected.parameter_types[index] == 'P'
                                           ? "type.pdb.primitive.void_pointer"
                                           : expected.parameter_types[index] == 'U' ? "type.uint4" : "type.int4";
            EXPECT_EQ(prototype->parameters[index].type_name, expected_type)
                << expected.name << " parameter " << index;
        }
    }
}

/// Forwards a verified imported API ABI and its return through one exact IAT thunk with no authoritative signature.
TEST(DecompilerServicePrototypeProvider, ForwardsImportedApiPrototypeThroughTailWrapper) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"mft_enum_thunk"}, core::Address{ram, 0x141732C72U}};
    root.signature = core::FunctionSignature{};
    root.signature->return_type = core::DataTypeId{"type.void"};
    root.signature->calling_convention.name = "unknown";
    root.signature->source = "ghidra.gzf";

    core::Symbol imported;
    imported.address = core::Address{ram, 0x1417866C0U};
    imported.name = "MFTEnum";
    imported.kind = core::SymbolKind::external;
    imported.source = core::SymbolSource::import;
    const std::array targets{ImportedTailCallTarget{0x141732C72U, imported, false}};

    const auto forwarded = imported_tail_wrapper_prototype(root, targets);

    ASSERT_TRUE(forwarded);
    EXPECT_TRUE(forwarded->direct_tail_thunk);
    EXPECT_FALSE(forwarded->infer_inputs);
    EXPECT_EQ(forwarded->return_type, "type.int4");
    ASSERT_EQ(forwarded->parameters.size(), 7U);
    EXPECT_EQ(forwarded->parameters.front().name, "guidCategory");
    EXPECT_EQ(forwarded->parameters.back().name, "pcMFTs");

    root.signature->source = "pdb";
    EXPECT_FALSE(imported_tail_wrapper_prototype(root, targets));
    root.signature->source = "ghidra.gzf";
    EXPECT_FALSE(imported_tail_wrapper_prototype(root, std::span<const ImportedTailCallTarget>{}));
}

/// Uses the DLL-qualified WS2_32 ordinal ABI and refuses to conflate the same ordinal from another DLL.
TEST(DecompilerServicePrototypeProvider, ForwardsOrdinalImportPrototypeOnlyForMatchingModule) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"wsafd_is_set_thunk"}, core::Address{ram, 0x141732C00U}};
    root.signature = core::FunctionSignature{};
    root.signature->return_type = core::DataTypeId{"type.void"};
    root.signature->calling_convention.name = "unknown";
    root.signature->source = "ghidra.gzf";

    core::Symbol imported;
    imported.address = core::Address{ram, 0x141786AE0U};
    imported.external_identity = "WS2_32.dll!ordinal-151";
    imported.name = "ordinal-151";
    imported.namespace_name = "WS2_32.dll";
    imported.kind = core::SymbolKind::external;
    imported.source = core::SymbolSource::import;
    const std::array targets{ImportedTailCallTarget{0x141732C00U, imported, false}};

    const auto forwarded = imported_tail_wrapper_prototype(root, targets);
    ASSERT_TRUE(forwarded);
    EXPECT_TRUE(forwarded->direct_tail_thunk);
    EXPECT_EQ(forwarded->return_type, "type.int4");
    ASSERT_EQ(forwarded->parameters.size(), 2U);
    EXPECT_EQ(forwarded->parameters[0].type_name, "type.uint8");
    EXPECT_EQ(forwarded->parameters[1].type_name, "type.pdb.primitive.void_pointer");

    imported.namespace_name = "KERNEL32.DLL";
    const std::array unrelated_targets{ImportedTailCallTarget{0x141732C00U, imported, false}};
    EXPECT_FALSE(imported_tail_wrapper_prototype(root, unrelated_targets));
}

/// Uses a known import ABI to repair an empty inferred thunk signature without overriding authoritative prototypes.
TEST(DecompilerServicePrototypeProvider, ImportedApiOverridesOnlyProvisionalEmptyTailWrapperSignature) {
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.calling_convention.name = "unknown";
    signature.source = "ghidra.gzf";

    EXPECT_TRUE(imported_api_signature_overrides_tail_wrapper(true, signature));
    EXPECT_FALSE(imported_api_signature_overrides_tail_wrapper(false, signature));

    signature.calling_convention.name = "default";
    EXPECT_TRUE(imported_api_signature_overrides_tail_wrapper(true, signature));
    signature.calling_convention.name = "__stdcall";
    EXPECT_FALSE(imported_api_signature_overrides_tail_wrapper(true, signature));
    signature.calling_convention.name.clear();

    core::FunctionParameter parameter;
    parameter.name = "lpCriticalSection";
    parameter.type = core::DataTypeId{"type.pdb.primitive.void_pointer"};
    signature.parameters.push_back(parameter);
    EXPECT_FALSE(imported_api_signature_overrides_tail_wrapper(true, signature));

    signature.parameters.clear();
    signature.source = "user";
    EXPECT_FALSE(imported_api_signature_overrides_tail_wrapper(true, signature));
    signature.source = "pdb";
    EXPECT_FALSE(imported_api_signature_overrides_tail_wrapper(true, signature));
    EXPECT_FALSE(imported_api_signature_overrides_tail_wrapper(true, std::optional<core::FunctionSignature>{}));
}

/// Forwards only concrete target ABI facts through a direct-tail thunk with no authoritative wrapper signature.
TEST(DecompilerServicePrototypeProvider, DirectTailTargetOverridesOnlyMissingOrProvisionalEmptyWrapperSignature) {
    core::FunctionSignature target;
    target.return_type = core::DataTypeId{"type.uint4"};
    target.calling_convention.name = "unknown";
    target.source = "decompiler-inferred";
    target.parameters.push_back(
        core::FunctionParameter{"mode", core::DataTypeId{"type.uint4"}, {}, 0U});

    EXPECT_TRUE(direct_tail_target_signature_overrides_wrapper(std::nullopt, target));

    core::FunctionSignature wrapper;
    wrapper.return_type = core::DataTypeId{"type.void"};
    wrapper.calling_convention.name = "unknown";
    wrapper.source = "ghidra.gzf";
    EXPECT_TRUE(direct_tail_target_signature_overrides_wrapper(wrapper, target));

    wrapper.parameters.push_back(
        core::FunctionParameter{"explicit", core::DataTypeId{"type.uint4"}, {}, 0U});
    EXPECT_FALSE(direct_tail_target_signature_overrides_wrapper(wrapper, target));
    wrapper.parameters.clear();
    wrapper.source = "user";
    EXPECT_FALSE(direct_tail_target_signature_overrides_wrapper(wrapper, target));

    target.parameters.clear();
    target.return_type = core::DataTypeId{"type.void"};
    EXPECT_FALSE(direct_tail_target_signature_overrides_wrapper(std::nullopt, target));
}

/// Resolves only the ABI at a thunk's exact recorded target entry and refuses unrelated candidates.
TEST(DecompilerServicePrototypeProvider, ResolvesDirectTailThunkPrototypeFromExactTargetBatch) {
    const core::AddressSpaceId ram{"ram"};
    core::contracts::FunctionPrototypeMetadata wrapper;
    wrapper.identity = core::EntityId{"wrapper"};
    wrapper.entry = core::Address{ram, 0x1000U};
    wrapper.name = "wrapper";
    wrapper.signature = core::FunctionSignature{};
    wrapper.signature->return_type = core::DataTypeId{"type.void"};
    wrapper.signature->calling_convention.name = "unknown";
    wrapper.signature->source = "ghidra.gzf";
    wrapper.thunk_target = core::FunctionKey{core::EntityId{"target"}, core::Address{ram, 0x2000U}};

    core::contracts::FunctionPrototypeMetadata unrelated;
    unrelated.identity = core::EntityId{"unrelated"};
    unrelated.entry = core::Address{ram, 0x3000U};
    unrelated.name = "unrelated";
    unrelated.signature = core::FunctionSignature{};
    unrelated.signature->return_type = core::DataTypeId{"type.int4"};
    core::contracts::FunctionPrototypeMetadata target;
    target.identity = core::EntityId{"target"};
    target.entry = core::Address{ram, 0x2000U};
    target.name = "target";
    target.signature = core::FunctionSignature{};
    target.signature->return_type = core::DataTypeId{"type.uint4"};
    target.signature->parameters.push_back(
        core::FunctionParameter{"mode", core::DataTypeId{"type.uint4"}, {}, 0U});
    const std::array candidates{unrelated, target};

    const auto forwarded = direct_tail_target_prototype(wrapper, candidates, ram);

    ASSERT_TRUE(forwarded);
    EXPECT_EQ(forwarded->identity, target.identity);
    ASSERT_TRUE(forwarded->signature);
    EXPECT_EQ(forwarded->signature->parameters.size(), 1U);

    wrapper.signature->parameters.push_back(
        core::FunctionParameter{"explicit", core::DataTypeId{"type.uint4"}, {}, 0U});
    EXPECT_FALSE(direct_tail_target_prototype(wrapper, candidates, ram));
    wrapper.signature->parameters.clear();
    wrapper.thunk_target->entry.space = core::AddressSpaceId{"other"};
    EXPECT_FALSE(direct_tail_target_prototype(wrapper, candidates, ram));

    // Matching opaque offsets do not by themselves prove a migrated function identity.
    const core::AddressSpaceId external{"ghidra-external"};
    target.entry.space = external;
    wrapper.thunk_target->entry = target.entry;
    EXPECT_FALSE(direct_tail_target_prototype(wrapper, std::array{target}, external));
    target.external = true;
    EXPECT_TRUE(direct_tail_target_prototype(wrapper, std::array{target}, external));
    const auto expected_import = target;
    target.identity = core::EntityId{"other-import"};
    EXPECT_FALSE(direct_tail_target_prototype(wrapper, std::array{target}, external));
    EXPECT_TRUE(direct_tail_target_prototype(wrapper, std::array{target, expected_import}, external));
}

/// Supplies a known API ABI for an exact import slot reached through each supported indirect-transfer category.
TEST(DecompilerServicePrototypeProvider, SelectsImportedApiSymbolForExactTailAndCallSlots) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t iat_slot = 0x14000C198U;
    core::Symbol import;
    import.address = core::Address{code_space, iat_slot};
    import.name = "RtlUnwindEx";
    import.kind = core::SymbolKind::external;
    import.source = core::SymbolSource::import;
    import.external_identity = "ghidra-key:0x500000000000003a";
    const ImportedTailCallTarget edge{0x140004120U, import, false};

    const std::array tail_targets{edge};
    const auto* tail_import = imported_symbol_for_prototype(
        iat_slot, code_space, tail_targets, std::span<const ImportedTailCallTarget>{},
        std::span<const ImportedTailCallTarget>{});
    ASSERT_NE(tail_import, nullptr);
    EXPECT_EQ(migrated_import_prototype_entry(tail_import),
              (core::Address{core::AddressSpaceId{"ghidra-external"}, 0x500000000000003aULL}));
    auto malformed = import;
    malformed.external_identity += "tail";
    EXPECT_FALSE(migrated_import_prototype_entry(&malformed));
    malformed.external_identity = "ghidra-key:0x";
    EXPECT_FALSE(migrated_import_prototype_entry(&malformed));
    ASSERT_TRUE(imported_windows_api_prototype(tail_import->name));
    EXPECT_EQ(imported_windows_api_prototype(tail_import->name)->parameters.size(), 6U);

    const std::array indirect_calls{edge};
    EXPECT_EQ(imported_symbol_for_prototype(
                  iat_slot, code_space, std::span<const ImportedTailCallTarget>{}, indirect_calls,
                  std::span<const ImportedTailCallTarget>{}),
              &indirect_calls.front().imported_symbol);

    const std::array branch_calls{edge};
    EXPECT_EQ(imported_symbol_for_prototype(
                  iat_slot, code_space, std::span<const ImportedTailCallTarget>{},
                  std::span<const ImportedTailCallTarget>{}, branch_calls),
              &branch_calls.front().imported_symbol);

    EXPECT_EQ(imported_symbol_for_prototype(
                  iat_slot + 8U, code_space, tail_targets, std::span<const ImportedTailCallTarget>{},
                  std::span<const ImportedTailCallTarget>{}),
              nullptr);
    auto non_import_edge = edge;
    non_import_edge.imported_symbol.source = core::SymbolSource::analysis;
    EXPECT_FALSE(migrated_import_prototype_entry(&non_import_edge.imported_symbol));
    const std::array non_import_targets{non_import_edge};
    EXPECT_EQ(imported_symbol_for_prototype(
                  iat_slot, code_space, non_import_targets, std::span<const ImportedTailCallTarget>{},
                  std::span<const ImportedTailCallTarget>{}),
              nullptr);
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

/// Exercises a migrated unconditional IAT jump where the import is not itself addressable in native RAM.
/// The slot's external reference is required and a second, conflicting target cannot select an arbitrary API.
TEST(DecompilerServicePrototypeProvider, ResolvesMigratedIndirectTailByExactSlotReference) {
    const core::AddressSpaceId ram{"ram"};
    const core::Address slot{ram, 0x8000U};
    const core::Address external{core::AddressSpaceId{"ghidra-external"}, 0x5000000000000017ULL};
    core::Symbol imported;
    imported.name = "ImportedFunction";
    imported.namespace_name = "SYSTEM_DLL";
    imported.source = core::SymbolSource::import;
    imported.kind = core::SymbolKind::external;
    imported.external_identity = "ghidra-key:0x5000000000000017";
    const std::array imports{imported};
    core::Reference edge;
    edge.source = slot;
    // The importer preserves the exact opaque offset in a distinct reference space.
    edge.target = core::Address{core::AddressSpaceId{"ghidra-key"}, external.offset};
    edge.external = true;
    core::DecodedInstruction jump;
    jump.address = 0x1000U;
    jump.mnemonic = "JMP qword ptr [0x8000]";
    jump.flow.kind = core::FlowKind::indirect_branch;
    jump.pcode.push_back(core::PcodeOp{core::PcodeOpcode::branch_ind, std::nullopt,
                                       {core::StorageLocation{ram, slot.offset, 8U}}});

    const std::array references{edge};
    const auto resolve = [&](const core::Address& requested) {
        return migrated_import_symbol_at_slot(requested, references, imports);
    };
    ASSERT_FALSE(imported.address.has_value());
    EXPECT_TRUE(identify_imported_tail_calls(std::array{jump}, imports, ram).empty());
    const auto targets = identify_imported_tail_calls(std::array{jump}, imports, ram, nullptr, resolve);
    ASSERT_EQ(targets.size(), 1U);
    EXPECT_EQ(targets.front().imported_symbol.address, slot);
    EXPECT_EQ(targets.front().imported_symbol.external_identity, imported.external_identity);
    EXPECT_EQ(migrated_import_prototype_entry(&targets.front().imported_symbol), external);

    EXPECT_FALSE(migrated_import_symbol_at_slot(core::Address{ram, slot.offset + 8U}, references, imports));
    auto native_edge = edge;
    native_edge.target->space = ram;
    EXPECT_FALSE(migrated_import_symbol_at_slot(slot, std::array{native_edge}, imports));
    auto conflicting = edge;
    conflicting.target->offset += 1U;
    EXPECT_FALSE(migrated_import_symbol_at_slot(slot, std::array{edge, conflicting}, imports));
    const core::StorageLocation temporary{core::AddressSpaceId{"unique"}, 0x100U, 8U};
    jump.pcode.front().inputs.front() = temporary;
    EXPECT_TRUE(identify_imported_tail_calls(std::array{jump}, imports, ram, nullptr, resolve).empty());
    jump.pcode.insert(jump.pcode.begin(), core::PcodeOp{core::PcodeOpcode::copy, temporary,
                                                      {core::StorageLocation{ram, slot.offset, 8U}}});
    EXPECT_EQ(identify_imported_tail_calls(std::array{jump}, imports, ram, nullptr, resolve).size(), 1U);
    jump.pcode.insert(jump.pcode.begin() + 1, core::PcodeOp{core::PcodeOpcode::copy, temporary,
                                                         {core::StorageLocation{"register", 0U, 8U}}});
    EXPECT_TRUE(identify_imported_tail_calls(std::array{jump}, imports, ram, nullptr, resolve).empty());
    jump.pcode[1].output->offset += 4U;
    jump.pcode[1].output->size = 4U;
    jump.pcode[1].inputs.front().size = 4U;
    EXPECT_TRUE(identify_imported_tail_calls(std::array{jump}, imports, ram, nullptr, resolve).empty());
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

/// Refines a dispatcher identity without renaming ordinary callees or preferring higher-priority GZF placeholders.
TEST(DecompilerServiceSymbolProvider, ExactFunctionAliasesDistinguishGuardDispatchFromSimilarTargets) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t dispatch_address{0xB3E0U};
    constexpr std::uint64_t ordinary_address{0xB400U};
    core::FunctionSnapshot dispatch_function;
    dispatch_function.key.entry = core::Address{code_space, dispatch_address};
    dispatch_function.name = "FUN_0000B3E0";
    core::FunctionSnapshot ordinary_function;
    ordinary_function.key.entry = core::Address{code_space, ordinary_address};
    ordinary_function.name = "FUN_0000B400";
    std::array<core::Instruction, 2U> instructions{};
    instructions[0].flow.kind = core::FlowKind::call;
    instructions[0].flow.target = dispatch_function.key.entry;
    instructions[1].flow.kind = core::FlowKind::call;
    instructions[1].flow.target = ordinary_function.key.entry;
    const std::array<const core::Instruction*, 2U> instruction_pointers{
        std::addressof(instructions[0]), std::addressof(instructions[1])};
    std::size_t exact_alias_batches{};
    std::size_t exact_alias_target_count{};
    const std::array projected_symbols{
        core::Symbol{.address = dispatch_function.key.entry, .name = "<unnamed symbol 24>",
                     .kind = core::SymbolKind::function, .primary = true},
        core::Symbol{.address = dispatch_function.key.entry, .name = "_guard_dispatch_icall",
                     .kind = core::SymbolKind::function},
        core::Symbol{.address = ordinary_function.key.entry, .name = "_unnamed_symbol_25",
                     .kind = core::SymbolKind::function, .primary = true},
        core::Symbol{.address = ordinary_function.key.entry, .name = "_unnamed_symbol_callback",
                     .kind = core::SymbolKind::function},
    };

    const auto symbols = direct_callee_symbol_descriptions(
        std::span<const core::Instruction* const>{instruction_pointers}, code_space,
        [&](core::Address target) -> std::optional<core::FunctionSnapshot> {
            if (target.offset == dispatch_address)
                return dispatch_function;
            if (target.offset == ordinary_address)
                return ordinary_function;
            return std::nullopt;
        },
        [](const core::Instruction&) -> const core::DecodedInstruction* { return nullptr; },
        [](core::Address) -> std::optional<recode::decompiler::SymbolDescription> { return std::nullopt; },
        [&](std::span<const core::Address> targets) {
            ++exact_alias_batches;
            exact_alias_target_count = targets.size();
            std::vector<recode::decompiler::SymbolDescription> result;
            for (const auto& target : targets) {
                if (auto alias = project_function_symbol_description(projected_symbols, target);
                    alias && is_guard_dispatch_function_name(alias->name, alias->namespace_name))
                    result.push_back(std::move(*alias));
            }
            return result;
        });

    ASSERT_EQ(symbols.size(), 2U);
    EXPECT_EQ(exact_alias_batches, 1U);
    EXPECT_EQ(exact_alias_target_count, 2U);
    EXPECT_EQ(symbols[0].name, "_guard_dispatch_icall");
    EXPECT_TRUE(is_guard_dispatch_function_name(symbols[0].name, symbols[0].namespace_name));
    EXPECT_EQ(symbols[1].name, ordinary_function.name);
    EXPECT_FALSE(is_guard_dispatch_function_name(symbols[1].name, symbols[1].namespace_name));
    const auto ordinary_alias = project_function_symbol_description(projected_symbols, ordinary_function.key.entry);
    ASSERT_TRUE(ordinary_alias);
    EXPECT_EQ(ordinary_alias->name, "_unnamed_symbol_callback");
    EXPECT_FALSE(project_function_symbol_description(std::span{projected_symbols}.first(1),
                                                     dispatch_function.key.entry));
    EXPECT_FALSE(is_default_function_name_at("FUN_0000B3E0", ordinary_address));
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

/// Keeps an offcut branch inside its owning function instead of importing that function's whole body into the root.
TEST(DecompilerServiceFunctionProvider, IncludesOnlyExactOutOfBodyFunctionEntries) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key.entry = core::Address{code_space, 0x140A28325U};
    root.body.add(core::AddressRange{root.key.entry, core::Address{code_space, 0x140A28331U}});

    core::FunctionSnapshot target_function;
    target_function.key.entry = core::Address{code_space, 0x140386D64U};
    target_function.body.add(core::AddressRange{target_function.key.entry,
                                                 core::Address{code_space, 0x140386DE2U}});

    EXPECT_TRUE(is_exact_out_of_body_function_target(root, target_function.key.entry, target_function));
    EXPECT_FALSE(is_exact_out_of_body_function_target(
        root, core::Address{code_space, 0x140386DA9U}, target_function));
    EXPECT_FALSE(is_exact_out_of_body_function_target(root, root.key.entry, root));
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

    // A helper call may return before the terminal virtual dispatch. Keeping this path linear lets the provider
    // render the final JMP as a call instead of borrowing and flattening one guessed target body.
    auto returning_call_prefix = virtual_call;
    returning_call_prefix[1U].mnemonic = "CALL 0x140001400";
    returning_call_prefix[1U].flow.kind = core::FlowKind::call;
    returning_call_prefix[1U].flow.has_fallthrough = true;
    EXPECT_TRUE(is_small_terminal_indirect_tail_transfer(virtual_stub, returning_call_prefix,
                                                         returning_call_prefix.back()));

    returning_call_prefix[1U].flow.has_fallthrough = false;
    EXPECT_FALSE(is_small_terminal_indirect_tail_transfer(virtual_stub, returning_call_prefix,
                                                          returning_call_prefix.back()));
}

/// Preserves a virtual tail call on one conditional path when its stack is restored before the indirect JMP.
TEST(DecompilerServiceFlowProvider, RecognizesEpilogueRestoredConditionalIndirectTailTransfers) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t entry = 0x140001350U;
    core::FunctionSnapshot root;
    root.key.entry = core::Address{code_space, entry};

    std::vector<core::Instruction> instructions;
    std::uint64_t next = entry;
    const auto append = [&](std::vector<std::uint8_t> bytes, std::string mnemonic,
                            core::FlowKind flow = core::FlowKind::none) {
        core::Instruction instruction;
        instruction.key.address = core::Address{code_space, next};
        instruction.bytes = core::Bytes{std::move(bytes)};
        instruction.length = instruction.bytes.size();
        instruction.mnemonic = std::move(mnemonic);
        instruction.assembly = instruction.mnemonic;
        instruction.flow.kind = flow;
        if (flow == core::FlowKind::indirect_branch || flow == core::FlowKind::return_op)
            instruction.flow.has_fallthrough = false;
        next += instruction.length;
        instructions.push_back(std::move(instruction));
    };
    append({0x48U, 0x83U, 0xECU, 0x28U}, "SUB RSP,0x28");
    append({0xE8U, 0U, 0U, 0U, 0U}, "CALL 0x140520AF0");
    append({0x84U, 0xC0U}, "TEST AL,AL");
    append({0x74U, 0x19U}, "JZ 0x14000138F", core::FlowKind::conditional_branch);
    append({0x48U, 0x8BU, 0x05U, 0U, 0U, 0U, 0U}, "MOV RAX,qword ptr [0x141C0F570]");
    append({0x48U, 0x8DU, 0x0DU, 0U, 0U, 0U, 0U}, "LEA RCX,[0x141C0F570]");
    append({0x83U, 0xCAU, 0xFFU}, "OR EDX,-1");
    append({0x48U, 0x83U, 0xC4U, 0x28U}, "ADD RSP,0x28");
    append({0x48U, 0xFFU, 0x60U, 0x68U}, "JMP qword ptr [RAX+0x68]", core::FlowKind::indirect_branch);
    append({0x0FU, 0x57U, 0xC0U}, "XORPS XMM0,XMM0");
    append({0x48U, 0x83U, 0xC4U, 0x28U}, "ADD RSP,0x28");
    append({0xC3U}, "RET", core::FlowKind::return_op);
    const auto& tail_call = instructions[8U];
    instructions[3U].flow.target = instructions[9U].key.address;
    instructions[3U].flow.has_fallthrough = true;
    root.body.add(core::AddressRange{root.key.entry, core::Address{code_space, next - 1U}});

    ASSERT_TRUE(is_epilogue_restored_conditional_indirect_tail_transfer(root, instructions, tail_call));
    EXPECT_TRUE(is_small_terminal_indirect_tail_transfer_with_fallback(root, instructions, {}, tail_call));

    auto mismatched_restore = instructions;
    auto mismatched_restore_bytes = mismatched_restore[7U].bytes.values();
    mismatched_restore_bytes.back() = 0x20U;
    mismatched_restore[7U].bytes = core::Bytes{std::move(mismatched_restore_bytes)};
    EXPECT_FALSE(is_epilogue_restored_conditional_indirect_tail_transfer(root, mismatched_restore,
                                                                        mismatched_restore[8U]));

    auto unbalanced_stack_use = instructions;
    unbalanced_stack_use[5U].mnemonic = "MOV RAX,qword ptr [RSP+0x8]";
    unbalanced_stack_use[5U].assembly = unbalanced_stack_use[5U].mnemonic;
    EXPECT_FALSE(is_epilogue_restored_conditional_indirect_tail_transfer(root, unbalanced_stack_use,
                                                                        unbalanced_stack_use[8U]));

    auto missing_return_path = instructions;
    missing_return_path.back().flow.kind = core::FlowKind::none;
    EXPECT_FALSE(is_epilogue_restored_conditional_indirect_tail_transfer(root, missing_return_path,
                                                                        missing_return_path[8U]));

    auto unrelated_conditional_target = instructions;
    unrelated_conditional_target[3U].flow.target = unrelated_conditional_target[4U].key.address;
    EXPECT_FALSE(is_epilogue_restored_conditional_indirect_tail_transfer(
        root, unrelated_conditional_target, unrelated_conditional_target[8U]));
}

/// Recognizes exact stack-relay tails at the end of discontiguous root body ranges.
TEST(DecompilerServiceFlowProvider, RecognizesTerminalStackRelayInEachRootBodyRange) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t entry = 0x140001800U;
    core::FunctionSnapshot root;
    root.key.entry = core::Address{code_space, entry};
    std::vector<core::Instruction> instructions;
    std::uint64_t next = entry;
    for (std::size_t index = 0U; index < 80U; ++index) {
        core::Instruction instruction;
        instruction.key.address = core::Address{code_space, next++};
        instruction.length = 1U;
        instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
        instruction.mnemonic = "NOP";
        instructions.push_back(std::move(instruction));
    }
    core::Instruction stack_restore;
    stack_restore.key.address = core::Address{code_space, next};
    stack_restore.length = 5U;
    stack_restore.bytes = core::Bytes{std::vector<std::uint8_t>{0x48U, 0x8DU, 0x64U, 0x24U, 0x08U}};
    stack_restore.mnemonic = "LEA RSP,[RSP + 0x8]";
    next += stack_restore.length;
    instructions.push_back(std::move(stack_restore));
    core::Instruction relay_jump;
    relay_jump.key.address = core::Address{code_space, next};
    relay_jump.length = 4U;
    relay_jump.bytes = core::Bytes{std::vector<std::uint8_t>{0xFFU, 0x64U, 0x24U, 0xF8U}};
    relay_jump.mnemonic = "JMP qword ptr [RSP + -0x8]";
    relay_jump.flow.kind = core::FlowKind::indirect_branch;
    relay_jump.flow.has_fallthrough = false;
    next += relay_jump.length;
    instructions.push_back(std::move(relay_jump));
    constexpr std::size_t first_branch_index = 81U;
    const std::uint64_t first_range_end = next - 1U;
    root.body.add(core::AddressRange{root.key.entry, core::Address{code_space, first_range_end}});

    const std::uint64_t second_entry = next + 0x100U;
    core::Instruction second_stack_restore;
    second_stack_restore.key.address = core::Address{code_space, second_entry};
    second_stack_restore.length = 5U;
    second_stack_restore.bytes = core::Bytes{std::vector<std::uint8_t>{0x48U, 0x8DU, 0x64U, 0x24U, 0x08U}};
    second_stack_restore.mnemonic = "LEA RSP,[RSP + 0x8]";
    instructions.push_back(std::move(second_stack_restore));
    core::Instruction second_relay_jump;
    second_relay_jump.key.address = core::Address{code_space, second_entry + 5U};
    second_relay_jump.length = 4U;
    second_relay_jump.bytes = core::Bytes{std::vector<std::uint8_t>{0xFFU, 0x64U, 0x24U, 0xF8U}};
    second_relay_jump.mnemonic = "JMP qword ptr [RSP + -0x8]";
    second_relay_jump.flow.kind = core::FlowKind::indirect_branch;
    second_relay_jump.flow.has_fallthrough = false;
    instructions.push_back(std::move(second_relay_jump));
    const std::uint64_t second_range_end = second_entry + 8U;
    root.body.add(core::AddressRange{core::Address{code_space, second_entry},
                                     core::Address{code_space, second_range_end}});

    EXPECT_TRUE(is_terminal_root_stack_relay_call(root, instructions, instructions[first_branch_index]));
    EXPECT_TRUE(is_terminal_root_stack_relay_call(root, instructions, instructions.back()));

    auto wrong_stack_restore = instructions;
    auto wrong_restore_bytes = wrong_stack_restore[80U].bytes.values();
    wrong_restore_bytes.back() = 0x10U;
    wrong_stack_restore[80U].bytes = core::Bytes{std::move(wrong_restore_bytes)};
    EXPECT_FALSE(is_terminal_root_stack_relay_call(root, wrong_stack_restore,
                                                   wrong_stack_restore[first_branch_index]));

    auto branch_with_fallthrough = instructions;
    branch_with_fallthrough[first_branch_index].flow.has_fallthrough = true;
    EXPECT_FALSE(is_terminal_root_stack_relay_call(root, branch_with_fallthrough,
                                                   branch_with_fallthrough[first_branch_index]));

    auto non_terminal_branch = instructions;
    core::Instruction after_branch;
    after_branch.key.address = core::Address{code_space, first_range_end + 1U};
    after_branch.length = 1U;
    after_branch.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
    after_branch.mnemonic = "NOP";
    non_terminal_branch.insert(non_terminal_branch.begin() + static_cast<std::ptrdiff_t>(first_branch_index + 1U),
                               std::move(after_branch));
    core::FunctionSnapshot extended_root;
    extended_root.key.entry = root.key.entry;
    extended_root.body.add(core::AddressRange{extended_root.key.entry,
                                              core::Address{code_space, first_range_end + 1U}});
    extended_root.body.add(core::AddressRange{core::Address{code_space, second_entry},
                                              core::Address{code_space, second_range_end}});
    EXPECT_FALSE(is_terminal_root_stack_relay_call(extended_root, non_terminal_branch,
                                                   non_terminal_branch[first_branch_index]));
}

/// Recognizes a migrated XCHG/LEA/JMP stack relay even when its saved flow kind is absent.
TEST(DecompilerServiceFlowProvider, RecognizesUnclassifiedXchgStackRelay) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t entry = 0x140001A00U;
    core::FunctionSnapshot root;
    root.key.entry = core::Address{code_space, entry};
    std::vector<core::Instruction> instructions;

    core::Instruction exchange;
    exchange.key.address = core::Address{code_space, entry};
    exchange.length = 4U;
    exchange.bytes = core::Bytes{std::vector<std::uint8_t>{0x48U, 0x87U, 0x2CU, 0x24U}};
    exchange.mnemonic = "XCHG";
    instructions.push_back(std::move(exchange));

    core::Instruction stack_restore;
    stack_restore.key.address = core::Address{code_space, entry + 4U};
    stack_restore.length = 5U;
    stack_restore.bytes = core::Bytes{std::vector<std::uint8_t>{0x48U, 0x8DU, 0x64U, 0x24U, 0x08U}};
    stack_restore.mnemonic = "LEA RSP,[RSP + 0x8]";
    instructions.push_back(std::move(stack_restore));

    core::Instruction relay_jump;
    relay_jump.key.address = core::Address{code_space, entry + 9U};
    relay_jump.length = 4U;
    relay_jump.bytes = core::Bytes{std::vector<std::uint8_t>{0xFFU, 0x64U, 0x24U, 0xF8U}};
    relay_jump.mnemonic = "JMP qword ptr [RSP + -0x8]";
    // A migrated listing may omit the decoded indirect-flow kind while retaining the exact bytes and JMP mnemonic.
    relay_jump.flow.kind = core::FlowKind::none;
    instructions.push_back(std::move(relay_jump));
    root.body.add(core::AddressRange{root.key.entry, core::Address{code_space, entry + 12U}});

    EXPECT_TRUE(is_terminal_root_stack_relay_call(root, instructions, instructions.back()));

    auto wrong_targeting_jump = instructions;
    wrong_targeting_jump.back().flow.target = core::Address{code_space, entry + 4U};
    EXPECT_FALSE(is_terminal_root_stack_relay_call(root, wrong_targeting_jump, wrong_targeting_jump.back()));

    auto wrong_encoding = instructions;
    wrong_encoding.back().bytes = core::Bytes{std::vector<std::uint8_t>{0xFFU, 0x64U, 0x24U, 0xF0U}};
    EXPECT_FALSE(is_terminal_root_stack_relay_call(root, wrong_encoding, wrong_encoding.back()));
}

/// Accepts a standalone stack-indirect thunk only for the exact terminal JMP encoding.
TEST(DecompilerServiceFlowProvider, RecognizesSingleInstructionStackIndirectTailThunk) {
    constexpr std::array<std::uint8_t, 4U> exact_jump{0xFFU, 0x64U, 0x24U, 0xF8U};
    EXPECT_TRUE(is_verified_single_instruction_stack_indirect_tail(
        core::FlowKind::indirect_branch, false, exact_jump));

    auto changed_displacement = exact_jump;
    changed_displacement.back() = 0xF0U;
    EXPECT_FALSE(is_verified_single_instruction_stack_indirect_tail(
        core::FlowKind::indirect_branch, false, changed_displacement));
    EXPECT_FALSE(is_verified_single_instruction_stack_indirect_tail(
        core::FlowKind::indirect_branch, true, exact_jump));
    EXPECT_FALSE(is_verified_single_instruction_stack_indirect_tail(
        core::FlowKind::branch, false, exact_jump));
}

/// Leaves a proven one-instruction local JMP wrapper as branch flow so its exact callee body can be recovered.
TEST(DecompilerServiceFlowProvider, RecognizesExactSingleInstructionDirectTailThunk) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot thunk;
    thunk.key = core::FunctionKey{core::EntityId{"direct-tail-thunk"}, core::Address{ram, 0x1000U}};
    thunk.body.add(core::AddressRange{thunk.key.entry, core::Address{ram, 0x1004U}});
    thunk.instruction_starts = {thunk.key.entry.offset};

    core::Instruction jump;
    jump.key = core::InstructionKey{core::EntityId{"direct-tail-thunk-jump"}, thunk.key.entry};
    jump.length = 5U;
    jump.flow.kind = core::FlowKind::branch;
    jump.flow.target = core::Address{ram, 0x1010U};

    EXPECT_TRUE(is_exact_single_instruction_direct_tail_thunk(thunk, jump));
    jump.length = 4U;
    EXPECT_FALSE(is_exact_single_instruction_direct_tail_thunk(thunk, jump));
    jump.length = 5U;
    jump.flow.kind = core::FlowKind::conditional_branch;
    EXPECT_FALSE(is_exact_single_instruction_direct_tail_thunk(thunk, jump));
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

    // A migrated no-return root can have no persisted instructions, with the exact small body supplied by the
    // bounded fallback decoder. Its terminal JMP must become CALLIND without adding a return edge.
    core::FunctionSnapshot migrated_non_returning_root;
    migrated_non_returning_root.key = core::FunctionKey{
        core::EntityId{"migrated-nonreturning-indirect-tail-root"},
        core::Address{ram, AdjacentFallthroughMemoryProvider::entry}};
    migrated_non_returning_root.name = "migrated_nonreturning_indirect_tail_root";
    migrated_non_returning_root.source = "fixture";
    migrated_non_returning_root.analysis_status = "analyzed";
    migrated_non_returning_root.no_return = true;
    migrated_non_returning_root.body.add(core::AddressRange{
        migrated_non_returning_root.key.entry,
        core::Address{ram, AdjacentFallthroughMemoryProvider::entry + 19U}});
    std::vector<core::events::EventDraft> migrated_root_drafts;
    migrated_root_drafts.push_back(
        core::events::function_state_changed(project_id, migrated_non_returning_root, correlation));
    const auto migrated_root_commit = coordinator.commit(project_id, migrated_root_drafts);
    ASSERT_TRUE(migrated_root_commit) << (migrated_root_commit ? "" : migrated_root_commit.error().message);

    auto migrated_instruction_cache = std::make_shared<QueryInstructionSnapshotCache>(query);
    auto fallback_memory = std::make_shared<AdjacentFallthroughMemoryProvider>(32U);
    auto fallback_decoder = std::make_shared<SmallIndirectTailPcodeDecoder>();
    auto fallback_pcode = std::make_shared<ContractPcodeProvider>(fallback_decoder, fallback_memory, query,
                                                                  migrated_instruction_cache, ram);
    auto empty_symbol_catalog = std::make_shared<ProjectSymbolCatalogSnapshot>();
    empty_symbol_catalog->address_space = "ram";
    std::string exception_stage;
    auto imported_tail_calls = std::make_shared<QueryImportedTailCallProvider>(
        query, empty_symbol_catalog, fallback_pcode, ram, migrated_non_returning_root, exception_stage,
        migrated_instruction_cache);
    ASSERT_EQ(imported_tail_calls->fallback_transfer_candidates().size(), 1U);

    QueryFlowProvider migrated_provider{query, ram, migrated_non_returning_root, imported_tail_calls,
                                        migrated_instruction_cache};
    const auto migrated_flow = migrated_provider.flow_at(AdjacentFallthroughMemoryProvider::entry);
    ASSERT_TRUE(migrated_flow);
    ASSERT_EQ(migrated_flow->flow_overrides.size(), 1U);
    EXPECT_EQ(migrated_flow->flow_overrides.front().address, AdjacentFallthroughMemoryProvider::entry + 16U);
    EXPECT_EQ(migrated_flow->flow_overrides.front().type, "call");
    EXPECT_TRUE(migrated_flow->jump_tables.empty());

    // An exact unconditional JMP to another function entry is a tail call even when that target has a complete body.
    constexpr std::uint64_t direct_root_entry = 0x1200U;
    constexpr std::uint64_t direct_target_entry = 0x1220U;
    core::FunctionSnapshot direct_root;
    direct_root.key = core::FunctionKey{core::EntityId{"direct-local-flow-root"},
                                        core::Address{ram, direct_root_entry}};
    direct_root.source = "fixture";
    direct_root.analysis_status = "ready";
    direct_root.body.add(core::AddressRange{direct_root.key.entry, core::Address{ram, direct_root_entry + 4U}});
    core::FunctionSnapshot direct_target;
    direct_target.key = core::FunctionKey{core::EntityId{"direct-local-flow-target"},
                                          core::Address{ram, direct_target_entry}};
    direct_target.source = "fixture";
    direct_target.analysis_status = "ready";
    direct_target.body.add(core::AddressRange{direct_target.key.entry, direct_target.key.entry});
    auto direct_jump = make_instruction("direct-local-flow-jump", direct_root_entry, 5U, "JMP", core::FlowKind::branch);
    direct_jump.flow.target = direct_target.key.entry;
    const auto make_return = make_instruction("direct-local-flow-return", direct_target_entry, 1U, "RET",
                                              core::FlowKind::return_op);
    const listing_storage::InstructionChunkHeader direct_listing_header{
        ram, "direct-local-flow-image", listing_scope_start, listing_scope_start + listing_scope_size - 1U,
        "direct-local-flow-decoder", "direct-local-flow-producer", std::string(64U, 'c'),
        "direct-local-flow-decoder-v1-" + std::string(64U, 'd')};
    const std::array direct_instructions{direct_jump, make_return};
    auto direct_listing_draft = listing_storage::publish_instruction_chunk(
        **object_store, project_id, direct_listing_header, direct_instructions,
        core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
    ASSERT_TRUE(direct_listing_draft) << (direct_listing_draft ? "" : direct_listing_draft.error().message);
    std::vector<core::events::EventDraft> direct_flow_drafts;
    direct_flow_drafts.push_back(core::events::function_state_changed(project_id, direct_root, correlation));
    direct_flow_drafts.push_back(core::events::function_state_changed(project_id, direct_target, correlation));
    direct_flow_drafts.push_back(std::move(*direct_listing_draft));
    const auto direct_flow_commit = coordinator.commit(project_id, direct_flow_drafts);
    ASSERT_TRUE(direct_flow_commit) << (direct_flow_commit ? "" : direct_flow_commit.error().message);

    auto direct_instruction_cache = std::make_shared<QueryInstructionSnapshotCache>(query);
    const auto direct_root_instructions = direct_instruction_cache->instructions_for(direct_root);
    ASSERT_TRUE(direct_root_instructions);
    ASSERT_EQ((**direct_root_instructions).size(), 1U);
    ASSERT_EQ((**direct_root_instructions).front().flow.target, std::optional{direct_target.key.entry});
    const auto direct_target_instructions = direct_instruction_cache->instructions_for(direct_target);
    ASSERT_TRUE(direct_target_instructions);
    ASSERT_EQ((**direct_target_instructions).size(), 1U);
    QueryFlowProvider direct_flow_provider{query, ram, direct_root, {}, direct_instruction_cache};
    const auto direct_local_flow = direct_flow_provider.flow_at(direct_root_entry);
    ASSERT_TRUE(direct_local_flow);
    ASSERT_EQ(direct_local_flow->flow_overrides.size(), 1U);
    EXPECT_EQ(direct_local_flow->flow_overrides.front().type, "callreturn")
        << "A tail jump to an exact local function entry must preserve the callee boundary";
}

/// Keeps the complete small-body facts from one fallback scan so an imported wrapper remains a call edge.
TEST(DecompilerServiceFlowProvider, FallbackScanRetainsSmallBodyForIndirectTailClassification) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t entry = AdjacentFallthroughMemoryProvider::entry;
    core::FunctionSnapshot root;
    root.key.entry = core::Address{code_space, entry};
    root.analysis_status = "analyzed";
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
    root.analysis_status = "analyzed";
    root.body.add(core::AddressRange{root.key.entry, core::Address{code_space, entry + 19U}});

    auto memory = std::make_shared<AdjacentFallthroughMemoryProvider>(32U);
    auto decoder = std::make_shared<SmallIndirectTailPcodeDecoder>();
    auto pcode = std::make_shared<ContractPcodeProvider>(decoder, memory, nullptr, nullptr, code_space);
    const auto scan = decode_function_transfer_candidates(root, pcode);
    ASSERT_TRUE(scan.complete);
    ASSERT_EQ(scan.small_body_instructions.size(), 4U);
    ASSERT_EQ(scan.candidates.size(), 1U);
    EXPECT_TRUE(is_small_terminal_indirect_tail_transfer_with_fallback(
        root, {}, scan.small_body_instructions, scan.candidates.front()));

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

/// Decodes only exact disjoint function ranges when a shared Listing chunk cannot be admitted.
TEST(DecompilerServiceProvider, BoundedMemorySnapshotPreservesExactDisjointRanges) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot function;
    function.key.entry = core::Address{code_space, 0x5000U};
    function.body.add(core::AddressRange{function.key.entry, core::Address{code_space, 0x5001U}});
    function.body.add(core::AddressRange{core::Address{code_space, 0x5100U}, core::Address{code_space, 0x5100U}});
    std::vector<std::uint64_t> decoded_addresses;

    auto snapshot = recode::services::decompiler::decode_bounded_memory_instruction_snapshot(
        function, code_space, [&](std::uint64_t address) -> core::Result<core::DecodedInstruction> {
            decoded_addresses.push_back(address);
            core::DecodedInstruction decoded;
            decoded.address = address;
            decoded.length = 1U;
            decoded.bytes = {0x90U};
            decoded.mnemonic = "NOP";
            decoded.assembly = "NOP";
            decoded.is_x86 = true;
            return decoded;
        });

    ASSERT_TRUE(snapshot) << (snapshot ? "" : snapshot.error().message);
    EXPECT_EQ(decoded_addresses, (std::vector<std::uint64_t>{0x5000U, 0x5001U, 0x5100U}));
    ASSERT_EQ(snapshot->size(), 3U);
    EXPECT_EQ(snapshot->front().key.address, function.key.entry);
    EXPECT_EQ(snapshot->back().key.address.offset, 0x5100U);
    EXPECT_EQ(snapshot->back().provenance, "sleigh");
}

/// Uses bounded memory decoding after cache pressure but preserves unrelated Listing-query failures.
TEST(DecompilerServiceProvider, InstructionSnapshotFallsBackOnlyForListingCachePressure) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot function;
    function.key.entry = core::Address{code_space, 0x5800U};
    std::size_t fallback_count{};
    const auto fallback = [&](const core::FunctionSnapshot&) -> core::Result<std::vector<core::Instruction>> {
        ++fallback_count;
        return std::vector<core::Instruction>{};
    };
    bool fallback_used{};

    auto recovered = recode::services::decompiler::instruction_snapshot_with_bounded_fallback(
        std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable, "listing cache pressure")),
        function, fallback, fallback_used);
    ASSERT_TRUE(recovered) << (recovered ? "" : recovered.error().message);
    EXPECT_TRUE(fallback_used);
    EXPECT_EQ(fallback_count, 1U);

    auto preserved = recode::services::decompiler::instruction_snapshot_with_bounded_fallback(
        std::unexpected(core::Error::make(core::DiagnosticCode::unsupported, "query unsupported")), function,
        fallback, fallback_used);
    ASSERT_FALSE(preserved);
    EXPECT_FALSE(fallback_used);
    EXPECT_EQ(preserved.error().code, core::DiagnosticCode::unsupported);
    EXPECT_EQ(fallback_count, 1U);
}

/// Rejects memory fallback before touching a body that exceeds the explicit per-request byte budget.
TEST(DecompilerServiceProvider, BoundedMemorySnapshotRejectsOversizedBodiesBeforeDecoding) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot function;
    function.key.entry = core::Address{code_space, 0x6000U};
    function.body.add(core::AddressRange{function.key.entry, core::Address{code_space, 0x6000U + 64U * 1024U}});
    std::size_t decode_count{};

    const auto snapshot = recode::services::decompiler::decode_bounded_memory_instruction_snapshot(
        function, code_space, [&](std::uint64_t address) -> core::Result<core::DecodedInstruction> {
            static_cast<void>(address);
            ++decode_count;
            return core::DecodedInstruction{};
        });

    ASSERT_FALSE(snapshot);
    EXPECT_EQ(snapshot.error().code, core::DiagnosticCode::resource_unavailable);
    EXPECT_EQ(decode_count, 0U);
}

/// Refuses instructions whose decoder output crosses a declared function-body boundary.
TEST(DecompilerServiceProvider, BoundedMemorySnapshotRejectsInstructionCrossingBodyRange) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot function;
    function.key.entry = core::Address{code_space, 0x7000U};
    function.body.add(core::AddressRange{function.key.entry, function.key.entry});

    const auto snapshot = recode::services::decompiler::decode_bounded_memory_instruction_snapshot(
        function, code_space, [](std::uint64_t address) -> core::Result<core::DecodedInstruction> {
            core::DecodedInstruction decoded;
            decoded.address = address;
            decoded.length = 2U;
            decoded.bytes = {0x90U, 0x90U};
            return decoded;
        });

    ASSERT_FALSE(snapshot);
    EXPECT_EQ(snapshot.error().code, core::DiagnosticCode::parse_failure);
}

/// Treats an unmapped out-of-body branch target as one rejected CFG candidate, not a failed function decompilation.
TEST(DecompilerServiceProvider, RecoveredBranchDecodeExceptionIsReturnedAsCandidateFailure) {
    const auto decoded = recode::services::decompiler::decode_recovered_branch_candidate([]()
        -> std::expected<recode::decompiler::Instruction, recode::decompiler::ProviderError> {
        throw std::runtime_error{"unmapped constructor"};
    });

    ASSERT_FALSE(decoded);
    EXPECT_NE(decoded.error().message.find("unmapped constructor"), std::string::npos);
}

} // namespace recode::services::decompiler::tests
