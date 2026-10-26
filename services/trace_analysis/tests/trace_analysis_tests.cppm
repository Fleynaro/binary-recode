// Module purpose: Verifies provider-neutral trace statistics, cross-origin address-set algebra, compact streaming JSON,
// and bounded concurrent instruction-batch aggregation using synthetic providers.
module;

#include <gtest/gtest.h>

export module recode.service.trace_analysis.tests;

import std;
import recode.core.trace_analysis;
import recode.core.contracts.operation;
import recode.core.contracts.trace_analysis;
import recode.service.trace_analysis;
import recode.service.trace_analysis_json;
import recode.service.trace_analysis_operations;

namespace recode::services::trace_analysis::tests {

namespace core = recode::core;
namespace contracts = recode::core::contracts;

inline constexpr std::string_view image_digest = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";

/// Owns a deterministic temporary directory for AST deserialization, glob, set-algebra, and output-file tests.
class TraceStatisticsOperationTest : public testing::Test {
protected:
    /// Removes output from a prior invocation and creates the test's isolated filesystem fixture.
    void SetUp() override {
        std::error_code error;
        std::filesystem::remove_all(root_, error);
        std::filesystem::create_directories(root_);
    }

    /// Removes temporary plan and statistics artifacts after each test case.
    void TearDown() override {
        std::error_code error;
        std::filesystem::remove_all(root_, error);
    }

    /// Returns the stable isolated test root.
    [[nodiscard]] const std::filesystem::path& root() const noexcept {
        return root_;
    }

    /// Writes one canonical compact set used by a plan test.
    /// @param path Destination statistics file.
    /// @param rows Sorted nonzero address/count entries.
    void write_set(const std::filesystem::path& path,
                   std::initializer_list<core::TraceInvocationCount> rows) const {
        std::filesystem::create_directories(path.parent_path());
        std::ofstream output{path, std::ios::binary | std::ios::trunc};
        const core::TraceInvocationStatistics statistics{
            std::string{image_digest}, std::vector<core::TraceInvocationCount>{rows}};
        const auto written = write_invocation_statistics(output, statistics);
        ASSERT_TRUE(written) << written.error().message;
    }

    /// Writes a UTF-8 plan document under the test root.
    /// @param path Plan destination path.
    /// @param json Complete plan source.
    /// @return Plan path passed to the operation service.
    [[nodiscard]] std::filesystem::path write_plan(const std::filesystem::path& path, std::string_view json) const {
        std::filesystem::create_directories(path.parent_path());
        std::ofstream output{path, std::ios::binary | std::ios::trunc};
        output.write(json.data(), static_cast<std::streamsize>(json.size()));
        output.flush();
        EXPECT_TRUE(output.good());
        return path;
    }

private:
    /// Stable temporary root; the test fixture removes any prior contents before creating it.
    std::filesystem::path root_{std::filesystem::temp_directory_path() / "recode-trace-statistics-operation-tests"};
};

/// Supplies deterministic raw instruction batches without importing any trace-format code.
class FakeInstructionProvider final : public contracts::ITraceInstructionProvider {
public:
    /// Executed absolute instruction addresses emitted by this source.
    std::vector<std::uint64_t> events;
    /// When enabled, divides event delivery over multiple simultaneous workers.
    bool parallel{};
    /// Error returned by the provider after an otherwise successful scan.
    std::optional<core::Error> scan_error;
    /// Count and ranges observed from the analyzer's provider request.
    std::optional<contracts::TraceInstructionScanRequest> last_request;
    /// Tracks whether the analyzer invoked this source.
    bool called{};

