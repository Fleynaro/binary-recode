module;

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

export module analyzer_execution_trace_tests;

import analyzer_base;
import analyzer_execution_trace;
import analyzer_manager;
import analyzer_test_support;
import std;

namespace recode::analyzer::tests {
namespace {

class ScopedEnvironmentValue final {
public:
    explicit ScopedEnvironmentValue(std::string name, std::optional<std::string> value)
        : name_(std::move(name)) {
        if (const char* previous = std::getenv(name_.c_str()); previous != nullptr) {
            previous_value_ = previous;
        }
        static_cast<void>(_putenv_s(name_.c_str(), value ? value->c_str() : ""));
    }

    ~ScopedEnvironmentValue() {
        static_cast<void>(_putenv_s(name_.c_str(), previous_value_ ? previous_value_->c_str() : ""));
    }

private:
    std::string name_;
    std::optional<std::string> previous_value_;
};

class ScopedDirectoryCleanup final {
public:
    explicit ScopedDirectoryCleanup(std::filesystem::path path) : path_(std::move(path)) {}

    ~ScopedDirectoryCleanup() {
        std::error_code ignored;
        std::filesystem::remove_all(path_, ignored);
    }

private:
    std::filesystem::path path_;
};

class JsonlTraceProbeAnalyzer final : public Analyzer {
public:
    explicit JsonlTraceProbeAnalyzer(Address entry) : entry_(entry) {}

    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return AnalyzerDescriptor{"Disassemble Entry Points", 101, {EventKind::memory_added}, {}};
    }

    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken&) override {
        ASSERT_FALSE(events.empty());
        EXPECT_EQ(events.front().kind, EventKind::memory_added);
        EXPECT_EQ(events.front().minimum_analyzer_priority, 101);
        const FunctionCandidateDecisionFacts candidate_facts{
            {"source_address", "140000010"},
            {"reference_type", "UNCONDITIONAL_CALL"},
        };
        context.report_entry_point_seed_decision(entry_, "validation", "accepted", "fixture_seed_valid",
                                                 candidate_facts);
        context.report_function_candidate_decision_with_facts(entry_, "JSONL Trace Probe", "accepted",
                                                               "fixture_probe", candidate_facts);
        context.report_analyzer_work_progress(AnalyzerWorkProgressSnapshot{
            .analyzer = "JSONL Trace Probe",
            .phase = "probe traversal",
            .completed = 1U,
            .total = 1U,
            .instructions_examined = 2U,
            .references_examined = 3U,
            .functions_examined = 4U,
            .is_final = true,
        });
        EXPECT_TRUE(context.create_function_placeholder(entry_, "jsonl_trace_probe"));
        EXPECT_GT(context.disassemble_flow(entry_), 0U);
        EXPECT_TRUE(context.rebuild_function_body(entry_));
        context.notify_function_defined(entry_);
        Reference traced_reference;
        traced_reference.source = entry_;
        traced_reference.target = entry_ + 0x10U;
        traced_reference.kind = ReferenceKind::conditional_call;
        traced_reference.operand_index = 1U;
        traced_reference.access = ReferenceAccess::read;
        EXPECT_TRUE(context.add_reference(std::move(traced_reference)));
    }

private:
    Address entry_{};
};

class JsonlTraceExternalProbeAnalyzer final : public Analyzer {
public:
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return AnalyzerDescriptor{"JSONL Trace External Probe", 101, {EventKind::memory_added}, {}};
    }

    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken&) override {
        ASSERT_FALSE(events.empty());
        const auto imported = std::ranges::find_if(context.external_symbols(), [](const ExternalSymbol& symbol) {
            return symbol.name == "ExitProcess";
        });
        ASSERT_NE(imported, context.external_symbols().end());
        EXPECT_TRUE(context.set_external_no_return(imported->iat_address, true));
    }
};

class JsonlTraceDeferredCreationProbeAnalyzer final : public Analyzer {
public:
    explicit JsonlTraceDeferredCreationProbeAnalyzer(Address entry) : entry_(entry) {}

    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return AnalyzerDescriptor{"JSONL Trace Deferred Creation Probe", 101, {EventKind::memory_added}, {}};
    }

    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken&) override {
        ASSERT_FALSE(events.empty());
        context.schedule_function_creation(entry_);
    }

