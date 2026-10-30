// Module purpose: This test module verifies the standalone decompiler's provider contracts, especially rejection of
// malformed p-code, preservation of native address spaces, and exact flow across bounded disjoint function bodies.
module;

#include <gtest/gtest.h>

export module provider_contract_tests;

import decompiler;
import recode.decompiler;
import std;

namespace recode::decompiler::provider_contract_tests {

/// Returns a malformed branch with no destination so validation is exercised
/// before the native `PcodeEmitFd::dump` operand array is indexed.
class MalformedArityProvider final : public PcodeProvider {
public:
    /// Produces the one malformed instruction used by the arity contract test.
    [[nodiscard]] std::expected<Instruction, ProviderError> decode(std::uint64_t address) const override {
        Instruction instruction;
        instruction.address = address;
        instruction.length = 1;
        instruction.pcode.push_back(PcodeOperation{static_cast<std::uint32_t>(ghidra::CPUI_BRANCH), std::nullopt, {}});
        return instruction;
    }
};

/// Records the native address-space name and returns deterministic bytes for
/// the space-aware LoadImage contract test.
class SpaceAwareMemoryProvider final : public MemoryProvider {
public:
    /// Rejects the legacy offset-only call so a lost address space is visible.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, ProviderError> read(std::uint64_t,
                                                                               std::size_t) const override {
        return std::unexpected(ProviderError{"The offset-only memory API was used"});
    }

    /// Records `space` and returns zero-filled bytes for any bounded request.
    [[nodiscard]] std::expected<std::vector<std::uint8_t>, ProviderError> read(std::string_view space, std::uint64_t,
                                                                               std::size_t size) const override {
        last_space_ = std::string(space);
        return std::vector<std::uint8_t>(size, 0);
    }

    /// Returns the most recent space observed by the provider.
    [[nodiscard]] std::string last_space() const {
        return last_space_;
    }

private:
    mutable std::string last_space_;
};

/// Emits one LOAD in the non-default `io` address space so ProviderLoadImage
/// must forward the native Address space rather than only its offset.
class IoLoadProvider final : public PcodeProvider {
public:
    /// Produces the bounded LOAD/RETURN body used by the address-space test.
    [[nodiscard]] std::expected<Instruction, ProviderError> decode(std::uint64_t address) const override {
        if (address != 0) {
            return std::unexpected(ProviderError{"IoLoadProvider has no instruction at this address"});
        }
        Instruction instruction;
        instruction.address = address;
        instruction.length = 1;
        instruction.pcode.push_back(PcodeOperation{static_cast<std::uint32_t>(ghidra::CPUI_LOAD),
                                                   Storage{"register", 0, 4},
                                                   {Storage{"const", 0x20, 4}},
                                                   std::optional<std::string>{"io"}});
        instruction.pcode.push_back(
            PcodeOperation{static_cast<std::uint32_t>(ghidra::CPUI_RETURN), std::nullopt, {Storage{"register", 0, 4}}});
        return instruction;
    }
};

/// Supplies RET instructions only at an explicitly admitted pair of disjoint candidate-body starts.
class CandidateDisjointBodyProvider final : public PcodeProvider {
public:
    /// Records each decode request and rejects addresses from body gaps or outside the captured evidence.
    /// @param address Requested machine-instruction byte address.
    /// @return One return instruction at either captured start, or a diagnostic for a gap address.
    [[nodiscard]] std::expected<Instruction, ProviderError> decode(std::uint64_t address) const override {
        requested_addresses_.push_back(address);
        if (address != 0x1000 && address != 0x1002)
            return std::unexpected(ProviderError{"Candidate provider rejected an address outside its body evidence"});
        Instruction instruction;
        instruction.address = address;
        instruction.length = 1;
        instruction.pcode.push_back(
            PcodeOperation{static_cast<std::uint32_t>(ghidra::CPUI_RETURN), std::nullopt, {Storage{"register", 0, 4}}});
        return instruction;
    }

    /// Returns every address passed to the native decompiler for exact-range assertions.
    [[nodiscard]] const std::vector<std::uint64_t>& requested_addresses() const noexcept {
        return requested_addresses_;
    }

private:
    /// Captured provider calls prove no decoder request crosses an unclaimed interval.
    mutable std::vector<std::uint64_t> requested_addresses_;
};

