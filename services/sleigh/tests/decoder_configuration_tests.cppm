// Module purpose: This module verifies that the production Sleigh service reports stable identities for the exact
// compiled specification bytes it loaded. It keeps machine-local paths out of those identities so analyzer read sets
// remain portable while distinguishing language configurations that decode differently.
module;

#include <gtest/gtest.h>

export module recode.service.sleigh.tests.configuration;

import recode.runtime.workers.pool;
import recode.service.sleigh;
import std;

namespace recode::services::sleigh::tests {
namespace {

/// Verifies equivalent reopenings share a fingerprint and a different compiled language gets a distinct token.
TEST(SleighServiceConfiguration, FingerprintTracksCompiledLanguageBytesWithoutUsingPath) {
    const auto specification_directory = std::filesystem::path{SLEIGH_RUNTIME_SPECIFICATION_DIR};
    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{1U, 1U});
    const auto x64_path = specification_directory / "x86-64.sla";
    const auto arm_path = specification_directory / "ARM8_le.sla";

    const auto first_x64 = SleighService::open(x64_path, workers);
    ASSERT_TRUE(first_x64) << (first_x64 ? "" : first_x64.error().message);
    const auto first_identity = (*first_x64)->configuration_fingerprint();
    ASSERT_TRUE(first_identity) << (first_identity ? "" : first_identity.error().message);
    EXPECT_TRUE(first_identity->starts_with("sleigh-decoder-config-sha256-v1-"));

    // The path is a loading detail; exact bytes plus adapter semantics determine the reusable input identity.
    const auto repeated_x64 = SleighService::open(x64_path, workers);
    ASSERT_TRUE(repeated_x64) << (repeated_x64 ? "" : repeated_x64.error().message);
    const auto repeated_identity = (*repeated_x64)->configuration_fingerprint();
    ASSERT_TRUE(repeated_identity) << (repeated_identity ? "" : repeated_identity.error().message);
    EXPECT_EQ(*repeated_identity, *first_identity);

    // A different compiled processor language must not retain the x64 decoder's read-set token.
    const auto arm = SleighService::open(arm_path, workers);
    ASSERT_TRUE(arm) << (arm ? "" : arm.error().message);
    const auto arm_identity = (*arm)->configuration_fingerprint();
    ASSERT_TRUE(arm_identity) << (arm_identity ? "" : arm_identity.error().message);
    EXPECT_NE(*arm_identity, *first_identity);
}

/// Verifies a same-size SLA rewrite cannot reuse a native runtime solely because its filesystem timestamp was restored.
TEST(SleighServiceConfiguration, RuntimeCacheRejectsChangedBytesWithRestoredTimestamp) {
    const auto source_path = std::filesystem::path{SLEIGH_RUNTIME_SPECIFICATION_DIR} / "x86-64.sla";
    const auto unique_suffix = std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto directory = std::filesystem::temp_directory_path() / ("recode-sleigh-cache-" + unique_suffix);
    std::error_code filesystem_error;
    std::filesystem::create_directories(directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    const auto copied_path = directory / "same-path.sla";
    std::filesystem::copy_file(source_path, copied_path, std::filesystem::copy_options::overwrite_existing,
                               filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    const auto original_timestamp = std::filesystem::last_write_time(copied_path, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    auto workers = std::make_shared<recode::runtime::workers::WorkerPool>(
        recode::runtime::workers::WorkerPoolConfig{1U, 1U});
    const auto original = SleighService::open(copied_path, workers);
    ASSERT_TRUE(original) << (original ? "" : original.error().message);

    char first_byte{};
    {
        std::ifstream input(copied_path, std::ios::binary);
        ASSERT_TRUE(input);
        input.get(first_byte);
        ASSERT_TRUE(input);
    }
    const auto changed_first_byte = static_cast<char>(static_cast<unsigned char>(first_byte) ^ 0xFFU);
    {
        std::fstream output(copied_path, std::ios::binary | std::ios::in | std::ios::out);
        ASSERT_TRUE(output);
        output.put(changed_first_byte);
        output.flush();
        ASSERT_TRUE(output);
    }
    std::filesystem::last_write_time(copied_path, original_timestamp, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    // The rewritten bytes are deliberately malformed; a content-keyed cache attempts to load them and fails instead
    // of returning the valid runtime that was previously associated with this path and its restored metadata.
    const auto changed = SleighService::open(copied_path, workers);
    EXPECT_FALSE(changed);
    workers->shutdown();
    std::filesystem::remove_all(directory, filesystem_error);
    EXPECT_FALSE(filesystem_error) << filesystem_error.message();
}

} // namespace
} // namespace recode::services::sleigh::tests
