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
        context.report_analyzer_diagnostic("fixture_body_repair", FunctionCandidateDecisionFacts{
            {"target", "0x140000020"},
            {"call_site", "0x140000010"},
            {"caller_entry", "0x140000000"},
            {"old_body_ranges", "0x140000000-0x14000000F"},
            {"new_body_ranges", "0x140000000-0x140000020"},
            {"body_changed", "true"},
        });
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
    explicit JsonlTraceDeferredCreationProbeAnalyzer(Address entry, bool repair_placeholders = false)
        : entries_{entry}, repair_placeholders_(repair_placeholders) {}
    explicit JsonlTraceDeferredCreationProbeAnalyzer(std::vector<Address> entries, bool repair_placeholders = false,
                                                     bool remove_existing_before_schedule = false,
                                                     bool schedule_disassembly = false)
        : entries_(std::move(entries)), repair_placeholders_(repair_placeholders),
          remove_existing_before_schedule_(remove_existing_before_schedule),
          schedule_disassembly_(schedule_disassembly) {}

    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return AnalyzerDescriptor{"JSONL Trace Deferred Creation Probe", 101, {EventKind::memory_added}, {}};
    }

    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken&) override {
        ASSERT_FALSE(events.empty());
        for (const Address entry : entries_) {
            if (remove_existing_before_schedule_) {
                ASSERT_TRUE(context.remove_function(entry));
            }
            const std::array<Address, 1> requested{entry};
            if (schedule_disassembly_) {
                context.schedule_disassembly_for_active_analyzer(requested);
            }
            context.schedule_function_creations(requested, {}, repair_placeholders_);
        }
    }

private:
    std::vector<Address> entries_;
    bool repair_placeholders_{};
    bool remove_existing_before_schedule_{};
    bool schedule_disassembly_{};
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
    std::size_t existing_diagnostic_callbacks{};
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
    static_cast<void>(context.exchange_analyzer_diagnostic_handler(
        [&](std::string_view, const FunctionCandidateDecisionFacts&) { ++existing_diagnostic_callbacks; }));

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
    EXPECT_EQ(existing_diagnostic_callbacks, 1U);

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
    for (std::size_t index = 0U; index < probe_lines.size(); ++index) {
        EXPECT_NE(probe_lines[index].find(std::format("\"sequence\":{},\"record_type\":", index + 1U)),
                  std::string::npos)
            << "Per-invocation detail sequence must preserve append order: " << probe_lines[index];
        if (probe_lines[index].find("\"record_type\":\"mutation\"") != std::string::npos) {
            EXPECT_NE(probe_lines[index].find("\"mutation_sequence\":"), std::string::npos)
                << probe_lines[index];
            EXPECT_EQ(probe_lines[index].find("\"sequence\":", probe_lines[index].find("\"sequence\":") + 1U),
                      std::string::npos)
                << "Mutation and per-detail order must not share a duplicate JSON key: " << probe_lines[index];
        }
    }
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
        return line.find("\"record_type\":\"analyzer_diagnostic\"") != std::string::npos &&
               line.find("\"diagnostic\":\"fixture_body_repair\"") != std::string::npos &&
               line.find("\"target\":\"0x140000020\"") != std::string::npos &&
               line.find("\"old_body_ranges\":\"0x140000000-0x14000000F\"") != std::string::npos &&
               line.find("\"body_changed\":\"true\"") != std::string::npos;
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