/// Supplies an unconditional edge from one authorized body interval to another across an excluded byte gap.
class CrossRangeBodyProvider final : public PcodeProvider {
public:
    /// Decodes only the branch and return instructions captured in the exact body ranges.
    /// @param address Requested machine instruction address from the native flow engine.
    /// @return The captured branch/return instruction, or a provider error if the gap is requested.
    [[nodiscard]] std::expected<Instruction, ProviderError> decode(std::uint64_t address) const override {
        requested_addresses_.push_back(address);
        Instruction instruction;
        instruction.address = address;
        instruction.length = 1;
        if (address == 0x1000) {
            instruction.pcode.push_back(PcodeOperation{
                static_cast<std::uint32_t>(ghidra::CPUI_BRANCH), std::nullopt, {Storage{"code", 0x1003, 4}}});
            return instruction;
        }
        if (address == 0x1003) {
            instruction.pcode.push_back(PcodeOperation{static_cast<std::uint32_t>(ghidra::CPUI_RETURN), std::nullopt,
                                                       {Storage{"register", 0, 4}}});
            return instruction;
        }
        return std::unexpected(ProviderError{"Cross-range provider rejected an address outside its body evidence"});
    }

    /// Returns all addresses requested by native flow recovery for the gap-exclusion assertion.
    /// @return Recorded instruction addresses, including repeated flow requests.
    [[nodiscard]] const std::vector<std::uint64_t>& requested_addresses() const noexcept {
        return requested_addresses_;
    }

private:
    /// Captured reads prove native flow follows allowed targets without decoding the gap between them.
    mutable std::vector<std::uint64_t> requested_addresses_;
};

/// Emits an indirect call at the end of one owned range and a return after an excluded byte gap.
class CallAtDisjointRangeEndProvider final : public PcodeProvider {
public:
    /// Decodes the captured call and return only; the gap is intentionally not an instruction.
    /// @param address Requested machine instruction address.
    /// @return One call instruction or one return instruction from the exact body evidence.
    [[nodiscard]] std::expected<Instruction, ProviderError> decode(std::uint64_t address) const override {
        requested_addresses_.push_back(address);
        Instruction instruction;
        instruction.address = address;
        instruction.length = 1;
        if (address == 0x1000) {
            instruction.pcode.push_back(PcodeOperation{static_cast<std::uint32_t>(ghidra::CPUI_CALLIND), std::nullopt,
                                                       {Storage{"register", 0, 4}}});
            return instruction;
        }
        if (address == 0x1002) {
            instruction.pcode.push_back(
                PcodeOperation{static_cast<std::uint32_t>(ghidra::CPUI_RETURN), std::nullopt,
                               {Storage{"register", 0, 4}}});
            return instruction;
        }
        return std::unexpected(ProviderError{"Call-at-range-end provider rejected an address outside its body"});
    }

    /// Returns all native decode requests so the test can assert that the excluded byte was not requested.
    [[nodiscard]] const std::vector<std::uint64_t>& requested_addresses() const noexcept {
        return requested_addresses_;
    }

private:
    mutable std::vector<std::uint64_t> requested_addresses_;
};

/// Emits a conditional branch whose fallthrough reaches an excluded body gap while its taken edge enters another range.
class ConditionalAtDisjointRangeEndProvider final : public PcodeProvider {
public:
    /// Decodes the captured conditional branch and return only; address 0x1001 is intentionally unowned.
    /// @param address Requested machine instruction address.
    /// @return The branch or return from the two body ranges, or a provider error for the gap.
    [[nodiscard]] std::expected<Instruction, ProviderError> decode(std::uint64_t address) const override {
        requested_addresses_.push_back(address);
        Instruction instruction;
        instruction.address = address;
        instruction.length = 1;
        if (address == 0x1000) {
            instruction.pcode.push_back(PcodeOperation{static_cast<std::uint32_t>(ghidra::CPUI_CBRANCH), std::nullopt,
                                                       {Storage{"code", 0x1002, 4}, Storage{"register", 0, 4}}});
            return instruction;
        }
        if (address == 0x1002) {
            instruction.pcode.push_back(
                PcodeOperation{static_cast<std::uint32_t>(ghidra::CPUI_RETURN), std::nullopt,
                               {Storage{"register", 0, 4}}});
            return instruction;
        }
        return std::unexpected(ProviderError{"Conditional-at-range-end provider rejected an address outside its body"});
    }