private:
    Address entry_{};
};

class YieldedSubroutineFixtureAnalyzer final : public Analyzer {
public:
    explicit YieldedSubroutineFixtureAnalyzer(std::vector<std::string>& order) : order_(order) {}

    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return AnalyzerDescriptor{"Yielded Subroutine Fixture", 202, {EventKind::function_added}, {}};
    }

    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override {
        order_.push_back("subroutine");
    }

private:
    std::vector<std::string>& order_;
};

class YieldingNoReturnFixtureAnalyzer final : public Analyzer {
public:
    YieldingNoReturnFixtureAnalyzer(std::vector<std::string>& order, Address entry)
        : order_(order), entry_(entry) {}

    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return AnalyzerDescriptor{"Yielding No-Return Fixture", 302, {EventKind::memory_added}, {}};
    }

    void analyze(AnalysisContext& context, std::span<const AnalysisEvent>, CancellationToken&) override {
        order_.push_back("nfr-before-yield");
        EXPECT_TRUE(context.create_function(entry_, "yielding_no_return_fixture"));
        context.yield_to_higher_priority_analyzers();
        order_.push_back("nfr-after-yield");
    }

private:
    std::vector<std::string>& order_;
    Address entry_{};
};

[[nodiscard]] std::vector<std::string> read_lines(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    EXPECT_TRUE(input.good()) << path.string();
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(input, line)) {
        lines.push_back(std::move(line));
        line.clear();
    }
    return lines;
}