/// Verifies compact detail mode retains candidate causes and deferred-command decisions while omitting hot mutation rows.
TEST(AnalyzerExecutionTraceTest, CapturesDeferredFunctionCreationInputAndOutput) {
    const auto token = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    const auto trace_root = std::filesystem::temp_directory_path() /
                            std::format("recode-analyzer-jsonl-deferred-function-test-{}", token);
    [[maybe_unused]] const ScopedDirectoryCleanup trace_cleanup{trace_root};
    ScopedEnvironmentValue trace_environment{"RECODE_ANALYZER_JSONL_TRACE_DIR", trace_root.string()};
    ScopedEnvironmentValue detail_environment{"RECODE_ANALYZER_JSONL_TRACE_DETAIL", "decisions"};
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
    EXPECT_NE(std::ranges::find_if(command_lines, [&](const std::string& line) {
                  return line.find("\"record_type\":\"function_creation_command_decision\"") !=
                             std::string::npos &&
                         line.find("\"parent_invocation_id\":1") != std::string::npos &&
                         line.find(command_id_field) != std::string::npos &&
                         line.find("\"reason\":\"function_creation_requested\"") != std::string::npos;
              }),
              command_lines.end());
    EXPECT_EQ(std::ranges::count_if(command_lines, [&](const std::string& line) {
                  return line.find("\"record_type\":\"function_creation_command_started\"") !=
                             std::string::npos &&
                         line.find(command_id_field) != std::string::npos;
              }),
              1);
    EXPECT_NE(command_finish->find("\"target_outcome_counts\":{"), std::string::npos);
    EXPECT_FALSE(std::ranges::any_of(command_lines, [](const std::string& line) {
        return line.find("\"record_type\":\"function_creation_command_mutation\"") != std::string::npos;
    })) << "compact decision mode must not retain command-level mutation rows";

    bool saw_invocation_boundary = false;
    for (const auto& detail_entry : std::filesystem::directory_iterator(run_directory / "details")) {
        const auto detail_rows = read_lines(detail_entry.path());
        saw_invocation_boundary = saw_invocation_boundary || std::ranges::any_of(
            detail_rows, [](const std::string& line) {
                return line.find("\"record_type\":\"invocation_started\"") != std::string::npos ||
                       line.find("\"record_type\":\"invocation_finished\"") != std::string::npos;
            });
        EXPECT_FALSE(std::ranges::any_of(detail_rows, [](const std::string& line) {
            return line.find("\"record_type\":\"mutation\"") != std::string::npos ||
                   line.find("\"record_type\":\"work_progress\"") != std::string::npos ||
                   line.find("\"record_type\":\"disassembly_instruction\"") != std::string::npos;
        }));
    }
    EXPECT_TRUE(saw_invocation_boundary);
}

/// Verifies full JSONL mode retains ordered mutation details, including reference targets and types, for deferred
/// function creation commands.
TEST(AnalyzerExecutionTraceTest, CapturesDeferredFunctionCreationMutationDetailsInFullMode) {
    const auto token = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    const auto trace_root = std::filesystem::temp_directory_path() /
                            std::format("recode-analyzer-jsonl-deferred-mutations-test-{}", token);
    [[maybe_unused]] const ScopedDirectoryCleanup trace_cleanup{trace_root};
    ScopedEnvironmentValue trace_environment{"RECODE_ANALYZER_JSONL_TRACE_DIR", trace_root.string()};
    ScopedEnvironmentValue detail_environment{"RECODE_ANALYZER_JSONL_TRACE_DETAIL", "full"};
    auto context = load_fixture("function_start_search");
    const auto& runtime_functions = context.image().exception_functions();
    ASSERT_FALSE(runtime_functions.empty());
    const auto entry_row = std::ranges::max_element(runtime_functions, {}, [](const auto& runtime) {
        return runtime.begin_va;
    });
    const std::vector<Address> entries{entry_row->begin_va};
    context.options().seed_provider_functions = true;

    AutoAnalysisManager manager(context);
    manager.register_analyzer(
        std::make_unique<JsonlTraceDeferredCreationProbeAnalyzer>(std::move(entries), true, true, true));
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    ASSERT_FALSE(result.jsonl_trace_directory.empty());

    const std::filesystem::path run_directory{result.jsonl_trace_directory};
    const auto command_lines = read_lines(run_directory / "deferred-function-creations.jsonl");
    std::vector<nlohmann::json> reference_mutations;
    for (const std::string& line : command_lines) {
        const auto parsed = nlohmann::json::parse(line, nullptr, false);
        ASSERT_FALSE(parsed.is_discarded()) << line;
        if (parsed.value("record_type", "") == "function_creation_command_mutation" &&
            parsed.value("event_kind", "") == "reference_added") {
            reference_mutations.push_back(parsed);
        }
    }
    std::string command_dump;
    for (const auto& line : command_lines) {
        command_dump.append(line).push_back('\n');
    }
    ASSERT_FALSE(reference_mutations.empty())
        << "the deferred command should retain concrete relation mutations; rows were:\n" << command_dump;
    EXPECT_TRUE(std::ranges::all_of(reference_mutations, [](const nlohmann::json& row) {
        return row.contains("target") && row.contains("reference_kind") && row.contains("mutation_sequence");
    }));
    bool saw_code_range_summary = false;
    for (const std::string& line : command_lines) {
        const auto parsed = nlohmann::json::parse(line, nullptr, false);
        ASSERT_FALSE(parsed.is_discarded()) << line;
        if (parsed.value("record_type", "") != "function_creation_command_finished") {
            continue;
        }
        for (const auto& event : parsed.value("output_events", nlohmann::json::array())) {
            if (event.value("kind", "") == "code_added" &&
                !event.value("memory_ranges", nlohmann::json::array()).empty()) {
                saw_code_range_summary = true;
            }
        }
    }
    EXPECT_TRUE(saw_code_range_summary)
        << "the parent function-creation command should retain deferred disassembly byte extents in its summary:\n"
        << command_dump;
    EXPECT_FALSE(std::ranges::any_of(command_lines, [](const std::string& line) {
        return line.find("\"record_type\":\"function_creation_command_mutation\"") != std::string::npos &&
               line.find("\"event_kind\":\"code_added\"") != std::string::npos;
    })) << "code extents already exist in the command summary and should not be duplicated per instruction";
}