    /// Resolves synthetic traces at their declared preferred base.
    /// @param request Synthetic image identity and preferred load address.
    /// @param context Cancellation observation for this test analysis.
    /// @return The preferred image base used by the fake trace.
    [[nodiscard]] core::Result<std::uint64_t>
    resolve_image_base(const contracts::TraceImageResolutionRequest& request,
                       contracts::OperationContext context) override {
        static_cast<void>(request);
        if (context.cancellation.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Synthetic trace analysis was cancelled before replay"));
        return 0x140000000ULL;
    }

    [[nodiscard]] core::Result<contracts::TraceInstructionScanSummary>
    enumerate(contracts::TraceInstructionScanRequest request, contracts::OperationContext,
              contracts::ITraceInstructionBatchSink& sink) override {
        called = true;
        last_request = request;
        if (scan_error)
            return std::unexpected(*scan_error);

        std::optional<core::Error> sink_error;
        if (parallel && events.size() > 1U) {
            constexpr std::size_t worker_count = 4U;
            std::array<std::jthread, worker_count> workers;
            std::mutex error_mutex;
            for (std::size_t worker = 0U; worker < worker_count; ++worker) {
                workers[worker] = std::jthread([&, worker] {
                    const auto begin = events.size() * worker / worker_count;
                    const auto end = events.size() * (worker + 1U) / worker_count;
                    if (begin == end)
                        return;
                    const auto result = sink.on_batch(std::span<const std::uint64_t>{events}.subspan(begin, end - begin));
                    if (!result) {
                        std::scoped_lock lock{error_mutex};
                        if (!sink_error)
                            sink_error = result.error();
                    }
                });
            }
            for (auto& worker : workers)
                if (worker.joinable())
                    worker.join();
        } else if (!events.empty()) {
            const auto result = sink.on_batch(events);
            if (!result)
                sink_error = result.error();
        }
        if (sink_error)
            return std::unexpected(*sink_error);
        return contracts::TraceInstructionScanSummary{static_cast<std::uint64_t>(events.size()), 1U,
                                                       std::chrono::nanoseconds{5}, std::chrono::nanoseconds{11}};
    }
};

/// Builds one request for an image with a trace-specific load base and two executable ranges.
[[nodiscard]] core::TraceAnalysisRequest basic_request() {
    core::TraceAnalysisRequest request;
    request.trace = "synthetic.run";
    request.image_path = "synthetic.exe";
    request.image_sha256 = image_digest;
    request.preferred_image_base = 0x140000000ULL;
    request.executable_ranges = {{0x1000U, 0x2000U}, {0x3000U, 0x4000U}};
    request.function_entry_rvas = {0x1000U, 0x1100U, 0x1000U};
    request.basic_block_entry_rvas = {0x1000U, 0x1008U, 0x1010U, 0x1100U};
    return request;
}

/// Creates a generic address set with the given rows for serialization and algebra tests.
[[nodiscard]] core::TraceInvocationStatistics make_set(std::initializer_list<core::TraceInvocationCount> rows,
                                                       std::string image = std::string(image_digest)) {
    return core::TraceInvocationStatistics{std::move(image), std::vector<core::TraceInvocationCount>{rows}};
}

TEST(TraceAnalysisService, CountsFunctionAndBasicBlockEntryHitsFromProviderBatches) {
    FakeInstructionProvider provider;
    const auto request = basic_request();
    const auto base = request.preferred_image_base;
    provider.events = {base + 0x1000U, base + 0x1000U, base + 0x1008U, base + 0x1010U,
                       base + 0x1100U, base + 0x1100U, base + 0x1000U, base + 0x2000U};
    TraceAnalysisService service{provider};

    const auto result = service.analyze(request, {});

    ASSERT_TRUE(result) << result.error().message;
    EXPECT_TRUE(provider.called);
    ASSERT_TRUE(provider.last_request.has_value());
    EXPECT_EQ(provider.last_request->ranges.size(), 2U);
    EXPECT_EQ(provider.last_request->ranges[0], (contracts::TraceInstructionRange{base + 0x1000U, base + 0x2000U}));
    EXPECT_EQ(provider.last_request->maximum_batch_instructions, 16'384U);
    EXPECT_EQ(result->summary.executed_instructions, 8U);
    EXPECT_EQ(result->summary.analyzed_segments, 1U);
    EXPECT_EQ(result->summary.timings.trace_open, std::chrono::nanoseconds{5});
    ASSERT_EQ(result->statistics.functions.entries.size(), 2U);
    EXPECT_EQ(result->statistics.functions.entries[0], (core::TraceInvocationCount{0x1000U, 3U}));
    EXPECT_EQ(result->statistics.functions.entries[1], (core::TraceInvocationCount{0x1100U, 2U}));
    ASSERT_EQ(result->statistics.basic_blocks.entries.size(), 4U);
    EXPECT_EQ(result->statistics.basic_blocks.entries[0], (core::TraceInvocationCount{0x1000U, 3U}));
    EXPECT_EQ(result->statistics.basic_blocks.entries[1], (core::TraceInvocationCount{0x1008U, 1U}));
    EXPECT_EQ(result->statistics.basic_blocks.entries[2], (core::TraceInvocationCount{0x1010U, 1U}));
    EXPECT_EQ(result->statistics.basic_blocks.entries[3], (core::TraceInvocationCount{0x1100U, 2U}));
}

TEST(TraceAnalysisService, CountsConcurrentBatchesWithoutChangingCanonicalAddressOrder) {
    FakeInstructionProvider provider;
    provider.parallel = true;
    const auto request = basic_request();
    const auto base = request.preferred_image_base;
    provider.events.reserve(40'000U);
    for (std::size_t index = 0U; index < 40'000U; ++index)
        provider.events.push_back(base + (index % 2U == 0U ? 0x1000U : 0x1008U));
    TraceAnalysisService service{provider};

    const auto result = service.analyze(request, {});

    ASSERT_TRUE(result) << result.error().message;
    ASSERT_EQ(result->statistics.functions.entries.size(), 1U);
    EXPECT_EQ(result->statistics.functions.entries[0], (core::TraceInvocationCount{0x1000U, 20'000U}));
    ASSERT_EQ(result->statistics.basic_blocks.entries.size(), 2U);
    EXPECT_EQ(result->statistics.basic_blocks.entries[0], (core::TraceInvocationCount{0x1000U, 20'000U}));
    EXPECT_EQ(result->statistics.basic_blocks.entries[1], (core::TraceInvocationCount{0x1008U, 20'000U}));
}

TEST(TraceAnalysisService, SkipsProviderWhenNoFunctionOrBlockTargetsAreRequested) {
    FakeInstructionProvider provider;
    auto request = basic_request();
    request.executable_ranges.clear();
    request.function_entry_rvas.clear();
    request.basic_block_entry_rvas.clear();
    TraceAnalysisService service{provider};

    const auto result = service.analyze(std::move(request), {});

    ASSERT_TRUE(result) << result.error().message;
    EXPECT_FALSE(provider.called);
    EXPECT_TRUE(result->statistics.functions.entries.empty());
    EXPECT_TRUE(result->statistics.basic_blocks.entries.empty());
}

TEST(TraceAnalysisService, RejectsTargetsOutsideTheExecutableCatalogBeforeOpeningTheTrace) {
    FakeInstructionProvider provider;
    auto request = basic_request();
    request.function_entry_rvas.push_back(0x2500U);
    TraceAnalysisService service{provider};

    const auto result = service.analyze(std::move(request), {});

    ASSERT_FALSE(result);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_FALSE(provider.called);
}

TEST(TraceAnalysisService, PropagatesCancellationAndProviderErrors) {
    FakeInstructionProvider provider;
    const auto request = basic_request();
    provider.events = {request.preferred_image_base + 0x1000U};
    TraceAnalysisService service{provider};
    contracts::OperationContext context;
    context.cancellation = contracts::CancellationQuery([] { return true; });

    const auto cancelled = service.analyze(request, context);
    ASSERT_FALSE(cancelled);
    EXPECT_EQ(cancelled.error().code, core::DiagnosticCode::cancelled);

    FakeInstructionProvider failing_provider;
    failing_provider.scan_error = core::Error::make(core::DiagnosticCode::resource_unavailable, "fixture source error");
    TraceAnalysisService failing_service{failing_provider};
    const auto failed = failing_service.analyze(request, {});
    ASSERT_FALSE(failed);
    EXPECT_EQ(failed.error().message, "fixture source error");
}

TEST(TraceInvocationSets, BooleanOperationsWorkAcrossFunctionAndBasicBlockOrigins) {
    const auto functions = make_set({{0U, 3U}, {16U, 5U}, {32U, 2U}});
    const auto blocks = make_set({{16U, 9U}, {48U, 7U}});

    const auto removed = difference(functions, blocks);
    const auto shared = intersection(functions, blocks);
    const auto either = set_union(functions, blocks);

    ASSERT_TRUE(removed);
    ASSERT_TRUE(shared);
    ASSERT_TRUE(either);
    EXPECT_EQ(removed->entries, (std::vector<core::TraceInvocationCount>{{0U, 3U}, {32U, 2U}}));
    EXPECT_EQ(shared->entries, (std::vector<core::TraceInvocationCount>{{16U, 5U}}));
    EXPECT_EQ(either->entries,
              (std::vector<core::TraceInvocationCount>{{0U, 3U}, {16U, 9U}, {32U, 2U}, {48U, 7U}}));
}

TEST(TraceInvocationSets, RejectsDifferentImagesAndNonCanonicalRows) {
    const auto left = make_set({{1U, 2U}});
    const auto other_image = make_set({{1U, 2U}}, std::string(64U, 'b'));
    const auto mismatch = intersection(left, other_image);
    ASSERT_FALSE(mismatch);
    EXPECT_EQ(mismatch.error().code, core::DiagnosticCode::resource_mismatch);

    const core::TraceInvocationStatistics unsorted{std::string(image_digest), {{4U, 1U}, {2U, 1U}}};
    const auto rejected = difference(unsorted, left);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, core::DiagnosticCode::invalid_argument);
}

TEST(TraceInvocationSets, HandlesOneMillionRowsWithLinearMergeOperations) {
    constexpr std::uint64_t row_count = 1'000'000U;
    core::TraceInvocationStatistics left;
    core::TraceInvocationStatistics right;
    left.image_sha256 = std::string(image_digest);
    right.image_sha256 = std::string(image_digest);
    left.entries.reserve(row_count);
    right.entries.reserve(row_count);
    for (std::uint64_t index = 0U; index < row_count; ++index) {
        left.entries.push_back({index * 8U, 1U});
        right.entries.push_back({(index + row_count / 2U) * 8U, 2U});
    }

    const auto shared = intersection(left, right);
    ASSERT_TRUE(shared);
    EXPECT_EQ(shared->entries.size(), row_count / 2U);
    EXPECT_EQ(shared->entries.front().address, (row_count / 2U) * 8U);
    EXPECT_EQ(shared->entries.back().address, (row_count - 1U) * 8U);
}

TEST(TraceStatisticsJson, WritesCompactAnalysisAndGenericSetDocuments) {
    core::TraceAnalysisStatistics analysis{
        make_set({{0x1000U, 3U}, {0x2000U, 17U}}),
        make_set({{0x1000U, 3U}, {0x1008U, 3U}})};
    const auto encoded = serialize_statistics(analysis);
    ASSERT_TRUE(encoded) << encoded.error().message;
    EXPECT_EQ(*encoded,
              "{\"v\":1,\"i\":\"" + std::string(image_digest) +
                  "\",\"f\":[[4096,3],[8192,17]],\"b\":[[4096,3],[4104,3]]}");

    const auto decoded = deserialize_statistics(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_EQ(*decoded, analysis);

    const auto generic = serialize_invocation_statistics(analysis.basic_blocks);
    ASSERT_TRUE(generic);
    EXPECT_EQ(*generic,
              "{\"v\":1,\"i\":\"" + std::string(image_digest) + "\",\"r\":[[4096,3],[4104,3]]}");
    const auto generic_decoded = deserialize_invocation_statistics(*generic);
    ASSERT_TRUE(generic_decoded) << generic_decoded.error().message;
    EXPECT_EQ(*generic_decoded, analysis.basic_blocks);
}

TEST(TraceStatisticsJson, StreamsRowsAndRejectsMalformedDocuments) {
    const auto stats = make_set({{0U, 1U}, {std::numeric_limits<std::uint64_t>::max(),
                                           std::numeric_limits<std::uint64_t>::max()}});
    std::ostringstream output;
    ASSERT_TRUE(write_invocation_statistics(output, stats));
    std::istringstream input{output.str()};
    const auto decoded = read_invocation_statistics(input);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_EQ(*decoded, stats);

    const std::array<std::string, 17> invalid_documents{
        "{}",
        "{\"v\":2,\"i\":\"" + std::string(image_digest) + "\",\"r\":[]}",
        "{\"v\":1,\"i\":\"bad\",\"r\":[]}",
        "{\"v\":1,\"i\":\"" + std::string(image_digest) + "\",\"r\":[[1,0]]}",
        "{\"v\":1,\"i\":\"" + std::string(image_digest) + "\",\"r\":[[2,1],[1,1]]}",
        "{\"v\":1,\"i\":\"" + std::string(image_digest) + "\",\"r\":[[1,1.5]]}",
        "{\"v\":1,\"i\":\"" + std::string(image_digest) + "\",\"r\":[[-1,1]]}",
        "{\"v\":1,\"i\":\"" + std::string(image_digest) + "\",\"x\":[]}",
        "{\"v\":1,\"i\":\"" + std::string(image_digest) + "\",\"r\":[]} {}",
        "{\"v\":1,\"i\":\"" + std::string(image_digest) + "\",\"r\":[[18446744073709551616,1]]}",
        "{\"v\":1,\"i\":\"" + std::string(image_digest) + "\",\"r\":[[1,18446744073709551616]]}",
        "{\"v\":1,\"i\":\"" + std::string(image_digest) + "\",\"r\":[[01,1]]}",
        "{\"v\":1,\"i\":\"" + std::string(image_digest) + "\",\"r\":[[1,1e0]]}",
        "{\"v\":1,\"v\":1,\"i\":\"" + std::string(image_digest) + "\",\"r\":[]}",
        "{\"v\":1,\"i\":\"" + std::string(image_digest) + "\",\"r\":[],}",
        "{\"v\":1,\"i\":\"" + std::string(image_digest) + "\",\"r\":[[1,1]]",
        "{\"v\":1,\"i\":\"" + std::string(63U, 'a') + "\\q\",\"r\":[]}"};
    for (const auto& document : invalid_documents) {
        const auto result = deserialize_invocation_statistics(document);
        EXPECT_FALSE(result) << document;
        if (!result)
            EXPECT_EQ(result.error().code, core::DiagnosticCode::parse_failure);
    }
}

TEST(TraceStatisticsJson, AcceptsFieldReorderingWhitespaceAndEscapedAsciiDigest) {
    const auto document = "{ \"r\" : [ [ 0 , 2 ] ] , \"i\" : \"\\u0061" + std::string(image_digest.substr(1U)) +
                          "\" , \"v\" : 1 }  \n";
    const auto decoded = deserialize_invocation_statistics(document);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_EQ(decoded->image_sha256, image_digest);
    EXPECT_EQ(decoded->entries, (std::vector<core::TraceInvocationCount>{{0U, 2U}}));
}

TEST(TraceStatisticsJson, ReadsLargeRowArraysIncrementally) {
    constexpr std::uint64_t row_count = 100'000U;
    core::TraceInvocationStatistics input;
    input.image_sha256 = std::string(image_digest);
    input.entries.reserve(row_count);
    for (std::uint64_t index = 0U; index < row_count; ++index)
        input.entries.push_back({index * 4U, index + 1U});
    const auto encoded = serialize_invocation_statistics(input);
    ASSERT_TRUE(encoded);
    const auto decoded = deserialize_invocation_statistics(*encoded);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_EQ(decoded->entries.size(), row_count);
    EXPECT_EQ(decoded->entries.back(), input.entries.back());
}

TEST_F(TraceStatisticsOperationTest, DeserializesNestedDifferenceAndDirectoryIntersection) {
    write_set(root() / "stats-function-jump.json", {{1U, 4U}, {2U, 3U}, {5U, 1U}});
    write_set(root() / "earlier" / "stats-function-walk.json", {{2U, 8U}, {3U, 1U}});
    write_set(root() / "earlier" / "stats-bb-idle.json", {{2U, 2U}, {4U, 1U}});
    const auto plan_path = write_plan(
        root() / "plans" / "jump-only.trace-ast.json",
        R"({"v":1,"out":"result.json","expr":{"op":"diff","args":[{"file":"../stats-function-jump.json"},{"op":"intersect","files":{"dir":"../earlier","pattern":"stats-*.json"}}]}})");

    const auto result = TraceStatisticsOperationService::execute(plan_path);

    ASSERT_TRUE(result) << result.error().message;
    EXPECT_EQ(result->first, root() / "plans" / "result.json");
    EXPECT_EQ(result->second.entries, (std::vector<core::TraceInvocationCount>{{1U, 4U}, {5U, 1U}}));
    std::ifstream output{result->first, std::ios::binary};
    const auto decoded = read_invocation_statistics(output);
    ASSERT_TRUE(decoded) << decoded.error().message;
    EXPECT_EQ(*decoded, result->second);
}

TEST_F(TraceStatisticsOperationTest, ExpandsRecursiveGlobAndDefaultsOutputBesidePlan) {
    write_set(root() / "inputs" / "first.json", {{4U, 2U}, {8U, 1U}});
    write_set(root() / "inputs" / "nested" / "second.json", {{8U, 9U}, {12U, 1U}});
    const auto plan_path = write_plan(
        root() / "plans" / "union.trace-ast.json",
        R"({"v":1,"expr":{"op":"union","files":{"glob":"../inputs/**/*.json"}}})");

    const auto result = TraceStatisticsOperationService::execute(plan_path);

    ASSERT_TRUE(result) << result.error().message;
    EXPECT_EQ(result->first, root() / "plans" / "stats-result-union.trace-ast.json");
    EXPECT_EQ(result->second.entries,
              (std::vector<core::TraceInvocationCount>{{4U, 2U}, {8U, 9U}, {12U, 1U}}));
}

TEST_F(TraceStatisticsOperationTest, ResolvesAbsoluteStatisticsPathsAndRejectsMismatchedImages) {
    write_set(root() / "first.json", {{1U, 2U}});
    const auto absolute_path = root() / "first.json";
    const auto plan_path = write_plan(
        root() / "absolute.trace-ast.json",
        "{\"v\":1,\"expr\":{\"file\":\"" + absolute_path.generic_string() + "\"}}");
    const auto absolute_result = TraceStatisticsOperationService::execute(plan_path);
    ASSERT_TRUE(absolute_result) << absolute_result.error().message;

    write_set(root() / "other-image.json", {{1U, 2U}});
    std::ofstream different_image{root() / "other-image.json", std::ios::binary | std::ios::trunc};
    ASSERT_TRUE(write_invocation_statistics(different_image,
                                            core::TraceInvocationStatistics{
                                                std::string(64U, 'b'), {{1U, 2U}}}));
    different_image.flush();
    different_image.close();
    const auto mismatch_plan = write_plan(
        root() / "mismatch.trace-ast.json",
        R"({"v":1,"expr":{"op":"intersect","args":[{"file":"first.json"},{"file":"other-image.json"}]}})");
    const auto mismatch = TraceStatisticsOperationService::execute(mismatch_plan);
    ASSERT_FALSE(mismatch);
    EXPECT_EQ(mismatch.error().code, core::DiagnosticCode::resource_mismatch);
}

TEST_F(TraceStatisticsOperationTest, RejectsMalformedAndOverdeepPlansBeforeEvaluation) {
    const auto bad_operation = write_plan(root() / "bad.trace-ast.json",
                                          R"({"v":1,"expr":{"op":"difference","args":[]}})");
    const auto malformed = TraceStatisticsOperationService::deserialize_plan(bad_operation);
    ASSERT_FALSE(malformed);
    EXPECT_EQ(malformed.error().code, core::DiagnosticCode::parse_failure);

    std::string deep_document = R"({"v":1,"expr":)";
    for (std::size_t index{}; index < 160U; ++index)
        deep_document += R"({"op":"union","args":[)";
    deep_document += R"({"file":"missing.json"})";
    for (std::size_t index{}; index < 160U; ++index)
        deep_document += "]}}";
    deep_document += "}";
    const auto deep_plan = write_plan(root() / "deep.trace-ast.json", deep_document);
    const auto too_deep = TraceStatisticsOperationService::deserialize_plan(deep_plan);
    ASSERT_FALSE(too_deep);
    EXPECT_EQ(too_deep.error().code, core::DiagnosticCode::parse_failure);
}

} // namespace recode::services::trace_analysis::tests