TEST(AnalyzerExecutionTraceTest, CapturesInputsMutationsDecisionsProgressAndOutputs) {
    const auto token = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    const auto trace_root = std::filesystem::temp_directory_path() /
                            std::format("recode-analyzer-jsonl-test-{}", token);
    [[maybe_unused]] const ScopedDirectoryCleanup trace_cleanup{trace_root};
    ScopedEnvironmentValue trace_environment{"RECODE_ANALYZER_JSONL_TRACE_DIR", trace_root.string()};
    auto context = load_shared_fixture("body_ranges");
    const auto owner = std::ranges::find_if(context.image().exported_symbols(), [](const auto& symbol) {
        return symbol.name == "body_overlap_owner";
    });
    ASSERT_NE(owner, context.image().exported_symbols().end());

    std::size_t existing_mutation_callbacks{};
    std::size_t existing_candidate_callbacks{};
    std::size_t existing_progress_callbacks{};
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation&) {
        ++existing_mutation_callbacks;
    });
    context.set_function_candidate_decision_handler(
        [&](Address, std::string_view, std::string_view, std::string_view, std::optional<Address>) {
            ++existing_candidate_callbacks;
        });
    context.set_analyzer_work_progress_handler([&](const AnalyzerWorkProgressSnapshot&) {
        ++existing_progress_callbacks;
    });

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<JsonlTraceProbeAnalyzer>(owner->address_va));
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    ASSERT_FALSE(result.jsonl_trace_directory.empty());
    ASSERT_EQ(result.jsonl_trace_invocation_count, 2U)
        << "one scheduled analyzer callback and one analysis-ended lifecycle callback are traced";
    EXPECT_GT(existing_mutation_callbacks, 0U);
    EXPECT_GT(existing_candidate_callbacks, 0U);
    EXPECT_GT(existing_progress_callbacks, 0U);

    const std::filesystem::path run_directory{result.jsonl_trace_directory};
    const auto invocation_lines = read_lines(run_directory / "analyzer-invocations.jsonl");
    ASSERT_EQ(invocation_lines.size(), result.jsonl_trace_invocation_count * 2U);
    EXPECT_NE(invocation_lines.front().find("\"record_type\":\"analyzer_invocation_started\""),
              std::string::npos);
    EXPECT_NE(invocation_lines.front().find("\"kind\":\"memory_added\""), std::string::npos);
    EXPECT_NE(invocation_lines.front().find("\"addresses\":[\"0x"), std::string::npos);
    EXPECT_NE(invocation_lines.front().find("\"minimum_analyzer_priority\":101"), std::string::npos);
    EXPECT_NE(invocation_lines[1].find("\"record_type\":\"analyzer_invocation_finished\""),
              std::string::npos);
    EXPECT_NE(invocation_lines[1].find("\"output_events\":"), std::string::npos);
    EXPECT_EQ(invocation_lines[1].find("\"invocation_id\""),
              invocation_lines[1].rfind("\"invocation_id\""));

    std::vector<std::filesystem::path> detail_files;
    for (const auto& item : std::filesystem::directory_iterator(run_directory / "details")) {
        if (item.is_regular_file() && item.path().extension() == ".jsonl") {
            detail_files.push_back(item.path());
        }
    }
    ASSERT_EQ(detail_files.size(), result.jsonl_trace_invocation_count);
    std::ranges::sort(detail_files);
    const auto probe_lines = read_lines(detail_files.front());
    EXPECT_GE(probe_lines.size(), 5U);
    EXPECT_NE(probe_lines.front().find("\"record_type\":\"invocation_started\""), std::string::npos);
    EXPECT_TRUE(std::ranges::any_of(probe_lines, [](const std::string& line) {
        return line.find("\"record_type\":\"mutation\"") != std::string::npos &&
               line.find("\"event_kind\":\"function_added\"") != std::string::npos;
    }));
    EXPECT_TRUE(std::ranges::any_of(probe_lines, [](const std::string& line) {
        return line.find("\"record_type\":\"mutation\"") != std::string::npos &&
               line.find("\"event_kind\":\"function_body_changed\"") != std::string::npos &&
               line.find("\"function_name\":\"jsonl_trace_probe\"") != std::string::npos;
    }));
    const auto scheduler_notification = std::ranges::find_if(probe_lines, [](const std::string& line) {
        return line.find("\"record_type\":\"scheduler_notification\"") != std::string::npos &&
               line.find("\"notification\":\"function_defined\"") != std::string::npos &&
               line.find("\"event_kind\":\"function_added\"") != std::string::npos;
    });
    ASSERT_NE(scheduler_notification, probe_lines.end());
    EXPECT_EQ(scheduler_notification->find("\"function_name\":"), std::string::npos)
        << "Scheduler notifications do not describe Listing function mutations";
    EXPECT_TRUE(std::ranges::any_of(probe_lines, [](const std::string& line) {
        return line.find("\"record_type\":\"disassembly_instruction\"") != std::string::npos &&
               line.find("\"length\":") != std::string::npos;
    })) << "Entry-point disassembly must expose its successful instruction order in the detail trace";
    EXPECT_TRUE(std::ranges::any_of(probe_lines, [](const std::string& line) {
        return line.find("\"record_type\":\"mutation\"") != std::string::npos &&
               line.find("\"event_kind\":\"reference_added\"") != std::string::npos &&
               line.find("\"target\":\"0x") != std::string::npos &&
               line.find("\"reference_kind\":\"CONDITIONAL_CALL\"") != std::string::npos &&
               line.find("\"operand_index\":1") != std::string::npos &&
               line.find("\"access\":\"read\"") != std::string::npos;
    }));
    EXPECT_TRUE(std::ranges::any_of(probe_lines, [](const std::string& line) {
        return line.find("\"record_type\":\"entry_point_seed_decision\"") != std::string::npos &&
               line.find("\"stage\":\"validation\"") != std::string::npos &&
               line.find("\"reason\":\"fixture_seed_valid\"") != std::string::npos &&
               line.find("\"source_address\":\"140000010\"") != std::string::npos;
    }));
    EXPECT_TRUE(std::ranges::any_of(probe_lines, [](const std::string& line) {
        return line.find("\"record_type\":\"function_candidate_decision\"") != std::string::npos &&
               line.find("fixture_probe") != std::string::npos &&
               line.find("\"source_address\":\"140000010\"") != std::string::npos &&
               line.find("\"reference_type\":\"UNCONDITIONAL_CALL\"") != std::string::npos;
    }));
    EXPECT_TRUE(std::ranges::any_of(probe_lines, [](const std::string& line) {
        return line.find("\"record_type\":\"work_progress\"") != std::string::npos &&
               line.find("probe traversal") != std::string::npos;
    }));
    EXPECT_NE(probe_lines.back().find("\"record_type\":\"invocation_finished\""), std::string::npos);
}