/// Keeps exact byte coverage in deferred-command output while coalescing adjacent CodeUnits like Ghidra's AddressSet.
TEST(AnalyzerExecutionTraceTest, WritesCodeUnitRangesForDeferredCommandOutput) {
    const auto token = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    const auto trace_root = std::filesystem::temp_directory_path() /
                            std::format("recode-analyzer-jsonl-command-code-ranges-test-{}", token);
    [[maybe_unused]] const ScopedDirectoryCleanup trace_cleanup{trace_root};
    std::filesystem::path run_directory;
    {
        AnalyzerJsonlTrace trace{trace_root};
        AnalysisEvent input;
        input.kind = EventKind::memory_added;
        input.addresses = {0x1000U};
        const std::array<EventKind, 1> triggers{EventKind::memory_added};
        const std::array<std::string_view, 1> callbacks{"analyze"};
        const std::array<AnalyzerTraceArtifactCount, 0> artifacts{};
        const std::array<AnalysisEvent, 1> inputs{input};
        const auto invocation_id = trace.begin_invocation("Deferred Range Probe", 101, triggers, callbacks, inputs,
                                                          artifacts, false);
        ASSERT_NE(invocation_id, 0U);

        const std::array<Address, 1> entries{0x1000U};
        trace.begin_deferred_function_creation(1U, invocation_id, 100, "Deferred Range Probe", false, entries,
                                               artifacts);
        AnalysisEvent code;
        code.kind = EventKind::code_added;
        code.addresses = {0x1000U, 0x1005U};
        code.trace_code_unit_lengths = {5U, 3U};
        code.source_event_count = code.addresses.size();
        const std::array<AnalysisEvent, 1> output_events{code};
        trace.finish_deferred_function_creation(1U, invocation_id, output_events, artifacts, 0U, "created", 1U,
                                                0U, 0U, 0U, 0U);
        trace.finish_invocation({}, artifacts, 0U, "completed");
        run_directory = trace.run_directory();
    }

    const auto command_rows = read_lines(run_directory / "deferred-function-creations.jsonl");
    const auto finish = std::ranges::find_if(command_rows, [](const std::string& line) {
        return line.find("\"record_type\":\"function_creation_command_finished\"") != std::string::npos;
    });
    ASSERT_NE(finish, command_rows.end());
    const auto parsed = nlohmann::json::parse(*finish);
    ASSERT_EQ(parsed["output_events"].size(), 1U);
    EXPECT_EQ(parsed["output_events"][0]["addresses"], nlohmann::json::array({"0x1000"}));
    EXPECT_EQ(parsed["output_events"][0]["memory_ranges"],
              nlohmann::json::array({{{"start", "0x1000"}, {"end", "0x1007"}}}));
}

