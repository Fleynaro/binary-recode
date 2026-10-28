// Module purpose: Covers automatic source-generation limits, environment precedence, dotenv parsing, and invalid overrides.
// Keeping policy cases isolated avoids coupling limit resolution to generated artifact or filesystem fixtures.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests.source_generation_policy;

import recode.runtime.rpc.tests;
import recode.core;
import std;

namespace recode::runtime::rpc::tests {
namespace protocol = recode::runtime::rpc::protocol;
namespace core = recode::core;
namespace source = recode::runtime::rpc::service::source;
namespace debugger_dto = recode::runtime::rpc::debugger::dto;
namespace debugger_model = recode::core::debugger;
namespace http = recode::runtime::rpc::http;
namespace rpc_service = recode::runtime::rpc::service;

namespace {

/// Verifies automatic project-wide generation is disabled by default while explicit generation remains available.
TEST(SourceTreeGenerationPolicy, DefaultsToOnDemandGeneration) {
    const auto configuration = source::resolve_function_generation_configuration(std::nullopt, std::nullopt,
                                                                                  std::nullopt);
    EXPECT_EQ(configuration.automatic_full_generation_limit, 0U);
    EXPECT_EQ(configuration.source, source::FunctionGenerationLimitSource::default_value);
    EXPECT_FALSE(configuration.invalid_override);
    EXPECT_FALSE(source::should_generate_all_functions(1U, false, configuration.automatic_full_generation_limit));
    EXPECT_TRUE(source::should_generate_all_functions(1U, true, configuration.automatic_full_generation_limit));
}

/// Keeps workspace initialization payload size bounded independently of the auto-decompilation policy.
TEST(SourceTreeGenerationPolicy, DefersLargeWorkspaceFunctionInventories) {
    EXPECT_FALSE(source::should_defer_workspace_function_inventory(0U));
    EXPECT_FALSE(source::should_defer_workspace_function_inventory(
        source::synchronous_workspace_function_inventory_limit));
    EXPECT_TRUE(source::should_defer_workspace_function_inventory(
        source::synchronous_workspace_function_inventory_limit + 1U));
}

/// Ensures only local snapshots with durable code ranges enter decompilation progress; imported APIs remain searchable.
TEST(SourceTreeGenerationPolicy, ExcludesExternalAndBodylessFunctionsFromSourceGeneration) {
    core::FunctionSnapshot external_declaration;
    external_declaration.external = true;
    external_declaration.body.add(core::AddressRange{
        core::Address{core::AddressSpaceId{"ghidra-external"}, 0x1000U},
        core::Address{core::AddressSpaceId{"ghidra-external"}, 0x1003U}});
    core::FunctionSnapshot bodyless_declaration;
    core::FunctionSnapshot analyzed_function;
    analyzed_function.body.add(core::AddressRange{
        core::Address{core::AddressSpaceId{"ram"}, 0x1000U},
        core::Address{core::AddressSpaceId{"ram"}, 0x1003U}});

    EXPECT_FALSE(source::is_function_source_candidate(external_declaration));
    EXPECT_FALSE(source::is_function_source_candidate(bodyless_declaration));
    EXPECT_TRUE(source::is_function_source_candidate(analyzed_function));
}

/// Verifies an executable-adjacent dotenv setting takes precedence over the working-directory dotenv fallback.
TEST(SourceTreeGenerationPolicy, ReadsQuotedLimitFromExecutableDotenvBeforeWorkingDirectory) {
    const auto configuration = source::resolve_function_generation_configuration(
        std::nullopt, "# backend setting\nexport RECODE_AUTO_FUNCTION_GENERATION_LIMIT = '750'\n",
        "RECODE_AUTO_FUNCTION_GENERATION_LIMIT=1200\n");

    EXPECT_EQ(configuration.automatic_full_generation_limit, 750U);
    EXPECT_EQ(configuration.source, source::FunctionGenerationLimitSource::executable_dotenv);
    EXPECT_FALSE(configuration.invalid_override);
    EXPECT_TRUE(source::should_generate_all_functions(750U, false, configuration.automatic_full_generation_limit));
    EXPECT_FALSE(source::should_generate_all_functions(751U, false, configuration.automatic_full_generation_limit));
}

/// Verifies the process environment has priority over both backend dotenv locations.
TEST(SourceTreeGenerationPolicy, ProcessEnvironmentOverridesDotenvValues) {
    const auto configuration = source::resolve_function_generation_configuration(
        "125", "RECODE_AUTO_FUNCTION_GENERATION_LIMIT=750\n", "RECODE_AUTO_FUNCTION_GENERATION_LIMIT=1200\n");

    EXPECT_EQ(configuration.automatic_full_generation_limit, 125U);
    EXPECT_EQ(configuration.source, source::FunctionGenerationLimitSource::process_environment);
    EXPECT_FALSE(configuration.invalid_override);
}

/// Verifies the documented `None` environment value means no automatic function-count cap.
TEST(SourceTreeGenerationPolicy, NoneMeansUnlimitedAutomaticGeneration) {
    const auto configuration = source::resolve_function_generation_configuration(
        "None", "RECODE_AUTO_FUNCTION_GENERATION_LIMIT=1\n", std::nullopt);

    EXPECT_EQ(configuration.automatic_full_generation_limit, (std::numeric_limits<std::size_t>::max)());
    EXPECT_EQ(configuration.source, source::FunctionGenerationLimitSource::process_environment);
    EXPECT_FALSE(configuration.invalid_override);
    EXPECT_TRUE(source::should_generate_all_functions(100'000U, false,
                                                      configuration.automatic_full_generation_limit));
}

/// Verifies the working-directory dotenv is used when the executable-adjacent file has no setting.
TEST(SourceTreeGenerationPolicy, UsesWorkingDirectoryDotenvWhenExecutableDotenvOmitsTheSetting) {
    const auto configuration = source::resolve_function_generation_configuration(
        std::nullopt, "RECODE_LOG_LEVEL=DEBUG\n", "RECODE_AUTO_FUNCTION_GENERATION_LIMIT=0\n");

    EXPECT_EQ(configuration.automatic_full_generation_limit, 0U);
    EXPECT_EQ(configuration.source, source::FunctionGenerationLimitSource::working_directory_dotenv);
    EXPECT_FALSE(configuration.invalid_override);
    EXPECT_FALSE(source::should_generate_all_functions(1U, false, configuration.automatic_full_generation_limit));
    EXPECT_TRUE(source::should_generate_all_functions(1U, true, configuration.automatic_full_generation_limit));
}

/// Verifies malformed overrides fall back safely instead of accidentally enabling full generation.
TEST(SourceTreeGenerationPolicy, InvalidOverrideUsesDefaultAndRetainsItsSource) {
    const auto configuration = source::resolve_function_generation_configuration(
        std::nullopt, "RECODE_AUTO_FUNCTION_GENERATION_LIMIT=-1\n", std::nullopt);

    EXPECT_EQ(configuration.automatic_full_generation_limit, 0U);
    EXPECT_EQ(configuration.source, source::FunctionGenerationLimitSource::executable_dotenv);
    EXPECT_TRUE(configuration.invalid_override);
}

} // namespace
} // namespace recode::runtime::rpc::tests