/// Mirrors Ghidra's ClearFlowAndRepairCmd yield: earlier-priority work finishes before the outer NFR callback ends.
TEST(AnalyzerExecutionTraceTest, RunsHigherPriorityCallbacksInsideTheActiveAnalyzerAndTracesTheNesting) {
    const auto token = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    const auto trace_root = std::filesystem::temp_directory_path() /
                            std::format("recode-analyzer-jsonl-yield-test-{}", token);
    [[maybe_unused]] const ScopedDirectoryCleanup trace_cleanup{trace_root};
    ScopedEnvironmentValue trace_environment{"RECODE_ANALYZER_JSONL_TRACE_DIR", trace_root.string()};
    auto context = load_shared_fixture("body_ranges");
    context.options().seed_provider_functions = false;
    const auto function_symbol = std::ranges::find_if(context.image().exported_symbols(), [](const auto& symbol) {
        return symbol.name == "body_overlap_owner";
    });
    ASSERT_NE(function_symbol, context.image().exported_symbols().end());
    const Address entry = function_symbol->address_va;
    std::vector<std::string> callback_order;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<YieldedSubroutineFixtureAnalyzer>(callback_order));
    manager.register_analyzer(std::make_unique<YieldingNoReturnFixtureAnalyzer>(callback_order, entry));
    const AnalysisResult result = manager.analyze();

    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    EXPECT_EQ(callback_order,
              (std::vector<std::string>{"nfr-before-yield", "subroutine", "nfr-after-yield"}));
    const auto invocation_lines = read_lines(std::filesystem::path{result.jsonl_trace_directory} /
                                             "analyzer-invocations.jsonl");
    ASSERT_GE(invocation_lines.size(), 4U);
    EXPECT_NE(invocation_lines[0].find("\"analyzer\":\"Yielding No-Return Fixture\""), std::string::npos);
    EXPECT_NE(invocation_lines[0].find("\"record_type\":\"analyzer_invocation_started\""), std::string::npos);
    EXPECT_NE(invocation_lines[1].find("\"analyzer\":\"Yielded Subroutine Fixture\""), std::string::npos);
    EXPECT_NE(invocation_lines[1].find("\"record_type\":\"analyzer_invocation_started\""), std::string::npos);
    EXPECT_NE(invocation_lines[2].find("\"analyzer\":\"Yielded Subroutine Fixture\""), std::string::npos);
    EXPECT_NE(invocation_lines[2].find("\"record_type\":\"analyzer_invocation_finished\""), std::string::npos);
    EXPECT_NE(invocation_lines[3].find("\"analyzer\":\"Yielding No-Return Fixture\""), std::string::npos);
    EXPECT_NE(invocation_lines[3].find("\"record_type\":\"analyzer_invocation_finished\""), std::string::npos);
}

TEST(AnalyzerExecutionTraceTest, RecordsExternalAddressSpaceAndFunctionIdentity) {
    const auto token = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    const auto trace_root = std::filesystem::temp_directory_path() /
                            std::format("recode-analyzer-jsonl-external-test-{}", token);
    [[maybe_unused]] const ScopedDirectoryCleanup trace_cleanup{trace_root};
    ScopedEnvironmentValue trace_environment{"RECODE_ANALYZER_JSONL_TRACE_DIR", trace_root.string()};
    auto context = load_shared_fixture("body_ranges");
    ASSERT_TRUE(std::ranges::any_of(context.external_symbols(), [](const ExternalSymbol& symbol) {
        return symbol.name == "ExitProcess";
    }));

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<JsonlTraceExternalProbeAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    ASSERT_FALSE(result.jsonl_trace_directory.empty());

    const std::filesystem::path run_directory{result.jsonl_trace_directory};
    const auto detail_files = std::filesystem::directory_iterator(run_directory / "details");
    ASSERT_NE(detail_files, std::filesystem::directory_iterator{});
    const auto rows = read_lines(detail_files->path());
    EXPECT_TRUE(std::ranges::any_of(rows, [](const std::string& row) {
        return row.find("\"event_kind\":\"symbol_added\"") != std::string::npos &&
               row.find("\"address_space\":\"EXTERNAL\"") != std::string::npos;
    }));
    EXPECT_TRUE(std::ranges::any_of(rows, [](const std::string& row) {
        return row.find("\"event_kind\":\"function_added\"") != std::string::npos &&
               row.find("\"address_space\":\"EXTERNAL\"") != std::string::npos &&
               row.find("\"function_name\":\"ExitProcess\"") != std::string::npos &&
               row.find("\"is_external\":true") != std::string::npos;
    }));
}