/// Verifies command-only details preserve callback boundaries while the shared command stream remains available.
TEST(AnalyzerExecutionTraceTest, CommandDetailModeKeepsBoundariesAndDeferredCommands) {
    const auto token = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    const auto trace_root = std::filesystem::temp_directory_path() /
                            std::format("recode-analyzer-jsonl-command-mode-test-{}", token);
    [[maybe_unused]] const ScopedDirectoryCleanup trace_cleanup{trace_root};
    ScopedEnvironmentValue trace_environment{"RECODE_ANALYZER_JSONL_TRACE_DIR", trace_root.string()};
    ScopedEnvironmentValue detail_environment{"RECODE_ANALYZER_JSONL_TRACE_DETAIL", "commands"};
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
    const auto command_rows = read_lines(run_directory / "deferred-function-creations.jsonl");
    EXPECT_TRUE(std::ranges::any_of(command_rows, [](const std::string& line) {
        return line.find("\"record_type\":\"function_creation_command_started\"") != std::string::npos;
    }));
    EXPECT_TRUE(std::ranges::any_of(command_rows, [](const std::string& line) {
        return line.find("\"record_type\":\"function_creation_command_finished\"") != std::string::npos;
    }));

    bool saw_invocation_boundary = false;
    for (const auto& detail_entry : std::filesystem::directory_iterator(run_directory / "details")) {
        for (const std::string& line : read_lines(detail_entry.path())) {
            const auto parsed = nlohmann::json::parse(line, nullptr, false);
            ASSERT_FALSE(parsed.is_discarded()) << line;
            const auto record_type = parsed.value("record_type", std::string{});
            saw_invocation_boundary = saw_invocation_boundary || record_type == "invocation_started" ||
                                      record_type == "invocation_finished";
            EXPECT_TRUE(record_type == "invocation_started" || record_type == "invocation_finished") << line;
        }
    }
    EXPECT_TRUE(saw_invocation_boundary);
}

