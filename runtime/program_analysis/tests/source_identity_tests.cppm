// Module purpose: Verifies stable Global DFG source/profile identities and their dependency boundaries.
module;

#include <gtest/gtest.h>

export module recode.runtime.program_analysis.tests.source_identity;

import recode.runtime.program_analysis.source_identity;
import recode.core.abi_calling_convention;
import recode.core.contracts.global_dfg;
import std;

namespace recode::runtime::program_analysis::tests {
namespace {

namespace core = recode::core;
namespace contracts = recode::core::contracts;

[[nodiscard]] GlobalDfgSourceProfileInput make_profile() {
    return GlobalDfgSourceProfileInput{.artifact_format = "PE",
                                       .architecture_hint = "x86-64",
                                       .language_id = "x86:LE:64:default",
                                       .compiler_spec_id = "windows",
                                       .artifact_sha256 = "sha256-primary-image",
                                       .effect_profile_fingerprint = "sha256-default-call-effects",
                                       .algorithm_identity = "global-dfg-local-v2",
                                       .source_provider_schema = 1U};
}

[[nodiscard]] core::AbiCallingConventionProfile make_effect_profile(std::uint64_t argument_offset) {
    core::AbiCallingConventionProfile profile;
    profile.id = "test-abi.v1";
    profile.compiler_spec_id = "test-compiler";
    profile.argument_register_slots.push_back(
        {0U, core::AbiValueClass::integer_or_pointer, core::StorageLocation{"register", argument_offset, 8U}});
    profile.return_register_slots.push_back(
        {0U, core::AbiValueClass::integer_or_pointer, core::StorageLocation{"register", 0x10U, 8U}});
    profile.callee_preserved_registers.push_back(core::StorageLocation{"register", 0x20U, 8U});
    profile.shadow_space_bytes = 32U;
    profile.first_stack_argument_offset_from_entry_sp = 40U;
    profile.stack_argument_alignment = 8U;
    profile.variadic_float_register_mirror = true;
    return profile;
}

TEST(GlobalDfgSourceIdentity, ProfileFingerprintIsDeterministicAndIncludesResolvedCompilerSpec) {
    const auto first = make_global_dfg_profile_fingerprint(make_profile());
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    const auto repeated = make_global_dfg_profile_fingerprint(make_profile());
    ASSERT_TRUE(repeated) << (repeated ? "" : repeated.error().message);
    EXPECT_EQ(*first, *repeated);

    auto changed_compiler = make_profile();
    changed_compiler.compiler_spec_id = "gcc";
    const auto other_profile = make_global_dfg_profile_fingerprint(changed_compiler);
    ASSERT_TRUE(other_profile) << (other_profile ? "" : other_profile.error().message);
    EXPECT_NE(*first, *other_profile)
        << "The compiler specification selects ABI and effect defaults and must fence graph reuse";
}

TEST(GlobalDfgSourceIdentity, EveryGraphBodyReuseDependencyChangesTheProfileFingerprint) {
    const auto baseline = make_global_dfg_profile_fingerprint(make_profile());
    ASSERT_TRUE(baseline) << (baseline ? "" : baseline.error().message);
    EXPECT_EQ(make_profile().body_codec_schema, contracts::global_dfg_local_graph_schema_version);

    const auto expect_distinct = [&](auto change, std::string_view dependency) {
        auto changed = make_profile();
        change(changed);
        const auto fingerprint = make_global_dfg_profile_fingerprint(changed);
        ASSERT_TRUE(fingerprint) << (fingerprint ? "" : fingerprint.error().message);
        EXPECT_NE(*baseline, *fingerprint) << dependency;
    };

    expect_distinct([](auto& value) { value.artifact_format = "ELF"; }, "container format");
    expect_distinct([](auto& value) { value.architecture_hint = "arm64"; }, "architecture hint");
    expect_distinct([](auto& value) { value.language_id = "x86:LE:32:default"; }, "resolved Sleigh language");
    expect_distinct([](auto& value) { value.compiler_spec_id = "gcc"; }, "resolved compiler specification");
    expect_distinct([](auto& value) { value.artifact_sha256 = "sha256-another-image"; }, "primary artifact bytes");
    expect_distinct([](auto& value) { value.effect_profile_fingerprint = "sha256-different-effects"; },
                    "resolved ABI and call-effect profile");
    expect_distinct([](auto& value) { value.algorithm_identity = "global-dfg-local-next"; },
                    "analysis algorithm epoch");
    expect_distinct([](auto& value) { ++value.body_codec_schema; }, "canonical graph-body schema");
    expect_distinct([](auto& value) { ++value.source_provider_schema; }, "Low P-code source-provider schema");
}

TEST(GlobalDfgSourceIdentity, LengthFramingKeepsAdjacentProfileFieldsDistinct) {
    auto first_input = make_profile();
    first_input.artifact_format = "a";
    first_input.architecture_hint = "bc";
    auto second_input = make_profile();
    second_input.artifact_format = "ab";
    second_input.architecture_hint = "c";

    const auto first = make_global_dfg_profile_fingerprint(first_input);
    const auto second = make_global_dfg_profile_fingerprint(second_input);
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    ASSERT_TRUE(second) << (second ? "" : second.error().message);
    EXPECT_NE(*first, *second);
}

TEST(GlobalDfgSourceIdentity, MachineDataContentIsAnIndependentGenerationDependency) {
    const auto profile = make_global_dfg_profile_fingerprint(make_profile());
    ASSERT_TRUE(profile) << (profile ? "" : profile.error().message);
    const auto image_a = make_global_dfg_machine_data_fingerprint("machine-image-content-a");
    const auto image_b = make_global_dfg_machine_data_fingerprint("machine-image-content-b");
    ASSERT_TRUE(image_a) << (image_a ? "" : image_a.error().message);
    ASSERT_TRUE(image_b) << (image_b ? "" : image_b.error().message);
    EXPECT_NE(*image_a, *image_b)
        << "Mapped bytes and relocation facts are graph inputs even when function bodies are unchanged";
    const auto repeated_profile = make_global_dfg_profile_fingerprint(make_profile());
    ASSERT_TRUE(repeated_profile) << (repeated_profile ? "" : repeated_profile.error().message);
    EXPECT_EQ(*profile, *repeated_profile);
}

TEST(GlobalDfgSourceIdentity, EffectFingerprintIncludesResolvedRegisterAndStackMappings) {
    const auto first = make_global_dfg_effect_profile_fingerprint(make_effect_profile(0x08U));
    const auto repeated = make_global_dfg_effect_profile_fingerprint(make_effect_profile(0x08U));
    const auto changed_register = make_global_dfg_effect_profile_fingerprint(make_effect_profile(0x18U));
    const auto absent = make_global_dfg_effect_profile_fingerprint(std::nullopt);
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    ASSERT_TRUE(repeated) << (repeated ? "" : repeated.error().message);
    ASSERT_TRUE(changed_register) << (changed_register ? "" : changed_register.error().message);
    ASSERT_TRUE(absent) << (absent ? "" : absent.error().message);
    EXPECT_EQ(*first, *repeated);
    EXPECT_NE(*first, *changed_register);
    EXPECT_NE(*first, *absent);

    auto changed_stack = make_effect_profile(0x08U);
    ++changed_stack.first_stack_argument_offset_from_entry_sp;
    const auto different_stack = make_global_dfg_effect_profile_fingerprint(changed_stack);
    ASSERT_TRUE(different_stack) << (different_stack ? "" : different_stack.error().message);
    EXPECT_NE(*first, *different_stack);
}

TEST(GlobalDfgSourceIdentity, EffectFingerprintIncludesCalleePreservedRanges) {
    const auto original = make_global_dfg_effect_profile_fingerprint(make_effect_profile(0x08U));
    auto changed_profile = make_effect_profile(0x08U);
    changed_profile.callee_preserved_registers.front().offset += 8U;
    const auto changed_preservation = make_global_dfg_effect_profile_fingerprint(changed_profile);
    ASSERT_TRUE(original) << (original ? "" : original.error().message);
    ASSERT_TRUE(changed_preservation) << (changed_preservation ? "" : changed_preservation.error().message);
    EXPECT_NE(*original, *changed_preservation) << "Changing a preserved machine range must still fence graph reuse";
}

TEST(GlobalDfgSourceIdentity, RejectsMissingMachineDataIdentityAndInvalidSchemaProfile) {
    EXPECT_FALSE(make_global_dfg_machine_data_fingerprint(""));
    auto invalid_profile = make_profile();
    invalid_profile.body_codec_schema = 0U;
    EXPECT_FALSE(make_global_dfg_profile_fingerprint(invalid_profile));
    invalid_profile = make_profile();
    invalid_profile.effect_profile_fingerprint.clear();
    EXPECT_FALSE(make_global_dfg_profile_fingerprint(invalid_profile));
}

} // namespace
} // namespace recode::runtime::program_analysis::tests