TEST(AnalyzerExecutionTraceTest, CapturesDeferredFunctionCreationInputAndOutput) {
    const auto token = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    const auto trace_root = std::filesystem::temp_directory_path() /
                            std::format("recode-analyzer-jsonl-deferred-function-test-{}", token);
    [[maybe_unused]] const ScopedDirectoryCleanup trace_cleanup{trace_root};
    ScopedEnvironmentValue trace_environment{"RECODE_ANALYZER_JSONL_TRACE_DIR", trace_root.string()};
    auto context = load_shared_fixture("body_ranges");
    const auto owner = std::ranges::find_if(context.image().exported_symbols(), [](const auto& symbol) {
        return symbol.name == "body_overlap_owner";
    });
    ASSERT_NE(owner, context.image().exported_symbols().end());

    AutoAnalysisManager manager(context);
    manager.register_analyzer(std::make_unique<JsonlTraceDeferredCreationProbeAnalyzer>(owner->address_va));
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    ASSERT_FALSE(result.jsonl_trace_directory.empty());

    const std::filesystem::path run_directory{result.jsonl_trace_directory};
    const auto command_lines = read_lines(run_directory / "deferred-function-creations.jsonl");
    ASSERT_GE(command_lines.size(), 3U);
    for (const std::string& line : command_lines) {
        const auto parsed = nlohmann::json::parse(line, nullptr, false);
        ASSERT_FALSE(parsed.is_discarded()) << line;
    }
    const auto command_start = std::ranges::find_if(command_lines, [](const std::string& line) {
        return line.find("\"record_type\":\"function_creation_command_started\"") != std::string::npos &&
               line.find("\"parent_invocation_id\":1") != std::string::npos;
    });
    ASSERT_NE(command_start, command_lines.end());
    EXPECT_NE(command_start->find("\"entries\":[\"0x"), std::string::npos);
    const auto command_id_begin = command_start->find("\"command_id\":") + std::string_view{"\"command_id\":"}.size();
    const auto command_id_end = command_start->find(',', command_id_begin);
    ASSERT_NE(command_id_end, std::string::npos);
    const std::string command_id_field = "\"command_id\":" + command_start->substr(command_id_begin,
                                                                                    command_id_end - command_id_begin);
    const auto command_target = std::ranges::find_if(command_lines, [&](const std::string& line) {
        return line.find("\"record_type\":\"function_creation_command_target\"") != std::string::npos &&
               line.find("\"parent_invocation_id\":1") != std::string::npos &&
               line.find(command_id_field) != std::string::npos;
    });
    ASSERT_NE(command_target, command_lines.end());
    const auto command_finish = std::ranges::find_if(command_lines, [&](const std::string& line) {
        return line.find("\"record_type\":\"function_creation_command_finished\"") != std::string::npos &&
               line.find("\"parent_invocation_id\":1") != std::string::npos &&
               line.find(command_id_field) != std::string::npos;
    });
    ASSERT_NE(command_finish, command_lines.end());
    EXPECT_EQ(std::ranges::count_if(command_lines, [&](const std::string& line) {
                  return line.find("\"record_type\":\"function_creation_command_started\"") !=
                             std::string::npos &&
                         line.find(command_id_field) != std::string::npos;
              }),
              1);
    EXPECT_NE(command_finish->find("\"target_outcome_counts\":{"), std::string::npos);
}