/// Verifies deferred-thunk decisions expose the exact owner range and candidate carve bound that prevented recursion.
TEST(AnalyzerExecutionTraceTest, CapturesOwnedThunkTargetCarveFacts) {
    const auto token = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    const auto trace_root = std::filesystem::temp_directory_path() /
                            std::format("recode-analyzer-jsonl-thunk-facts-test-{}", token);
    [[maybe_unused]] const ScopedDirectoryCleanup trace_cleanup{trace_root};
    ScopedEnvironmentValue trace_environment{"RECODE_ANALYZER_JSONL_TRACE_DIR", trace_root.string()};
    ScopedEnvironmentValue detail_environment{"RECODE_ANALYZER_JSONL_TRACE_DETAIL", "decisions"};
    auto context = load_fixture("shared_return_calls", "test_shared_return_owned_forward_thunk_target.exe");
    context.options().seed_provider_functions = false;

    const auto find_export = [&context](std::string_view name) -> std::optional<Address> {
        const auto& symbols = context.image().exported_symbols();
        const auto found = std::ranges::find_if(symbols, [name](const pe::ExportedSymbol& symbol) {
            return symbol.name == name;
        });
        return found == symbols.end() ? std::nullopt : std::optional<Address>{found->address_va};
    };
    const auto wrapper_entry = find_export("shared_return_later_owner_thunk_wrapper");
    const auto owner_entry = find_export("shared_return_later_owner_thunk_owner");
    const auto target_entry = find_export("shared_return_later_owner_thunk_target");
    ASSERT_TRUE(wrapper_entry.has_value());
    ASSERT_TRUE(owner_entry.has_value());
    ASSERT_TRUE(target_entry.has_value());
    const auto address_text = [](Address address) { return std::format("0x{:X}", address); };

    AnalysisEvent input;
    input.kind = EventKind::memory_added;
    input.addresses = {*wrapper_entry};
    const std::array<EventKind, 1> triggers{EventKind::memory_added};
    const std::array<std::string_view, 1> callbacks{"analyze"};
    const std::array<AnalyzerTraceArtifactCount, 0> artifacts{};
    const std::array<AnalysisEvent, 1> events{std::move(input)};
    AnalyzerJsonlTrace trace{trace_root};
    const auto invocation_id = trace.begin_invocation("Owned Thunk Facts Probe", 101, triggers, callbacks, events,
                                                      artifacts, false);
    ASSERT_NE(invocation_id, 0U);
    auto previous_handler = context.exchange_function_candidate_decision_facts_handler(
        [&trace](Address entry, std::string_view producer, std::string_view outcome, std::string_view reason,
                 std::optional<Address> conflicting_owner, const FunctionCandidateDecisionFacts& facts) {
            trace.record_candidate_decision(entry, producer, outcome, reason, conflicting_owner, facts);
        });
    EXPECT_GT(context.disassemble_flow(*owner_entry), 0U);
    EXPECT_GT(context.disassemble_flow(*wrapper_entry), 0U);
    ASSERT_TRUE(context.create_function(*owner_entry));
    ASSERT_EQ(context.function_containing(*target_entry), context.function_at(*owner_entry));
    ASSERT_TRUE(context.create_function(*wrapper_entry));
    static_cast<void>(context.exchange_function_candidate_decision_facts_handler(std::move(previous_handler)));
    trace.finish_invocation({}, artifacts, 0U, "completed");

    const auto detail_path = trace.run_directory() / "details" / "00000001_owned_thunk_facts_probe.jsonl";
    const auto lines = read_lines(detail_path);
    const auto deferred = std::ranges::find_if(lines, [&](const std::string& line) {
        return line.find("\"entry\":\"" + address_text(*wrapper_entry) + "\"") != std::string::npos &&
               line.find("\"outcome\":\"deferred\"") != std::string::npos &&
               line.find("\"reason\":\"thunk_target_owned_outside_candidate_carve_interval\"") !=
                   std::string::npos;
    });
    ASSERT_NE(deferred, lines.end());
    const auto row = nlohmann::json::parse(*deferred);
    EXPECT_EQ(row.value("thunk_target", std::string{}), address_text(*target_entry));
    EXPECT_EQ(row.value("target_instruction_decoded", std::string{}), "true");
    EXPECT_EQ(row.value("target_owner_entry", std::string{}), address_text(*owner_entry));
    EXPECT_EQ(row.value("candidate_body_contains_target", std::string{}), "true");
    EXPECT_EQ(row.value("candidate_releases_owned_target", std::string{}), "false");
    const auto target_owner_range_start = std::stoull(
        row.value("target_owner_range_start", std::string{"0x0"}).substr(2), nullptr, 16);
    const auto target_owner_range_end = std::stoull(
        row.value("target_owner_range_end", std::string{"0x0"}).substr(2), nullptr, 16);
    const auto candidate_carve_end = std::stoull(
        row.value("candidate_carve_end", std::string{"0x0"}).substr(2), nullptr, 16);
    EXPECT_LE(target_owner_range_start, *target_entry);
    EXPECT_GE(target_owner_range_end, *target_entry);
    EXPECT_LT(candidate_carve_end, *target_entry);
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
    AnalysisEvent overlapping_input;
    overlapping_input.kind = EventKind::memory_added;
    overlapping_input.addresses = {0x1005U};
    overlapping_input.memory_ranges = {{0x1005U, 0x1010U}};
    const std::array<EventKind, 1> triggers{EventKind::memory_added};
    const std::array<std::string_view, 1> callbacks{"analyze"};
    const std::array<AnalyzerTraceArtifactCount, 0> artifacts{};
    const std::array<AnalysisEvent, 2> events{std::move(input), std::move(overlapping_input)};
    const auto invocation_id = trace.begin_invocation("Address Count Probe", 101, triggers, callbacks, events,
                                                      artifacts, false);
    ASSERT_NE(invocation_id, 0U);
    trace.finish_invocation({}, artifacts, 0U, "completed");

    const auto rows = read_lines(trace.run_directory() / "analyzer-invocations.jsonl");
    ASSERT_EQ(rows.size(), 2U);
    EXPECT_NE(rows.front().find("\"input_address_count\":274"), std::string::npos);
}

