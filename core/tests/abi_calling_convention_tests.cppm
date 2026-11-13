// Module purpose: This module verifies ABI profile validation and language register resolution independently from
// Global DFG, so malformed or incomplete machine profiles cannot silently become positional argument facts.
module;

#include <gtest/gtest.h>

export module recode.core.tests.abi_calling_convention;

import recode.core;
import std;

using namespace recode::core;

namespace {

/// Builds a deterministic language register map with overlapping SIMD aliases sharing their physical byte ranges.
/// @return A complete register table sufficient to resolve the supported Microsoft x64 profile.
[[nodiscard]] std::map<std::string, StorageLocation, std::less<>> complete_x64_register_map() {
    std::map<std::string, StorageLocation, std::less<>> registers;
    constexpr std::array<std::string_view, 14U> integer_names{
        "RCX", "RDX", "R8", "R9", "RAX", "RSP", "RBX", "RBP", "RSI", "RDI", "R12", "R13", "R14", "R15"};
    for (std::size_t index = 0U; index < integer_names.size(); ++index)
        registers.emplace(integer_names[index], StorageLocation{"register", 0x10U + index * 0x10U, 8U});

    for (std::size_t ordinal = 0U; ordinal < 4U; ++ordinal) {
        const auto offset = 0x200U + ordinal * 0x10U;
        registers.emplace("XMM" + std::to_string(ordinal) + "_Qa", StorageLocation{"register", offset, 8U});
        registers.emplace("XMM" + std::to_string(ordinal), StorageLocation{"register", offset, 16U});
    }
    for (std::size_t ordinal = 6U; ordinal < 16U; ++ordinal)
        registers.emplace("XMM" + std::to_string(ordinal),
                          StorageLocation{"register", 0x300U + ordinal * 0x10U, 16U});
    return registers;
}

/// Resolves exact named register storage from a fixture table without guessing absent aliases.
/// @param registers Immutable register-name table for the synthetic language.
/// @param name Exact processor register name requested by profile construction.
/// @return The stored byte range, or no value when the register is absent.
[[nodiscard]] std::optional<StorageLocation>
resolve_register_map(const std::map<std::string, StorageLocation, std::less<>>& registers, std::string_view name) {
    const auto found = registers.find(name);
    return found == registers.end() ? std::nullopt : std::optional<StorageLocation>{found->second};
}

/// Verifies register-class alternatives share logical ordinals while retaining exact language-resolved storage.
TEST(AbiCallingConvention, KeepsRegisterClassesAtTheSameLogicalPosition) {
    const auto registers = complete_x64_register_map();
    const auto profile_result = make_microsoft_x64_abi_profile(
        [&](std::string_view name) { return resolve_register_map(registers, name); });

    ASSERT_TRUE(profile_result) << (profile_result ? "" : profile_result.error().message);
    ASSERT_TRUE(profile_result->has_value());
    const auto& profile = profile_result->value();
    EXPECT_EQ(profile.id, "microsoft-x64.windows.v1");
    ASSERT_EQ(profile.argument_register_slots.size(), 8U);
    EXPECT_EQ(profile.argument_register_slots[0].ordinal, 0U);
    EXPECT_EQ(profile.argument_register_slots[0].value_class, AbiValueClass::integer_or_pointer);
    EXPECT_EQ(profile.argument_register_slots[1].ordinal, 0U);
    EXPECT_EQ(profile.argument_register_slots[1].value_class, AbiValueClass::floating_point);
    EXPECT_EQ(profile.argument_register_slots[0].storage,
              (StorageLocation{"register", 0x10U, 8U}));
    EXPECT_EQ(profile.argument_register_slots[1].storage,
              (StorageLocation{"register", 0x200U, 8U}));
    ASSERT_EQ(profile.return_register_slots.size(), 3U);
    EXPECT_EQ(profile.return_register_slots[0].storage, (StorageLocation{"register", 0x50U, 8U}));
    EXPECT_EQ(profile.return_register_slots[1].storage, (StorageLocation{"register", 0x200U, 8U}));
    EXPECT_EQ(profile.return_register_slots[2].storage, (StorageLocation{"register", 0x200U, 16U}));
    EXPECT_EQ(profile.shadow_space_bytes, 32U);
    EXPECT_EQ(profile.first_stack_argument_offset_from_entry_sp, 40U);
    EXPECT_EQ(profile.stack_argument_alignment, 8U);
    EXPECT_EQ(profile.callee_preserved_registers.size(), 19U);
}

/// Verifies a missing required alias suppresses the profile instead of publishing an incomplete argument mapping.
TEST(AbiCallingConvention, SuppressesTheProfileWhenARequiredRegisterIsMissing) {
    const auto registers = complete_x64_register_map();
    const auto profile_result = make_microsoft_x64_abi_profile([&](std::string_view name) {
        if (name == "XMM3_Qa")
            return std::optional<StorageLocation>{};
        return resolve_register_map(registers, name);
    });

    ASSERT_TRUE(profile_result) << (profile_result ? "" : profile_result.error().message);
    EXPECT_FALSE(profile_result->has_value());
}

/// Verifies duplicate logical position/class rows are rejected before a profile can enter a graph snapshot.
TEST(AbiCallingConvention, RejectsDuplicatePositionAndClassAlternatives) {
    const auto registers = complete_x64_register_map();
    auto profile_result = make_microsoft_x64_abi_profile(
        [&](std::string_view name) { return resolve_register_map(registers, name); });
    ASSERT_TRUE(profile_result) << (profile_result ? "" : profile_result.error().message);
    ASSERT_TRUE(profile_result->has_value());

    auto invalid_profile = profile_result->value();
    invalid_profile.argument_register_slots.push_back(invalid_profile.argument_register_slots.front());
    EXPECT_FALSE(validate_abi_calling_convention_profile(invalid_profile));

    invalid_profile = profile_result->value();
    invalid_profile.stack_argument_alignment = 0U;
    EXPECT_FALSE(validate_abi_calling_convention_profile(invalid_profile));
}

} // namespace