TEST(AnalyzerExecutionTraceTest, CountsUniquePointAndRangeAddressesWithoutExpandingRanges) {
    const auto token = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    const auto trace_root = std::filesystem::temp_directory_path() /
                            std::format("recode-analyzer-jsonl-address-count-test-{}", token);
    [[maybe_unused]] const ScopedDirectoryCleanup trace_cleanup{trace_root};
    AnalyzerJsonlTrace trace{trace_root};

    AnalysisEvent input;
    input.kind = EventKind::memory_added;
    input.addresses = {0x1000U, 0x1005U, 0x2000U, 0x1005U};
    input.memory_ranges = {{0x1000U, 0x1009U}};
    input.external_memory_ranges = {{0x0U, 0xFFU}};
    const std::array<EventKind, 1> triggers{EventKind::memory_added};
    const std::array<std::string_view, 1> callbacks{"analyze"};
    const std::array<AnalyzerTraceArtifactCount, 0> artifacts{};
    const std::array<AnalysisEvent, 1> events{std::move(input)};
    const auto invocation_id = trace.begin_invocation("Address Count Probe", 101, triggers, callbacks, events,
                                                      artifacts, false);
    ASSERT_NE(invocation_id, 0U);
    trace.finish_invocation({}, artifacts, 0U, "completed");

    const auto rows = read_lines(trace.run_directory() / "analyzer-invocations.jsonl");
    ASSERT_EQ(rows.size(), 2U);
    EXPECT_NE(rows.front().find("\"input_address_count\":267"), std::string::npos);
}

/// A flow-override callback is scheduled as code-defined work in Ghidra, but its AddressSet is the changed point only.
TEST(AnalyzerExecutionTraceTest, PreservesPointRangesForAliasedFlowCallbacks) {
    const auto token = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    const auto trace_root = std::filesystem::temp_directory_path() /
                            std::format("recode-analyzer-jsonl-flow-point-test-{}", token);
    [[maybe_unused]] const ScopedDirectoryCleanup trace_cleanup{trace_root};
    AnalyzerJsonlTrace trace{trace_root};

    AnalysisEvent input;
    input.kind = EventKind::code_added;
    input.addresses = {0x1000U, 0x1005U, 0x100AU};
    input.trace_point_addresses = input.addresses;
    const std::array<EventKind, 1> triggers{EventKind::flow_changed};
    const std::array<std::string_view, 1> callbacks{"analyze"};
    const std::array<AnalyzerTraceArtifactCount, 0> artifacts{};
    const std::array<AnalysisEvent, 1> events{std::move(input)};
    const auto invocation_id = trace.begin_invocation("Aliased Flow Probe", 202, triggers, callbacks, events,
                                                      artifacts, false);
    ASSERT_NE(invocation_id, 0U);
    trace.finish_invocation({}, artifacts, 0U, "completed");

    const auto rows = read_lines(trace.run_directory() / "analyzer-invocations.jsonl");
    ASSERT_EQ(rows.size(), 2U);
    EXPECT_NE(rows.front().find("\"addresses\":[\"0x1000\",\"0x1005\",\"0x100A\"]"),
              std::string::npos);
    EXPECT_NE(rows.front().find(
                  "\"memory_ranges\":[{\"start\":\"0x1000\",\"end\":\"0x1000\"},"
                  "{\"start\":\"0x1005\",\"end\":\"0x1005\"},"
                  "{\"start\":\"0x100A\",\"end\":\"0x100A\"}]"),
              std::string::npos);
}

/// Preserves the CodeUnit extent seen when code was defined even if a later analyzer clears or replaces that unit.
TEST(AnalyzerExecutionTraceTest, UsesCapturedHistoricalCodeUnitLengthForCallbackInput) {
    const auto token = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    const auto trace_root = std::filesystem::temp_directory_path() /
                            std::format("recode-analyzer-jsonl-code-range-test-{}", token);
    [[maybe_unused]] const ScopedDirectoryCleanup trace_cleanup{trace_root};
    AnalyzerJsonlTrace trace{trace_root};

    AnalysisEvent input;
    input.kind = EventKind::code_added;
    input.addresses = {0x1000U};
    input.trace_code_unit_addresses = {0x1000U};
    input.trace_code_unit_lengths = {7U};
    const std::array<EventKind, 1> triggers{EventKind::code_added};
    const std::array<std::string_view, 1> callbacks{"analyze"};
    const std::array<AnalyzerTraceArtifactCount, 0> artifacts{};
    const std::array<AnalysisEvent, 1> events{std::move(input)};
    const auto invocation_id = trace.begin_invocation("Historical Code Range Probe", 202, triggers, callbacks,
                                                      events, artifacts, false);
    ASSERT_NE(invocation_id, 0U);
    trace.finish_invocation({}, artifacts, 0U, "completed");

    const auto rows = read_lines(trace.run_directory() / "analyzer-invocations.jsonl");
    ASSERT_EQ(rows.size(), 2U);
    EXPECT_NE(rows.front().find(
                  "\"memory_ranges\":[{\"start\":\"0x1000\",\"end\":\"0x1006\"}]"),
              std::string::npos);
}