/// Splits high-cardinality callback inputs into bounded JSONL rows while preserving every exact range.
TEST(AnalyzerExecutionTraceTest, BatchesLargeInvocationInputsIntoCompleteJsonlRows) {
    const auto token = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    const auto trace_root = std::filesystem::temp_directory_path() /
                            std::format("recode-analyzer-jsonl-input-batch-test-{}", token);
    [[maybe_unused]] const ScopedDirectoryCleanup trace_cleanup{trace_root};
    AnalyzerJsonlTrace trace{trace_root};

    constexpr std::size_t input_range_count{126032U};
    AnalysisEvent input;
    input.kind = EventKind::memory_added;
    input.addresses.reserve(input_range_count);
    for (std::size_t index{}; index < input_range_count; ++index)
        input.addresses.push_back(0x1000U + static_cast<Address>(index * 4U));
    const std::array<EventKind, 1> triggers{EventKind::memory_added};
    const std::array<std::string_view, 1> callbacks{"analyze"};
    const std::array<AnalyzerTraceArtifactCount, 0> artifacts{};
    const std::array<AnalysisEvent, 1> events{std::move(input)};
    const auto invocation_id = trace.begin_invocation("Large Input Probe", 101, triggers, callbacks, events,
                                                      artifacts, false);
    ASSERT_NE(invocation_id, 0U);
    trace.finish_invocation({}, artifacts, 0U, "completed");

    const auto rows = read_lines(trace.run_directory() / "analyzer-invocations.jsonl");
    const std::size_t expected_batch_count = input_range_count / 256U +
                                             (input_range_count % 256U != 0U ? 1U : 0U);
    ASSERT_EQ(rows.size(), expected_batch_count + 2U);
    const auto started = nlohmann::json::parse(rows.front());
    EXPECT_EQ(started.value("input_address_count", 0U), input_range_count);
    EXPECT_TRUE(started.at("input_events").empty());
    EXPECT_EQ(started.value("input_range_batch_count", 0U), expected_batch_count);

    std::size_t preserved_ranges{};
    for (std::size_t index = 1U; index + 1U < rows.size(); ++index) {
        EXPECT_LT(rows[index].size(), 32U * 1024U);
        const auto batch = nlohmann::json::parse(rows[index]);
        ASSERT_EQ(batch.value("record_type", std::string{}), "analyzer_invocation_input_range_batch");
        ASSERT_EQ(batch.value("event_index", std::size_t{}), 0U);
        preserved_ranges += batch.at("memory_ranges").size();
    }
    EXPECT_EQ(preserved_ranges, input_range_count);
    EXPECT_EQ(nlohmann::json::parse(rows.back()).value("record_type", std::string{}),
              "analyzer_invocation_finished");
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
    // The code-unit start is already in `addresses`; preserve the exact extent without a duplicate start vector.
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

/// Emits coalesced byte coverage in callback summaries while keeping each CodeUnit mutation in detail records.
TEST(AnalyzerExecutionTraceTest, CompactsCodeAddedInvocationOutputToExactAddressSetRanges) {
    const auto token = std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    const auto trace_root = std::filesystem::temp_directory_path() /
                            std::format("recode-analyzer-jsonl-compact-output-test-{}", token);
    [[maybe_unused]] const ScopedDirectoryCleanup trace_cleanup{trace_root};
    AnalyzerJsonlTrace trace{trace_root};

    AnalysisEvent input;
    input.kind = EventKind::memory_added;
    input.addresses = {0x1000U};
    const std::array<EventKind, 1> triggers{EventKind::memory_added};
    const std::array<std::string_view, 1> callbacks{"analyze"};
    const std::array<AnalyzerTraceArtifactCount, 0> artifacts{};
    const auto invocation_id = trace.begin_invocation("Code Range Output Probe", 202, triggers, callbacks,
                                                      std::span{&input, 1U}, artifacts, false);
    ASSERT_NE(invocation_id, 0U);

    AnalysisEvent output;
    output.kind = EventKind::code_added;
    output.addresses = {0x1000U, 0x1002U, 0x1007U};
    output.trace_code_unit_addresses = output.addresses;
    output.trace_code_unit_lengths = {2U, 3U, 1U};
    const std::array<AnalysisEvent, 1> outputs{std::move(output)};
    trace.finish_invocation(outputs, artifacts, 0U, "completed_with_changes");

    const auto rows = read_lines(trace.run_directory() / "analyzer-invocations.jsonl");
    ASSERT_EQ(rows.size(), 2U);
    EXPECT_NE(rows.back().find("\"addresses\":[\"0x1000\",\"0x1007\"]"), std::string::npos);
    EXPECT_NE(rows.back().find(
                  "\"memory_ranges\":[{\"start\":\"0x1000\",\"end\":\"0x1004\"},"
                  "{\"start\":\"0x1007\",\"end\":\"0x1007\"}]"),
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
