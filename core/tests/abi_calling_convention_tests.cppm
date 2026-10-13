// Module purpose: This module verifies explicit ABI profile data before endpoint analysis consumes it. The cases
// protect positional register-class alternatives and ensure a partial language register map never becomes a profile.
module;

#include <gtest/gtest.h>

export module recode.core.tests.abi_calling_convention;

import recode.core;
import std;

using namespace recode::core;

namespace {

/// Resolves one synthetic register name from a deterministic fixture map.
/// @param registers Complete register-name/storage table retained by the test resolver.
/// @param name Exact processor register alias requested by profile construction.
/// @return The mapped byte storage, or no value when the fixture does not declare the name.
[[nodiscard]] std::optional<StorageLocation>
resolve_register_map(const std::map<std::string, StorageLocation, std::less<>>& registers, std::string_view name) {
    const auto found = registers.find(name);
    if (found == registers.end())
        return std::nullopt;
    return found->second;
}

/// Simulates a language that lacks one required SIMD alias while preserving its other exact register mappings.
/// @param complete Resolver for the full fixture language register table.
/// @param name Exact register alias requested by the convention profile.
/// @return No value for XMM3_Qa, otherwise the complete resolver's exact storage.
[[nodiscard]] std::optional<StorageLocation> resolve_missing_xmm3(const AbiRegisterStorageResolver& complete,
                                                                  std::string_view name) {
    if (name == "XMM3_Qa")
        return std::nullopt;
    return complete(name);
}

/// Simulates a Windows x64 language that omits the vector return alias required by the profile.
/// @param complete Resolver for the full fixture language register table.
/// @param name Exact register alias requested by the convention profile.
/// @return No value for the full-width XMM0 return alias, otherwise the complete resolver's exact storage.
[[nodiscard]] std::optional<StorageLocation> resolve_missing_xmm0_vector(const AbiRegisterStorageResolver& complete,
                                                                         std::string_view name) {
    if (name == "XMM0")
        return std::nullopt;
    return complete(name);
}

/// Matches one declared logical ordinal and physical value class in an ABI profile.
/// @param ordinal Logical argument position required by the assertion.
/// @param value_class Physical register class required by the assertion.
/// @param slot Profile alternative being examined.
/// @return True when the row represents the exact position/class alternative.
[[nodiscard]] bool is_position_class(std::uint32_t ordinal, AbiValueClass value_class, const AbiRegisterSlot& slot) {
    return slot.ordinal == ordinal && slot.value_class == value_class;
}

/// Creates a deterministic x86 register-name map for Windows x64 profile tests.
/// @return Resolver whose storage is unique, byte-addressable, and stable across test runs.
[[nodiscard]] AbiRegisterStorageResolver complete_x64_register_map() {
    std::map<std::string, StorageLocation, std::less<>> registers;
    registers.emplace("RAX", StorageLocation{"register", 0x00U, 8U});
    registers.emplace("RCX", StorageLocation{"register", 0x08U, 8U});
    registers.emplace("RDX", StorageLocation{"register", 0x10U, 8U});
    registers.emplace("RBX", StorageLocation{"register", 0x18U, 8U});
    registers.emplace("RSP", StorageLocation{"register", 0x20U, 8U});
    registers.emplace("RBP", StorageLocation{"register", 0x28U, 8U});
    registers.emplace("RSI", StorageLocation{"register", 0x30U, 8U});
    registers.emplace("RDI", StorageLocation{"register", 0x38U, 8U});
    registers.emplace("R8", StorageLocation{"register", 0x40U, 8U});
    registers.emplace("R9", StorageLocation{"register", 0x48U, 8U});
    registers.emplace("R12", StorageLocation{"register", 0x60U, 8U});
    registers.emplace("R13", StorageLocation{"register", 0x68U, 8U});
    registers.emplace("R14", StorageLocation{"register", 0x70U, 8U});
    registers.emplace("R15", StorageLocation{"register", 0x78U, 8U});
    for (std::uint64_t ordinal = 0U; ordinal < 4U; ++ordinal) {
        const auto base = 0x100U + ordinal * 8U;
        const auto register_suffix = std::to_string(ordinal);
        registers.emplace("XMM" + register_suffix + "_Qa", StorageLocation{"register", base, 8U});
        registers.emplace("XMM" + register_suffix, StorageLocation{"register", base, 16U});
    }
    for (std::uint64_t ordinal = 6U; ordinal < 16U; ++ordinal) {
        const auto base = 0x100U + ordinal * 8U;
        registers.emplace("XMM" + std::to_string(ordinal), StorageLocation{"register", base, 16U});
    }
    /// Resolves aliases from the fixture table rather than inventing a calling-convention storage layout.
    /// @param name Exact processor register alias requested by the profile builder.
    /// @return Exact fixture storage, or no value for an unknown name.
    return std::bind_front(resolve_register_map, std::move(registers));
}

/// Verifies Windows x64 integer/scalar-float argument alternatives share positions and returns keep their proper classes.
TEST(AbiCallingConvention, KeepsRegisterClassesAtTheSameLogicalPosition) {
    const auto result = make_microsoft_x64_abi_profile(complete_x64_register_map());
    ASSERT_TRUE(result) << (result ? "" : result.error().message);
    ASSERT_TRUE(result->has_value());
    const auto& profile = result->value();

    ASSERT_EQ(profile.argument_register_slots.size(), 8U);
    ASSERT_EQ(profile.return_register_slots.size(), 3U);
    ASSERT_EQ(profile.callee_preserved_registers.size(), 19U);
    const auto gp_first = std::ranges::find_if(
        profile.argument_register_slots, std::bind_front(is_position_class, 0U, AbiValueClass::integer_or_pointer));
    const auto fp_first = std::ranges::find_if(profile.argument_register_slots,
                                               std::bind_front(is_position_class, 0U, AbiValueClass::floating_point));
    ASSERT_NE(gp_first, profile.argument_register_slots.end());
    ASSERT_NE(fp_first, profile.argument_register_slots.end());
    EXPECT_EQ(gp_first->storage, (StorageLocation{"register", 0x08U, 8U}));
    EXPECT_EQ(fp_first->storage, (StorageLocation{"register", 0x100U, 8U}));
    EXPECT_EQ(std::ranges::find(profile.argument_register_slots, AbiValueClass::vector,
                                &AbiRegisterSlot::value_class), profile.argument_register_slots.end());
    const auto vector_return = std::ranges::find_if(
        profile.return_register_slots, std::bind_front(is_position_class, 0U, AbiValueClass::vector));
    ASSERT_NE(vector_return, profile.return_register_slots.end());
    EXPECT_EQ(vector_return->storage, (StorageLocation{"register", 0x100U, 16U}));
    EXPECT_EQ(profile.id, "microsoft-x64.windows.v1");
    EXPECT_EQ(profile.shadow_space_bytes, 32U);
    EXPECT_EQ(profile.first_stack_argument_offset_from_entry_sp, 40U);
    EXPECT_TRUE(profile.variadic_float_register_mirror);
    EXPECT_NE(
        std::ranges::find_if(profile.callee_preserved_registers,
                             [](const auto& storage) { return storage == StorageLocation{"register", 0x78U, 8U}; }),
        profile.callee_preserved_registers.end());
    EXPECT_NE(std::ranges::find_if(profile.callee_preserved_registers, [](const auto& storage) {
                  return storage == StorageLocation{"register", 0x130U, 16U};
              }),
              profile.callee_preserved_registers.end());
    EXPECT_TRUE(validate_abi_calling_convention_profile(profile));
}

/// Verifies one unresolved required alias suppresses the whole profile instead of exposing an incomplete slot set.
TEST(AbiCallingConvention, SuppressesTheProfileWhenARequiredRegisterIsMissing) {
    const auto full = complete_x64_register_map();
    /// Keeps all aliases except the required final SIMD argument register absent from this synthetic language.
    /// @param name Requested register alias.
    /// @return Mapped storage except for XMM3_Qa, which models an incomplete profile.
    const AbiRegisterStorageResolver missing_last_float = std::bind_front(resolve_missing_xmm3, full);
    const auto result = make_microsoft_x64_abi_profile(missing_last_float);

    ASSERT_TRUE(result) << (result ? "" : result.error().message);
    EXPECT_FALSE(result->has_value());

    // The vector return uses the full XMM0 range; its absence cannot be replaced by the scalar XMM0 alias.
    const AbiRegisterStorageResolver missing_vector_return = std::bind_front(resolve_missing_xmm0_vector, full);
    const auto vector_result = make_microsoft_x64_abi_profile(missing_vector_return);
    ASSERT_TRUE(vector_result) << (vector_result ? "" : vector_result.error().message);
    EXPECT_FALSE(vector_result->has_value());
}

/// Verifies malformed duplicate class/position data is rejected before it can classify observations.
TEST(AbiCallingConvention, RejectsDuplicatePositionAndClassAlternatives) {
    AbiCallingConventionProfile profile;
    profile.id = "fixture.v1";
    profile.compiler_spec_id = "fixture";
    profile.stack_argument_alignment = 1U;
    profile.argument_register_slots = {
        AbiRegisterSlot{0U, AbiValueClass::integer_or_pointer, StorageLocation{"register", 0U, 8U}},
        AbiRegisterSlot{0U, AbiValueClass::integer_or_pointer, StorageLocation{"register", 8U, 8U}},
    };

    EXPECT_FALSE(validate_abi_calling_convention_profile(profile));

    profile.argument_register_slots.clear();
    profile.callee_preserved_registers = {StorageLocation{"register", 0x100U, 8U},
                                          StorageLocation{"register", 0x100U, 8U}};
    EXPECT_FALSE(validate_abi_calling_convention_profile(profile));
}

/// Verifies raw entry and pre-call byte provenance maps to logical ABI positions without promoting classes to types.
TEST(AbiCallingConvention, MapsEntryUsesAndCallSnapshotsToConditionalPositions) {
    const auto profile_result = make_microsoft_x64_abi_profile(complete_x64_register_map());
    ASSERT_TRUE(profile_result) << (profile_result ? "" : profile_result.error().message);
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = profile_result->value();

    AbiRegisterInputEvidence evidence;
    evidence.register_address_spaces = {"register"};
    evidence.body_instructions_complete = true;
    evidence.observations = {
        AbiRegisterInputObservation{Address{AddressSpaceId{"ram"}, 0x401000U},
                                    2U,
                                    1U,
                                    StorageLocation{"register", 0x0aU, 4U},
                                    {StorageLocation{"register", 0x09U, 6U}},
                                    false},
        AbiRegisterInputObservation{Address{AddressSpaceId{"ram"}, 0x401004U},
                                    1U,
                                    0U,
                                    StorageLocation{"register", 0x100U, 8U},
                                    {StorageLocation{"register", 0x100U, 8U}},
                                    false},
        AbiRegisterInputObservation{Address{AddressSpaceId{"ram"}, 0x401008U},
                                    0U,
                                    0U,
                                    StorageLocation{"register", 0x300U, 8U},
                                    {StorageLocation{"register", 0x300U, 8U}},
                                    false},
    };
    evidence.call_boundaries = {
        AbiCallBoundaryObservation{Address{AddressSpaceId{"ram"}, 0x401010U},
                                   3U,
                                   {StorageLocation{"register", 0x08U, 8U}, StorageLocation{"register", 0x100U, 8U},
                                    StorageLocation{"register", 0x300U, 8U}},
                                   false},
    };
    const std::array profiles{profile};

    const auto mapped = map_abi_register_slots(evidence, profiles);

    ASSERT_TRUE(mapped) << (mapped ? "" : mapped.error().message);
    EXPECT_FALSE(evidence.convention_mapping_budget_exceeded);
    ASSERT_EQ(evidence.convention_profiles.size(), profiles.size());
    EXPECT_EQ(evidence.convention_profiles.front(), profiles.front());
    ASSERT_EQ(evidence.register_slot_observations.size(), 4U);
    EXPECT_EQ(std::ranges::count(evidence.register_slot_observations, AbiValueClass::integer_or_pointer,
                                 &AbiRegisterSlotObservation::value_class), 2U);
    EXPECT_EQ(std::ranges::count(evidence.register_slot_observations, AbiValueClass::floating_point,
                                 &AbiRegisterSlotObservation::value_class), 2U);
    EXPECT_EQ(std::ranges::count(evidence.register_slot_observations, AbiValueClass::vector,
                                 &AbiRegisterSlotObservation::value_class), 0U);
    for (const auto& observation : evidence.register_slot_observations) {
        // Register classes share ordinal zero; class alternatives do not increase the logical argument count.
        EXPECT_EQ(observation.ordinal, 0U);
        EXPECT_EQ(observation.profile_id, "microsoft-x64.windows.v1");
    }
    const auto& partial_entry = evidence.register_slot_observations.front();
    ASSERT_EQ(partial_entry.site, AbiRegisterSlotObservationSite::function_entry_input);
    ASSERT_EQ(partial_entry.entry_backed_pieces.size(), 1U);
    EXPECT_EQ(partial_entry.entry_backed_pieces.front(), (StorageLocation{"register", 0x0aU, 4U}));
}

/// Verifies missing body coverage keeps validated profile metadata but emits no misleading positional may-matches.
TEST(AbiCallingConvention, DoesNotMapIncompleteBodyEvidence) {
    const auto profile_result = make_microsoft_x64_abi_profile(complete_x64_register_map());
    ASSERT_TRUE(profile_result) << (profile_result ? "" : profile_result.error().message);
    ASSERT_TRUE(profile_result->has_value());
    const std::array profiles{profile_result->value()};
    AbiRegisterInputEvidence evidence;
    evidence.register_address_spaces = {"register"};
    evidence.body_instructions_complete = false;
    evidence.observations.push_back(AbiRegisterInputObservation{Address{AddressSpaceId{"ram"}, 0x401000U},
                                                                0U,
                                                                0U,
                                                                StorageLocation{"register", 0U, 8U},
                                                                {StorageLocation{"register", 0U, 8U}},
                                                                false});

    const auto mapped = map_abi_register_slots(evidence, profiles);

    ASSERT_TRUE(mapped) << (mapped ? "" : mapped.error().message);
    EXPECT_TRUE(evidence.register_slot_observations.empty());
    ASSERT_EQ(evidence.convention_profiles.size(), profiles.size());
    EXPECT_EQ(evidence.convention_profiles.front(), profiles.front());
}

} // namespace
