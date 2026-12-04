// Module purpose: Verifies non-executable data references create idempotent undefined functions through the shared
// function-creation path, while executable-code references and already-owned destinations are ignored.
module;

#include <gtest/gtest.h>

export module analyzer_data_referenced_function_discovery_tests;

import analyzer_data_referenced_function_discovery;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

struct DataReferenceFixture final {
    AnalysisContext context{load_fixture("external_entry_references")};
    Address entry{};
    Address data_source{};

    DataReferenceFixture() {
        context.options().seed_provider_functions = false;
        const auto code = std::find_if(context.image().exported_symbols().begin(),
                                       context.image().exported_symbols().end(), [&](const auto& symbol) {
                                           return !symbol.forwarded && context.image().is_executable(symbol.address_va);
                                       });
        if (code != context.image().exported_symbols().end())
            entry = code->address_va;
        const auto data = std::find_if(context.image().memory_regions().begin(),
                                       context.image().memory_regions().end(), [](const auto& region) {
                                           return !region.executable && region.size != 0U;
                                       });
        if (data != context.image().memory_regions().end())
            data_source = data->start;
    }

    [[nodiscard]] bool ready() const {
        return entry != 0U && data_source != 0U && context.image().is_mapped(data_source) &&
               !context.image().is_executable(data_source) && context.image().is_executable(entry);
    }
};

TEST(DataReferencedFunctionDiscoveryAnalyzerTest, CreatesUndefinedFunctionAndIsIdempotent) {
    DataReferenceFixture fixture;
    ASSERT_TRUE(fixture.ready());
    ASSERT_TRUE(fixture.context.disassemble_flow(fixture.entry));
    ASSERT_TRUE(fixture.context.add_reference(Reference{fixture.data_source, fixture.entry, ReferenceKind::data,
                                                        std::nullopt, std::nullopt, FlowOverride::none, true}));

    DataReferencedFunctionDiscoveryAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(fixture.context, {}, cancellation);

    const Function* created = fixture.context.function_at(fixture.entry);
    ASSERT_NE(created, nullptr);
    EXPECT_TRUE(created->undefined);
    EXPECT_EQ(created->analysis_provenance, "undefined_function_data_referenced");
    EXPECT_FALSE(created->body_ranges.empty());
    const std::size_t function_count = fixture.context.functions().size();

    analyzer.analyze(fixture.context, {}, cancellation);

    EXPECT_EQ(fixture.context.functions().size(), function_count);
    EXPECT_EQ(fixture.context.function_at(fixture.entry), created);
    EXPECT_TRUE(fixture.context.function_at(fixture.entry)->undefined);
}

TEST(DataReferencedFunctionDiscoveryAnalyzerTest, UndefinedPlaceholderRetainsItsClassification) {
    DataReferenceFixture fixture;
    ASSERT_TRUE(fixture.ready());

    ASSERT_TRUE(fixture.context.create_function_placeholder(
        fixture.entry, {}, "undefined_function_data_referenced", true));

    const Function* created = fixture.context.function_at(fixture.entry);
    ASSERT_NE(created, nullptr);
    EXPECT_TRUE(created->undefined);
    EXPECT_EQ(created->analysis_provenance, "undefined_function_data_referenced");
}

TEST(DataReferencedFunctionDiscoveryAnalyzerTest, IgnoresReferencesFromExecutableCode) {
    DataReferenceFixture fixture;
    ASSERT_TRUE(fixture.ready());
    ASSERT_TRUE(fixture.context.disassemble_flow(fixture.entry));
    const Address executable_source = fixture.entry;
    const Address target = fixture.entry + 0x14U;
    ASSERT_TRUE(fixture.context.image().is_executable(target));
    ASSERT_TRUE(fixture.context.add_reference(Reference{executable_source, target, ReferenceKind::data,
                                                        std::nullopt, std::nullopt, FlowOverride::none, true}));
    DataReferencedFunctionDiscoveryAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(fixture.context, {}, cancellation);

    EXPECT_EQ(fixture.context.function_at(target), nullptr);
}

TEST(DataReferencedFunctionDiscoveryAnalyzerTest, PreservesAnExistingOrdinaryFunction) {
    DataReferenceFixture fixture;
    ASSERT_TRUE(fixture.ready());
    ASSERT_TRUE(fixture.context.disassemble_flow(fixture.entry));
    ASSERT_TRUE(fixture.context.create_function(fixture.entry, "existing_function"));
    ASSERT_TRUE(fixture.context.add_reference(Reference{fixture.data_source, fixture.entry, ReferenceKind::data,
                                                        std::nullopt, std::nullopt, FlowOverride::none, true}));
    const Function* existing = fixture.context.function_at(fixture.entry);

    DataReferencedFunctionDiscoveryAnalyzer analyzer;
    CancellationToken cancellation;
    analyzer.analyze(fixture.context, {}, cancellation);

    ASSERT_NE(fixture.context.function_at(fixture.entry), nullptr);
    EXPECT_EQ(fixture.context.function_at(fixture.entry), existing);
    EXPECT_FALSE(fixture.context.function_at(fixture.entry)->undefined);
}

TEST(DataReferencedFunctionDiscoveryAnalyzerTest, RunsAfterReferenceAndFunctionStartPasses) {
    const auto descriptor = DataReferencedFunctionDiscoveryAnalyzer{}.descriptor();
    EXPECT_EQ(descriptor.name, "Data Referenced Function Discovery");
    EXPECT_EQ(descriptor.priority, 899);
    EXPECT_EQ(descriptor.initial_reanalysis_event, EventKind::reference_added);
}

} // namespace
} // namespace recode::analyzer::tests