    /// Returns all native decode requests so the test can assert that the excluded byte was not requested.
    [[nodiscard]] const std::vector<std::uint64_t>& requested_addresses() const noexcept {
        return requested_addresses_;
    }

private:
    mutable std::vector<std::uint64_t> requested_addresses_;
};

/// Builds an architecture whose data space is `io` and whose addressable unit
/// size differs from the code space, covering the production Address boundary.
static ArchitectureDescription contract_architecture() {
    ArchitectureDescription description;
    description.name = "provider-contract-architecture";
    description.code_space = "code";
    description.data_space = "io";
    description.stack_register = "SP";
    description.pointer_size = 4;
    description.spaces = {
        SpaceDescription{"code", 4, 1, false, 2, 0, true},
        SpaceDescription{"io", 4, 2, false, 3, 0, true},
        SpaceDescription{"register", 4, 1, false, 4, 0, true},
    };
    description.registers = {
        RegisterDescription{"R0", Storage{"register", 0, 4}},
        RegisterDescription{"SP", Storage{"register", 4, 4}},
    };
    return description;
}

/// Verifies that malformed fixed-arity p-code becomes a clear provider error
/// instead of reaching native operand indexing with an undersized array.
TEST(ProviderContract, RejectsMalformedPcodeArityBeforeNativeEmission) {
    auto provider = std::make_shared<MalformedArityProvider>();
    auto memory = std::make_shared<SparseMemory>(0, std::vector<std::uint8_t>{0});
    Decompiler decompiler(contract_architecture(), std::move(provider), std::move(memory));

    try {
        static_cast<void>(decompiler.decompile(FunctionDescription{"malformed", 0, 1}));
        FAIL() << "Malformed p-code unexpectedly reached native analysis";
    } catch (const std::runtime_error& error) {
        EXPECT_NE(std::string(error.what()).find("Provider p-code BRANCH has 0 inputs; expected 1"), std::string::npos);
    }
}

/// Verifies both backward-compatible delegation and end-to-end preservation of
/// a non-default native address space through ProviderLoadImage.
TEST(ProviderContract, PreservesMemorySpaceThroughLoadImage) {
    auto provider = std::make_shared<IoLoadProvider>();
    auto memory = std::make_shared<SpaceAwareMemoryProvider>();
    MemoryProvider& memory_contract = *memory;
    const auto direct_read = memory_contract.read("io", 0x20, 4);
    ASSERT_TRUE(direct_read);
    ASSERT_EQ(direct_read->size(), 4U);

    Decompiler decompiler(contract_architecture(), std::move(provider), memory);
    static_cast<void>(decompiler.decompile(FunctionDescription{"io_load", 0, 1}));

    EXPECT_EQ(memory->last_space(), "io");
}

/// Verifies an explicit branch crosses authorized body intervals without decoding the excluded gap.
TEST(ProviderContract, FollowsBranchesBetweenDisjointBodyRangesWithoutDecodingGap) {
    auto provider = std::make_shared<CrossRangeBodyProvider>();
    auto memory = std::make_shared<SparseMemory>(0x1000, std::vector<std::uint8_t>{0x90, 0x90, 0x90, 0x90});
    Decompiler decompiler(contract_architecture(), provider, std::move(memory));
    FunctionDescription function{"cross_range_flow", 0x1000, 0x1004};
    function.body_ranges = {FunctionCodeRange{0x1000, 0x1001}, FunctionCodeRange{0x1003, 0x1004}};
    function.instruction_starts = {0x1000, 0x1003};

    DecompilationResult result;
    try {
        result = decompiler.decompile(function);
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << error.explain;
        return;
    }

    EXPECT_EQ(result.c_source.find("Function flows out of bounds"), std::string::npos) << result.c_source;
    EXPECT_EQ(result.c_source.find("halt_missing()"), std::string::npos) << result.c_source;
    EXPECT_FALSE(provider->requested_addresses().empty());
    EXPECT_TRUE(std::ranges::all_of(provider->requested_addresses(), [](std::uint64_t address) {
        return address == 0x1000 || address == 0x1003;
    }));
}