/// Keeps parent and yielded callback records in separate detail files while preserving their nested completion order.
TEST(AnalyzerExecutionTraceTest, SupportsNestedAnalyzerInvocationScopes) {
    const auto token = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    const auto trace_root = std::filesystem::temp_directory_path() /
                            std::format("recode-analyzer-jsonl-nested-test-{}", token);
    [[maybe_unused]] const ScopedDirectoryCleanup trace_cleanup{trace_root};
    AnalyzerJsonlTrace trace{trace_root};

    AnalysisEvent parent_input;
    parent_input.kind = EventKind::memory_added;
    parent_input.addresses = {0x1000U};
    const AnalysisEvent child_input{EventKind::flow_changed, {0x1010U}, 2U, false};
    const std::array<EventKind, 1> parent_triggers{EventKind::memory_added};
    const std::array<EventKind, 1> child_triggers{EventKind::flow_changed};
    const std::array<std::string_view, 1> callbacks{"analyze"};
    const std::array<AnalyzerTraceArtifactCount, 0> artifacts{};

    const auto parent_id = trace.begin_invocation("Outer NFR Fixture", 302, parent_triggers, callbacks,
                                                  std::span{&parent_input, 1U}, artifacts, false);
    ASSERT_NE(parent_id, 0U);
    trace.record_candidate_decision(0x1000U, "Outer NFR Fixture", "observed", "before_yield", std::nullopt, {});

    const auto child_id = trace.begin_invocation("Yielded Subroutine Fixture", 202, child_triggers, callbacks,
                                                 std::span{&child_input, 1U}, artifacts, false);
    ASSERT_NE(child_id, 0U);
    trace.record_work_progress(AnalyzerWorkProgressSnapshot{
        .analyzer = "Yielded Subroutine Fixture",
        .phase = "nested callback",
        .completed = 1U,
        .total = 1U,
    });
    trace.finish_invocation({}, artifacts, 7U, "completed_with_changes");

    trace.record_candidate_decision(0x1001U, "Outer NFR Fixture", "accepted", "after_yield", std::nullopt, {});
    trace.finish_invocation({}, artifacts, 13U, "completed_with_changes");

    const auto invocation_lines = read_lines(trace.run_directory() / "analyzer-invocations.jsonl");
    ASSERT_EQ(invocation_lines.size(), 4U);
    EXPECT_NE(invocation_lines[0].find("\"invocation_id\":1"), std::string::npos);
    EXPECT_NE(invocation_lines[0].find("\"record_type\":\"analyzer_invocation_started\""), std::string::npos);
    EXPECT_NE(invocation_lines[1].find("\"invocation_id\":2"), std::string::npos);
    EXPECT_NE(invocation_lines[1].find("\"record_type\":\"analyzer_invocation_started\""), std::string::npos);
    EXPECT_NE(invocation_lines[2].find("\"invocation_id\":2"), std::string::npos);
    EXPECT_NE(invocation_lines[2].find("\"record_type\":\"analyzer_invocation_finished\""), std::string::npos);
    EXPECT_NE(invocation_lines[3].find("\"invocation_id\":1"), std::string::npos);
    EXPECT_NE(invocation_lines[3].find("\"record_type\":\"analyzer_invocation_finished\""), std::string::npos);

    const auto parent_lines = read_lines(trace.run_directory() / "details" / "00000001_outer_nfr_fixture.jsonl");
    const auto child_lines = read_lines(trace.run_directory() / "details" / "00000002_yielded_subroutine_fixture.jsonl");
    EXPECT_TRUE(std::ranges::any_of(parent_lines, [](const std::string& line) {
        return line.find("before_yield") != std::string::npos;
    }));
    EXPECT_TRUE(std::ranges::any_of(parent_lines, [](const std::string& line) {
        return line.find("after_yield") != std::string::npos;
    }));
    EXPECT_TRUE(std::ranges::any_of(child_lines, [](const std::string& line) {
        return line.find("nested callback") != std::string::npos;
    }));
}

} // namespace
} // namespace recode::analyzer::tests