/// Verifies CFG construction omits a sequential edge that falls through an excluded gap between owned ranges.
TEST(ProviderContract, OmitsFallthroughEdgeAcrossDisjointBodyGap) {
    auto provider = std::make_shared<CallAtDisjointRangeEndProvider>();
    auto memory = std::make_shared<SparseMemory>(0x1000, std::vector<std::uint8_t>{0x90, 0x90, 0x90});
    Decompiler decompiler(contract_architecture(), provider, std::move(memory));
    FunctionDescription function{"call_at_disjoint_range_end", 0x1000, 0x1003};
    function.body_ranges = {FunctionCodeRange{0x1000, 0x1001}, FunctionCodeRange{0x1002, 0x1003}};
    function.instruction_starts = {0x1000, 0x1002};

    const DecompilationResult result = decompiler.decompile(function);

    EXPECT_EQ(result.c_source.find("halt_missing()"), std::string::npos) << result.c_source;
    EXPECT_TRUE(std::ranges::all_of(provider->requested_addresses(), [](std::uint64_t address) {
        return address == 0x1000 || address == 0x1002;
    }));
}

/// Verifies conditional fallthrough at a disjoint range end becomes a bounded missing edge instead of a target error.
TEST(ProviderContract, HandlesConditionalFallthroughAtDisjointBodyBoundary) {
    auto provider = std::make_shared<ConditionalAtDisjointRangeEndProvider>();
    auto memory = std::make_shared<SparseMemory>(0x1000, std::vector<std::uint8_t>{0x90, 0x90, 0x90});
    Decompiler decompiler(contract_architecture(), provider, std::move(memory));
    FunctionDescription function{"conditional_at_disjoint_range_end", 0x1000, 0x1003};
    function.body_ranges = {FunctionCodeRange{0x1000, 0x1001}, FunctionCodeRange{0x1002, 0x1003}};
    function.instruction_starts = {0x1000, 0x1002};

    DecompilationResult result;
    try {
        result = decompiler.decompile(function);
    } catch (const ghidra::LowlevelError& error) {
        FAIL() << error.explain;
        return;
    }

    EXPECT_TRUE(std::ranges::all_of(provider->requested_addresses(), [](std::uint64_t address) {
        return address == 0x1000 || address == 0x1002;
    }));
    EXPECT_NE(result.c_source.find("conditional_at_disjoint_range_end"), std::string::npos) << result.c_source;
}

/// Verifies disjoint candidate ranges and exact instruction starts prevent native flow recovery from decoding a gap.
TEST(ProviderContract, DecompilesOnlyCandidateRangesAndInstructionEvidence) {
    auto provider = std::make_shared<CandidateDisjointBodyProvider>();
    auto memory = std::make_shared<SparseMemory>(0x1000, std::vector<std::uint8_t>{0xC3, 0x90, 0xC3});
    Decompiler decompiler(contract_architecture(), provider, std::move(memory));
    FunctionDescription function{"disjoint_candidate", 0x1000, 0x1003};
    function.body_ranges = {FunctionCodeRange{0x1000, 0x1001}, FunctionCodeRange{0x1002, 0x1003}};
    function.instruction_starts = {0x1000, 0x1002};

    const auto result = decompiler.decompile(function);

    ASSERT_EQ(result.raw_instructions.size(), 2U);
    EXPECT_EQ(result.raw_instructions[0].address, 0x1000U);
    EXPECT_EQ(result.raw_instructions[1].address, 0x1002U);
    EXPECT_FALSE(provider->requested_addresses().empty());
    EXPECT_TRUE(std::ranges::all_of(provider->requested_addresses(),
                                    [](std::uint64_t address) { return address == 0x1000 || address == 0x1002; }));
}

} // namespace recode::decompiler::provider_contract_tests
