// Module purpose: These focused tests protect the isolated AnalysisContext and AutoAnalysisManager contracts using
// real PE fixtures and bounded synthetic mutations. They cover loader-owned Listing state, queue reentry/FIFO,
// code/data exclusion and indexed lookups, function CFG/body/thunk creation, transactional overlap carving, and cache
// restoration. Full analyzer/oracle integration is tested separately; these cases isolate each shared boundary.
module;

#include <gtest/gtest.h>

export module function_body_tests;

import analyzer_test_support;
import recode.core.contracts.project_query;
import recode.core.instruction;
import recode.core.reference;
import std;

namespace recode::analyzer::tests {

/// Saves and restores one process environment value so cache tests do not leak scheduler settings into later tests.
class ScopedEnvironmentValue final {
public:
    /// Captures the current value before applying the test-specific setting.
    /// @param name Environment variable changed by the current test.
    /// @param value Replacement text, or no value to clear the variable.
    explicit ScopedEnvironmentValue(std::string name, std::optional<std::string> value)
        : name_(std::move(name)) {
        if (const char* previous = std::getenv(name_.c_str()); previous != nullptr) {
            previous_value_ = previous;
        }
        set(std::move(value));
    }

    /// Restores the environment value observed by the constructor.
    ~ScopedEnvironmentValue() {
        static_cast<void>(_putenv_s(name_.c_str(), previous_value_ ? previous_value_->c_str() : ""));
    }

    /// Applies one environment value while retaining the constructor's original restoration state.
    /// @param value Replacement text, or no value to clear the variable.
    /// @throws std::runtime_error When the Windows process environment cannot be updated.
    void set(std::optional<std::string> value) {
        // AnalyzerManager reads through the MSVC CRT, so update its environment table instead of only Win32's block.
        if (_putenv_s(name_.c_str(), value ? value->c_str() : "") != 0) {
            throw std::runtime_error("Unable to configure analyzer-cache test environment variable " + name_);
        }
    }

private:
    /// Environment name owned by this scoped override.
    std::string name_;
    /// Original value restored when the override leaves scope.
    std::optional<std::string> previous_value_;
};

/// Owns a unique temporary directory and removes its cache files when the fixture exits.
class ScopedTemporaryDirectory final {
public:
    /// Creates a process-unique cache directory below the system temporary directory.
    ScopedTemporaryDirectory() {
        const auto nonce = std::chrono::steady_clock::now().time_since_epoch().count();
        path_ = std::filesystem::temp_directory_path() /
                ("recode-analyzer-phase-cache-" + std::to_string(nonce));
        std::filesystem::create_directories(path_);
    }

    /// Removes only the unique directory created by this fixture instance.
    ~ScopedTemporaryDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    /// Returns the isolated cache root used by the fixture managers.
    /// @return Directory created by this owner and removed by its destructor.
    [[nodiscard]] const std::filesystem::path& path() const noexcept {
        return path_;
    }

private:
    /// Unique test-owned cache root; it never points at a repository or user cache directory.
    std::filesystem::path path_;
};

/// Emits one reference during selected callbacks and records the selected phase before ordinary fixture work.
class CachePreferredFixtureAnalyzer final : public Analyzer {
public:
    /// Creates the preferred analyzer with an output order sink and deterministic fixture relation.
    /// @param order Shared sequence populated by preferred and ordinary fixture callbacks.
    /// @param source First endpoint of the synthetic reference emitted on initial memory discovery.
    /// @param priority Scheduling priority varied to prove the selected phase overrides legacy queue ordering.
    explicit CachePreferredFixtureAnalyzer(std::vector<std::string>& order, Address source, std::int32_t priority)
        : order_(order), source_(source), priority_(priority) {}

    /// Declares memory and reference events so the ordinary-phase relation can reschedule this analyzer after boundary.
    /// @return Stable scheduler name selected by the phase-cache environment.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        AnalyzerDescriptor descriptor{"Cache Preferred Fixture", priority_,
                                      {EventKind::memory_added, EventKind::reference_added}, {}};
        descriptor.priority_reentry_triggers = {EventKind::reference_added};
        return descriptor;
    }

    /// Emits exactly one relation and records every callback in the delivered event order.
    /// @param context Mutable fixture context receiving the first relation.
    /// @param events Coalesced memory or reference facts that caused this callback.
    /// @param cancellation Cooperative token unused by this bounded fixture callback.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events, CancellationToken&) override {
        order_.push_back("preferred");
        const bool memory_event = std::ranges::any_of(events, [](const AnalysisEvent& event) {
            return event.kind == EventKind::memory_added;
        });
        if (memory_event && !initial_relation_emitted_) {
            initial_relation_emitted_ = context.add_reference(
                Reference{source_, source_ + 1U, ReferenceKind::unconditional_jump, std::nullopt, std::nullopt,
                          FlowOverride::none, false});
        }
    }

private:
    /// Shared callback sequence used to prove the selected queue drains before ordinary work begins.
    std::vector<std::string>& order_;
    /// Source endpoint used for the first unique synthetic reference.
    Address source_{};
    /// Legacy scheduler priority varied by the fixture while cache mode keeps this callback in its preferred phase.
    std::int32_t priority_{};
    /// Prevents repeated memory batches from inventing duplicate relations in one callback family.
    bool initial_relation_emitted_{};
};

/// Emits a second relation from ordinary work to exercise selected callbacks after the checkpoint boundary.
class CacheDeferredFixtureAnalyzer final : public Analyzer {
public:
    /// Creates the ordinary analyzer with an output sequence sink and a disjoint fixture relation.
    /// @param order Shared sequence populated by preferred and ordinary fixture callbacks.
    /// @param source First endpoint of the synthetic relation created after the selected queue drains.
    /// @param priority Scheduling priority varied to prove ordinary work waits for the selected phase to drain.
    explicit CacheDeferredFixtureAnalyzer(std::vector<std::string>& order, Address source, std::int32_t priority)
        : order_(order), source_(source), priority_(priority) {}

    /// Declares only initial memory discovery so this callback remains in the ordinary queue at the boundary.
    /// @return Stable scheduler name not selected by the phase-cache environment.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"Cache Deferred Fixture", priority_, {EventKind::memory_added}, {}};
    }

    /// Adds one distinct reference whose event schedules a cache-selected analyzer after the one-way transition.
    /// @param context Mutable fixture context receiving the second relation.
    /// @param events Coalesced initial memory ranges that trigger this ordinary callback.
    /// @param cancellation Cooperative token unused by this bounded fixture callback.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent>, CancellationToken&) override {
        order_.push_back("deferred");
        static_cast<void>(context.add_reference(
            Reference{source_, source_ + 1U, ReferenceKind::unconditional_jump, std::nullopt, std::nullopt,
                      FlowOverride::none, false}));
    }

private:
    /// Shared callback sequence used to prove ordinary work follows all preferred calls.
    std::vector<std::string>& order_;
    /// Source endpoint kept disjoint from the preferred analyzer's reference.
    Address source_{};
    /// Legacy scheduler priority varied by the fixture to prove cache mode can run this callback after selected work.
    std::int32_t priority_{};
};

/// Records scheduler callbacks and optionally emits bounded fixture work to test ordering without real analyzers.
/// The descriptor and action are owned; the order sink must outlive the manager that owns this probe.
class SchedulerProbeAnalyzer final : public Analyzer {
public:
    /// Configures one independently scheduled callback and its optional mutation action.
    /// @param descriptor Trigger and priority contract being compared with Ghidra's scheduler.
    /// @param order Test-owned callback sequence; it must remain alive through analysis finalization.
    /// @param action Optional bounded action applied to each delivered event set, including removals.
    SchedulerProbeAnalyzer(AnalyzerDescriptor descriptor, std::vector<std::string>& order,
                           std::function<void(AnalysisContext&, std::span<const AnalysisEvent>)> action = {})
        : descriptor_(std::move(descriptor)), order_(order), action_(std::move(action)) {}

    /// Returns this probe's immutable subscription, independent of the other probe registrations.
    /// @return Owned descriptor copied for manager dispatch.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return descriptor_;
    }

    /// Records the added callback before applying its bounded synthetic mutation.
    /// @param context Fixture state supplied to the optional action.
    /// @param events Accumulated added events supplied by the manager.
    /// @param cancellation Unused cooperative token; each probe action is bounded by the test.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 [[maybe_unused]] CancellationToken& cancellation) override {
        order_.push_back(descriptor_.name);
        if (action_) {
            action_(context, events);
        }
    }

    /// Records removal callbacks separately so an earlier-priority removal cannot be silently suppressed.
    /// @param context Fixture state supplied to the optional action.
    /// @param events Accumulated removed events supplied by the manager.
    /// @param cancellation Unused cooperative token; each probe action is bounded by the test.
    void removed(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 [[maybe_unused]] CancellationToken& cancellation) override {
        order_.push_back(descriptor_.name + " removed");
        if (action_) {
            action_(context, events);
        }
    }

private:
    /// Stable identity, priority, and subscriptions retained for each independent queue entry.
    AnalyzerDescriptor descriptor_;
    /// Test-owned sequence that observes actual execution rather than registration order.
    std::vector<std::string>& order_;
    /// Optional synchronous action; captures must outlive the manager's callbacks.
    std::function<void(AnalysisContext&, std::span<const AnalysisEvent>)> action_;
};

/// Models a disabled no-op callback that can be explicitly included to extend an equivalent cache prefix.
class CacheDisabledFixtureAnalyzer final : public Analyzer {
public:
    /// Creates the disabled callback fixture with an invocation counter for cold and warm comparisons.
    /// @param invocation_count Counter incremented whenever the disabled descriptor is actually invoked.
    explicit CacheDisabledFixtureAnalyzer(std::size_t& invocation_count) : invocation_count_(invocation_count) {}

    /// Uses the known no-return descriptor so the manager can verify explicit caching of an option-disabled callback.
    /// @return Stable runtime label whose option gate is false in the test context.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"Non-Returning Functions - Known", 97, {EventKind::memory_added}, {}};
    }

    /// Records execution without mutating the context, matching an analyzer callback whose feature is disabled.
    /// @param context Mutable context left unchanged because the known no-return option is disabled.
    /// @param events Initial memory events accepted by the descriptor contract.
    /// @param cancellation Cooperative cancellation token unused by this bounded no-op fixture.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override {
        ++invocation_count_;
    }

private:
    /// Test-owned count used to prove warm restore skips only the saved disabled no-op call.
    std::size_t& invocation_count_;
};

/// Captures coalesced event addresses so scheduler tests can verify their order and duplicate policy.
class EventAddressCaptureAnalyzer final : public Analyzer {
public:
    /// Returns a stable trigger contract for code creation and reference updates.
    /// @return Descriptor used by the test manager to route the two event families.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"Event Address Capture", 10, {EventKind::code_added, EventKind::reference_added}, {}};
    }

    /// Retains event addresses in delivery order without changing the analysis context.
    /// @param context Read-only-use analysis state; this test analyzer does not mutate it.
    /// @param events Coalesced add events scheduled by the manager.
    /// @param cancellation Cooperative stop token, unused because the capture is bounded by fixture setup.
    void analyze(AnalysisContext&, std::span<const AnalysisEvent> events, CancellationToken&) override {
        for (const auto& event : events) {
            auto& addresses = addresses_by_kind[event.kind];
            addresses.insert(addresses.end(), event.addresses.begin(), event.addresses.end());
            auto& callback_batches = address_batches_by_kind[event.kind];
            callback_batches.insert(callback_batches.end(), event.address_batches.begin(), event.address_batches.end());
            source_event_counts_by_kind[event.kind] += event.source_event_count;
            last_sequences_by_kind[event.kind] = event.last_sequence;
        }
    }

    /// Address batches captured for each triggered event family, preserving manager delivery order.
    std::map<EventKind, std::vector<Address>> addresses_by_kind;
    /// Compact source callback slices captured from event families that retain causal boundaries.
    std::map<EventKind, std::vector<AnalysisEventAddressBatch>> address_batches_by_kind;
    /// Original mutation counts reported by each coalesced event family.
    std::map<EventKind, std::uint64_t> source_event_counts_by_kind;
    /// Last known source sequence for each delivered event family; zero marks a partial batch.
    std::map<EventKind, std::uint64_t> last_sequences_by_kind;
};

/// Captures the initial imported memory set and records any startup function-added callback.
class InitialMemorySetCaptureAnalyzer final : public Analyzer {
public:
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"Initial Memory Set Capture", 10, {EventKind::memory_added, EventKind::function_added}, {}};
    }

    void analyze(AnalysisContext&, std::span<const AnalysisEvent> events, CancellationToken&) override {
        for (const AnalysisEvent& event : events) {
            if (event.kind == EventKind::memory_added) {
                memory_events.push_back(event);
            } else if (event.kind == EventKind::function_added) {
                ++function_added_callbacks;
            }
        }
    }

    std::vector<AnalysisEvent> memory_events;
    std::size_t function_added_callbacks{};
};

/// Cancels from a finalizer to verify the manager observes the live lifecycle token after the callback returns.
class FinalizerCancellationProbeAnalyzer final : public Analyzer {
public:
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"Finalizer Cancellation Probe", 899, {}, {}};
    }

    void analyze(AnalysisContext&, std::span<const AnalysisEvent>, CancellationToken&) override {}

    void analysis_ended(AnalysisContext&, bool cancelled, CancellationToken& cancellation) override {
        invoked = true;
        started_cancelled = cancelled;
        cancellation.cancel();
    }

    bool invoked{};
    bool started_cancelled{};
};

/// Expands seeded provider functions without running unrelated analyzers so the runtime-boundary regression stays local.
class ProviderRangeFlowAnalyzer final : public Analyzer {
public:
    /// Returns the single event contract needed to process provisional PE provider entries.
    /// @return Descriptor that schedules this fixture analyzer after provider functions are seeded.
    [[nodiscard]] AnalyzerDescriptor descriptor() const override {
        return {"Provider Range Flow Fixture", 10, {EventKind::memory_added}, {}};
    }

    /// Decodes each loader-created provider entry and rebuilds its body from committed flow references.
    /// @param context Mutable fixture analysis state containing provider entries and executable bytes.
    /// @param events The imported memory set that starts byte analysis after provider entries already exist.
    /// @param cancellation Cooperative stop token passed through to bounded flow disassembly.
    /// @sideeffects Decodes reachable instructions and refreshes each seeded function's body ranges.
    void analyze(AnalysisContext& context, std::span<const AnalysisEvent> events,
                 CancellationToken& cancellation) override {
        if (events.empty()) {
            return;
        }
        for (const auto& [entry, function] : context.functions()) {
            static_cast<void>(function);
            if (cancellation.is_cancelled()) {
                // Do not publish a partially traversed fixture body after cooperative cancellation.
                return;
            }
            // The manager seeds all provider rows before initial memory dispatch, matching imported Ghidra state;
            // this fixture analyzer expands them without depending on artificial functionAdded callbacks.
            static_cast<void>(context.disassemble_flow(entry, &cancellation));
            static_cast<void>(context.rebuild_function_body(entry));
        }
    }
};

/// Verifies option-disabled analyzers are absent from ordinary callback dispatch, as in Ghidra's scheduler.
TEST(AnalyzerManagerEnablementTest, SkipsDisabledAnalyzerOutsidePhaseCache) {
    auto context = load_shared_fixture("function_body");
    context.options().known_non_returning_functions = false;
    context.options().seed_provider_functions = false;
    ScopedEnvironmentValue phase_cache{"RECODE_ANALYZER_PHASE_CACHE", std::string{"0"}};
    std::size_t callback_count{};

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<CacheDisabledFixtureAnalyzer>(callback_count));
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(result.errors.empty());
    EXPECT_EQ(callback_count, 0U);
}

/// Cancellation requested during finalization marks the analysis result cancelled instead of successful.
TEST(AnalyzerManagerLifecycleTest, PropagatesCancellationRequestedByEndCallback) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    ScopedEnvironmentValue phase_cache{"RECODE_ANALYZER_PHASE_CACHE", std::string{"0"}};
    auto probe = std::make_unique<FinalizerCancellationProbeAnalyzer>();
    auto* probe_view = probe.get();
    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::move(probe));

    const AnalysisResult result = manager.analyze();

    EXPECT_TRUE(probe_view->invoked);
    EXPECT_FALSE(probe_view->started_cancelled);
    EXPECT_TRUE(result.cancelled);
    EXPECT_FALSE(result.completed);
}

/// Ghidra sorts each notification list by priority/name before insertion, even though its execution queue uses FIFO.
TEST(AnalyzerManagerSchedulingTest, OrdersInitialSubscribersByPriorityThenName) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    ScopedEnvironmentValue phase_cache{"RECODE_ANALYZER_PHASE_CACHE", std::string{"0"}};
    std::vector<std::string> order;
    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<SchedulerProbeAnalyzer>(
        AnalyzerDescriptor{"Zulu", 100, {EventKind::memory_added}, {}}, order));
    manager.register_analyzer(std::make_unique<SchedulerProbeAnalyzer>(
        AnalyzerDescriptor{"Alpha", 100, {EventKind::memory_added}, {}}, order));

    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    EXPECT_EQ(order, (std::vector<std::string>{"Alpha", "Zulu"}));
}

/// A later analyzer's new instruction notifications requeue an earlier analyzer without an opt-in priority exception.
TEST(AnalyzerManagerSchedulingTest, RequeuesEarlierPriorityForAddedAndRemovedEvents) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    ScopedEnvironmentValue phase_cache{"RECODE_ANALYZER_PHASE_CACHE", std::string{"0"}};
    std::vector<std::string> order;
    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<SchedulerProbeAnalyzer>(
        AnalyzerDescriptor{"Earlier", 100,
                           {EventKind::code_added, EventKind::function_added, EventKind::function_changed}, {}}, order));
    // Only the producer gets initial memory work; its synthetic code notifications must jump ahead of the tail.
    manager.register_analyzer(std::make_unique<SchedulerProbeAnalyzer>(
        AnalyzerDescriptor{"Producer", 200, {EventKind::memory_added}, {}}, order,
        [](AnalysisContext& state, std::span<const AnalysisEvent>) {
            const Address entry = state.image().optional_header().image_base +
                                  state.image().optional_header().address_of_entry_point;
            sleigh_runtime::Instruction instruction;
            instruction.address = entry;
            instruction.length = 1U;
            instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
            ASSERT_TRUE(state.define_instruction(std::move(instruction)));
            // Use public Listing/function mutations rather than bypassing the context's private event emitter.
            ASSERT_TRUE(state.create_function_placeholder(entry));
            ASSERT_TRUE(state.remove_function(entry));
        }));
    manager.register_analyzer(std::make_unique<SchedulerProbeAnalyzer>(
        AnalyzerDescriptor{"Tail", 300, {EventKind::memory_added}, {}}, order));

    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    EXPECT_EQ(order, (std::vector<std::string>{"Producer", "Earlier", "Earlier removed", "Tail"}));
}

/// Equal-priority callbacks triggered by different event families retain notification order, not alphabetical order.
TEST(AnalyzerManagerSchedulingTest, PreservesFifoAcrossEqualPriorityNotifications) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    ScopedEnvironmentValue phase_cache{"RECODE_ANALYZER_PHASE_CACHE", std::string{"0"}};
    const Address entry = context.image().optional_header().image_base + context.image().optional_header().address_of_entry_point;
    ASSERT_TRUE(context.add_data(DataObject{entry, 1U, "byte"}));
    std::vector<std::string> order;
    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<SchedulerProbeAnalyzer>(
        AnalyzerDescriptor{"Alpha", 100, {EventKind::memory_added}, {}}, order));
    manager.register_analyzer(std::make_unique<SchedulerProbeAnalyzer>(
        AnalyzerDescriptor{"Zulu", 100, {EventKind::data_added}, {}}, order));

    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    EXPECT_EQ(order, (std::vector<std::string>{"Zulu", "Alpha"}));
}

/// BYTE analyzers with one-time support run after the first successful callback, not after later matching events.
TEST(AnalyzerManagerSchedulingTest, RunsOneTimeAnalyzerOnlyOnceAcrossManagerInvocations) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    ScopedEnvironmentValue phase_cache{"RECODE_ANALYZER_PHASE_CACHE", std::string{"0"}};
    const auto executable =
        std::ranges::find_if(context.image().memory_regions(), [](const pe::MemoryRegion& region) {
            // The fixture's loader classifies the first executable block as headers-backed even where no Data exists.
            return region.executable && region.size >= 0x200U;
        });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address first_entry = executable->start + 0xC0U;
    const Address later_entry = executable->start + 0xE0U;
    ASSERT_TRUE(context.create_function_placeholder(first_entry, "initial_one_time_candidate"));
    std::vector<std::string> order;
    AnalyzerDescriptor descriptor{"One-time probe", 100, {EventKind::function_added}, {}};
    descriptor.one_time = true;
    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<SchedulerProbeAnalyzer>(descriptor, order));

    ASSERT_TRUE(manager.analyze().completed);
    ASSERT_EQ(order, (std::vector<std::string>{"One-time probe"}));
    ASSERT_TRUE(context.create_function_placeholder(later_entry, "later_one_time_candidate"));
    ASSERT_TRUE(manager.analyze().completed);
    EXPECT_EQ(order, (std::vector<std::string>{"One-time probe"}));
}

/// A command scheduled later at the same priority must not overtake an analyzer already waiting at that priority.
TEST(AnalyzerManagerSchedulingTest, KeepsExistingCallbackBeforeEqualPriorityDisassembly) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    ScopedEnvironmentValue phase_cache{"RECODE_ANALYZER_PHASE_CACHE", std::string{"0"}};
    const Address entry = context.image().optional_header().image_base + context.image().optional_header().address_of_entry_point;
    std::vector<std::string> order;
    AutoAnalysisManager manager{context};
    // The initial memory callback at priority 100 is queued before the producer can schedule its command.
    manager.register_analyzer(std::make_unique<SchedulerProbeAnalyzer>(
        AnalyzerDescriptor{"Existing", 100, {EventKind::memory_added}, {}}, order,
        [entry](AnalysisContext& state, std::span<const AnalysisEvent>) {
            EXPECT_FALSE(state.instructions().contains(entry));
        }));
    manager.register_analyzer(std::make_unique<SchedulerProbeAnalyzer>(
        AnalyzerDescriptor{"Producer", 10, {EventKind::memory_added}, {}}, order,
        [entry](AnalysisContext& state, std::span<const AnalysisEvent>) {
            state.schedule_disassembly(std::array<Address, 1>{entry}, 100);
        }));

    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    EXPECT_EQ(order, (std::vector<std::string>{"Producer", "Existing"}));
    EXPECT_TRUE(context.instructions().contains(entry));
}

/// Verifies createFunction-style work waits behind callbacks whose priority precedes its queued command.
TEST(AnalyzerManagerSchedulingTest, DefersFunctionCreationUntilItsManagerPriority) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    ScopedEnvironmentValue phase_cache{"RECODE_ANALYZER_PHASE_CACHE", std::string{"0"}};
    const Address entry = context.image().optional_header().image_base +
                          context.image().optional_header().address_of_entry_point + 0x40U;
    ASSERT_EQ(context.function_at(entry), nullptr);

    std::vector<std::string> order;
    bool higher_priority_observer_saw_no_function{};
    bool producer_callback_completed{};
    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<SchedulerProbeAnalyzer>(
        AnalyzerDescriptor{"Deferred Function Producer", 398, {EventKind::memory_added}, {}}, order,
        [entry, &producer_callback_completed](AnalysisContext& state, std::span<const AnalysisEvent>) {
            state.schedule_function_creation(entry);
            EXPECT_TRUE(state.add_reference(Reference{entry + 0x100U, entry + 0x200U, ReferenceKind::data,
                                                      std::nullopt, std::nullopt, FlowOverride::none, true}));
            producer_callback_completed = true;
        }));
    manager.register_analyzer(std::make_unique<SchedulerProbeAnalyzer>(
        AnalyzerDescriptor{"Earlier Function Observer", 302, {EventKind::reference_added}, {}}, order,
        [entry, &producer_callback_completed, &higher_priority_observer_saw_no_function](
            AnalysisContext& state, std::span<const AnalysisEvent>) {
            if (producer_callback_completed && state.function_at(entry) == nullptr) {
                higher_priority_observer_saw_no_function = true;
            }
        }));

    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    const auto producer_position = std::ranges::find(order, "Deferred Function Producer");
    ASSERT_NE(producer_position, order.end());
    const auto observer_position = std::ranges::find(std::next(producer_position), order.end(),
                                                     "Earlier Function Observer");
    EXPECT_NE(observer_position, order.end());
    EXPECT_TRUE(higher_priority_observer_saw_no_function);
    EXPECT_NE(context.function_at(entry), nullptr);
}

/// Commands queued inside a callback precede equally prioritized analyzers queued by that callback's later event flush.
TEST(AnalyzerManagerSchedulingTest, KeepsEarlierDisassemblyBeforeNewEqualPriorityCallback) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    ScopedEnvironmentValue phase_cache{"RECODE_ANALYZER_PHASE_CACHE", std::string{"0"}};
    // Imported pointer/data mutations predate this producer; drain them so the observer really is newly queued.
    AutoAnalysisManager loader_event_drain{context};
    ASSERT_TRUE(loader_event_drain.analyze().completed);
    const Address entry = context.image().optional_header().image_base + context.image().optional_header().address_of_entry_point;
    std::vector<std::string> order;
    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<SchedulerProbeAnalyzer>(
        AnalyzerDescriptor{"Producer", 10, {EventKind::memory_added}, {}}, order,
        [entry](AnalysisContext& state, std::span<const AnalysisEvent>) {
            state.schedule_disassembly(std::array<Address, 1>{entry}, 100);
            // Use untyped mapped code bytes outside the seed instead of overwriting loader-defined PE header data.
            ASSERT_TRUE(state.add_data(DataObject{entry + 0x20U, 1U, "byte"}));
        }));
    manager.register_analyzer(std::make_unique<SchedulerProbeAnalyzer>(
        AnalyzerDescriptor{"New", 100, {EventKind::data_added}, {}}, order,
        [entry](AnalysisContext& state, std::span<const AnalysisEvent>) {
            EXPECT_TRUE(state.instructions().contains(entry));
        }));

    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    EXPECT_EQ(order, (std::vector<std::string>{"Producer", "New"}));
}

/// Verifies imported PE memory is delivered once as a coalesced set without synthetic loader function events.
TEST(AnalyzerManagerInitialInputTest, CoalescesImportedMemoryAndKeepsProviderFunctionsAsInitialState) {
    auto context = load_shared_fixture("body_ranges");
    AutoAnalysisManager manager{context};
    auto capture = std::make_unique<InitialMemorySetCaptureAnalyzer>();
    auto* captured = capture.get();
    manager.register_analyzer(std::move(capture));

    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    ASSERT_EQ(captured->memory_events.size(), 1U);
    EXPECT_EQ(captured->function_added_callbacks, 0U);
    const AnalysisEvent& initial_memory = captured->memory_events.front();
    EXPECT_EQ(initial_memory.source_event_count, 1U);
    EXPECT_EQ(initial_memory.external_memory_ranges.size(), 1U);
    EXPECT_EQ(initial_memory.external_memory_ranges.front().start, 0U);
    EXPECT_EQ(initial_memory.external_memory_ranges.front().end,
              static_cast<Address>(std::numeric_limits<std::uint32_t>::max()));
    ASSERT_EQ(initial_memory.addresses.size(), initial_memory.memory_ranges.size() + 1U);
    EXPECT_EQ(initial_memory.addresses.front(), 0U);
    ASSERT_FALSE(initial_memory.memory_ranges.empty());
    for (std::size_t index = 0U; index < initial_memory.memory_ranges.size(); ++index) {
        EXPECT_EQ(initial_memory.addresses[index + 1U], initial_memory.memory_ranges[index].start);
        if (index > 0U) {
            EXPECT_LT(initial_memory.memory_ranges[index - 1U].end, initial_memory.memory_ranges[index].start);
        }
    }
}

/// Queues one full-range callback for analyzer families that Ghidra seeds through initial reAnalyzeAll().
TEST(AnalyzerManagerInitialInputTest, SchedulesOptedInInitialFullAddressSetCallback) {
    auto context = load_shared_fixture("body_ranges");
    context.options().seed_provider_functions = false;
    ScopedEnvironmentValue phase_cache{"RECODE_ANALYZER_PHASE_CACHE", std::string{"0"}};
    std::vector<AnalysisEvent> received;
    std::vector<std::string> order;
    AnalyzerDescriptor descriptor{"Initial Function Scope Probe", 500, {EventKind::function_added}, {}};
    descriptor.initial_reanalysis_event = EventKind::function_added;

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<SchedulerProbeAnalyzer>(
        descriptor, order,
        [&received](AnalysisContext&, std::span<const AnalysisEvent> events) {
            received.assign(events.begin(), events.end());
        }));

    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    ASSERT_EQ(received.size(), 1U);
    EXPECT_EQ(received.front().kind, EventKind::function_added);
    EXPECT_TRUE(received.front().reanalyze_all_scope);
    ASSERT_FALSE(received.front().memory_ranges.empty());
    ASSERT_EQ(received.front().addresses.size(), received.front().memory_ranges.size());
    for (std::size_t index = 0; index < received.front().memory_ranges.size(); ++index) {
        EXPECT_EQ(received.front().addresses[index], received.front().memory_ranges[index].start);
    }
}

/// Verifies instruction-byte telemetry stays exact as listing records are accepted and duplicate inserts are rejected.
TEST(AnalysisContextInstructionStorageTest, TracksRetainedInstructionByteCountIncrementally) {
    auto context = load_shared_fixture("function_body");
    const auto executable = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                         [](const pe::MemoryRegion& region) {
                                             return region.executable && region.size >= 4U;
                                         });
    ASSERT_NE(executable, context.image().memory_regions().end());

    sleigh_runtime::Instruction first;
    first.address = executable->start;
    first.length = 1U;
    first.bytes = {0x90U};
    ASSERT_TRUE(context.define_instruction(std::move(first)));

    sleigh_runtime::Instruction second;
    second.address = executable->start + 1U;
    second.length = 2U;
    second.bytes = {0x48U, 0x89U};
    ASSERT_TRUE(context.define_instruction(std::move(second)));

    sleigh_runtime::Instruction duplicate;
    duplicate.address = executable->start;
    duplicate.length = 1U;
    duplicate.bytes = {0x90U};
    EXPECT_FALSE(context.define_instruction(std::move(duplicate)));

    std::size_t retained_bytes{};
    for (const auto& [address, record] : context.instructions()) {
        static_cast<void>(address);
        retained_bytes += record.instruction.bytes.size();
    }
    EXPECT_EQ(context.instruction_byte_count(), retained_bytes);
    EXPECT_EQ(context.instruction_byte_count(), 3U);
}


/// P-code indirect targets can be unique-space temporaries whose numeric offsets happen to map inside executable PE
/// memory. The test deliberately maps those offsets into the fixture's code section so only address-space validation
/// can prevent a false direct call/jump edge and the resulting bogus function or no-return evidence.
TEST(AnalysisContextReferenceTest, DoesNotTranslatePcodeUniqueOffsetsIntoDirectFlowTargets) {
    constexpr Address image_base = 0x140000000ULL;
    constexpr std::uint32_t image_size = 0x80000U;
    auto storage = std::make_unique<pe::LoadedPeImage::Storage>();
    storage->coff.machine = pe::Machine::amd64;
    storage->coff.machine_raw = static_cast<std::uint16_t>(pe::Machine::amd64);
    storage->optional.magic = 0x20bU;
    storage->optional.pe32_plus = true;
    storage->optional.image_base = image_base;
    storage->optional.size_of_image = image_size;
    storage->mapped_image.resize(image_size);
    storage->memory_regions.push_back(
        pe::MemoryRegion{"synthetic-executable", image_base, image_size, true, false, true, true, false, std::nullopt});
    storage->memory_region_indices_by_start.push_back(0U);
    AnalysisContext context{pe::LoadedPeImage{std::move(storage)}, "x86-64.sla"};

    // These unique offsets deliberately map to executable RVAs, reproducing the GTA5 collision at RVA 0x75000.
    constexpr pe::Rva call_target_rva = 0x75000U;
    constexpr pe::Rva jump_target_rva = 0x76000U;
    const auto call_target = context.image().rva_to_va(call_target_rva);
    const auto jump_target = context.image().rva_to_va(jump_target_rva);
    ASSERT_TRUE(call_target.has_value());
    ASSERT_TRUE(jump_target.has_value());

    const Address call_source = image_base + 0x1000U;
    sleigh_runtime::Instruction indirect_call;
    indirect_call.address = call_source;
    indirect_call.length = 6U;
    indirect_call.flow = {sleigh_runtime::FlowKind::indirect_call,
                          sleigh_runtime::Varnode{"unique", call_target_rva, 8U}, true, false};
    ASSERT_TRUE(context.define_instruction(std::move(indirect_call)));

    const Address jump_source = image_base + 0x2000U;
    sleigh_runtime::Instruction indirect_jump;
    indirect_jump.address = jump_source;
    indirect_jump.length = 2U;
    indirect_jump.flow = {sleigh_runtime::FlowKind::indirect_branch,
                          sleigh_runtime::Varnode{"unique", jump_target_rva, 8U}, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(indirect_jump)));

    bool invented_call_target{};
    bool invented_jump_target{};
    bool retained_call_fallthrough{};
    for (const auto& reference : context.references()) {
        invented_call_target = invented_call_target ||
                               (reference.source == call_source && reference.target == *call_target &&
                                reference.kind == ReferenceKind::computed_call);
        invented_jump_target = invented_jump_target ||
                               (reference.source == jump_source && reference.target == *jump_target &&
                                reference.kind == ReferenceKind::computed_jump);
        retained_call_fallthrough = retained_call_fallthrough ||
                                    (reference.source == call_source && reference.target == call_source + 6U &&
                                     reference.kind == ReferenceKind::fallthrough);
    }
    EXPECT_FALSE(invented_call_target);
    EXPECT_FALSE(invented_jump_target);
    EXPECT_TRUE(retained_call_fallthrough);
}

/// Verifies candidate provenance names the exact compiled specification retained by the decoder runtime.
TEST(AnalysisContextDecoderIdentity, UsesLoadedSpecificationFingerprint) {
    const auto context = load_shared_fixture("function_body");
    constexpr std::string_view specification_prefix{"sleigh-spec-sha256-v1-"};
    const auto specification = context.decoder_specification_fingerprint();
    ASSERT_TRUE(specification.starts_with(specification_prefix));
    ASSERT_EQ(specification.size(), specification_prefix.size() + 64U);

    const auto expected_identity =
        "sleigh-sla-sha256-v1:" + specification.substr(specification_prefix.size()) + ":pe-machine:" +
        std::to_string(static_cast<std::uint16_t>(context.image().coff_header().machine));
    EXPECT_EQ(context.decoder_identity(), expected_identity);
}

/// Verifies AMD64 chained rows retain their root metadata and a short jump does not absorb unreachable padding.
TEST(AnalysisContextProviderFunctionTest, FoldsChainedRuntimeRowsIntoTheirParent) {
    const auto fixture_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);
    AnalysisContext context{std::move(*image), "x86-64.sla"};
    const auto qsort_entry = find_pdb_function_address(context, "qsort");
    ASSERT_TRUE(qsort_entry.has_value());
    const auto image_base = context.image().optional_header().image_base;
    const auto qsort_rva = static_cast<std::uint32_t>(*qsort_entry - image_base);
    const auto chained_rva = qsort_rva + 0x92U;
    const auto chained = std::find_if(context.image().exception_functions().begin(),
                                      context.image().exception_functions().end(),
                                      [chained_rva](const pe::RuntimeFunction& runtime) {
                                          return runtime.begin_rva == chained_rva;
                                      });
    ASSERT_NE(chained, context.image().exception_functions().end());
    ASSERT_TRUE(chained->chained_function.has_value());
    EXPECT_EQ(chained->chained_function->begin_rva, qsort_rva);

    auto pdb_path = fixture_path;
    pdb_path.replace_extension(".pdb");
    ASSERT_TRUE(std::filesystem::is_regular_file(pdb_path)) << pdb_path.string();
    // Match the report-generation test's all-analyzer profile because discovery passes can alter body ownership.
    auto& options = context.options();
    options.aggressive_instruction_finder = true;
    options.apply_data_archives = true;
    options.ascii_strings = true;
    options.call_convention_id = true;
    options.call_fixup_installer = true;
    options.condense_filler_bytes = true;
    options.constant_propagation = true;
    options.create_address_tables = true;
    options.data_reference = true;
    options.decompiler_parameter_id = true;
    options.decompiler_switch_analysis = true;
    options.demangler_microsoft = true;
    options.disassemble_entry_points = true;
    options.embedded_media = true;
    options.external_entry_references = true;
    options.function_id = true;
    options.function_start_search = true;
    options.non_returning_functions = true;
    options.known_non_returning_functions = true;
    options.discovered_non_returning_functions = true;
    options.pdb_universal = true;
    options.pdb_path = pdb_path;
    options.reference = true;
    options.scalar_operand_references = true;
    options.shared_return_calls = true;
    options.stack = true;
    options.subroutine_references = true;
    options.variadic_function_signature_override = true;
    options.windows_pe_x86_propagate_external_parameters = true;
    options.windows_resource_reference = true;
    options.x86_constant_reference = true;
    options.address_table_alignment = 4U;
    options.address_table_minimum_entries = 2U;
    options.address_table_auto_label = false;
    options.create_stack_parameters = false;
    options.aggressive_minimum_functions = 20U;
    options.ascii_minimum_length = 5U;
    options.ascii_require_null_termination = true;
    options.ascii_end_alignment = 4U;
    options.filler_minimum_length = 1U;
    options.maximum_disassembly_instructions = 200000U;
    options.maximum_events = 300000U;
    const auto at_qsort_offset = [qsort_entry](Address address) { return *qsort_entry + (address - 0x140002200ULL); };
    const auto short_jump = context.decode(at_qsort_offset(0x14000244AULL));
    ASSERT_TRUE(short_jump.has_value()) << short_jump.error().message;
    EXPECT_EQ(short_jump->length, 2U);

    AutoAnalysisManager manager{context};
    manager.register_builtin_analyzers();
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(result.errors.empty());
    ASSERT_TRUE(context.functions().contains(*qsort_entry));
    EXPECT_FALSE(context.functions().contains(at_qsort_offset(0x140002292ULL)));
    EXPECT_FALSE(context.functions().contains(at_qsort_offset(0x140002578ULL)));
    const auto& qsort = context.functions().at(*qsort_entry);
    ASSERT_TRUE(qsort.provider_end.has_value());
    EXPECT_EQ(*qsort.provider_end, at_qsort_offset(0x140002597ULL));
    EXPECT_EQ(qsort.body_ranges,
              (std::vector<AddressRange>{{*qsort_entry, at_qsort_offset(0x14000244BULL)},
                                         {at_qsort_offset(0x140002450ULL), at_qsort_offset(0x140002597ULL)}}));
    EXPECT_FALSE(qsort.body.contains(at_qsort_offset(0x14000244CULL)));

    // The project adapter rebuilds placeholder provider bodies after manager execution; this must not reclaim
    // alignment padding that the branch-driven analysis correctly left outside the function body.
    static_cast<void>(context.rebuild_function_body(*qsort_entry));
    EXPECT_EQ(context.functions().at(*qsort_entry).body_ranges,
              (std::vector<AddressRange>{{*qsort_entry, at_qsort_offset(0x14000244BULL)},
                                         {at_qsort_offset(0x140002450ULL), at_qsort_offset(0x140002597ULL)}}));
    EXPECT_FALSE(context.functions().at(*qsort_entry).body.contains(at_qsort_offset(0x14000244CULL)));
}

/// Uses the PE export label as the primary function name when a caller creates that local entry.
TEST(AnalysisContextFunctionCreationTest, UsesExecutableExportNameForNewFunction) {
    auto context = load_shared_fixture("body_ranges");
    const auto exported = std::ranges::find_if(context.image().exported_symbols(), [](const auto& symbol) {
        return symbol.name == "body_root";
    });
    ASSERT_NE(exported, context.image().exported_symbols().end());
    ASSERT_TRUE(context.create_function(exported->address_va));

    const auto* function = context.function_at(exported->address_va);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->name, "body_root");
    EXPECT_EQ(function->name_source, SymbolSource::imported);
}

/// Verifies unwind-seeded entries inherit PE export labels before analyzer callbacks start.
TEST(AnalysisContextFunctionCreationTest, SeedsProviderFunctionNamesFromPeExports) {
    const auto fixture_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);
    AnalysisContext context{std::move(*image), "x86-64.sla"};
    const auto exported = std::ranges::find_if(context.image().exported_symbols(), [](const auto& symbol) {
        return symbol.name == "abort_path_one";
    });
    ASSERT_NE(exported, context.image().exported_symbols().end());

    AutoAnalysisManager manager{context};
    const AnalysisResult result = manager.analyze();
    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    const Function* function = context.function_at(exported->address_va);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->name, "abort_path_one");
    EXPECT_EQ(function->name_source, SymbolSource::imported);
}

/// Verifies an explicit branch can extend a provider-seeded function body into code beyond its .pdata unwind row.
TEST(AnalysisContextProviderFunctionTest, FollowsBranchTargetsBeyondRuntimeFunctionEnd) {
    auto context = load_shared_fixture("body_ranges");
    const auto exported_root = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "body_root"; });
    ASSERT_NE(exported_root, context.image().exported_symbols().end());
    const Address entry = exported_root->address_va;
    const auto runtime_row = std::find_if(context.image().exception_functions().begin(),
                                          context.image().exception_functions().end(),
                                          [entry](const pe::RuntimeFunction& row) { return row.begin_va == entry; });
    ASSERT_NE(runtime_row, context.image().exception_functions().end());

    // The fixture places MOV at entry and its direct JMP two bytes later, targeting a second executable subsection.
    const auto jump = context.decode(entry + 2U);
    ASSERT_TRUE(jump.has_value()) << jump.error().message;
    ASSERT_EQ(jump->flow.kind, sleigh_runtime::FlowKind::branch);
    ASSERT_TRUE(jump->flow.target.has_value());
    ASSERT_EQ(jump->flow.target->space, "ram");
    const Address cold_entry = jump->flow.target->offset;
    ASSERT_GT(cold_entry, runtime_row->end_va);

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<ProviderRangeFlowAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(result.errors.empty());

    const auto* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    ASSERT_TRUE(function->provider_end.has_value());
    EXPECT_EQ(*function->provider_end, runtime_row->end_va - 1U);
    EXPECT_EQ(function->body_ranges,
              (std::vector<AddressRange>{{entry, entry + 6U}, {cold_entry, cold_entry + 3U}}));
}

/// Verifies provider metadata does not suppress a tail-jump instruction whose own address equals the row end.
TEST(AnalysisContextProviderFunctionTest, FollowsTailJumpBeginningAfterRuntimeFunctionEnd) {
    auto context = load_shared_fixture("body_ranges");
    const auto exported_root = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "body_tail_root"; });
    ASSERT_NE(exported_root, context.image().exported_symbols().end());
    const Address entry = exported_root->address_va;
    const auto runtime_row = std::find_if(context.image().exception_functions().begin(),
                                          context.image().exception_functions().end(),
                                          [entry](const pe::RuntimeFunction& row) { return row.begin_va == entry; });
    ASSERT_NE(runtime_row, context.image().exception_functions().end());

    // The export ends its .pdata row after MOV; the subsequent JMP is reachable only by fall-through.
    const Address jump_address = runtime_row->end_va;
    ASSERT_EQ(jump_address, entry + 2U);
    const auto jump = context.decode(jump_address);
    ASSERT_TRUE(jump.has_value()) << jump.error().message;
    ASSERT_EQ(jump->flow.kind, sleigh_runtime::FlowKind::branch);
    ASSERT_TRUE(jump->flow.target.has_value());
    ASSERT_EQ(jump->flow.target->space, "ram");
    const Address cold_entry = jump->flow.target->offset;
    ASSERT_GT(cold_entry, runtime_row->end_va);

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<ProviderRangeFlowAnalyzer>());
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed);
    EXPECT_TRUE(result.errors.empty());

    const auto* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    ASSERT_TRUE(function->provider_end.has_value());
    EXPECT_EQ(*function->provider_end, jump_address - 1U);
    EXPECT_EQ(function->body_ranges,
              (std::vector<AddressRange>{{entry, jump_address + jump->length - 1U},
                                         {cold_entry, cold_entry + 3U}}));
}

/// Verifies a known no-return import's IAT READ reference does not erase provider-backed computed-call fall-through.
TEST(AnalysisContextProviderFunctionTest, KeepsIatCallFallthroughWithinProviderFunctionBody) {
    auto context = load_shared_fixture("body_ranges");
    const auto exported = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "body_known_noreturn_provider_tail"; });
    ASSERT_NE(exported, context.image().exported_symbols().end());
    const Address entry = exported->address_va;
    const auto runtime_row = std::find_if(
        context.image().exception_functions().begin(), context.image().exception_functions().end(),
        [entry](const pe::RuntimeFunction& row) { return row.begin_va == entry; });
    ASSERT_NE(runtime_row, context.image().exception_functions().end());

    AutoAnalysisManager manager{context};
    manager.register_builtin_analyzers();
    const auto result = manager.analyze();
    ASSERT_TRUE(result.completed) << (result.errors.empty() ? "" : result.errors.front());
    EXPECT_TRUE(result.errors.empty());

    const auto* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    const auto external = std::find_if(context.external_symbols().begin(), context.external_symbols().end(),
                                       [](const ExternalSymbol& symbol) { return symbol.name == "ExitProcess"; });
    ASSERT_NE(external, context.external_symbols().end());
    EXPECT_TRUE(external->no_return);

    const Address call_address = entry + 2U;
    const Address fallthrough = call_address + 6U;
    const auto call = context.decode(call_address);
    ASSERT_TRUE(call.has_value()) << call.error().message;
    EXPECT_EQ(call->flow.kind, sleigh_runtime::FlowKind::indirect_call);
    EXPECT_TRUE(call->flow.has_fallthrough);
    ASSERT_TRUE(function->instruction_starts.contains(fallthrough));
    ASSERT_TRUE(function->body.contains(runtime_row->end_va - 1U));
    EXPECT_EQ(function->body_ranges,
              (std::vector<AddressRange>{{entry, runtime_row->end_va - 1U}}));
}

/// Verifies a later function creation carves a previously followed branch target out of its owner's body.
/// Ghidra's CreateFunctionCmd.subtractBodyFromExisting applies this ownership repair when discovery order is reversed.
TEST(AnalysisContextFunctionCreationTest, LaterFunctionEntryCarvesBranchTargetFromExistingBody) {
    auto context = load_shared_fixture("body_ranges");
    const auto exported_root = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "body_root"; });
    ASSERT_NE(exported_root, context.image().exported_symbols().end());
    const Address owner_entry = exported_root->address_va;

    // The existing root follows an unconditional branch into a separate code subsection without a provider row.
    const auto jump = context.decode(owner_entry + 2U);
    ASSERT_TRUE(jump.has_value()) << jump.error().message;
    ASSERT_TRUE(jump->flow.target.has_value());
    const Address target_entry = jump->flow.target->offset;

    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<ProviderRangeFlowAnalyzer>());
    const auto analysis = manager.analyze();
    ASSERT_TRUE(analysis.completed);
    EXPECT_TRUE(analysis.errors.empty());

    ASSERT_EQ(context.function_at(target_entry), nullptr);
    const Function* owner_before = context.function_at(owner_entry);
    ASSERT_NE(owner_before, nullptr);
    ASSERT_EQ(owner_before->body_ranges,
              (std::vector<AddressRange>{{owner_entry, owner_entry + 6U}, {target_entry, target_entry + 3U}}));

    // Creating the discovered target later must split its exact instruction bytes away from the earlier owner.
    ASSERT_TRUE(context.create_function(target_entry, "body_root_cold"));
    const Function* target_function = context.function_at(target_entry);
    ASSERT_NE(target_function, nullptr);
    ASSERT_EQ(target_function->body_ranges,
              (std::vector<AddressRange>{{target_entry, target_entry + 3U}}));
    const Function* owner_after = context.function_at(owner_entry);
    ASSERT_NE(owner_after, nullptr);
    EXPECT_EQ(owner_after->body_ranges,
              (std::vector<AddressRange>{{owner_entry, owner_entry + 6U}}));
}

/// Verifies call-reachable wrappers without PE unwind rows still include their tail-jump instruction and target.
TEST(AnalysisContextFunctionCreationTest, FollowsCallDiscoveredWrapperTailJump) {
    auto context = load_shared_fixture("body_ranges");
    const auto exported_entry = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "fixture_entry"; });
    ASSERT_NE(exported_entry, context.image().exported_symbols().end());
    const Address entry = exported_entry->address_va;

    // The third direct call is deliberately the only root for this wrapper, mirroring an oracle-discovered helper.
    const auto call = context.decode(entry + 10U);
    ASSERT_TRUE(call.has_value()) << call.error().message;
    ASSERT_EQ(call->flow.kind, sleigh_runtime::FlowKind::call);
    ASSERT_TRUE(call->flow.target.has_value());
    const Address wrapper_entry = call->flow.target->offset;
    EXPECT_FALSE(std::any_of(context.image().exception_functions().begin(),
                             context.image().exception_functions().end(),
                             [wrapper_entry](const pe::RuntimeFunction& row) {
                                 return row.begin_va == wrapper_entry;
                             }));

    // Seed provider functions and decode the caller before creating the no-row target, as production analysis does.
    AutoAnalysisManager manager{context};
    manager.register_analyzer(std::make_unique<ProviderRangeFlowAnalyzer>());
    const auto analysis = manager.analyze();
    ASSERT_TRUE(analysis.completed);
    EXPECT_TRUE(analysis.errors.empty());
    const auto first_instruction = context.decode(wrapper_entry);
    ASSERT_TRUE(first_instruction.has_value()) << first_instruction.error().message;
    ASSERT_EQ(first_instruction->length, 6U);
    ASSERT_EQ(first_instruction->pcode.size(), 1U);
    EXPECT_EQ(first_instruction->pcode.front().opcode, sleigh_runtime::PcodeOpcode::copy);
    ASSERT_TRUE(first_instruction->pcode.front().output.has_value());
    EXPECT_EQ(first_instruction->pcode.front().output->space, "ram");
    const auto tail_jump = context.decode(wrapper_entry + first_instruction->length);
    ASSERT_TRUE(tail_jump.has_value()) << tail_jump.error().message;
    ASSERT_EQ(tail_jump->flow.kind, sleigh_runtime::FlowKind::branch);
    ASSERT_EQ(tail_jump->length, 5U);
    ASSERT_TRUE(tail_jump->flow.target.has_value());
    const auto exported_body_root = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "body_root"; });
    ASSERT_NE(exported_body_root, context.image().exported_symbols().end());
    EXPECT_EQ(tail_jump->flow.target->offset, exported_body_root->address_va);

    ASSERT_TRUE(context.create_function(wrapper_entry, "body_unwindless_root"));
    const auto* function = context.function_at(wrapper_entry);
    ASSERT_NE(function, nullptr);
    EXPECT_FALSE(function->provider_end.has_value());
    EXPECT_FALSE(function->thunk);
    EXPECT_EQ(function->body_ranges, (std::vector<AddressRange>{{wrapper_entry, wrapper_entry + 10U}}));
}

/// Verifies an unused 8-bit register write does not prevent Ghidra-compatible thunk recognition on PE code.
TEST(AnalysisContextFunctionCreationTest, RecognizesThunkWithUnusedByteRegisterWrite) {
    auto context = load_shared_fixture("body_ranges");
    const auto find_export = [&context](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [name](const pe::ExportedSymbol& symbol) { return symbol.name == name; });
    };
    const auto wrapper_export = find_export("body_byte_register_thunk");
    const auto target_export = find_export("body_root");
    ASSERT_NE(wrapper_export, context.image().exported_symbols().end());
    ASSERT_NE(target_export, context.image().exported_symbols().end());
    const Address wrapper_entry = wrapper_export->address_va;
    const Address target_entry = target_export->address_va;

    // This reproduces GTA5 wrappers such as `mov dl, 1; jmp target`: Ghidra tracks byte writes as ignorable flag-like
    // outputs on x64, while native discovery must still resolve the direct jump and preserve the wrapper as a thunk.
    const auto byte_move = context.decode(wrapper_entry);
    ASSERT_TRUE(byte_move.has_value()) << byte_move.error().message;
    ASSERT_EQ(byte_move->pcode.size(), 1U);
    ASSERT_TRUE(byte_move->pcode.front().output.has_value());
    EXPECT_EQ(byte_move->pcode.front().output->space, "register");
    EXPECT_EQ(byte_move->pcode.front().output->size, 1U);

    ASSERT_TRUE(context.create_function(wrapper_entry, "body_byte_register_thunk"));
    const Function* wrapper = context.function_at(wrapper_entry);
    ASSERT_NE(wrapper, nullptr);
    EXPECT_TRUE(wrapper->thunk);
    ASSERT_TRUE(wrapper->thunk_target.has_value());
    EXPECT_EQ(*wrapper->thunk_target, target_entry);
    EXPECT_EQ(wrapper->body_ranges, (std::vector<AddressRange>{{wrapper_entry, wrapper_entry + 6U}}));
    const Function* target = context.function_at(target_entry);
    ASSERT_NE(target, nullptr);
    EXPECT_FALSE(target->thunk);
}

/// Verifies Ghidra follows a direct branch within eight bytes as local flow while testing a multi-instruction thunk.
/// The fixture's JMP lands on a RET, so the byte-register write must not cause the wrapper to be labeled a thunk.
TEST(AnalysisContextFunctionCreationTest, FollowsShortLocalBranchBeforeClassifyingThunk) {
    auto context = load_shared_fixture("body_ranges");
    const auto wrapper_export = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "body_near_local_branch_wrapper"; });
    ASSERT_NE(wrapper_export, context.image().exported_symbols().end());
    const Address entry = wrapper_export->address_va;

    // The short jump is only two bytes from its target; Ghidra follows that local branch and sees the RET instead of
    // treating it as the thunk's final transfer to another function.
    ASSERT_TRUE(context.create_function(entry, "body_near_local_branch_wrapper"));
    const Function* wrapper = context.function_at(entry);
    ASSERT_NE(wrapper, nullptr);
    EXPECT_FALSE(wrapper->thunk);
    EXPECT_FALSE(wrapper->thunk_target.has_value());
    EXPECT_EQ(wrapper->body_ranges, (std::vector<AddressRange>{{entry, entry + 4U}}));
}

/// Verifies Ghidra's initial single-instruction jump shortcut still identifies a thunk when its destination is nearby.
/// This protects the direct-JMP path from the local-branch rule used only after a fall-through instruction.
TEST(AnalysisContextFunctionCreationTest, RecognizesFirstInstructionJumpAsNearThunk) {
    auto context = load_shared_fixture("body_ranges");
    context.options().seed_provider_functions = false;
    const auto caller_export = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "fixture_entry"; });
    ASSERT_NE(caller_export, context.image().exported_symbols().end());
    const auto call = context.decode(caller_export->address_va + 15U);
    ASSERT_TRUE(call.has_value()) << call.error().message;
    ASSERT_TRUE(call->flow.target.has_value());
    const Address entry = call->flow.target->offset;
    const auto jump = context.decode(entry);
    ASSERT_TRUE(jump.has_value()) << jump.error().message;
    ASSERT_TRUE(jump->flow.target.has_value());
    ASSERT_LT(jump->flow.target->offset - entry, 8U);

    ASSERT_TRUE(context.create_function(entry, "provider_owned_wrapper"));
    const Function* wrapper = context.function_at(entry);
    ASSERT_NE(wrapper, nullptr);
    EXPECT_TRUE(wrapper->thunk);
    EXPECT_EQ(wrapper->thunk_target, std::optional<Address>{jump->flow.target->offset});
}

/// Verifies overlap carving can preserve a Ghidra-style one-byte function entry when a later owner starts inside the
/// candidate's first decoded instruction. The placeholder owns the remaining entry byte but claims no partial code unit.
TEST(AnalysisContextFunctionCreationTest, CreatesOneBytePlaceholderWhenOverlapCutsFirstInstruction) {
    auto context = load_shared_fixture("body_ranges");
    context.options().seed_provider_functions = false;
    const auto owner_export = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "body_overlap_owner"; });
    ASSERT_NE(owner_export, context.image().exported_symbols().end());
    const Address owner_entry = owner_export->address_va;
    ASSERT_GT(owner_entry, 0U);
    const Address candidate_entry = owner_entry - 1U;

    // Seed the later owner first, mirroring the provider/body state present when Subroutine References sees the GTA5
    // call target. The candidate begins one byte earlier and decodes across the owner's first instruction.
    ASSERT_TRUE(context.create_function(owner_entry, "body_overlap_owner"));
    const auto overlapping_move = context.decode(candidate_entry);
    ASSERT_TRUE(overlapping_move.has_value()) << overlapping_move.error().message;
    ASSERT_EQ(overlapping_move->length, 5U);
    ASSERT_TRUE(context.create_function(candidate_entry, "body_overlap_candidate"));

    const Function* candidate = context.function_at(candidate_entry);
    ASSERT_NE(candidate, nullptr);
    EXPECT_EQ(candidate->body_ranges, (std::vector<AddressRange>{{candidate_entry, candidate_entry}}));
    EXPECT_TRUE(candidate->instruction_starts.empty());
    EXPECT_FALSE(candidate->thunk);
    const Function* owner = context.function_at(owner_entry);
    ASSERT_NE(owner, nullptr);
    EXPECT_TRUE(owner->instruction_starts.contains(owner_entry));
    const Function* owner_at_entry = context.function_containing(owner_entry);
    ASSERT_NE(owner_at_entry, nullptr);
    EXPECT_EQ(owner_at_entry->entry, owner_entry);
}

/// Verifies Ghidra permits a RAM arithmetic output before a direct tail jump when the thunk has no forbidden register
/// side effects; `AND [global], 0` produces this shape in GTA5 and must not be rejected as a STORE operation.
TEST(AnalysisContextFunctionCreationTest, RecognizesThunkWithInPlaceRamArithmetic) {
    auto context = load_shared_fixture("body_ranges");
    const auto find_export = [&context](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [name](const pe::ExportedSymbol& symbol) { return symbol.name == name; });
    };
    const auto wrapper_export = find_export("body_memory_arithmetic_thunk");
    const auto target_export = find_export("body_root");
    ASSERT_NE(wrapper_export, context.image().exported_symbols().end());
    ASSERT_NE(target_export, context.image().exported_symbols().end());
    const Address wrapper_entry = wrapper_export->address_va;
    const Address target_entry = target_export->address_va;

    const auto memory_and = context.decode(wrapper_entry);
    ASSERT_TRUE(memory_and.has_value()) << memory_and.error().message;
    const auto ram_arithmetic = std::ranges::find_if(memory_and->pcode, [](const sleigh_runtime::PcodeOp& operation) {
        return operation.opcode == sleigh_runtime::PcodeOpcode::int_and && operation.output &&
               operation.output->space == "ram";
    });
    ASSERT_NE(ram_arithmetic, memory_and->pcode.end());

    ASSERT_TRUE(context.create_function(wrapper_entry, "body_memory_arithmetic_thunk"));
    const Function* wrapper = context.function_at(wrapper_entry);
    ASSERT_NE(wrapper, nullptr);
    EXPECT_TRUE(wrapper->thunk);
    EXPECT_EQ(wrapper->thunk_target, std::optional<Address>{target_entry});
    const Function* target = context.function_at(target_entry);
    ASSERT_NE(target, nullptr);
    EXPECT_FALSE(target->thunk);
}

/// Verifies an indirect jump becomes a thunk only when the target RAM slot is resolved by parsed PE import metadata.
/// The adjacent ordinary-data-slot case keeps this exact IAT lookup from turning arbitrary indirect jumps into thunks.
TEST(AnalysisContextFunctionCreationTest, ResolvesImportedIndirectJumpAsExternalThunk) {
    auto context = load_shared_fixture("body_ranges");
    const auto wrapper_export = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "body_import_thunk"; });
    ASSERT_NE(wrapper_export, context.image().exported_symbols().end());
    const Address entry = wrapper_export->address_va;

    const auto imported = std::find_if(context.external_symbols().begin(), context.external_symbols().end(),
                                       [](const ExternalSymbol& symbol) {
                                           return symbol.name == "GetCurrentProcess";
                                       });
    ASSERT_NE(imported, context.external_symbols().end());
    const auto jump = context.decode(entry);
    ASSERT_TRUE(jump.has_value()) << jump.error().message;
    ASSERT_EQ(jump->flow.kind, sleigh_runtime::FlowKind::indirect_branch);
    ASSERT_TRUE(jump->flow.target.has_value());
    EXPECT_EQ(jump->flow.target->space, "ram");
    EXPECT_EQ(jump->flow.target->offset, imported->iat_address);

    ASSERT_TRUE(context.create_function(entry, "body_import_thunk"));
    const Function* thunk = context.function_at(entry);
    ASSERT_NE(thunk, nullptr);
    EXPECT_TRUE(thunk->thunk);
    EXPECT_EQ(thunk->thunk_target, std::optional<Address>{imported->iat_address});
    EXPECT_EQ(thunk->body_ranges, (std::vector<AddressRange>{{entry, entry + jump->length - 1U}}));
    EXPECT_FALSE(context.instructions().contains(imported->iat_address));
}

/// Verifies a known imported indirect destination does not override Ghidra's final register-side-effect check.
/// The MOV defines RCX without a later use, so this two-instruction wrapper must remain ordinary despite its IAT JMP.
TEST(AnalysisContextFunctionCreationTest, RejectsImportedThunkWithUnusedWideRegisterWrite) {
    auto context = load_shared_fixture("body_ranges");
    const auto wrapper_export = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "body_import_jump_with_register_side_effect"; });
    ASSERT_NE(wrapper_export, context.image().exported_symbols().end());
    const Address entry = wrapper_export->address_va;
    const auto first = context.decode(entry);
    ASSERT_TRUE(first.has_value()) << first.error().message;
    ASSERT_EQ(first->pcode.size(), 1U);
    ASSERT_TRUE(first->pcode.front().output.has_value());
    EXPECT_EQ(first->pcode.front().output->space, "register");
    EXPECT_EQ(first->pcode.front().output->size, 8U);

    const auto jump = context.decode(entry + first->length);
    ASSERT_TRUE(jump.has_value()) << jump.error().message;
    ASSERT_EQ(jump->flow.kind, sleigh_runtime::FlowKind::indirect_branch);
    ASSERT_TRUE(jump->flow.target.has_value());
    ASSERT_TRUE(std::ranges::any_of(context.external_symbols(), [&jump](const ExternalSymbol& symbol) {
        return symbol.iat_address == jump->flow.target->offset;
    }));

    // Ghidra resolves the slot but rejects the thunk because the visible RCX write is never consumed. Keeping the
    // wrapper ordinary prevents PE import metadata alone from bypassing its p-code side-effect analysis.
    ASSERT_TRUE(context.create_function(entry, "body_import_jump_with_register_side_effect"));
    const Function* wrapper = context.function_at(entry);
    ASSERT_NE(wrapper, nullptr);
    EXPECT_FALSE(wrapper->thunk);
    EXPECT_FALSE(wrapper->thunk_target.has_value());
    EXPECT_FALSE(context.instructions().contains(jump->flow.target->offset));
}

/// Keeps a RAM operand of an indirect JMP from being mistaken for its code destination during function creation.
/// The matched Ghidra three-analyzer fixture leaves this wrapper ordinary because its pointer slot is not a resolved
/// flow destination; rejecting it as an unresolved local thunk target would lose a valid exported function.
TEST(AnalysisContextFunctionCreationTest, KeepsUnresolvedMemoryIndirectJumpAsOrdinaryFunction) {
    auto context = load_shared_fixture("body_ranges");
    const auto wrapper_export = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "body_indirect_data_jump_wrapper"; });
    ASSERT_NE(wrapper_export, context.image().exported_symbols().end());
    const Address entry = wrapper_export->address_va;

    // Sleigh exposes the RAM slot as BRANCHIND input. That operand is storage; the selected analyzers did not resolve
    // it to a flow, so native creation must not recursively create a function at the slot address.
    const auto decoded = context.decode(entry);
    ASSERT_TRUE(decoded.has_value()) << decoded.error().message;
    ASSERT_EQ(decoded->flow.kind, sleigh_runtime::FlowKind::indirect_branch);
    ASSERT_TRUE(decoded->flow.target.has_value());
    EXPECT_EQ(decoded->flow.target->space, "ram");
    const auto slot_region = context.image().find_memory_region(decoded->flow.target->offset);
    ASSERT_TRUE(slot_region.has_value());
    EXPECT_FALSE(slot_region->executable);

    ASSERT_TRUE(context.create_function(entry, "body_indirect_data_jump_wrapper"));
    const Function* wrapper = context.function_at(entry);
    ASSERT_NE(wrapper, nullptr);
    EXPECT_FALSE(wrapper->thunk);
    EXPECT_EQ(wrapper->thunk_target, std::nullopt);
    EXPECT_EQ(wrapper->body_ranges, (std::vector<AddressRange>{{entry, entry + 5U}}));
    EXPECT_FALSE(context.instructions().contains(decoded->flow.target->offset));
}

/// Verifies a byte-sized flags write cannot hide an uninitialized wide-register input in thunk recognition.
TEST(AnalysisContextFunctionCreationTest, RejectsThunkUsingUninitializedWideRegister) {
    auto context = load_shared_fixture("body_ranges");
    const auto find_export = [&context](std::string_view name) {
        return std::find_if(context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
                            [name](const pe::ExportedSymbol& symbol) { return symbol.name == name; });
    };
    const auto wrapper_export = find_export("body_compare_register_wrapper");
    const auto target_export = find_export("body_root");
    ASSERT_NE(wrapper_export, context.image().exported_symbols().end());
    ASSERT_NE(target_export, context.image().exported_symbols().end());
    const Address wrapper_entry = wrapper_export->address_va;
    const Address target_entry = target_export->address_va;

    // CMP writes one-byte flags, but its ECX input has no definition in the wrapper. Ghidra rejects that unknown
    // dataflow even though byte-sized output registers alone are ignored by its thunk side-effect check.
    const auto comparison = context.decode(wrapper_entry);
    ASSERT_TRUE(comparison.has_value()) << comparison.error().message;
    EXPECT_TRUE(std::ranges::any_of(comparison->pcode, [](const sleigh_runtime::PcodeOp& operation) {
        return std::ranges::any_of(operation.inputs, [](const sleigh_runtime::Varnode& input) {
            return input.space == "register" && input.offset == 8U && input.size == 4U;
        });
    }));

    ASSERT_TRUE(context.create_function(target_entry, "body_root"));
    ASSERT_TRUE(context.create_function(wrapper_entry, "body_compare_register_wrapper"));
    const Function* wrapper = context.function_at(wrapper_entry);
    ASSERT_NE(wrapper, nullptr);
    EXPECT_FALSE(wrapper->thunk);
    EXPECT_FALSE(wrapper->thunk_target.has_value());
    EXPECT_EQ(wrapper->body_ranges, (std::vector<AddressRange>{{wrapper_entry, wrapper_entry + 7U}}));
}

/// Verifies a later flow pass extends a committed body when its previously missing fall-through instruction is decoded.
/// The separate destination function proves the repaired walk still observes FollowFlow's function-entry barrier.
TEST(AnalysisContextFunctionCreationTest, RefreshesBodyAfterLaterFlowDecodesItsFallthroughSuccessor) {
    auto context = load_shared_fixture("body_ranges");
    const auto exported_entry = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "fixture_entry"; });
    ASSERT_NE(exported_entry, context.image().exported_symbols().end());

    // The third call identifies the no-unwind wrapper, whose memory-writing MOV can be committed before its near tail
    // JMP; its RAM output must also keep automatic thunk recognition from discarding that first instruction's effect.
    const auto call = context.decode(exported_entry->address_va + 10U);
    ASSERT_TRUE(call.has_value()) << call.error().message;
    ASSERT_TRUE(call->flow.target.has_value());
    const Address wrapper_entry = call->flow.target->offset;
    const auto first_instruction = context.decode(wrapper_entry);
    ASSERT_TRUE(first_instruction.has_value()) << first_instruction.error().message;
    ASSERT_EQ(first_instruction->length, 6U);
    ASSERT_TRUE(context.define_instruction(*first_instruction));
    ASSERT_TRUE(context.create_function(wrapper_entry, "late_body_wrapper"));
    ASSERT_EQ(context.function_at(wrapper_entry)->body_ranges,
              (std::vector<AddressRange>{{wrapper_entry, wrapper_entry + 5U}}));
    EXPECT_FALSE(context.function_at(wrapper_entry)->thunk);
    EXPECT_FALSE(context.instructions().contains(wrapper_entry + first_instruction->length));

    // Seed the JMP destination as its own function so a correct repair adds the JMP but does not absorb that target.
    const auto tail_jump = context.decode(wrapper_entry + first_instruction->length);
    ASSERT_TRUE(tail_jump.has_value()) << tail_jump.error().message;
    ASSERT_TRUE(tail_jump->flow.target.has_value());
    const Address target_entry = tail_jump->flow.target->offset;
    ASSERT_TRUE(context.create_function(target_entry, "tail_target"));

    // This later traversal inserts the missing successor and refreshes the wrapper body only after flow completion.
    EXPECT_EQ(context.disassemble_flow(wrapper_entry + first_instruction->length), 1U);
    const Function* repaired = context.function_at(wrapper_entry);
    ASSERT_NE(repaired, nullptr);
    EXPECT_TRUE(repaired->instruction_starts.contains(wrapper_entry + first_instruction->length));
    EXPECT_EQ(repaired->body_ranges,
              (std::vector<AddressRange>{{wrapper_entry, wrapper_entry + 10U}}));
    EXPECT_FALSE(repaired->instruction_starts.contains(target_entry));
}

/// Verifies a predecoded thunk retains its complete NOP-and-jump body while the target entry remains excluded.
/// This matches CreateFunctionCmd's complete body handoff to CreateThunkFunctionCmd instead of storing only the head.
TEST(AnalysisContextFunctionCreationTest, PreservesPredecodedThunkWrapperBody) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size >= 0x200U; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address entry = executable->start + 0x40U;
    const Address jump_address = entry + 1U;
    const Address target = entry + 0x40U;
    sleigh_runtime::Instruction leading_nop;
    leading_nop.address = entry;
    leading_nop.length = 1U;
    leading_nop.bytes = {0x90U};
    leading_nop.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction tail_jump;
    tail_jump.address = jump_address;
    tail_jump.length = 2U;
    tail_jump.bytes = {0xEBU, 0x1EU};
    tail_jump.flow = {sleigh_runtime::FlowKind::branch, sleigh_runtime::Varnode{"ram", target, 8U}, false, true};
    sleigh_runtime::Instruction target_return;
    target_return.address = target;
    target_return.length = 1U;
    target_return.bytes = {0xC3U};
    target_return.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};

    ASSERT_TRUE(context.define_instruction(std::move(leading_nop)));
    ASSERT_TRUE(context.define_instruction(std::move(tail_jump)));
    ASSERT_TRUE(context.define_instruction(std::move(target_return)));
    EXPECT_EQ(context.thunk_target(entry), std::optional<Address>{target});
    EXPECT_FALSE(context.is_external_iat_address(target));
    ASSERT_TRUE(context.create_function(target, "thunk_target"));
    ASSERT_TRUE(context.create_function(entry, "thunk_wrapper"));

    const Function* wrapper = context.function_at(entry);
    ASSERT_NE(wrapper, nullptr);
    EXPECT_TRUE(wrapper->thunk);
    EXPECT_EQ(wrapper->thunk_target, std::optional<Address>{target});
    EXPECT_EQ(wrapper->body_ranges, (std::vector<AddressRange>{{entry, jump_address + 1U}}));
    EXPECT_EQ(wrapper->instruction_starts, (std::set<Address>{entry, jump_address}));
    EXPECT_FALSE(wrapper->instruction_starts.contains(target));
}

/// Verifies a late-decoded terminal jump extends an existing thunk placeholder and upgrades its identity.
/// A complete target function row lets the rebuilt flow body stop exactly where Ghidra's thunk body stops.
TEST(AnalysisContextFunctionCreationTest, ReclassifiesThunkAfterLateJumpDecode) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size >= 0x200U; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address entry = executable->start + 0xA0U;
    const Address jump_address = entry + 1U;
    const Address target = entry + 0x40U;
    sleigh_runtime::Instruction leading_nop;
    leading_nop.address = entry;
    leading_nop.length = 1U;
    leading_nop.bytes = {0x90U};
    leading_nop.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    ASSERT_TRUE(context.define_instruction(std::move(leading_nop)));
    ASSERT_TRUE(context.create_function(entry, "late_thunk_wrapper"));
    ASSERT_FALSE(context.function_at(entry)->thunk);

    sleigh_runtime::Instruction tail_jump;
    tail_jump.address = jump_address;
    tail_jump.length = 2U;
    tail_jump.bytes = {0xEBU, 0x1EU};
    tail_jump.flow = {sleigh_runtime::FlowKind::branch, sleigh_runtime::Varnode{"ram", target, 8U}, false, true};
    sleigh_runtime::Instruction target_return;
    target_return.address = target;
    target_return.length = 1U;
    target_return.bytes = {0xC3U};
    target_return.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(tail_jump)));
    ASSERT_TRUE(context.define_instruction(std::move(target_return)));
    ASSERT_TRUE(context.create_function(target, "late_thunk_target"));

    EXPECT_EQ(context.disassemble_flow(jump_address), 0U);
    const Function* wrapper = context.function_at(entry);
    ASSERT_NE(wrapper, nullptr);
    EXPECT_TRUE(wrapper->thunk);
    EXPECT_EQ(wrapper->thunk_target, std::optional<Address>{target});
    EXPECT_EQ(wrapper->body_ranges, (std::vector<AddressRange>{{entry, jump_address + 1U}}));
    EXPECT_EQ(wrapper->instruction_starts, (std::set<Address>{entry, jump_address}));
}

/// Verifies body repair creates a missing local thunk destination before rebuilding its one-byte wrapper placeholder.
/// This mirrors EntryPointAnalyzer's Ghidra fixup path, where resolving the wrapper also promotes its decoded target.
TEST(AnalysisContextFunctionCreationTest, RepairsPlaceholderThunkAndCreatesMissingLocalTarget) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size >= 0x200U; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address entry = executable->start + 0xC0U;
    const Address jump_address = entry + 1U;
    const Address target = entry + 0x40U;
    sleigh_runtime::Instruction leading_nop;
    leading_nop.address = entry;
    leading_nop.length = 1U;
    leading_nop.bytes = {0x90U};
    leading_nop.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    ASSERT_TRUE(context.define_instruction(std::move(leading_nop)));
    ASSERT_TRUE(context.create_function(entry, "placeholder_thunk"));
    ASSERT_EQ(context.function_at(entry)->body_ranges, (std::vector<AddressRange>{{entry, entry}}));

    sleigh_runtime::Instruction tail_jump;
    tail_jump.address = jump_address;
    tail_jump.length = 2U;
    tail_jump.bytes = {0xEBU, 0x3DU};
    tail_jump.flow = {sleigh_runtime::FlowKind::branch, sleigh_runtime::Varnode{"ram", target, 8U}, false, true};
    sleigh_runtime::Instruction target_return;
    target_return.address = target;
    target_return.length = 1U;
    target_return.bytes = {0xC3U};
    target_return.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(tail_jump)));
    ASSERT_TRUE(context.define_instruction(std::move(target_return)));
    ASSERT_FALSE(context.functions().contains(target));

    ASSERT_TRUE(context.rebuild_function_body(entry));

    const Function* wrapper = context.function_at(entry);
    ASSERT_NE(wrapper, nullptr);
    const Function* destination = context.function_at(target);
    ASSERT_NE(destination, nullptr);
    EXPECT_TRUE(wrapper->thunk);
    EXPECT_EQ(wrapper->thunk_target, std::optional<Address>{target});
    EXPECT_EQ(wrapper->body_ranges, (std::vector<AddressRange>{{entry, jump_address + 1U}}));
    EXPECT_EQ(destination->body_ranges, (std::vector<AddressRange>{{target, target}}));
}

/// Verifies decoding a one-byte placeholder does not report a body change when its address set stays identical.
/// Ghidra's CreateFunctionCmd.fixupFunctionBody() returns without a FUNCTION_BODY_CHANGED event when the old and new
/// address sets are equal, even if the Listing gains its first instruction at that address.
TEST(AnalysisContextFunctionCreationTest, DoesNotReportPlaceholderBodyChangeWhenOnlyInstructionEvidenceAppears) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    context.set_materialize_function_body_bytes(false);
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size >= 0x200U; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address entry = executable->start + 0xC0U;
    ASSERT_TRUE(context.create_function_placeholder(entry, "single_byte_placeholder"));
    ASSERT_EQ(context.function_at(entry)->body_ranges, (std::vector<AddressRange>{{entry, entry}}));
    std::vector<EventKind> observed_events;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        observed_events.push_back(mutation.kind);
    });

    sleigh_runtime::Instruction instruction;
    instruction.address = entry;
    instruction.length = 1U;
    instruction.bytes = {0xC3U};
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.rebuild_function_body(entry));

    const Function* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->body_ranges, (std::vector<AddressRange>{{entry, entry}}));
    EXPECT_EQ(function->instruction_starts, (std::set<Address>{entry}));
    EXPECT_EQ(std::count(observed_events.begin(), observed_events.end(), EventKind::function_body_changed), 0);
}

/// Ghidra reports a changed address set through FUNCTION_BODY_CHANGED without also fabricating FUNCTION_CHANGED.
TEST(AnalysisContextFunctionCreationTest, RebuildReportsBodyChangeWithoutGenericFunctionChange) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                         [](const pe::MemoryRegion& region) {
                                             return region.executable && region.size >= 0x200U;
                                         });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start + 0xC0U;
    ASSERT_TRUE(context.create_function_placeholder(entry, "body_event_fixture"));
    std::vector<EventKind> events;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        if (mutation.address == entry) {
            events.push_back(mutation.kind);
        }
    });

    sleigh_runtime::Instruction nop;
    nop.address = entry;
    nop.length = 1U;
    nop.bytes = {0x90U};
    nop.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    ASSERT_TRUE(context.define_instruction(std::move(nop)));
    sleigh_runtime::Instruction ret;
    ret.address = entry + 1U;
    ret.length = 1U;
    ret.bytes = {0xC3U};
    ret.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(ret)));

    ASSERT_TRUE(context.rebuild_function_body(entry));
    EXPECT_EQ(std::count(events.begin(), events.end(), EventKind::function_body_changed), 1);
    EXPECT_EQ(std::count(events.begin(), events.end(), EventKind::function_changed), 0);
}

/// Ghidra subtracts a displaced owner's overlapping body before publishing the rebuilt candidate body's change.
TEST(AnalysisContextFunctionCreationTest, RebuildPublishesCarvedOwnerBodyBeforeCandidateBody) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable = std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                                         [](const pe::MemoryRegion& region) {
                                             return region.executable && region.size >= 0x200U;
                                         });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address candidate_entry = executable->start + 0x80U;
    const Address shared_entry = executable->start + 0xA0U;
    const Address owner_entry = executable->start + 0xC0U;
    sleigh_runtime::Instruction candidate_branch;
    candidate_branch.address = candidate_entry;
    candidate_branch.length = 2U;
    candidate_branch.bytes = {0x74U, 0x1EU};
    candidate_branch.flow = {sleigh_runtime::FlowKind::conditional_branch,
                             sleigh_runtime::Varnode{"ram", shared_entry, 8U}, true, false};
    ASSERT_TRUE(context.define_instruction(std::move(candidate_branch)));

    sleigh_runtime::Instruction candidate_return;
    candidate_return.address = candidate_entry + 2U;
    candidate_return.length = 1U;
    candidate_return.bytes = {0xC3U};
    candidate_return.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(candidate_return)));

    sleigh_runtime::Instruction shared_return;
    shared_return.address = shared_entry;
    shared_return.length = 1U;
    shared_return.bytes = {0xC3U};
    shared_return.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(shared_return)));

    sleigh_runtime::Instruction owner_branch;
    owner_branch.address = owner_entry;
    owner_branch.length = 2U;
    owner_branch.bytes = {0x74U, 0xDEU};
    owner_branch.flow = {sleigh_runtime::FlowKind::conditional_branch,
                         sleigh_runtime::Varnode{"ram", shared_entry, 8U}, true, false};
    ASSERT_TRUE(context.define_instruction(std::move(owner_branch)));

    sleigh_runtime::Instruction owner_return;
    owner_return.address = owner_entry + 2U;
    owner_return.length = 1U;
    owner_return.bytes = {0xC3U};
    owner_return.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(owner_return)));

    ASSERT_TRUE(context.create_function_placeholder(candidate_entry, "candidate_placeholder"));
    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_TRUE(context.function_at(owner_entry)->instruction_starts.contains(shared_entry));

    std::vector<Address> body_change_order;
    context.set_event_observer([&body_change_order](const AnalysisContext&, const AnalysisMutation& mutation) {
        if (mutation.kind == EventKind::function_body_changed) {
            body_change_order.push_back(mutation.address);
        }
    });
    ASSERT_TRUE(context.rebuild_function_body(candidate_entry));

    EXPECT_EQ(body_change_order, (std::vector<Address>{owner_entry, candidate_entry}));
    const Function* owner = context.function_at(owner_entry);
    const Function* candidate = context.function_at(candidate_entry);
    ASSERT_NE(owner, nullptr);
    ASSERT_NE(candidate, nullptr);
    EXPECT_EQ(owner->body_ranges, (std::vector<AddressRange>{{owner_entry, owner_entry + 2U}}));
    EXPECT_EQ(candidate->body_ranges,
              (std::vector<AddressRange>{{candidate_entry, candidate_entry + 2U}, {shared_entry, shared_entry}}));
}

/// Verifies recursive thunk creation does not reject the thunk's own entry as a referring wrapper.
/// The outer provider placeholder supplies the referral chain; Ghidra resolves the nested thunk before checking a
/// normal function body for reclaimed referring entries, so both wrappers must remain separate from the final target.
TEST(AnalysisContextFunctionCreationTest, CreatesNestedThunkFromProviderPlaceholderReferral) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size >= 0x200U; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address outer_entry = executable->start + 0x100U;
    const Address nested_thunk_entry = executable->start + 0x120U;
    const Address final_target_entry = executable->start + 0x140U;
    ASSERT_TRUE(context.create_function_placeholder(outer_entry, "outer_provider_placeholder"));

    sleigh_runtime::Instruction outer_jump;
    outer_jump.address = outer_entry;
    outer_jump.length = 2U;
    outer_jump.bytes = {0xEBU, 0x1EU};
    outer_jump.flow = {sleigh_runtime::FlowKind::branch,
                       sleigh_runtime::Varnode{"ram", nested_thunk_entry, 8U}, false, true};
    sleigh_runtime::Instruction nested_jump;
    nested_jump.address = nested_thunk_entry;
    nested_jump.length = 2U;
    nested_jump.bytes = {0xEBU, 0x1EU};
    nested_jump.flow = {sleigh_runtime::FlowKind::branch,
                        sleigh_runtime::Varnode{"ram", final_target_entry, 8U}, false, true};
    sleigh_runtime::Instruction target_return;
    target_return.address = final_target_entry;
    target_return.length = 1U;
    target_return.bytes = {0xC3U};
    target_return.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};

    ASSERT_TRUE(context.define_instruction(std::move(outer_jump)));
    ASSERT_TRUE(context.define_instruction(std::move(nested_jump)));
    ASSERT_TRUE(context.define_instruction(std::move(target_return)));
    ASSERT_TRUE(context.rebuild_function_body(outer_entry));

    const Function* outer = context.function_at(outer_entry);
    ASSERT_NE(outer, nullptr);
    EXPECT_TRUE(outer->thunk);
    EXPECT_EQ(outer->thunk_target, std::optional<Address>{nested_thunk_entry});
    EXPECT_EQ(outer->body_ranges, (std::vector<AddressRange>{{outer_entry, outer_entry + 1U}}));

    const Function* nested = context.function_at(nested_thunk_entry);
    ASSERT_NE(nested, nullptr);
    EXPECT_TRUE(nested->thunk);
    EXPECT_EQ(nested->thunk_target, std::optional<Address>{final_target_entry});
    EXPECT_EQ(nested->body_ranges,
              (std::vector<AddressRange>{{nested_thunk_entry, nested_thunk_entry + 1U}}));
    EXPECT_NE(context.function_at(final_target_entry), nullptr);
}

/// Verifies a real PE provider placeholder can promote a two-hop thunk chain discovered from machine code.
/// The fixture's root has unwind metadata while both destinations have none, reproducing Ghidra's late body-fixup path.
TEST(AnalysisContextFunctionCreationTest, RepairsPeProviderPlaceholderThroughUnseededThunkChain) {
    auto context = load_shared_fixture("body_ranges");
    std::vector<std::array<Address, 3U>> thunk_chain_roots;
    for (const auto& provider_row : context.image().exception_functions()) {
        const auto root_instruction = context.decode(provider_row.begin_va);
        if (!root_instruction || root_instruction->flow.kind != sleigh_runtime::FlowKind::branch ||
            !root_instruction->flow.target) {
            continue;
        }
        const Address nested_entry = root_instruction->flow.target->offset;
        const auto nested_instruction = context.decode(nested_entry);
        if (!nested_instruction || nested_instruction->flow.kind != sleigh_runtime::FlowKind::branch ||
            !nested_instruction->flow.target) {
            continue;
        }
        const Address final_entry = nested_instruction->flow.target->offset;
        const auto final_instruction = context.decode(final_entry);
        if (final_instruction && final_instruction->flow.kind == sleigh_runtime::FlowKind::return_op) {
            thunk_chain_roots.push_back({provider_row.begin_va, nested_entry, final_entry});
        }
    }
    ASSERT_EQ(thunk_chain_roots.size(), 1U) << "the fixture must contain exactly one provider-backed JMP -> JMP -> RET chain";
    const auto [root_entry, nested_entry, final_entry] = thunk_chain_roots.front();
    ASSERT_TRUE(context.create_function_placeholder(root_entry, "provider_thunk_chain_root"));

    ASSERT_GT(context.disassemble_flow(root_entry), 0U);
    const auto nested_target = context.thunk_target(root_entry);
    ASSERT_TRUE(nested_target.has_value());
    const auto final_target = context.thunk_target(*nested_target);
    ASSERT_TRUE(final_target.has_value());
    EXPECT_EQ(*nested_target, nested_entry);
    EXPECT_EQ(*final_target, final_entry);
    ASSERT_TRUE(context.rebuild_function_body(root_entry));

    const Function* root = context.function_at(root_entry);
    const Function* nested = context.function_at(*nested_target);
    const Function* final = context.function_at(*final_target);
    ASSERT_NE(root, nullptr);
    ASSERT_NE(nested, nullptr);
    ASSERT_NE(final, nullptr);
    EXPECT_TRUE(root->thunk);
    EXPECT_EQ(root->thunk_target, nested_target);
    EXPECT_TRUE(nested->thunk);
    EXPECT_EQ(nested->thunk_target, final_target);
    EXPECT_EQ(root->body_ranges,
              (std::vector<AddressRange>{{root_entry, root_entry +
                                                         context.instructions().at(root_entry).instruction.length - 1U}}));
    EXPECT_EQ(nested->body_ranges,
              (std::vector<AddressRange>{{*nested_target, *nested_target +
                                                            context.instructions().at(*nested_target).instruction.length -
                                                            1U}}));
    EXPECT_EQ(final->body_ranges,
              (std::vector<AddressRange>{{*final_target, *final_target +
                                                           context.instructions().at(*final_target).instruction.length -
                                                           1U}}));
}

/// Verifies provider-placeholder repair snapshots a thunk body's flow before creating its target, preserving a lower
/// shared return block on the wrapper while the later target body is carved to match Ghidra's creation order.
TEST(AnalysisContextFunctionCreationTest, PreservesLowerSharedReturnWhenRepairingNestedThunkPlaceholder) {
    auto context = load_shared_fixture("body_ranges");
    std::vector<std::array<Address, 4U>> thunk_flow_roots;
    for (const auto& provider_row : context.image().exception_functions()) {
        const auto root_instruction = context.decode(provider_row.begin_va);
        if (!root_instruction || root_instruction->flow.kind != sleigh_runtime::FlowKind::branch ||
            !root_instruction->flow.target) {
            continue;
        }
        const Address middle_entry = root_instruction->flow.target->offset;
        const auto middle_instruction = context.decode(middle_entry);
        if (!middle_instruction || middle_instruction->flow.kind != sleigh_runtime::FlowKind::branch ||
            !middle_instruction->flow.target) {
            continue;
        }
        const Address target_entry = middle_instruction->flow.target->offset;
        const auto target_instruction = context.decode(target_entry);
        if (!target_instruction || target_instruction->length == 0U) {
            continue;
        }
        const auto target_tail = context.decode(target_entry + target_instruction->length);
        if (!target_tail || target_tail->flow.kind != sleigh_runtime::FlowKind::branch ||
            !target_tail->flow.target || target_tail->flow.target->offset >= target_entry) {
            continue;
        }
        const Address cold_return_entry = target_tail->flow.target->offset;
        const auto cold_return = context.decode(cold_return_entry);
        if (cold_return && cold_return->flow.kind == sleigh_runtime::FlowKind::return_op) {
            thunk_flow_roots.push_back({provider_row.begin_va, middle_entry, target_entry, cold_return_entry});
        }
    }
    ASSERT_EQ(thunk_flow_roots.size(), 1U)
        << "the fixture must contain exactly one provider-backed JMP -> thunk -> lower RET ownership chain";
    const auto [root_entry, middle_entry, target_entry, cold_return_entry] = thunk_flow_roots.front();
    ASSERT_TRUE(context.create_function_placeholder(root_entry, "provider_thunk_flow_root"));

    ASSERT_GT(context.disassemble_flow(root_entry), 0U);
    ASSERT_TRUE(context.rebuild_function_body(root_entry));

    const Function* root = context.function_at(root_entry);
    const Function* middle = context.function_at(middle_entry);
    const Function* target = context.function_at(target_entry);
    ASSERT_NE(root, nullptr);
    ASSERT_NE(middle, nullptr);
    ASSERT_NE(target, nullptr);
    EXPECT_TRUE(root->thunk);
    EXPECT_EQ(root->thunk_target, std::optional<Address>{middle_entry});
    EXPECT_EQ(root->body_ranges, (std::vector<AddressRange>{{root_entry, cold_return_entry}}));
    EXPECT_TRUE(middle->thunk);
    EXPECT_EQ(middle->thunk_target, std::optional<Address>{target_entry});
    EXPECT_EQ(middle->body_ranges,
              (std::vector<AddressRange>{{middle_entry, middle_entry +
                                                           context.instructions().at(middle_entry).instruction.length -
                                                           1U}}));
    EXPECT_FALSE(target->thunk);
    const Address target_tail_entry = target_entry + context.instructions().at(target_entry).instruction.length;
    const auto target_tail_instruction = context.instructions().find(target_tail_entry);
    ASSERT_NE(target_tail_instruction, context.instructions().end());
    EXPECT_EQ(target->body_ranges,
              (std::vector<AddressRange>{{target_entry, target_tail_entry +
                                                            target_tail_instruction->second.instruction.length -
                                                        1U}}));
}

/// Verifies an ordinary candidate still fails when its followed body contains a referring thunk address.
/// This keeps the circular-body safeguard active while the resolved-thunk path is corrected separately.
TEST(AnalysisContextFunctionCreationTest, RejectsOrdinaryBodyThatReclaimsReferringThunk) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size >= 0x200U; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address candidate_entry = executable->start + 0x100U;
    const Address referring_entry = executable->start + 0x120U;
    const Address fallthrough_return = candidate_entry + 2U;
    sleigh_runtime::Instruction candidate_branch;
    candidate_branch.address = candidate_entry;
    candidate_branch.length = 2U;
    candidate_branch.bytes = {0x75U, 0x1EU};
    candidate_branch.flow = {sleigh_runtime::FlowKind::conditional_branch,
                             sleigh_runtime::Varnode{"ram", referring_entry, 8U}, true, false};
    sleigh_runtime::Instruction candidate_return;
    candidate_return.address = fallthrough_return;
    candidate_return.length = 1U;
    candidate_return.bytes = {0xC3U};
    candidate_return.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    sleigh_runtime::Instruction referring_return;
    referring_return.address = referring_entry;
    referring_return.length = 1U;
    referring_return.bytes = {0xC3U};
    referring_return.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};

    ASSERT_TRUE(context.define_instruction(std::move(candidate_branch)));
    ASSERT_TRUE(context.define_instruction(std::move(candidate_return)));
    ASSERT_TRUE(context.define_instruction(std::move(referring_return)));

    EXPECT_FALSE(context.create_function(candidate_entry, "overlapping_ordinary_candidate", {}, 0U, 0U,
                                          std::vector<Address>{referring_entry}));
    EXPECT_EQ(context.function_at(candidate_entry), nullptr);
}

/// Verifies thunk resolution does not promote an interior address already owned by another function body.
/// Ghidra's CreateThunkFunctionCmd rejects such a referenced address and leaves the wrapper as ordinary code.
TEST(AnalysisContextFunctionCreationTest, DoesNotCreateThunkTargetInsideExistingFunctionBody) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size >= 0x200U; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address owner_entry = executable->start + 0x100U;
    const Address target = owner_entry + 0x20U;
    const Address wrapper_entry = owner_entry + 0x40U;
    sleigh_runtime::Instruction owner_branch;
    owner_branch.address = owner_entry;
    owner_branch.length = 1U;
    owner_branch.bytes = {0x70U};
    owner_branch.flow = {sleigh_runtime::FlowKind::conditional_branch,
                         sleigh_runtime::Varnode{"ram", target, 8U}, true, false};
    sleigh_runtime::Instruction owner_return;
    owner_return.address = target;
    owner_return.length = 1U;
    owner_return.bytes = {0xC3U};
    owner_return.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    sleigh_runtime::Instruction wrapper_jump;
    wrapper_jump.address = wrapper_entry;
    wrapper_jump.length = 2U;
    wrapper_jump.bytes = {0xEBU, 0xDEU};
    wrapper_jump.flow = {sleigh_runtime::FlowKind::branch, sleigh_runtime::Varnode{"ram", target, 8U}, false, true};

    ASSERT_TRUE(context.define_instruction(std::move(owner_branch)));
    ASSERT_TRUE(context.define_instruction(std::move(owner_return)));
    ASSERT_TRUE(context.create_function(owner_entry, "body_owner"));
    const Function* owner_before = context.function_containing(target);
    ASSERT_NE(owner_before, nullptr);
    ASSERT_EQ(owner_before->entry, owner_entry);
    ASSERT_TRUE(context.define_instruction(std::move(wrapper_jump)));

    // The wrapper's direct jump resembles a thunk, but the destination is already part of the owner's body.
    ASSERT_TRUE(context.create_function(wrapper_entry, "interior_target_wrapper"));

    const Function* wrapper = context.function_at(wrapper_entry);
    ASSERT_NE(wrapper, nullptr);
    EXPECT_FALSE(wrapper->thunk);
    EXPECT_EQ(wrapper->thunk_target, std::nullopt);
    EXPECT_EQ(context.function_at(target), nullptr);
    const Function* owner_after = context.function_containing(target);
    ASSERT_NE(owner_after, nullptr);
    EXPECT_EQ(owner_after->entry, owner_entry);
    EXPECT_TRUE(owner_after->instruction_starts.contains(target));
}

/// Verifies a new wrapper can claim a thunk target from a later-starting function body before thunk resolution.
/// Ghidra subtracts the wrapper candidate interval from later owners before creating the referenced function, so this
/// case must promote the target while the existing-owner test above continues to protect bytes before the wrapper.
TEST(AnalysisContextFunctionCreationTest, CreatesThunkTargetReleasedFromLaterFunctionBody) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size >= 0x200U; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address wrapper_entry = executable->start + 0x80U;
    const Address target_entry = executable->start + 0x100U;
    const Address owner_entry = executable->start + 0x180U;
    sleigh_runtime::Instruction wrapper_jump;
    wrapper_jump.address = wrapper_entry;
    wrapper_jump.length = 2U;
    wrapper_jump.bytes = {0xEBU, 0x7EU};
    wrapper_jump.flow = {sleigh_runtime::FlowKind::branch,
                         sleigh_runtime::Varnode{"ram", target_entry, 8U}, false, true};
    sleigh_runtime::Instruction target_return;
    target_return.address = target_entry;
    target_return.length = 1U;
    target_return.bytes = {0xC3U};
    target_return.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    sleigh_runtime::Instruction owner_branch;
    owner_branch.address = owner_entry;
    owner_branch.length = 2U;
    owner_branch.bytes = {0x75U, 0x00U};
    owner_branch.flow = {sleigh_runtime::FlowKind::conditional_branch,
                         sleigh_runtime::Varnode{"ram", target_entry, 8U}, true, false};
    sleigh_runtime::Instruction owner_return;
    owner_return.address = owner_entry + 2U;
    owner_return.length = 1U;
    owner_return.bytes = {0xC3U};
    owner_return.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};

    ASSERT_TRUE(context.define_instruction(std::move(wrapper_jump)));
    ASSERT_TRUE(context.define_instruction(std::move(target_return)));
    ASSERT_TRUE(context.define_instruction(std::move(owner_branch)));
    ASSERT_TRUE(context.define_instruction(std::move(owner_return)));
    ASSERT_TRUE(context.create_function(owner_entry, "later_body_owner"));
    ASSERT_EQ(context.function_containing(target_entry)->entry, owner_entry);

    // The candidate starts before its target and owner, so Ghidra's overlap interval releases the target before the
    // referenced function is created by thunk resolution.
    ASSERT_TRUE(context.create_function(wrapper_entry, "thunk_wrapper"));

    const Function* wrapper = context.function_at(wrapper_entry);
    ASSERT_NE(wrapper, nullptr);
    EXPECT_TRUE(wrapper->thunk);
    EXPECT_EQ(wrapper->thunk_target, std::optional<Address>{target_entry});
    EXPECT_EQ(wrapper->body_ranges, (std::vector<AddressRange>{{wrapper_entry, wrapper_entry + 1U}}));
    const Function* target = context.function_at(target_entry);
    ASSERT_NE(target, nullptr);
    EXPECT_EQ(target->body_ranges, (std::vector<AddressRange>{{target_entry, target_entry}}));
    const Function* owner = context.function_at(owner_entry);
    ASSERT_NE(owner, nullptr);
    EXPECT_EQ(owner->body_ranges, (std::vector<AddressRange>{{owner_entry, owner_entry + 2U}}));
}

/// Verifies removing a temporary entry barrier reclaims an already decoded fall-through instruction for its caller.
/// This covers body extensions whose target instruction finished expansion before the competing entry disappears.
TEST(AnalysisContextFunctionCreationTest, RefreshesBodyAfterRemovingFallthroughFunctionEntry) {
    auto context = load_shared_fixture("body_ranges");
    const auto existing_target = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "body_root"; });
    ASSERT_NE(existing_target, context.image().exported_symbols().end());
    // Ghidra's snapshot already has this explicit jump destination as a function before the temporary boundary is
    // inserted, so seed that ordering instead of asking thunk repair to split an owner that has not been discovered.
    ASSERT_TRUE(context.create_function(existing_target->address_va, "existing_jump_target"));
    const auto exported_entry = std::find_if(
        context.image().exported_symbols().begin(), context.image().exported_symbols().end(),
        [](const pe::ExportedSymbol& symbol) { return symbol.name == "fixture_entry"; });
    ASSERT_NE(exported_entry, context.image().exported_symbols().end());
    const auto call = context.decode(exported_entry->address_va + 10U);
    ASSERT_TRUE(call.has_value()) << call.error().message;
    ASSERT_TRUE(call->flow.target.has_value());
    const Address wrapper_entry = call->flow.target->offset;
    const auto first_instruction = context.decode(wrapper_entry);
    ASSERT_TRUE(first_instruction.has_value()) << first_instruction.error().message;
    ASSERT_TRUE(context.define_instruction(*first_instruction));
    ASSERT_TRUE(context.create_function(wrapper_entry, "late_body_wrapper"));
    ASSERT_EQ(context.function_at(wrapper_entry)->body_ranges,
              (std::vector<AddressRange>{{wrapper_entry, wrapper_entry + 5U}}));

    const Address boundary_entry = wrapper_entry + first_instruction->length;
    // Creating a function at the missing successor makes it a FollowFlow barrier and carves it from the caller body.
    ASSERT_TRUE(context.create_function(boundary_entry, "temporary_boundary"));
    ASSERT_NE(context.function_at(boundary_entry), nullptr);
    const Function* blocked = context.function_at(wrapper_entry);
    ASSERT_NE(blocked, nullptr);
    ASSERT_FALSE(blocked->body_ranges.empty());
    EXPECT_EQ(blocked->body_ranges.front(), (AddressRange{wrapper_entry, wrapper_entry + 5U}));
    EXPECT_FALSE(blocked->instruction_starts.contains(boundary_entry));

    // The target instruction is already flow-expanded, so removing its entry can safely trigger immediate repair.
    ASSERT_TRUE(context.instructions().at(boundary_entry).flow_expanded);
    ASSERT_TRUE(context.remove_function(boundary_entry));
    const Function* repaired = context.function_at(wrapper_entry);
    ASSERT_NE(repaired, nullptr);
    EXPECT_TRUE(repaired->instruction_starts.contains(boundary_entry));
    EXPECT_EQ(repaired->body_ranges,
              (std::vector<AddressRange>{{wrapper_entry, wrapper_entry + 10U}}));
}

/// Verifies one-instruction indirect jumps through known IAT slots are recognized as thunks without decoding the
/// non-executable import slot as a local function body.
TEST(AnalysisContextFunctionCreationTest, RecognizesImportedJumpStubsAsThunks) {
    const auto fixture_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);
    AnalysisContext context{std::move(*image), "x86-64.sla"};

    constexpr std::array<std::string_view, 3> import_stubs{
        "__acrt_FlsGetValue", "__acrt_FlsSetValue", "__acrt_InitializeCriticalSectionEx"};
    for (const auto name : import_stubs) {
        const auto entry_value = find_pdb_function_address(context, name);
        ASSERT_TRUE(entry_value.has_value()) << name;
        const Address entry = *entry_value;
        // The PE import table resolves each slot to an external API, so Ghidra treats the local jump as a thunk while
        // keeping the external slot out of local function creation.
        ASSERT_TRUE(std::any_of(context.external_symbols().begin(), context.external_symbols().end(),
                                [&](const ExternalSymbol& symbol) {
                                    return symbol.name == name.substr(std::string_view{"__acrt_"}.size());
                                })) << name;
        const auto* incoming = context.reference_indices_to(entry);
        ASSERT_TRUE(incoming == nullptr || incoming->empty())
            << "this direct-create test has no inbound Listing reference, so Ghidra has no dynamic primary symbol";
        EXPECT_EQ(std::ranges::find(context.symbols(), entry, &SymbolRecord::address), context.symbols().end())
            << "the fixture entry must not have an existing primary label";
        std::vector<std::pair<EventKind, bool>> function_symbol_events;
        context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
            if (mutation.address == entry &&
                (mutation.kind == EventKind::symbol_added || mutation.kind == EventKind::function_added)) {
                function_symbol_events.emplace_back(mutation.kind, mutation.removed);
            }
        });
        ASSERT_TRUE(context.create_function(entry, std::string{name})) << name;
        context.set_event_observer({});
        EXPECT_EQ(function_symbol_events,
                  (std::vector<std::pair<EventKind, bool>>{{EventKind::symbol_added, false},
                                                           {EventKind::function_added, false}})) << name;
        const auto* function = context.function_at(entry);
        ASSERT_NE(function, nullptr) << name;
        EXPECT_EQ(function->name, name);
        EXPECT_TRUE(function->thunk) << name;
        EXPECT_TRUE(function->thunk_target.has_value()) << name;
        EXPECT_TRUE(context.is_external_iat_address(*function->thunk_target)) << name;
        const auto external_function = std::ranges::find_if(
            context.external_symbols(), [&](const ExternalSymbol& symbol) {
                return symbol.iat_address == *function->thunk_target;
            });
        ASSERT_NE(external_function, context.external_symbols().end()) << name;
        EXPECT_TRUE(external_function->function) << name;
        EXPECT_NE(external_function->external_space_address, 0U) << name;
        EXPECT_EQ(function->instruction_starts.size(), 1U) << name;
        ASSERT_EQ(function->body_ranges.size(), 1U) << name;
        EXPECT_EQ(function->body_ranges.front(), (AddressRange{entry, entry + 6U})) << name;
    }
}

/// Verifies a referenced memory address has Ghidra's dynamic primary symbol and emits its cleanup before function
/// symbol creation.
TEST(AnalysisContextFunctionCreationTest, RemovesDynamicPrimarySymbolWhenCreatingReferencedFunction) {
    const auto fixture_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);
    AnalysisContext context{std::move(*image), "x86-64.sla"};

    constexpr Address entry = 0x140003C8CULL;
    const auto executable = std::find_if(
        context.image().memory_regions().begin(), context.image().memory_regions().end(),
        [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address reference_source = executable->start + 0x600U;
    ASSERT_NE(reference_source, entry);
    ASSERT_TRUE(context.add_reference(Reference{reference_source, entry, ReferenceKind::unconditional_call,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));
    const auto* incoming = context.reference_indices_to(entry);
    ASSERT_NE(incoming, nullptr);
    ASSERT_FALSE(incoming->empty());

    std::vector<std::pair<EventKind, bool>> function_symbol_events;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        if (mutation.address == entry &&
            (mutation.kind == EventKind::symbol_added || mutation.kind == EventKind::function_added)) {
            function_symbol_events.emplace_back(mutation.kind, mutation.removed);
        }
    });
    ASSERT_TRUE(context.create_function(entry));
    context.set_event_observer({});

    EXPECT_EQ(function_symbol_events,
              (std::vector<std::pair<EventKind, bool>>{{EventKind::symbol_added, true},
                                                       {EventKind::symbol_added, false},
                                                       {EventKind::function_added, false}}));
}

/// Matches Ghidra's function-symbol and thunk-rename mutation order for an unnamed imported jump stub.
TEST(AnalysisContextFunctionCreationTest, PublishesThunkNameChangeBetweenSymbolAndFunctionCreation) {
    const auto fixture_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);
    AnalysisContext context{std::move(*image), "x86-64.sla"};

    const auto imported = std::ranges::find(context.external_symbols(), std::string_view{"FlsGetValue"},
                                            &ExternalSymbol::name);
    ASSERT_NE(imported, context.external_symbols().end());
    std::optional<Address> thunk_entry;
    for (const auto& region : context.image().memory_regions()) {
        if (!region.executable)
            continue;
        const auto bytes = context.image().read_memory(region.start, region.size);
        if (!bytes)
            continue;
        for (std::size_t offset = 0; offset < bytes->size(); ++offset) {
            if ((*bytes)[offset] != 0xFFU)
                continue;
            const auto decoded = context.decode(region.start + offset);
            if (decoded && decoded->flow.kind == sleigh_runtime::FlowKind::indirect_branch &&
                decoded->flow.target && decoded->flow.target->offset == imported->iat_address) {
                thunk_entry = region.start + offset;
                break;
            }
        }
        if (thunk_entry)
            break;
    }
    ASSERT_TRUE(thunk_entry.has_value());
    const Address entry = *thunk_entry;
    const auto* incoming = context.reference_indices_to(entry);
    ASSERT_TRUE(incoming == nullptr || incoming->empty());
    ASSERT_EQ(std::ranges::find(context.symbols(), entry, &SymbolRecord::address), context.symbols().end());
    std::vector<std::pair<EventKind, bool>> function_symbol_events;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        if (mutation.address == entry &&
            (mutation.kind == EventKind::symbol_added || mutation.kind == EventKind::function_name_changed ||
             mutation.kind == EventKind::function_added)) {
            function_symbol_events.emplace_back(mutation.kind, mutation.removed);
        }
    });

    ASSERT_TRUE(context.create_function(entry));
    context.set_event_observer({});
    EXPECT_EQ(function_symbol_events,
              (std::vector<std::pair<EventKind, bool>>{{EventKind::symbol_added, false},
                                                       {EventKind::function_name_changed, false},
                                                       {EventKind::function_added, false}}));
    const Function* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    EXPECT_TRUE(function->thunk);
    EXPECT_EQ(function->name, "FlsGetValue");
}

/// Matches Ghidra's unconditional SYMBOL_RENAMED callback for a thunk whose explicit export name stays unchanged.
TEST(AnalysisContextFunctionCreationTest, PublishesThunkRenameEventForUnchangedExportName) {
    const auto fixture_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);
    AnalysisContext context{std::move(*image), "x86-64.sla"};

    const auto entry_value = find_pdb_function_address(context, "snapshot_kernel_api_tail");
    ASSERT_TRUE(entry_value.has_value());
    const Address entry = *entry_value;
    const std::size_t named_functions_before = context.artifact_statistics().named_functions;
    std::vector<std::pair<EventKind, bool>> function_symbol_events;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        if (mutation.address == entry &&
            (mutation.kind == EventKind::symbol_added || mutation.kind == EventKind::function_name_changed ||
             mutation.kind == EventKind::function_added)) {
            function_symbol_events.emplace_back(mutation.kind, mutation.removed);
        }
    });

    ASSERT_TRUE(context.create_function(entry));
    context.set_event_observer({});

    EXPECT_EQ(function_symbol_events,
              (std::vector<std::pair<EventKind, bool>>{{EventKind::symbol_added, true},
                                                       {EventKind::symbol_added, false},
                                                       {EventKind::function_name_changed, false},
                                                       {EventKind::function_added, false}}));
    const Function* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    EXPECT_TRUE(function->thunk);
    EXPECT_EQ(function->name, "snapshot_kernel_api_tail");
    EXPECT_EQ(function->name_source, SymbolSource::imported);
    ASSERT_TRUE(function->thunk_target.has_value());
    EXPECT_TRUE(context.is_external_iat_address(*function->thunk_target));
    EXPECT_EQ(context.artifact_statistics().named_functions, named_functions_before + 1U);
}

/// Reproduces the Subroutine References trace mismatch at 0x1400015C0: Ghidra clears an imported thunk label when it
/// is identical to the referenced function name, then publishes the dynamic default-name transition.
TEST(AnalysisContextFunctionCreationTest, ClearsImportedThunkNameWhenItMatchesItsTarget) {
    const auto fixture_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);
    AnalysisContext context{std::move(*image), "x86-64.sla"};

    constexpr Address entry = 0x1400015C0ULL;
    ASSERT_GT(context.disassemble_flow(entry), 0U);
    const auto target = context.thunk_target(entry);
    ASSERT_TRUE(target.has_value());
    const auto imported_function = std::ranges::find_if(
        context.external_symbols(), [target](const ExternalSymbol& symbol) {
            return symbol.iat_address == *target;
        });
    ASSERT_NE(imported_function, context.external_symbols().end());
    ASSERT_FALSE(imported_function->name.empty());
    const auto* incoming = context.reference_indices_to(entry);
    ASSERT_TRUE(incoming == nullptr || incoming->empty());
    ASSERT_EQ(std::ranges::find(context.symbols(), entry, &SymbolRecord::address), context.symbols().end());

    const std::size_t named_functions_before = context.artifact_statistics().named_functions;
    std::vector<std::pair<EventKind, bool>> function_symbol_events;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        if (mutation.address == entry &&
            (mutation.kind == EventKind::symbol_added || mutation.kind == EventKind::function_name_changed ||
             mutation.kind == EventKind::function_added)) {
            function_symbol_events.emplace_back(mutation.kind, mutation.removed);
        }
    });

    ASSERT_TRUE(context.create_function(entry, imported_function->name, "test-matching-thunk-name", 0U, 0U, {},
                                        SymbolSource::imported));
    context.set_event_observer({});

    EXPECT_EQ(function_symbol_events,
              (std::vector<std::pair<EventKind, bool>>{{EventKind::symbol_added, false},
                                                       {EventKind::function_name_changed, false},
                                                       {EventKind::function_added, false}}));
    const Function* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    EXPECT_TRUE(function->thunk);
    EXPECT_EQ(function->name, imported_function->name);
    EXPECT_EQ(function->name_source, SymbolSource::default_source);
    EXPECT_EQ(context.artifact_statistics().named_functions, named_functions_before);
}

/// Verifies body repair gives a default-named thunk the imported target name that Ghidra exposes dynamically.
TEST(AnalysisContextFunctionCreationTest, RenamesDefaultThunkToImportedFunctionNameAfterBodyRepair) {
    const auto fixture_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);
    AnalysisContext context{std::move(*image), "x86-64.sla"};

    // In the Ghidra 12.3 integration trace, EntryPointAnalyzer repairs this loader placeholder and resolves its IAT
    // jump to the imported `_guard_dispatch_icall` function. FunctionSymbol.doGetName() then exposes that target name.
    const auto wrapper_address = find_pdb_function_address(context, "_guard_dispatch_icall");
    ASSERT_TRUE(wrapper_address.has_value());
    const Address wrapper_entry = *wrapper_address;
    const auto imported_function = std::ranges::find_if(context.functions(), [](const auto& item) {
        return item.second.name == "_guard_dispatch_icall";
    });
    ASSERT_NE(imported_function, context.functions().end());
    const Address imported_function_entry = imported_function->first;
    const Function* imported = context.function_at(imported_function_entry);
    ASSERT_NE(imported, nullptr);
    EXPECT_EQ(imported->name, "_guard_dispatch_icall");
    EXPECT_EQ(imported->name_source, SymbolSource::imported);
    ASSERT_TRUE(context.create_function_placeholder(wrapper_entry));

    ASSERT_GT(context.disassemble_flow(wrapper_entry), 0U);
    static_cast<void>(context.rebuild_function_body(wrapper_entry));

    const Function* wrapper = context.function_at(wrapper_entry);
    ASSERT_NE(wrapper, nullptr);
    EXPECT_TRUE(wrapper->thunk);
    EXPECT_EQ(wrapper->thunk_target, std::optional<Address>{imported_function_entry});
    EXPECT_EQ(wrapper->name, imported->name);
    EXPECT_EQ(wrapper->name_source, SymbolSource::default_source);
}

/// Verifies that executable-section IAT slots remain undecoded while an indirect call retains its default memory ref.
/// The synthetic PE deliberately marks its import slot executable because packed binaries can store import metadata
/// in code sections; the indirect call target stays unresolved while its memory operand names the IAT slot.
TEST(AnalysisContextDisassemblyTest, DoesNotExposeRepStringLoopsAsConditionalFlow) {
    const auto fixture_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);
    AnalysisContext context{std::move(*image), "x86-64.sla"};
    context.options().seed_provider_functions = false;

    for (const auto name : {"memset_repstos", "memcpy_repmovs"}) {
        const auto entry = find_pdb_function_address(context, name);
        ASSERT_TRUE(entry.has_value()) << name;
        static_cast<void>(context.disassemble_flow(*entry));
    }
    std::size_t repeat_instructions = 0U;
    for (const auto& [address, decoded] : context.instructions()) {
        const auto& instruction = decoded.instruction;
        const auto& bytes = instruction.bytes;
        if (bytes.empty() || (bytes.front() != 0xF3U && !(bytes.size() > 1U && bytes[0] == 0x66U && bytes[1] == 0xF3U)))
            continue;
        if (std::ranges::find(bytes, std::uint8_t{0xA4U}) == bytes.end() &&
            std::ranges::find(bytes, std::uint8_t{0xA5U}) == bytes.end() &&
            std::ranges::find(bytes, std::uint8_t{0xAAU}) == bytes.end() &&
            std::ranges::find(bytes, std::uint8_t{0xABU}) == bytes.end())
            continue;
        ++repeat_instructions;
        EXPECT_EQ(instruction.flow.kind, sleigh_runtime::FlowKind::none) << std::format("{:#x}", address);
        EXPECT_FALSE(instruction.flow.target.has_value()) << std::format("{:#x}", address);
    }
    EXPECT_GE(repeat_instructions, 2U);
}

TEST(AnalysisContextDisassemblyTest, KeepsImportOperandReferencesWithoutDecodingImportSlots) {
    constexpr Address image_base = 0x140000000ULL;
    constexpr std::uint32_t image_size = 0x4000U;
    constexpr std::uint32_t jump_source_rva = 0x1000U;
    constexpr std::uint32_t call_source_rva = 0x1010U;
    constexpr std::uint32_t iat_slot_rva = 0x2000U;
    constexpr Address jump_source = image_base + jump_source_rva;
    constexpr Address call_source = image_base + call_source_rva;
    constexpr Address iat_address = image_base + iat_slot_rva;

    auto storage = std::make_unique<pe::LoadedPeImage::Storage>();
    storage->coff.machine = pe::Machine::amd64;
    storage->coff.machine_raw = static_cast<std::uint16_t>(pe::Machine::amd64);
    storage->optional.magic = 0x20bU;
    storage->optional.pe32_plus = true;
    storage->optional.image_base = image_base;
    storage->optional.size_of_image = image_size;
    storage->mapped_image.resize(image_size);
    storage->memory_regions.push_back(pe::MemoryRegion{"executable-with-import-slots", image_base, image_size, true,
                                                       false, true, true, false, std::nullopt});
    storage->memory_region_indices_by_start.push_back(0U);

    // Each RIP-relative instruction names the same imported slot; the signed displacements are positive and fit in
    // these fixed test bytes, while the return after the call proves local fall-through remains traversable.
    const std::array<pe::Byte, 6> indirect_jump{0xffU, 0x25U, 0xfaU, 0x0fU, 0x00U, 0x00U};
    const std::array<pe::Byte, 6> indirect_call{0xffU, 0x15U, 0xeaU, 0x0fU, 0x00U, 0x00U};
    std::copy(indirect_jump.begin(), indirect_jump.end(), storage->mapped_image.begin() + jump_source_rva);
    storage->mapped_image[call_source_rva + indirect_call.size()] = 0xc3U;

    pe::ImportDescriptor descriptor;
    descriptor.dll_name = "kernel32.dll";
    pe::ImportedSymbol imported_symbol;
    imported_symbol.name = "GetCurrentProcess";
    imported_symbol.iat_slot_rva = iat_slot_rva;
    imported_symbol.iat_slot_va = iat_address;
    descriptor.symbols.push_back(std::move(imported_symbol));
    storage->imports.push_back(std::move(descriptor));

    AnalysisContext context{pe::LoadedPeImage{std::move(storage)}, "x86-64.sla"};
    // Model a normal unresolved CALLIND target separately from its explicit memory operand. Ghidra's CodeManager adds
    // a default READ reference to the IAT cell but must not turn that cell into a local call destination.
    sleigh_runtime::Instruction import_call;
    import_call.address = call_source;
    import_call.length = static_cast<std::uint32_t>(indirect_call.size());
    import_call.bytes.assign(indirect_call.begin(), indirect_call.end());
    import_call.flow = {sleigh_runtime::FlowKind::indirect_call,
                        std::optional{sleigh_runtime::Varnode{"unique", 0x100U, 8U}}, true, false};
    import_call.operands.push_back(
        sleigh_runtime::Operand{"qword ptr [IAT]", sleigh_runtime::OperandKind::memory, iat_address});
    ASSERT_TRUE(context.define_instruction(std::move(import_call)));
    ASSERT_TRUE(context.is_external_iat_address(iat_address));
    ASSERT_EQ(context.disassemble_flow(jump_source), 1U);
    ASSERT_EQ(context.disassemble_flow(call_source), 1U);

    const auto& jump_target = context.instructions().at(jump_source).instruction.flow.target;
    const auto& call_target = context.instructions().at(call_source).instruction.flow.target;
    ASSERT_TRUE(jump_target.has_value());
    ASSERT_TRUE(call_target.has_value());
    EXPECT_EQ(jump_target->offset, iat_address);
    EXPECT_EQ(call_target->offset, 0x100U);
    EXPECT_FALSE(context.instructions().contains(iat_address));
    EXPECT_FALSE(context.functions().contains(iat_address));
    const auto reference = std::ranges::find_if(context.references(), [&](const Reference& candidate) {
        return candidate.source == call_source && candidate.target == iat_address;
    });
    ASSERT_NE(reference, context.references().end());
    EXPECT_EQ(reference->kind, ReferenceKind::data);
    EXPECT_EQ(reference->operand_index, std::optional<std::size_t>{0U});
    EXPECT_EQ(reference->access, ReferenceAccess::read);

    // Ghidra distinguishes a pointer cell used as an indirect branch destination from a call's ordinary memory
    // read. CodeManager preserves the INDIRECTION RefType for BRANCHIND operands even when the IAT cell is not a
    // decoded local flow destination.
    const auto jump_reference = std::ranges::find_if(context.references(), [&](const Reference& candidate) {
        return candidate.source == jump_source && candidate.target == iat_address;
    });
    ASSERT_NE(jump_reference, context.references().end());
    EXPECT_EQ(jump_reference->kind, ReferenceKind::indirection);
    EXPECT_EQ(jump_reference->operand_index, std::optional<std::size_t>{0U});
    EXPECT_EQ(jump_reference->access, ReferenceAccess::unspecified);

    // Import wrappers remain valid local procedures; recognizing the slot prevents recursive target-function creation.
    ASSERT_TRUE(context.create_function(jump_source, "import_jump_wrapper"));
    EXPECT_FALSE(context.functions().contains(iat_address));
}

/// Verifies a stronger pre-existing memory reference retains its origin while later analysis refines access direction.
TEST(AnalysisContextReferenceTest, EnrichesStrongerReferenceAccessWithoutReplacingIt) {
    auto context = load_shared_fixture("function_body");
    const std::size_t loader_reference_count = context.references().size();
    constexpr Address source = 0x140001000ULL;
    constexpr Address target = 0x140002000ULL;
    Reference original{source, target, ReferenceKind::data, 1U, std::nullopt, FlowOverride::none, false};
    ASSERT_TRUE(context.add_reference(original));

    Reference analyzed{source, target, ReferenceKind::data, 1U, std::nullopt, FlowOverride::none, true};
    analyzed.access = ReferenceAccess::read;
    EXPECT_TRUE(context.add_reference(analyzed));
    analyzed.access = ReferenceAccess::write;
    EXPECT_TRUE(context.add_reference(analyzed));

    ASSERT_EQ(context.references().size(), loader_reference_count + 1U);
    const auto& enriched = context.references().back();
    EXPECT_FALSE(enriched.analysis_source);
    EXPECT_EQ(enriched.kind, ReferenceKind::data);
    EXPECT_EQ(enriched.access, ReferenceAccess::read_write);
}

/// Verifies reference identity indexes follow mutable flow kinds through apply, deduplication, and restoration.
TEST(AnalysisContextReferenceTest, ReindexesReferenceIdentityAcrossFlowOverride) {
    auto context = load_shared_fixture("function_body");
    const std::size_t loader_reference_count = context.references().size();
    constexpr Address source = 0x140001100ULL;
    constexpr Address target = 0x140001200ULL;
    const Reference jump{source, target, ReferenceKind::unconditional_jump, std::nullopt, std::nullopt,
                         FlowOverride::none, false};
    ASSERT_TRUE(context.add_reference(jump));
    std::vector<AnalysisMutation> mutations;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        mutations.push_back(mutation);
    });

    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::call_return, target));
    ASSERT_EQ(mutations.size(), 3U);
    EXPECT_EQ(mutations[0].kind, EventKind::reference_added);
    EXPECT_TRUE(mutations[0].removed);
    EXPECT_EQ(mutations[1].kind, EventKind::reference_added);
    EXPECT_FALSE(mutations[1].removed);
    EXPECT_EQ(mutations[2].kind, EventKind::flow_changed);
    EXPECT_FALSE(mutations[2].removed);
    ASSERT_EQ(context.references().size(), loader_reference_count + 1U);
    EXPECT_EQ(context.references()[loader_reference_count].kind, ReferenceKind::unconditional_call);
    EXPECT_FALSE(context.add_reference(
        Reference{source, target, ReferenceKind::unconditional_call, std::nullopt, std::nullopt,
                  FlowOverride::none, false}));

    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::none, target));
    ASSERT_EQ(mutations.size(), 6U);
    EXPECT_EQ(mutations[3].kind, EventKind::reference_added);
    EXPECT_TRUE(mutations[3].removed);
    EXPECT_EQ(mutations[4].kind, EventKind::reference_added);
    EXPECT_FALSE(mutations[4].removed);
    EXPECT_EQ(mutations[5].kind, EventKind::flow_changed);
    EXPECT_FALSE(mutations[5].removed);
    EXPECT_EQ(context.references()[loader_reference_count].kind, ReferenceKind::unconditional_jump);
    EXPECT_FALSE(context.add_reference(jump));
    EXPECT_EQ(context.references().size(), loader_reference_count + 1U);
}

/// Verifies no-return flow repair traces carry the exact edge that was removed, not only its source address.
TEST(AnalysisContextReferenceTest, PreservesRemovedReferenceMetadataDuringNoReturnRepair) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address call_source = executable->start + 0x600U;
    const Address fallthrough = call_source + 1U;
    const Address callee = call_source + 0x40U;
    const Address jump_target = call_source + 0x80U;

    sleigh_runtime::Instruction call;
    call.address = call_source;
    call.length = 1U;
    call.flow = {sleigh_runtime::FlowKind::call, sleigh_runtime::Varnode{"ram", callee, 8U}, true, false};
    sleigh_runtime::Instruction terminal_jump;
    terminal_jump.address = fallthrough;
    terminal_jump.length = 1U;
    terminal_jump.flow = {sleigh_runtime::FlowKind::none, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(call)));
    ASSERT_TRUE(context.define_instruction(std::move(terminal_jump)));
    ASSERT_TRUE(context.add_reference(Reference{call_source, callee, ReferenceKind::unconditional_call, std::nullopt,
                                                fallthrough, FlowOverride::call_return, false}));
    ASSERT_TRUE(context.add_reference(Reference{fallthrough, jump_target, ReferenceKind::unconditional_jump,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));

    std::vector<AnalysisMutation> mutations;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        mutations.push_back(mutation);
    });
    const std::array repaired_fallthroughs{std::pair{call_source, fallthrough}};
    std::vector<Reference> removed_references;
    EXPECT_EQ(context.clear_unreferenced_call_fallthrough_instructions(repaired_fallthroughs, nullptr,
                                                                       &removed_references),
              1U);
    EXPECT_FALSE(context.instructions().contains(fallthrough));

    const auto removed_jump = std::find_if(removed_references.begin(), removed_references.end(),
                                           [&](const Reference& reference) {
                                               return reference.source == fallthrough &&
                                                      reference.target == jump_target &&
                                                      reference.kind == ReferenceKind::unconditional_jump;
                                           });
    ASSERT_NE(removed_jump, removed_references.end());
    const auto traced_jump = std::find_if(mutations.begin(), mutations.end(), [&](const AnalysisMutation& mutation) {
        return mutation.kind == EventKind::reference_added && mutation.removed &&
               mutation.address == fallthrough && mutation.reference_target == jump_target &&
               mutation.reference_kind == ReferenceKind::unconditional_jump;
    });
    EXPECT_NE(traced_jump, mutations.end());
}

/// Verifies computed jump identities map to computed calls and restore the exact original kind on reset.
TEST(AnalysisContextReferenceTest, PreservesComputedJumpKindAcrossCallReturnOverride) {
    auto context = load_shared_fixture("function_body");
    const std::size_t loader_reference_count = context.references().size();
    constexpr Address source = 0x140001300ULL;
    constexpr Address target = 0x140001400ULL;
    const Reference jump{source, target, ReferenceKind::computed_jump, std::nullopt, std::nullopt,
                         FlowOverride::none, false};
    ASSERT_TRUE(context.add_reference(jump));

    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::call_return, target));
    ASSERT_EQ(context.references().size(), loader_reference_count + 1U);
    ASSERT_EQ(context.references()[loader_reference_count].kind, ReferenceKind::computed_call);
    ASSERT_EQ(context.references()[loader_reference_count].flow_original_kind, ReferenceKind::computed_jump);
    EXPECT_EQ(context.references()[loader_reference_count].flow_override, FlowOverride::call_return);
    EXPECT_FALSE(context.add_reference(
        Reference{source, target, ReferenceKind::computed_call, std::nullopt, std::nullopt,
                  FlowOverride::none, false}));

    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::none, target));
    EXPECT_EQ(context.references()[loader_reference_count].kind, ReferenceKind::computed_jump);
    EXPECT_EQ(context.references()[loader_reference_count].flow_override, FlowOverride::none);
    EXPECT_FALSE(context.add_reference(jump));
}

/// Verifies provider references recorded before decoding are attached to both source and lazily built target indexes,
/// and that later inserts extend the target index without disturbing stable source relations.
TEST(AnalysisContextReferenceTest, AttachesPendingReferencesWhenSourceInstructionIsDefined) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const std::size_t loader_reference_count = context.references().size();
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address source = executable->start + 0x600U;
    const Address target = source + 0x20U;
    const Address unrelated_source = source + 0x40U;
    const Address unrelated_target = source + 0x60U;
    const Reference source_jump{source, target, ReferenceKind::unconditional_jump, std::nullopt, std::nullopt,
                                FlowOverride::none, false};
    const Reference unrelated_jump{unrelated_source, unrelated_target, ReferenceKind::unconditional_jump,
                                   std::nullopt, std::nullopt, FlowOverride::none, false};
    ASSERT_TRUE(context.add_reference(source_jump));
    ASSERT_TRUE(context.add_reference(unrelated_jump));
    const auto* incoming = context.reference_indices_to(target);
    ASSERT_NE(incoming, nullptr);
    ASSERT_EQ(incoming->size(), 1U);
    EXPECT_EQ(incoming->front(), loader_reference_count);
    const auto* unrelated_incoming = context.reference_indices_to(unrelated_target);
    ASSERT_NE(unrelated_incoming, nullptr);
    ASSERT_EQ(unrelated_incoming->size(), 1U);
    EXPECT_EQ(unrelated_incoming->front(), loader_reference_count + 1U);
    ASSERT_TRUE(context.add_reference(Reference{source + 0x80U, target, ReferenceKind::unconditional_jump,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));
    incoming = context.reference_indices_to(target);
    ASSERT_NE(incoming, nullptr);
    ASSERT_EQ(incoming->size(), 2U);
    EXPECT_EQ(incoming->front(), loader_reference_count);
    EXPECT_EQ(incoming->back(), loader_reference_count + 2U);

    sleigh_runtime::Instruction instruction;
    instruction.address = source;
    instruction.length = 2U;
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));

    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::call_return, target));
    EXPECT_EQ(context.references()[loader_reference_count].kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(context.references()[loader_reference_count + 1U].kind, ReferenceKind::unconditional_jump);
    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::none, target));
    EXPECT_EQ(context.references()[loader_reference_count].kind, ReferenceKind::unconditional_jump);
}

/// Verifies event coalescing keeps code discovery order and removes repeated reference-source addresses.
TEST(AnalysisContextEventDispatchTest, CoalescesLargeAddressFamiliesInFirstSeenOrder) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    // Consume loader setup events before observing the explicit fixture mutations below.
    AutoAnalysisManager loader_event_drain{context};
    ASSERT_TRUE(loader_event_drain.analyze().completed);
    const std::uint64_t initial_sequence = context.latest_mutation_sequence();
    std::vector<AnalysisMutation> observed_mutations;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& event) {
        observed_mutations.push_back(event);
    });
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const std::array<Address, 3> code_addresses{executable->start + 0x220U, executable->start + 0x200U,
                                                 executable->start + 0x210U};
    for (const Address address : code_addresses) {
        sleigh_runtime::Instruction instruction;
        instruction.address = address;
        instruction.length = 1U;
        instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
        ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    }
    ASSERT_TRUE(context.add_reference(
        Reference{code_addresses.front(), code_addresses[1], ReferenceKind::unconditional_jump, std::nullopt,
                  std::nullopt, FlowOverride::none, false}));
    ASSERT_TRUE(context.add_reference(
        Reference{code_addresses.front(), code_addresses[2], ReferenceKind::unconditional_jump, std::nullopt,
                  std::nullopt, FlowOverride::none, false}));
    ASSERT_EQ(observed_mutations.size(), 5U);
    const std::array<Address, 5> expected_mutation_addresses{code_addresses[0], code_addresses[1], code_addresses[2],
                                                              code_addresses[0], code_addresses[0]};
    for (std::size_t index = 0; index < expected_mutation_addresses.size(); ++index) {
        EXPECT_EQ(observed_mutations[index].address, expected_mutation_addresses[index]);
    }

    AutoAnalysisManager manager{context};
    auto capture = std::make_unique<EventAddressCaptureAnalyzer>();
    auto* captured = capture.get();
    manager.register_analyzer(std::move(capture));
    const auto result = manager.analyze();

    ASSERT_TRUE(result.completed);
    ASSERT_EQ(captured->addresses_by_kind[EventKind::code_added].size(), code_addresses.size());
    EXPECT_TRUE(std::equal(captured->addresses_by_kind[EventKind::code_added].begin(),
                           captured->addresses_by_kind[EventKind::code_added].end(), code_addresses.begin()));
    EXPECT_EQ(captured->addresses_by_kind[EventKind::reference_added],
              (std::vector<Address>{code_addresses.front()}));
    EXPECT_EQ(captured->source_event_counts_by_kind[EventKind::code_added], 3U);
    EXPECT_EQ(captured->source_event_counts_by_kind[EventKind::reference_added], 2U);
    EXPECT_EQ(captured->last_sequences_by_kind[EventKind::code_added], initial_sequence + 3U);
    EXPECT_EQ(captured->last_sequences_by_kind[EventKind::reference_added], initial_sequence + 5U);
    const auto& code_batches = captured->address_batches_by_kind[EventKind::code_added];
    ASSERT_EQ(code_batches.size(), 1U);
    EXPECT_EQ(code_batches.front().first_address_index, 0U);
    EXPECT_EQ(code_batches.front().address_count, 3U);
    EXPECT_EQ(code_batches.front().first_sequence, initial_sequence + 1U);
    EXPECT_EQ(code_batches.front().last_sequence, initial_sequence + 3U);
}

/// Verifies a batched event is truncated at the original mutation boundary when the scheduler event budget is reached.
TEST(AnalysisContextEventDispatchTest, PreservesPartialEventBudgetWhenDispatchingBatches) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    // Drain loader setup batches before setting the small budget for the explicit fixture mutations below.
    AutoAnalysisManager loader_event_drain{context};
    ASSERT_TRUE(loader_event_drain.analyze().completed);
    const std::uint64_t initial_sequence = context.latest_mutation_sequence();
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const std::array<Address, 3> code_addresses{executable->start + 0x320U, executable->start + 0x300U,
                                                 executable->start + 0x310U};
    for (const Address address : code_addresses) {
        sleigh_runtime::Instruction instruction;
        instruction.address = address;
        instruction.length = 1U;
        instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
        ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    }
    ASSERT_TRUE(context.add_reference(
        Reference{code_addresses.front(), code_addresses[1], ReferenceKind::unconditional_jump, std::nullopt,
                  std::nullopt, FlowOverride::none, false}));
    ASSERT_TRUE(context.add_reference(
        Reference{code_addresses.front(), code_addresses[2], ReferenceKind::unconditional_jump, std::nullopt,
                  std::nullopt, FlowOverride::none, false}));
    context.options().maximum_events = 4U;

    AutoAnalysisManager manager{context};
    auto capture = std::make_unique<EventAddressCaptureAnalyzer>();
    auto* captured = capture.get();
    manager.register_analyzer(std::move(capture));
    const std::array<Address, 1> seeds{executable->start};
    const auto result = manager.analyze(seeds);

    EXPECT_FALSE(result.completed);
    ASSERT_EQ(result.errors.size(), 1U);
    EXPECT_EQ(result.errors.front(), "AutoAnalysisManager: maximum event count exceeded");
    ASSERT_EQ(captured->addresses_by_kind[EventKind::code_added].size(), code_addresses.size());
    EXPECT_EQ(captured->addresses_by_kind[EventKind::reference_added],
              (std::vector<Address>{code_addresses.front()}));
    EXPECT_EQ(captured->source_event_counts_by_kind[EventKind::code_added], 3U);
    EXPECT_EQ(captured->source_event_counts_by_kind[EventKind::reference_added], 1U);
    EXPECT_EQ(captured->last_sequences_by_kind[EventKind::code_added], initial_sequence + 3U);
    EXPECT_EQ(captured->last_sequences_by_kind[EventKind::reference_added], 0U);
}

/// Verifies analysis output cannot demote imported labels or rewrite imported/user function metadata.
TEST(AnalysisContextSourcePriorityTest, PreservesHigherPrioritySymbolsNamesAndSignatures) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start + 0x200U;
    sleigh_runtime::Instruction instruction;
    instruction.address = entry;
    instruction.length = 1U;
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.create_function(entry, "provider_name"));
    ASSERT_TRUE(context.set_function_name(entry, "user_name", SymbolSource::user_defined));
    ASSERT_TRUE(context.set_function_signature(entry, "__cdecl", "long", {}, false, true, SymbolSource::imported));
    ASSERT_TRUE(context.add_symbol(
        SymbolRecord{entry, {}, "imported_label", {}, "label", false, true, SymbolSource::imported}));

    EXPECT_FALSE(context.set_function_name(entry, "analysis_name", SymbolSource::analysis));
    EXPECT_FALSE(context.set_function_signature(entry, "__stdcall", "int", {}, false, true, SymbolSource::analysis));
    ASSERT_TRUE(context.add_symbol(
        SymbolRecord{entry, {}, "analysis_label", {}, "label", false, true, SymbolSource::analysis}));

    const auto* function = context.function_at(entry);
    ASSERT_NE(function, nullptr);
    EXPECT_EQ(function->name, "user_name");
    EXPECT_EQ(function->name_source, SymbolSource::user_defined);
    EXPECT_EQ(function->calling_convention, "__cdecl");
    EXPECT_EQ(function->return_type, "long");
    EXPECT_EQ(function->signature_source, SymbolSource::imported);
    const auto imported = std::find_if(context.symbols().begin(), context.symbols().end(),
                                       [](const auto& symbol) { return symbol.demangled_name == "imported_label"; });
    const auto analysis = std::find_if(context.symbols().begin(), context.symbols().end(),
                                       [](const auto& symbol) { return symbol.demangled_name == "analysis_label"; });
    ASSERT_NE(imported, context.symbols().end());
    ASSERT_NE(analysis, context.symbols().end());
    EXPECT_TRUE(imported->primary);
    EXPECT_FALSE(analysis->primary);
}

namespace {

/// Verifies generated function names use Ghidra's lowercase address spelling, including hexadecimal letters.
TEST(AnalyzerPipelineTest, GeneratedFunctionNamesUseGhidraHexCase) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;

    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start + 0xa0U;

    sleigh_runtime::Instruction instruction;
    instruction.address = entry;
    instruction.length = 1U;
    instruction.bytes = {0xc3U};
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.create_function(entry));

    EXPECT_EQ(context.functions().at(entry).name, "FUN_1400010a0");
}

/// Verifies data references do not become control-flow edges during function creation.
TEST(AnalyzerPipelineTest, FunctionBodiesIgnoreDataReferences) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address entry = executable->start;
    const Address fallthrough = entry + 1;
    const Address data_target = entry + 0x20;
    sleigh_runtime::Instruction first;
    first.address = entry;
    first.length = 1;
    first.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction second;
    second.address = fallthrough;
    second.length = 1;
    second.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    sleigh_runtime::Instruction pointed_to;
    pointed_to.address = data_target;
    pointed_to.length = 1;
    pointed_to.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first)));
    ASSERT_TRUE(context.define_instruction(std::move(second)));
    ASSERT_TRUE(context.define_instruction(std::move(pointed_to)));
    ASSERT_TRUE(context.add_reference(
        Reference{entry, data_target, ReferenceKind::data, 0, std::nullopt, FlowOverride::none, true}));
    ASSERT_TRUE(context.create_function(entry));

    const auto& function = context.functions().at(entry);
    EXPECT_TRUE(function.instruction_starts.contains(entry));
    EXPECT_TRUE(function.instruction_starts.contains(fallthrough));
    EXPECT_FALSE(function.instruction_starts.contains(data_target));
}

/// Verifies the iterator-based fall-through fast path keeps exact lookup semantics when decoded instructions have gaps.
TEST(AnalyzerPipelineTest, DoesNotFollowFallthroughAcrossUndecodedGaps) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start;
    const Address after_gap = entry + 2U;

    // The next map node is not the architectural fall-through address. The fast path must reject it just as an exact
    // key lookup did, otherwise sparse decoded regions would become fabricated straight-line function bodies.
    sleigh_runtime::Instruction first;
    first.address = entry;
    first.length = 1U;
    first.bytes = {0x90U};
    first.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction later;
    later.address = after_gap;
    later.length = 1U;
    later.bytes = {0xc3U};
    later.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first)));
    ASSERT_TRUE(context.define_instruction(std::move(later)));
    ASSERT_TRUE(context.create_function(entry));

    const auto& function = context.functions().at(entry);
    EXPECT_TRUE(function.instruction_starts.contains(entry));
    EXPECT_FALSE(function.instruction_starts.contains(after_gap));
}

/// Verifies an overlapping map neighbor cannot hide a separately decoded architectural fall-through instruction.
TEST(AnalyzerPipelineTest, FollowsExactFallthroughPastOverlappingInstructionStarts) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start;
    const Address overlapping_start = entry + 1U;
    const Address exact_fallthrough = entry + 2U;

    // A permissive direct insertion may place an alternate one-byte decode inside the first code unit. The ordered
    // instruction map then puts that alternate before the architectural next address even though the exact target is
    // present, so body discovery must fall back to a keyed lookup instead of ending the flow walk.
    sleigh_runtime::Instruction first;
    first.address = entry;
    first.length = 2U;
    first.bytes = {0x48U, 0x89U};
    first.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction overlapping;
    overlapping.address = overlapping_start;
    overlapping.length = 1U;
    overlapping.bytes = {0x90U};
    overlapping.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    sleigh_runtime::Instruction target;
    target.address = exact_fallthrough;
    target.length = 1U;
    target.bytes = {0xc3U};
    target.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first)));
    ASSERT_TRUE(context.define_instruction(std::move(overlapping)));
    ASSERT_TRUE(context.define_instruction(std::move(target)));
    ASSERT_TRUE(context.create_function(entry));

    const auto& function = context.functions().at(entry);
    EXPECT_TRUE(function.instruction_starts.contains(entry));
    EXPECT_FALSE(function.instruction_starts.contains(overlapping_start));
    EXPECT_TRUE(function.instruction_starts.contains(exact_fallthrough));
}

/// Verifies conditional branches split the block at both the target and fall-through leaders.
TEST(AnalyzerPipelineTest, BuildsConditionalBranchCfg) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start;
    const Address fallthrough = entry + 1;
    const Address target = entry + 2;

    sleigh_runtime::Instruction branch;
    branch.address = entry;
    branch.length = 1;
    branch.flow = {sleigh_runtime::FlowKind::conditional_branch, sleigh_runtime::Varnode{"ram", target, 8}, true,
                   false};
    sleigh_runtime::Instruction fallthrough_instruction;
    fallthrough_instruction.address = fallthrough;
    fallthrough_instruction.length = 1;
    fallthrough_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    sleigh_runtime::Instruction target_instruction;
    target_instruction.address = target;
    target_instruction.length = 1;
    target_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(branch)));
    ASSERT_TRUE(context.define_instruction(std::move(fallthrough_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(target_instruction)));
    ASSERT_TRUE(context.create_function(entry));

    const auto& function = context.functions().at(entry);
    ASSERT_EQ(function.blocks.size(), 3U);
    EXPECT_EQ(function.blocks[0].instructions, std::vector<Address>{entry});
    EXPECT_EQ(function.blocks[1].instructions, std::vector<Address>{fallthrough});
    EXPECT_EQ(function.blocks[2].instructions, std::vector<Address>{target});
    EXPECT_EQ(function.blocks[0].successors, (std::vector<Address>{target, fallthrough}));
    EXPECT_EQ(function.simple_blocks.size(), function.blocks.size());
}

/// Verifies explicitly discovered overlapping entries retain a shared code address.
TEST(AnalyzerPipelineTest, PreservesSharedFunctionBodies) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    context.options().allow_shared_function_body = true;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address first = executable->start;
    const Address shared = first + 1;
    sleigh_runtime::Instruction first_instruction;
    first_instruction.address = first;
    first_instruction.length = 1;
    first_instruction.bytes = {0x90U};
    sleigh_runtime::Instruction shared_instruction;
    shared_instruction.address = shared;
    shared_instruction.length = 1;
    shared_instruction.bytes = {0xc3U};
    shared_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(shared_instruction)));
    ASSERT_TRUE(context.create_function(first));
    ASSERT_TRUE(context.create_function(shared));
    EXPECT_TRUE(context.functions().at(first).body.contains(shared));
    EXPECT_TRUE(context.functions().at(shared).body.contains(shared));
    ASSERT_NE(context.function_containing(shared), nullptr);
    EXPECT_EQ(context.function_containing(shared)->entry, first);
}

/// Verifies the default CreateFunctionCmd contract carves a newly discovered
/// entry out of an existing body instead of silently retaining overlapping
/// ownership when shared bodies are not requested.
TEST(AnalyzerPipelineTest, CarvesOverlappingFunctionBodyByDefault) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address first = executable->start;
    const Address shared = first + 2;

    sleigh_runtime::Instruction first_instruction;
    first_instruction.address = first;
    first_instruction.length = 2;
    first_instruction.bytes = {0x90U, 0x90U};
    first_instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction shared_instruction;
    shared_instruction.address = shared;
    shared_instruction.length = 3;
    shared_instruction.bytes = {0xc3U, 0x90U, 0x90U};
    shared_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(shared_instruction)));
    ASSERT_TRUE(context.create_function(first));
    ASSERT_TRUE(context.functions().at(first).body.contains(shared));
    EXPECT_TRUE(context.functions().at(first).body.contains(shared + 2U));
    ASSERT_TRUE(context.create_function(shared));
    EXPECT_FALSE(context.functions().at(first).body.contains(shared));
    EXPECT_FALSE(context.functions().at(first).body.contains(shared + 2U));
    EXPECT_TRUE(context.functions().at(shared).body.contains(shared));
    EXPECT_TRUE(context.functions().at(shared).body.contains(shared + 2U));
    ASSERT_NE(context.function_containing(shared), nullptr);
    EXPECT_EQ(context.function_containing(shared)->entry, shared);

}

/// Verifies overlap planning leaves an owner unchanged when its shared interior lies beyond the carve window.
TEST(AnalyzerPipelineTest, KeepsUnchangedOwnerForInteriorSharedReachability) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address candidate_entry = executable->start;
    const Address owner_entry = candidate_entry + 2U;
    const Address shared = candidate_entry + 0x20U;
    // Conditional branches avoid the direct-jump thunk shortcut and make both owners traverse the shared interior.
    const auto define_conditional_branch = [&](Address entry) {
        sleigh_runtime::Instruction branch;
        branch.address = entry;
        branch.length = 1U;
        branch.flow =
            {sleigh_runtime::FlowKind::conditional_branch, sleigh_runtime::Varnode{"ram", shared, 8U}, true, false};
        return context.define_instruction(std::move(branch));
    };
    const auto define_return = [&](Address address) {
        sleigh_runtime::Instruction instruction;
        instruction.address = address;
        instruction.length = 1U;
        instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
        return context.define_instruction(std::move(instruction));
    };
    ASSERT_TRUE(define_conditional_branch(owner_entry));
    ASSERT_TRUE(define_return(owner_entry + 1U));
    ASSERT_TRUE(define_return(shared));
    ASSERT_TRUE(define_conditional_branch(candidate_entry));
    ASSERT_TRUE(define_return(candidate_entry + 1U));
    ASSERT_TRUE(context.create_function(owner_entry));
    const auto owner_body_before = context.functions().at(owner_entry).body_ranges;
    ASSERT_EQ(owner_body_before,
              (std::vector<AddressRange>{{owner_entry, owner_entry + 1U}, {shared, shared}}));

    // The new candidate reaches the owner's interior from a separate entry. Its carve window excludes that interior,
    // so the owner keeps its exact body while the candidate retains its entry and fall-through instruction.
    ASSERT_TRUE(context.create_function(candidate_entry));
    EXPECT_EQ(context.functions().at(owner_entry).body_ranges, owner_body_before);
    EXPECT_EQ(context.functions().at(candidate_entry).body_ranges,
              (std::vector<AddressRange>{{candidate_entry, candidate_entry + 1U}}));
    ASSERT_NE(context.function_containing(shared), nullptr);
    EXPECT_EQ(context.function_containing(shared)->entry, owner_entry);
}

/// Verifies candidate carving can skip a large-body scan when an owner overlaps only inside the preserved interval.
TEST(AnalyzerPipelineTest, SkipsCandidateCarveForOwnerOverlapInsidePreservedInterval) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address candidate_entry = executable->start;
    const Address owner_entry = candidate_entry + 2U;
    const Address outside_target = candidate_entry + 0x20U;
    // Build branch records that share the same decoded target but retain distinct function entry points.
    const auto define_conditional_branch = [&](Address entry, Address target) {
        sleigh_runtime::Instruction branch;
        branch.address = entry;
        branch.length = 1U;
        branch.flow = {sleigh_runtime::FlowKind::conditional_branch,
                       sleigh_runtime::Varnode{"ram", target, 8U}, true, false};
        return context.define_instruction(std::move(branch));
    };
    // Return records terminate each synthetic path so no unrelated bytes enter either body.
    const auto define_return = [&](Address address) {
        sleigh_runtime::Instruction instruction;
        instruction.address = address;
        instruction.length = 1U;
        instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
        return context.define_instruction(std::move(instruction));
    };

    // The owner reaches only the candidate's second byte, while the candidate has a separate range beyond the keep
    // interval. That shape forces the owner-specific no-op check rather than the whole-candidate fast path.
    ASSERT_TRUE(define_conditional_branch(owner_entry, candidate_entry + 1U));
    ASSERT_TRUE(define_return(owner_entry + 1U));
    ASSERT_TRUE(define_conditional_branch(candidate_entry, outside_target));
    ASSERT_TRUE(define_return(candidate_entry + 1U));
    ASSERT_TRUE(define_return(outside_target));
    ASSERT_TRUE(context.create_function(owner_entry));
    ASSERT_EQ(context.functions().at(owner_entry).body_ranges,
              (std::vector<AddressRange>{{candidate_entry + 1U, owner_entry + 1U}}));

    // Carving removes the shared byte from the old owner but leaves every candidate range untouched.
    ASSERT_TRUE(context.create_function(candidate_entry));
    EXPECT_EQ(context.functions().at(owner_entry).body_ranges,
              (std::vector<AddressRange>{{owner_entry, owner_entry + 1U}}));
    EXPECT_EQ(context.functions().at(candidate_entry).body_ranges,
              (std::vector<AddressRange>{{candidate_entry, candidate_entry + 1U},
                                         {outside_target, outside_target}}));
}

/// Verifies page-local overlap queries clip a large multi-page body without losing the exact carve boundary.
TEST(AnalyzerPipelineTest, FindsLargeOverlapsAcrossPageBoundaries) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    constexpr std::size_t instruction_count = 4500U;
    constexpr Address first = 0x500000000ULL;
    const Address second = first + 4095U;
    const Address last = first + instruction_count - 1U;
    ASSERT_LT(second, last);

    // Synthetic decoded records outside the fixture image isolate page-index semantics from its short executable
    // sections while preserving the same ordered instruction and fall-through contract used by the body walker.
    for (std::size_t index = 0U; index < instruction_count; ++index) {
        sleigh_runtime::Instruction instruction;
        instruction.address = first + index;
        instruction.length = 1U;
        instruction.bytes = {0x90U};
        instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, index + 1U < instruction_count,
                            index + 1U == instruction_count};
        ASSERT_TRUE(context.define_instruction(std::move(instruction))) << index;
    }

    ASSERT_TRUE(context.create_function(first));
    ASSERT_EQ(context.functions().at(first).body_ranges, (std::vector<AddressRange>{{first, last}}));
    ASSERT_TRUE(context.create_function(second));

    EXPECT_EQ(context.functions().at(first).body_ranges, (std::vector<AddressRange>{{first, second - 1U}}));
    EXPECT_EQ(context.functions().at(second).body_ranges, (std::vector<AddressRange>{{second, last}}));
    ASSERT_NE(context.function_containing(second - 1U), nullptr);
    EXPECT_EQ(context.function_containing(second - 1U)->entry, first);
    ASSERT_NE(context.function_containing(second), nullptr);
    EXPECT_EQ(context.function_containing(second)->entry, second);
}

/// Verifies broad multi-owner carving edits only indexed ranges while preserving all unclaimed candidate instructions.
TEST(AnalyzerPipelineTest, CarvesBroadCandidateThroughMutableRangeIndex) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address candidate_entry = executable->start;
    const auto leaf_region =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) {
                         return !region.executable && !region.headers && region.size >= 159U;
                     });
    ASSERT_NE(leaf_region, context.image().memory_regions().end());
    context.options().respect_execute_flag = false;
    constexpr std::size_t branch_count = 80U;
    constexpr std::size_t owner_count = 64U;
    const Address owner_entry_base = candidate_entry + branch_count;
    const Address leaf_base = leaf_region->start;
    // Keep terminal leaves disjoint so the test exercises many independent interval removals.
    const auto leaf_address = [leaf_base](std::size_t index) {
        return leaf_base + static_cast<Address>(index) * 2U;
    };

    // A contiguous branch ladder reaches a separate mapped terminal range for each owner, producing a disjoint body.
    for (std::size_t index = 0U; index < branch_count; ++index) {
        sleigh_runtime::Instruction branch;
        branch.address = candidate_entry + static_cast<Address>(index);
        branch.length = 1U;
        branch.flow = {sleigh_runtime::FlowKind::conditional_branch,
                       sleigh_runtime::Varnode{"ram", leaf_address(index), 8U}, true, false};
        ASSERT_TRUE(context.define_instruction(std::move(branch))) << index;

        sleigh_runtime::Instruction leaf;
        leaf.address = leaf_address(index);
        leaf.length = 1U;
        leaf.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
        ASSERT_TRUE(context.define_instruction(std::move(leaf))) << index;
    }

    // Each existing owner claims one non-executable mapped leaf from a separate entry after the ladder. Disabling the
    // execute-only guard is limited to this synthetic test so the native flow contract can cover mapped data regions.
    for (std::size_t index = 0U; index < owner_count; ++index) {
        const Address owner_entry = owner_entry_base + static_cast<Address>(index);
        sleigh_runtime::Instruction branch;
        branch.address = owner_entry;
        branch.length = 1U;
        branch.flow = {sleigh_runtime::FlowKind::conditional_branch,
                       sleigh_runtime::Varnode{"ram", leaf_address(index), 8U}, false, false};
        ASSERT_TRUE(context.define_instruction(std::move(branch))) << index;
        ASSERT_TRUE(context.create_function(owner_entry)) << index;
        ASSERT_EQ(context.functions().at(owner_entry).body_ranges,
                  (std::vector<AddressRange>{{owner_entry, owner_entry},
                                             {leaf_address(index), leaf_address(index)}}))
            << index;
    }

    // The map path is selected for 65 candidate ranges and 64 page-index overlaps; the interval removals must match
    // the ordered vector semantics exactly at both sides of the carved leaf set.
    ASSERT_TRUE(context.create_function(candidate_entry));
    std::vector<AddressRange> expected{{candidate_entry, candidate_entry + branch_count - 1U}};
    for (std::size_t index = owner_count; index < branch_count; ++index) {
        expected.push_back(AddressRange{leaf_address(index), leaf_address(index)});
    }
    EXPECT_EQ(context.functions().at(candidate_entry).body_ranges, expected);
    for (std::size_t index = 0U; index < owner_count; ++index) {
        ASSERT_NE(context.function_containing(leaf_address(index)), nullptr);
        EXPECT_EQ(context.function_containing(leaf_address(index))->entry,
                  owner_entry_base + static_cast<Address>(index));
    }
}

/// Verifies range-only benchmark storage preserves exact ownership and overlap carving without allocating byte sets.
TEST(AnalysisContextFunctionStorageTest, KeepsExactRangeMembershipWithoutExpandedBodyBytes) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    context.set_materialize_function_body_bytes(false);
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address first = executable->start;
    const Address second = first + 2U;

    sleigh_runtime::Instruction first_instruction;
    first_instruction.address = first;
    first_instruction.length = 2U;
    first_instruction.bytes = {0x90U, 0x90U};
    first_instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction second_instruction;
    second_instruction.address = second;
    second_instruction.length = 3U;
    second_instruction.bytes = {0xc3U, 0x90U, 0x90U};
    second_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(second_instruction)));

    ASSERT_TRUE(context.create_function(first));
    ASSERT_TRUE(context.functions().at(first).body.empty());
    EXPECT_EQ(context.functions().at(first).body_ranges, (std::vector<AddressRange>{{first, second + 2U}}));
    EXPECT_EQ(context.functions().at(first).instruction_starts, (std::set<Address>{first, second}));
    ASSERT_NE(context.function_containing(second), nullptr);
    EXPECT_EQ(context.function_containing(second)->entry, first);

    // The compact body index must still discover overlap so a later exact entry carves the earlier function identically.
    ASSERT_TRUE(context.create_function(second));
    EXPECT_TRUE(context.functions().at(first).body.empty());
    EXPECT_TRUE(context.functions().at(second).body.empty());
    EXPECT_EQ(context.functions().at(first).body_ranges, (std::vector<AddressRange>{{first, first + 1U}}));
    EXPECT_EQ(context.functions().at(second).body_ranges, (std::vector<AddressRange>{{second, second + 2U}}));
    ASSERT_NE(context.function_containing(second), nullptr);
    EXPECT_EQ(context.function_containing(second)->entry, second);
}

/// Verifies removing a function also removes its exact-entry traversal barrier so a later body can flow through it.
TEST(AnalysisContextFunctionCreationTest, RemovesFunctionEntryFromBodyTraversalIndex) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address first = executable->start;
    const Address second = first + 1U;

    // The first decoded instruction flows directly into the second; deleting the second function should restore that
    // exact path to the next function-body traversal rather than leaving a stale membership-index boundary.
    sleigh_runtime::Instruction first_instruction;
    first_instruction.address = first;
    first_instruction.length = 1U;
    first_instruction.bytes = {0x90U};
    first_instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction second_instruction;
    second_instruction.address = second;
    second_instruction.length = 1U;
    second_instruction.bytes = {0xc3U};
    second_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(second_instruction)));

    ASSERT_TRUE(context.create_function(second));
    ASSERT_TRUE(context.remove_function(second));
    ASSERT_TRUE(context.create_function(first));

    const auto* function = context.function_at(first);
    ASSERT_NE(function, nullptr);
    EXPECT_TRUE(function->instruction_starts.contains(first));
    EXPECT_TRUE(function->instruction_starts.contains(second));
    EXPECT_EQ(function->body_ranges, (std::vector<AddressRange>{{first, second}}));
}

/// Verifies exact range intersection leaves an unrelated function untouched when it lies in a gap between body ranges.
TEST(AnalyzerPipelineTest, PreservesFunctionInsideGapBetweenDiscoveredBodyRanges) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start;
    const Address fallthrough = entry + 1U;
    const Address unrelated = entry + 5U;
    const Address branch_target = entry + 10U;

    // The pre-existing function occupies an address between two disjoint regions reached by the candidate flow.
    sleigh_runtime::Instruction unrelated_instruction;
    unrelated_instruction.address = unrelated;
    unrelated_instruction.length = 1U;
    unrelated_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    sleigh_runtime::Instruction branch;
    branch.address = entry;
    branch.length = 1U;
    branch.flow = {sleigh_runtime::FlowKind::conditional_branch,
                   sleigh_runtime::Varnode{"ram", branch_target, 8U}, true, false};
    sleigh_runtime::Instruction fallthrough_instruction;
    fallthrough_instruction.address = fallthrough;
    fallthrough_instruction.length = 1U;
    fallthrough_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    sleigh_runtime::Instruction target_instruction;
    target_instruction.address = branch_target;
    target_instruction.length = 1U;
    target_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(unrelated_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(branch)));
    ASSERT_TRUE(context.define_instruction(std::move(fallthrough_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(target_instruction)));
    ASSERT_TRUE(context.create_function(unrelated));

    ASSERT_TRUE(context.create_function(entry));
    ASSERT_EQ(context.functions().size(), 2U);
    EXPECT_TRUE(context.functions().at(unrelated).body.contains(unrelated));
    EXPECT_FALSE(context.functions().at(entry).body.contains(unrelated));
    ASSERT_NE(context.function_containing(unrelated), nullptr);
    EXPECT_EQ(context.function_containing(unrelated)->entry, unrelated);
    // The later disjoint range belongs to the earlier map entry even though the gap owner is the nearest entry.
    ASSERT_NE(context.function_containing(branch_target), nullptr);
    EXPECT_EQ(context.function_containing(branch_target)->entry, entry);
    EXPECT_EQ(context.functions().at(entry).body_ranges.size(), 2U);
}

/// Verifies the coarse body-page index tracks new and carved functions before the next overlap decision.
TEST(AnalyzerPipelineTest, ReindexesFunctionBodiesAfterSequentialOverlapCarving) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address first = executable->start;
    const Address second = first + 1U;
    const Address third = first + 2U;

    // A straight-line body lets each later entry carve the prior owner while remaining on one index page.
    sleigh_runtime::Instruction first_instruction;
    first_instruction.address = first;
    first_instruction.length = 1U;
    first_instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction second_instruction;
    second_instruction.address = second;
    second_instruction.length = 1U;
    second_instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction third_instruction;
    third_instruction.address = third;
    third_instruction.length = 1U;
    third_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(second_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(third_instruction)));

    ASSERT_TRUE(context.create_function(first));
    ASSERT_TRUE(context.create_function(second));
    ASSERT_TRUE(context.create_function(third));

    EXPECT_TRUE(context.functions().at(first).body.contains(first));
    EXPECT_FALSE(context.functions().at(first).body.contains(second));
    EXPECT_FALSE(context.functions().at(first).body.contains(third));
    EXPECT_TRUE(context.functions().at(second).body.contains(second));
    EXPECT_FALSE(context.functions().at(second).body.contains(third));
    EXPECT_TRUE(context.functions().at(third).body.contains(third));
}

/// Verifies direct function creation remains available when a decoder does not retain instruction bytes.
TEST(AnalyzerPipelineTest, CreatesFunctionWhenInstructionBytesAreUnavailable) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address entry = executable->start;
    sleigh_runtime::Instruction instruction;
    instruction.address = entry;
    instruction.length = 1U;
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.create_function(entry, "legacy_only"));

    ASSERT_TRUE(context.functions().contains(entry));
}

/// Verifies a repeated function entry leaves the first directly stored snapshot intact.
TEST(AnalyzerPipelineTest, DuplicateFunctionEntryKeepsTheFirstSnapshot) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start;
    sleigh_runtime::Instruction instruction;
    instruction.address = entry;

    instruction.length = 1;
    instruction.bytes = {0x90U};
    const Address second_candidate_instruction = entry + 0x10U;
    instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, false, false};
    sleigh_runtime::Instruction target;
    target.address = second_candidate_instruction;
    target.length = 1;
    target.bytes = {0xc3U};
    target.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(target)));

    ASSERT_TRUE(context.create_function(entry, "first_name", "producer-a"));
    ASSERT_TRUE(context.add_reference(Reference{entry, second_candidate_instruction, ReferenceKind::conditional_jump,
                                                std::nullopt, std::nullopt, FlowOverride::none, false}));
    EXPECT_FALSE(context.create_function(entry, "second_name", "producer-b"));
    ASSERT_EQ(context.function_candidate_proposals().size(), 2U);
    EXPECT_EQ(context.function_candidate_proposals()[0].producer, "producer-a");
    EXPECT_EQ(context.function_candidate_proposals()[1].producer, "producer-b");
    EXPECT_TRUE(context.function_candidate_proposals()[0].decoder_identity.starts_with("sleigh-sla-sha256-v1:"));
    EXPECT_EQ(context.function_candidate_proposals()[0].decoder_identity,
              context.function_candidate_proposals()[1].decoder_identity);
    EXPECT_EQ(context.function_candidate_proposals()[0].instruction_starts, std::vector<Address>{entry});
    EXPECT_EQ(context.function_candidate_proposals()[1].instruction_starts,
              (std::vector<Address>{entry, second_candidate_instruction}));
    EXPECT_EQ(context.function_candidate_proposals()[1].instruction_evidence,
              (std::vector<recode::core::FunctionInstructionEvidence>{{entry, {0x90U}},
                                                                      {second_candidate_instruction, {0xc3U}}}));
    // Repeating the same producer, name, body, decoder, and bytes must match the indexed proposal identity.
    EXPECT_FALSE(context.create_function(entry, "second_name", "producer-b"));
    EXPECT_EQ(context.function_candidate_proposals().size(), 2U);
    ASSERT_EQ(context.functions().size(), 1U);
    EXPECT_EQ(context.functions().at(entry).name, "first_name");
}

/// Verifies transient benchmark mode counts distinct candidate identities without retaining large body evidence.
TEST(AnalysisContextFunctionStorageTest, CountsCandidateProposalsWithoutRetainingTheirBodies) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    context.set_retain_function_candidate_proposals(false);
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start;

    // Complete byte evidence is available, so both names should contribute to the metric while only compact
    // fingerprints and entry-to-producer attribution remain; repeating the second identity must not increment the
    // distinct-proposal count again.
    sleigh_runtime::Instruction instruction;
    instruction.address = entry;
}

/// Verifies the exact-entry pointer index stays valid across ordered-map insertion and is cleared on function removal.
TEST(AnalysisContextFunctionStorageTest, ExactEntryIndexTracksStableFunctionNodes) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address stable_entry = executable->start;
    sleigh_runtime::Instruction stable_instruction;
    stable_instruction.address = stable_entry;
    stable_instruction.length = 1U;
    stable_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(stable_instruction)));
    ASSERT_TRUE(context.create_function(stable_entry));
    const Function* const stable_function = context.function_at(stable_entry);
    ASSERT_NE(stable_function, nullptr);
    AnalysisContext moved_context{std::move(context)};
    EXPECT_EQ(moved_context.function_at(stable_entry), stable_function);

    // A terminal instruction keeps the inserted body to one byte, isolating map-node lifetime from flow traversal.
    const Address inserted_entry = stable_entry + 0x10U;
    ASSERT_TRUE(moved_context.image().find_memory_region(inserted_entry).has_value());
    sleigh_runtime::Instruction inserted_instruction;
    inserted_instruction.address = inserted_entry;
    inserted_instruction.length = 1U;
    inserted_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(moved_context.define_instruction(std::move(inserted_instruction)));
    ASSERT_TRUE(moved_context.create_function(inserted_entry));
    EXPECT_EQ(moved_context.function_at(stable_entry), stable_function);
    ASSERT_NE(moved_context.function_at(inserted_entry), nullptr);

    ASSERT_TRUE(moved_context.remove_function(inserted_entry));
    EXPECT_EQ(moved_context.function_at(inserted_entry), nullptr);
    EXPECT_EQ(moved_context.function_at(stable_entry), stable_function);
}

/// Verifies that overlap carving remains authoritative when an existing
/// function reaches shared interior code through a branch that does not pass
/// through the newly created function entry. Recomputing the old body after
/// insertion would incorrectly reclaim the shared address.
TEST(AnalyzerPipelineTest, PreservesCarvingAgainstInteriorSharedReachability) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address first = executable->start;
    const Address existing_branch = first + 1U;
    const Address new_entry = first + 0x10U;
    const Address shared = first + 0x20U;

    sleigh_runtime::Instruction first_instruction;
    first_instruction.address = first;
    first_instruction.length = 1;
    first_instruction.flow = {sleigh_runtime::FlowKind::none, std::nullopt, true, false};
    sleigh_runtime::Instruction existing_branch_instruction;
    existing_branch_instruction.address = existing_branch;
    existing_branch_instruction.length = 1;
    existing_branch_instruction.flow = {sleigh_runtime::FlowKind::conditional_branch,
                                        sleigh_runtime::Varnode{"ram", shared, 8}, false, false};
    sleigh_runtime::Instruction new_entry_instruction;
    new_entry_instruction.address = new_entry;
    new_entry_instruction.length = 1;
    new_entry_instruction.flow = {sleigh_runtime::FlowKind::conditional_branch,
                                  sleigh_runtime::Varnode{"ram", shared, 8}, false, false};
    sleigh_runtime::Instruction shared_instruction;
    shared_instruction.address = shared;
    shared_instruction.length = 1;
    shared_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};

    ASSERT_TRUE(context.define_instruction(std::move(first_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(existing_branch_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(new_entry_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(shared_instruction)));
    static_cast<void>(context.add_reference(Reference{existing_branch, shared, ReferenceKind::conditional_jump,
                                                      std::nullopt, std::nullopt, FlowOverride::none, false}));
    static_cast<void>(context.add_reference(Reference{new_entry, shared, ReferenceKind::conditional_jump, std::nullopt,
                                                      std::nullopt, FlowOverride::none, false}));

    ASSERT_TRUE(context.create_function(first));
    ASSERT_TRUE(context.create_function(new_entry));
    EXPECT_FALSE(context.functions().at(first).body.contains(shared));
    EXPECT_TRUE(context.functions().at(new_entry).body.contains(shared));
}

/// Verifies that a branch with a p-code memory store is not promoted to a
/// thunk. Ghidra's CreateThunkFunctionCmd rejects STORE side effects even when
/// the final control flow has a resolved destination.
TEST(AnalyzerPipelineTest, RejectsThunkWithMemorySideEffect) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address entry = executable->start;
    const Address target = entry + 0x10U;
    sleigh_runtime::Instruction branch;
    branch.address = entry;
    branch.length = 1;
    branch.flow = {sleigh_runtime::FlowKind::branch, sleigh_runtime::Varnode{"ram", target, 8}, false, true};
    sleigh_runtime::PcodeOp store;
    store.opcode = sleigh_runtime::PcodeOpcode::store;
    branch.pcode.push_back(store);
    sleigh_runtime::Instruction destination;
    destination.address = target;
    destination.length = 1;
    destination.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};

    ASSERT_TRUE(context.define_instruction(std::move(branch)));
    ASSERT_TRUE(context.define_instruction(std::move(destination)));
    static_cast<void>(context.add_reference(Reference{entry, target, ReferenceKind::unconditional_jump, std::nullopt,
                                                      std::nullopt, FlowOverride::none, false}));
    ASSERT_TRUE(context.create_function(entry));
    EXPECT_FALSE(context.functions().at(entry).thunk);
    EXPECT_TRUE(context.functions().at(entry).body.contains(target));
}

/// Verifies CreateFunctionCmd rejects an entry that would split an existing
/// instruction, preserving one coherent code-unit ownership boundary.
TEST(AnalyzerPipelineTest, RejectsOffcutFunctionEntry) {
    auto context = load_shared_fixture("function_body");
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    sleigh_runtime::Instruction instruction;
    instruction.address = executable->start;
    instruction.length = 2;
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.create_function(executable->start));
    EXPECT_FALSE(context.create_function(executable->start + 1));
}

/// Verifies a late-decoded direct jump destination repairs its owner before another analyzer can claim it separately.
/// The fixture starts with only the branch decoded, so the first committed body has an unresolved second chunk; after
/// the destination completes flow expansion, the owner must include it as a discontiguous body range.
TEST(AnalyzerPipelineTest, RepairsBodyWhenDirectJumpTargetIsDecodedLater) {
    constexpr Address image_base = 0x140000000ULL;
    constexpr std::uint32_t image_size = 0x10000U;
    auto storage = std::make_unique<pe::LoadedPeImage::Storage>();
    storage->coff.machine = pe::Machine::amd64;
    storage->coff.machine_raw = static_cast<std::uint16_t>(pe::Machine::amd64);
    storage->optional.magic = 0x20bU;
    storage->optional.pe32_plus = true;
    storage->optional.image_base = image_base;
    storage->optional.size_of_image = image_size;
    storage->mapped_image.resize(image_size);
    storage->memory_regions.push_back(
        pe::MemoryRegion{"synthetic-executable", image_base, image_size, true, false, true, true, false, std::nullopt});
    storage->memory_region_indices_by_start.push_back(0U);
    AnalysisContext context{pe::LoadedPeImage{std::move(storage)}, "x86-64.sla"};

    const Address entry = image_base + 0x1000U;
    const Address target = entry + 0x80U;
    sleigh_runtime::Instruction branch;
    branch.address = entry;
    branch.length = 1U;
    branch.flow = {sleigh_runtime::FlowKind::conditional_branch, sleigh_runtime::Varnode{"ram", target, 8U},
                   true, false};
    ASSERT_TRUE(context.define_instruction(std::move(branch)));
    sleigh_runtime::Instruction fallthrough;
    fallthrough.address = entry + 1U;
    fallthrough.length = 1U;
    fallthrough.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(fallthrough)));
    ASSERT_TRUE(context.create_function(entry));
    ASSERT_FALSE(context.functions().at(entry).instruction_starts.contains(target));

    sleigh_runtime::Instruction destination;
    destination.address = target;
    destination.length = 1U;
    destination.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(destination)));
    EXPECT_EQ(context.disassemble_flow(target), 0U);
    ASSERT_TRUE(context.instructions().at(target).flow_expanded);

    const auto& repaired = context.functions().at(entry);
    EXPECT_TRUE(repaired.instruction_starts.contains(target));
    EXPECT_EQ(repaired.body_ranges.size(), 2U);
    EXPECT_FALSE(context.functions().contains(target));
}

/// Verifies call destinations are excluded, recursive conditional flow is
/// visited once, and a CALL_RETURN override removes the post-call path.
TEST(AnalyzerPipelineTest, HandlesCallsLoopsAndNoReturnBodyRepair) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    const Address entry = executable->start + 0x100U;
    const Address post_call = entry + 1U;
    const Address loop_branch = entry + 2U;
    const Address loop_body = entry + 3U;
    const Address terminal = entry + 4U;
    const Address callee = entry + 0x20U;
    const auto instruction = [](Address address, sleigh_runtime::FlowKind kind, std::optional<Address> target,
                                bool fallthrough, bool is_terminal) {
        sleigh_runtime::Instruction result;
        result.address = address;
        result.length = 1;
        result.flow = {kind, target ? std::optional{sleigh_runtime::Varnode{"ram", *target, 8}} : std::nullopt,
                       fallthrough, is_terminal};
        return result;
    };

    ASSERT_TRUE(context.define_instruction(instruction(entry, sleigh_runtime::FlowKind::call, callee, true, false)));
    ASSERT_TRUE(
        context.define_instruction(instruction(post_call, sleigh_runtime::FlowKind::none, std::nullopt, true, false)));
    ASSERT_TRUE(context.define_instruction(
        instruction(loop_branch, sleigh_runtime::FlowKind::conditional_branch, terminal, true, false)));
    ASSERT_TRUE(context.define_instruction(
        instruction(loop_body, sleigh_runtime::FlowKind::conditional_branch, loop_branch, true, false)));
    ASSERT_TRUE(context.define_instruction(
        instruction(terminal, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.define_instruction(
        instruction(callee, sleigh_runtime::FlowKind::return_op, std::nullopt, false, true)));
    ASSERT_TRUE(context.create_function(entry));
    const auto& normal = context.functions().at(entry);
    EXPECT_TRUE(normal.body.contains(post_call));
    EXPECT_TRUE(normal.body.contains(loop_body));
    EXPECT_FALSE(normal.body.contains(callee));
    EXPECT_EQ(normal.instruction_starts.size(), 5U);
    EXPECT_TRUE(context.functions().at(entry).blocks.size() >= 2U);

    ASSERT_TRUE(context.set_flow_override(entry, FlowOverride::call_return, callee));
    ASSERT_TRUE(context.rebuild_function_body(entry));
    const auto& repaired = context.functions().at(entry);
    EXPECT_EQ(repaired.instruction_starts, (std::set<Address>{entry}));
    EXPECT_FALSE(repaired.body.contains(post_call));
    EXPECT_FALSE(repaired.body.contains(loop_branch));
    EXPECT_FALSE(repaired.body.contains(loop_body));
    EXPECT_FALSE(repaired.body.contains(callee));
}

/// Verifies the extended native listing model keeps string data and committed
/// signatures as first-class state instead of forcing analyzers to encode them
/// as unrelated bookmarks or comments.
TEST(AnalyzerPipelineTest, StoresStringAndFunctionSignatureState) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start + 0x200U;
    sleigh_runtime::Instruction instruction;
    instruction.address = entry;
    instruction.length = 1;
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    ASSERT_TRUE(context.create_function(entry));

    const auto string_region =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) {
                         return !region.headers && !region.executable && region.size >= 6U;
                     });
    // Loader header structures are not an empty scratch region; the same string contract is tested in untyped data.
    ASSERT_NE(string_region, context.image().memory_regions().end());
    const Address string_address = string_region->start;
    const auto imported_strings = context.strings();
    EXPECT_TRUE(context.add_string(StringRecord{string_address, 6U, 1U, "hello", "string", true, true, false}));
    EXPECT_EQ(context.strings().size(), imported_strings.size() + 1U);
    EXPECT_EQ(context.data().at(string_address).type, "string");
    for (const auto& imported : imported_strings) {
        // Import metadata is part of initial state; adding the test string must preserve every preexisting record.
        const auto retained = std::ranges::find_if(context.strings(), [&](const StringRecord& string) {
            return string.address == imported.address;
        });
        ASSERT_NE(retained, context.strings().end());
        EXPECT_EQ(std::tie(retained->address, retained->size, retained->character_width, retained->value,
                           retained->type, retained->terminated, retained->aligned, retained->existing),
                  std::tie(imported.address, imported.size, imported.character_width, imported.value,
                           imported.type, imported.terminated, imported.aligned, imported.existing));
    }

    const std::vector<FunctionParameter> parameters{{"value", "int32", "register", 0x20, 4, false}};
    EXPECT_TRUE(context.set_function_signature(entry, "__cdecl", "int32", parameters, false));
    ASSERT_EQ(context.functions().at(entry).parameters, parameters);
    EXPECT_EQ(context.functions().at(entry).calling_convention, "__cdecl");
    EXPECT_TRUE(context.functions().at(entry).signature_committed);
}

/// Verifies cached artifact totals stay identical to a full recount through function, reference, and import mutations.
TEST(AnalysisContextArtifactStatisticsTest, TracksAggregateCountsAcrossStateTransitionsAndRemoval) {
    // This integration binary includes PE imports, allowing the same fixture to cover external no-return accounting.
    const auto fixture_path = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "tests" / "data" /
                              "test_analyzers_integration.exe";
    auto image = pe::PeLoader::load_file(fixture_path);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);
    AnalysisContext context{std::move(*image), "x86-64.sla"};
    context.options().seed_provider_functions = false;

    // This independent recount is deliberately test-only; production snapshots use the maintained totals to avoid
    // repeatedly walking a GTA5-sized function and reference model around every analyzer callback.
    const auto expect_cached_totals_match_storage = [&]() {
        AnalysisContextArtifactStatistics expected{};
        for (const auto& [entry, function] : context.functions()) {
            static_cast<void>(entry);
            expected.stack_variables += function.stack_variables.size();
            expected.named_functions += function.name_source != SymbolSource::default_source ? 1U : 0U;
            expected.committed_signatures += function.signature_committed ? 1U : 0U;
            expected.no_return_functions += function.no_return ? 1U : 0U;
            expected.thunk_functions += function.thunk ? 1U : 0U;
            expected.functions_with_stack_frames +=
                function.stack_frame_size != 0U || function.stack_pointer_delta != 0 ||
                        function.frame_pointer.has_value() || !function.stack_variables.empty()
                    ? 1U
                    : 0U;
        }
        for (const auto& reference : context.references()) {
            expected.flow_overrides += reference.flow_override != FlowOverride::none ? 1U : 0U;
        }
        for (const auto& symbol : context.external_symbols()) {
            expected.external_no_return_symbols += symbol.no_return ? 1U : 0U;
        }

        const auto& actual = context.artifact_statistics();
        EXPECT_EQ(actual.stack_variables, expected.stack_variables);
        EXPECT_EQ(actual.named_functions, expected.named_functions);
        EXPECT_EQ(actual.committed_signatures, expected.committed_signatures);
        EXPECT_EQ(actual.no_return_functions, expected.no_return_functions);
        EXPECT_EQ(actual.thunk_functions, expected.thunk_functions);
        EXPECT_EQ(actual.functions_with_stack_frames, expected.functions_with_stack_frames);
        EXPECT_EQ(actual.flow_overrides, expected.flow_overrides);
        EXPECT_EQ(actual.external_no_return_symbols, expected.external_no_return_symbols);
    };
    expect_cached_totals_match_storage();

    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size >= 0x100U; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    Address entry = executable->start + 0x20U;
    const Address last_safe_entry = executable->start + executable->size - 0x80U;
    while (context.functions().contains(entry) && entry < last_safe_entry) {
        entry += 0x10U;
    }
    ASSERT_FALSE(context.functions().contains(entry));
    ASSERT_LT(entry + 0x40U, executable->start + executable->size);

    sleigh_runtime::Instruction function_return;
    function_return.address = entry;
    function_return.length = 1U;
    function_return.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(function_return)));
    ASSERT_TRUE(context.create_function(entry));
    expect_cached_totals_match_storage();

    ASSERT_TRUE(context.set_function_name(entry, "recovered_name", SymbolSource::user_defined));
    ASSERT_TRUE(context.set_function_signature(entry, "__fastcall", "void", {}, false, true));
    ASSERT_TRUE(context.set_function_no_return(entry, true));
    ASSERT_TRUE(context.set_function_thunk(entry, true));
    ASSERT_TRUE(context.set_function_stack_frame(entry, 0x20U, -0x20, std::string{"rbp"}));
    ASSERT_TRUE(context.add_stack_variable(entry, StackVariable{-8, 4U, "local", false}));
    expect_cached_totals_match_storage();

    // Reversing metadata independently proves the counters handle transitions in both directions before deletion.
    ASSERT_TRUE(context.set_function_thunk(entry, false));
    ASSERT_TRUE(context.set_function_no_return(entry, false));
    ASSERT_TRUE(context.set_function_signature(entry, "__fastcall", "void", {}, false, false));
    ASSERT_TRUE(context.set_function_stack_frame(entry, 0U, 0, std::nullopt));
    expect_cached_totals_match_storage();

    const Address source = entry + 0x20U;
    const Address target = entry + 0x40U;
    sleigh_runtime::Instruction branch;
    branch.address = source;
    branch.length = 2U;
    branch.flow = {sleigh_runtime::FlowKind::branch, sleigh_runtime::Varnode{"ram", target, 8U}, false, true};
    sleigh_runtime::Instruction target_return;
    target_return.address = target;
    target_return.length = 1U;
    target_return.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(branch)));
    ASSERT_TRUE(context.define_instruction(std::move(target_return)));
    // Instruction insertion has already materialized the direct jump, so the test reuses that canonical edge.
    ASSERT_TRUE(std::any_of(context.references().begin(), context.references().end(), [&](const Reference& reference) {
        return reference.source == source && reference.target == target &&
               reference.kind == ReferenceKind::unconditional_jump;
    }));
    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::call_return, target));
    expect_cached_totals_match_storage();
    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::none, target));

    ASSERT_FALSE(context.external_symbols().empty());
    const Address import_address = context.external_symbols().front().iat_address;
    ASSERT_TRUE(context.set_external_no_return(import_address, true));
    expect_cached_totals_match_storage();
    ASSERT_TRUE(context.set_external_no_return(import_address, false));

    ASSERT_TRUE(context.set_function_no_return(entry, true));
    ASSERT_TRUE(context.set_function_thunk(entry, true));
    ASSERT_TRUE(context.set_function_signature(entry, "__fastcall", "void", {}, false, true));
    ASSERT_TRUE(context.remove_function(entry));
    expect_cached_totals_match_storage();
}

/// Verifies flow repair accepts a shared-return jump and converts it to a
/// call-return edge, matching SharedReturnJumpAnalyzer's required mutation.
TEST(AnalyzerPipelineTest, ConvertsSharedReturnJumpToCallReturn) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address source = executable->start + 0x300U;
    const Address target = source + 0x10U;
    sleigh_runtime::Instruction source_instruction;
    source_instruction.address = source;
    source_instruction.length = 2;
    source_instruction.flow = {sleigh_runtime::FlowKind::branch, sleigh_runtime::Varnode{"ram", target, 8}, false,
                               true};
    sleigh_runtime::Instruction target_instruction;
    target_instruction.address = target;
    target_instruction.length = 1;
    target_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(source_instruction)));
    ASSERT_TRUE(context.define_instruction(std::move(target_instruction)));
    ASSERT_TRUE(context.add_reference(Reference{source, target, ReferenceKind::unconditional_jump, std::nullopt,
                                                std::nullopt, FlowOverride::none, false}));
    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::call_return, target));
    const auto& reference = context.references().back();
    EXPECT_EQ(reference.kind, ReferenceKind::unconditional_call);
    EXPECT_EQ(reference.flow_override, FlowOverride::call_return);
    // The source is an unconditional JMP. Converting its reference to CALL_RETURN does not make the instruction
    // itself fall through; the Listing must not invent a sequential edge for a terminal branch.
    EXPECT_EQ(reference.fallthrough, std::nullopt);
    ASSERT_TRUE(context.set_flow_override(source, FlowOverride::none, target));
    EXPECT_EQ(context.references().back().kind, ReferenceKind::unconditional_jump);
    EXPECT_EQ(context.references().back().flow_override, FlowOverride::none);
}

/// Verifies address-table publication is atomic when the table range collides
/// with code, preventing a record without corresponding listing data.
TEST(AnalyzerPipelineTest, RejectsAddressTableThatCannotCreateData) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address entry = executable->start + 0x400U;
    sleigh_runtime::Instruction instruction;
    instruction.address = entry;
    instruction.length = 8;
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    EXPECT_FALSE(context.add_address_table(AddressTableRecord{entry, 8U, {entry + 0x20U}, false, false, false}));
    EXPECT_TRUE(context.address_tables().empty());
    EXPECT_FALSE(context.data().contains(entry));
}

/// Verifies address-table preflight retains an older overlapping instruction even when the nearest start lies outside
/// the table cell; the exact page index must protect permissive direct-insertion semantics.
TEST(AnalyzerPipelineTest, RejectsAddressTableCoveredByOlderOverlappingInstruction) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size >= 0x40U; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address table = executable->start + 0x10U;

    sleigh_runtime::Instruction older_overlapping;
    older_overlapping.address = table - 0x10U;
    older_overlapping.length = 0x20U;
    older_overlapping.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(older_overlapping)));

    sleigh_runtime::Instruction nearest_but_disjoint;
    nearest_but_disjoint.address = table - 0x08U;
    nearest_but_disjoint.length = 1U;
    nearest_but_disjoint.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(nearest_but_disjoint)));

    EXPECT_FALSE(context.add_address_table(AddressTableRecord{table, 8U, {table + 0x20U}, false, false, false}));
    EXPECT_TRUE(context.address_tables().empty());
    EXPECT_FALSE(context.data().contains(table));
}

/// Verifies the hash index rejects only complete duplicate identities and retains facts in their original order.
TEST(AnalysisContextConstantFactTest, HashIndexPreservesExactDuplicateSemantics) {
    auto context = load_shared_fixture("function_body");
    const ConstantFact original{0x1010U, sleigh_runtime::Varnode{"register", 0x20U, 4U}, 0x1234U, true,
                                0x1000U};

    EXPECT_TRUE(context.add_constant_fact(original));
    EXPECT_FALSE(context.add_constant_fact(original));

    ConstantFact changed_instruction = original;
    changed_instruction.instruction += 1U;
    EXPECT_TRUE(context.add_constant_fact(changed_instruction));

    ConstantFact changed_space = original;
    changed_space.location.space = std::string{"unique"};
    EXPECT_TRUE(context.add_constant_fact(changed_space));

    ConstantFact changed_offset = original;
    changed_offset.location.offset += 1U;
    EXPECT_TRUE(context.add_constant_fact(changed_offset));

    ConstantFact changed_size = original;
    changed_size.location.size += 1U;
    EXPECT_TRUE(context.add_constant_fact(changed_size));

    ConstantFact changed_value = original;
    changed_value.value += 1U;
    EXPECT_TRUE(context.add_constant_fact(changed_value));

    ConstantFact changed_path_precision = original;
    changed_path_precision.path_stable = false;
    EXPECT_TRUE(context.add_constant_fact(changed_path_precision));

    ConstantFact changed_function = original;
    changed_function.function_entry += 1U;
    EXPECT_TRUE(context.add_constant_fact(changed_function));

    EXPECT_FALSE(context.add_constant_fact(original));
    ASSERT_EQ(context.constant_facts().size(), 8U);
    EXPECT_EQ(context.constant_facts().front().instruction, original.instruction);
    EXPECT_EQ(context.constant_facts().back().function_entry, changed_function.function_entry);
}

/// Verifies code-unit insertion rejects a data collision and accepts the
/// inclusive maximum-address one-byte boundary without arithmetic overflow.
TEST(AnalyzerPipelineTest, EnforcesCodeDataExclusionAndMaximumAddress) {
    auto context = load_shared_fixture("function_body");
    // These defaults are part of the original analyzer contracts: Condense
    // Filler Bytes is enabled, while Address Tables is explicitly opt-in.
    EXPECT_TRUE(context.options().condense_filler_bytes);
    EXPECT_FALSE(context.options().create_address_tables);
    EXPECT_TRUE(context.options().shared_return_assume_contiguous_functions_only);
    EXPECT_FALSE(context.options().shared_return_allow_conditional_jumps);
    const auto non_executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return !region.headers && !region.executable; });
    // Choose actual data bytes instead of treating the newly defined DOS structure's offcut as an empty CodeUnit.
    ASSERT_NE(non_executable, context.image().memory_regions().end());
    Address collision = non_executable->start;
    while (context.instructions().contains(collision) || context.data().contains(collision)) {
        ++collision;
    }
    ASSERT_TRUE(context.add_data(DataObject{collision, 1U, "byte"}));
    sleigh_runtime::Instruction conflicting;
    conflicting.address = collision;
    conflicting.length = 1U;
    conflicting.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    EXPECT_FALSE(context.define_instruction(std::move(conflicting)));

    sleigh_runtime::Instruction boundary;
    boundary.address = std::numeric_limits<Address>::max();
    boundary.length = 1U;
    boundary.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    EXPECT_TRUE(context.define_instruction(std::move(boundary)));
}

/// Verifies data overlap checks inspect only neighboring ordered code units in a normal non-overlapping listing.
TEST(AnalysisContextDataOverlapTest, UsesOrderedCodeUnitNeighborsForDataRanges) {
    auto context = load_shared_fixture("function_body");
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size >= 16U; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    sleigh_runtime::Instruction first;
    first.address = executable->start;
    first.length = 5U;
    first.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(first)));

    sleigh_runtime::Instruction next;
    next.address = executable->start + 10U;
    next.length = 1U;
    next.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(next)));

    // The public guard and data admission must agree at the inclusive end byte and across the following gap.
    EXPECT_TRUE(context.instruction_range_overlaps(executable->start + 4U, executable->start + 4U));
    EXPECT_FALSE(context.instruction_range_overlaps(executable->start + 5U, executable->start + 6U));
    EXPECT_FALSE(context.add_data(DataObject{executable->start + 4U, 1U, "overlapping byte"}));
    EXPECT_TRUE(context.add_data(DataObject{executable->start + 5U, 2U, "non-code bytes"}));
    EXPECT_TRUE(context.data().contains(executable->start + 5U));
}

/// Verifies data insertion detects a spanning predecessor and bounded successor overlaps after the map grows.
TEST(AnalysisContextDataOverlapTest, UsesOrderedDataNeighborsForRangeChecks) {
    auto context = load_shared_fixture("function_body");
    const auto region =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& candidate) {
                         return !candidate.headers && candidate.initialized && candidate.size >= 0x120U;
                     });
    ASSERT_NE(region, context.image().memory_regions().end());

    // Pick an empty interval away from loader-created objects so the assertions exercise only this context's inserts.
    const auto is_unlisted = [&](Address start, Address end) {
        if (context.instruction_range_overlaps(start, end)) {
            return false;
        }
        auto candidate = context.data().upper_bound(start);
        if (candidate != context.data().begin()) {
            const auto previous = std::prev(candidate);
            const auto previous_end = previous->first + previous->second.size - 1U;
            if (previous_end >= start) {
                return false;
            }
        }
        candidate = context.data().lower_bound(start);
        return candidate == context.data().end() || candidate->first > end;
    };
    std::optional<Address> base;
    // All 128 sparse objects and the final neighbor fit in 0x120 bytes; header data is not cleared for test setup.
    const Address last_start = region->start + region->size - 0x120U;
    for (Address candidate = region->start; candidate <= last_start; ++candidate) {
        if (is_unlisted(candidate, candidate + 0x11FU)) {
            base = candidate;
            break;
        }
    }
    ASSERT_TRUE(base.has_value());

    ASSERT_TRUE(context.add_data(DataObject{*base, 4U, "undefined"}));
    EXPECT_FALSE(context.add_data(DataObject{*base + 2U, 1U, "byte"}));
    EXPECT_TRUE(context.add_data(DataObject{*base + 4U, 1U, "byte"}));

    // Sparse objects keep the fixture modest while forcing range checks to navigate a populated ordered map.
    for (Address index = 0U; index < 128U; ++index) {
        ASSERT_TRUE(context.add_data(DataObject{*base + 0x20U + index * 2U, 1U, "byte"}));
    }
    EXPECT_FALSE(context.add_data(DataObject{*base + 0x21U, 2U, "overlaps successor"}));
    EXPECT_TRUE(context.add_data(DataObject{*base + 0x21U, 1U, "gap byte"}));
    EXPECT_FALSE(context.add_data(DataObject{*base + 0x21U, 3U, "overlaps later successor"}));

    // Instruction insertion uses the same ordered data neighbors, so table growth cannot turn code checks quadratic.
    sleigh_runtime::Instruction inside_spanning_data;
    inside_spanning_data.address = *base + 2U;
    inside_spanning_data.length = 1U;
    inside_spanning_data.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    EXPECT_FALSE(context.define_instruction(std::move(inside_spanning_data)));

    sleigh_runtime::Instruction spanning_sparse_data;
    spanning_sparse_data.address = *base + 0x11DU;
    spanning_sparse_data.length = 2U;
    spanning_sparse_data.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    EXPECT_FALSE(context.define_instruction(std::move(spanning_sparse_data)));

    sleigh_runtime::Instruction clear_neighbor;
    clear_neighbor.address = *base + 0x11FU;
    clear_neighbor.length = 1U;
    clear_neighbor.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    EXPECT_TRUE(context.define_instruction(std::move(clear_neighbor)));
}

/// Verifies overlapping code units use exact page-index checks and later direct insertions remain visible.
TEST(AnalysisContextDataOverlapTest, IndexesDirectInstructionOverlapsForDataChecks) {
    auto context = load_shared_fixture("function_body");
    const std::size_t loader_data_count = context.data().size();
    const auto executable =
        std::find_if(context.image().memory_regions().begin(), context.image().memory_regions().end(),
                     [](const pe::MemoryRegion& region) { return region.executable && region.size >= 32U; });
    ASSERT_NE(executable, context.image().memory_regions().end());

    sleigh_runtime::Instruction long_instruction;
    long_instruction.address = executable->start;
    long_instruction.length = 16U;
    long_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(long_instruction)));

    sleigh_runtime::Instruction overlapping_instruction;
    overlapping_instruction.address = executable->start + 4U;
    overlapping_instruction.length = 1U;
    overlapping_instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(overlapping_instruction)));

    // The nearest preceding instruction ends before this byte, but the older long unit still covers it; this query
    // forces the lazy index to preserve the exact intersection behavior without walking the whole listing.
    EXPECT_TRUE(context.instruction_range_overlaps(executable->start + 8U, executable->start + 8U));
    EXPECT_EQ(context.instruction_overlap_query_count(), 1U);
    EXPECT_FALSE(context.add_data(DataObject{executable->start + 8U, 1U, "inside older code unit"}));
    EXPECT_EQ(context.data().size(), loader_data_count);
    EXPECT_EQ(context.instruction_overlap_query_count(), 2U);
    EXPECT_GT(context.instruction_overlap_index_page_count(), 0U);
    EXPECT_GE(context.instruction_overlap_indexed_interval_count(), 2U);

    // Direct insertions are permitted after index construction, so the page bucket must receive the new interval.
    sleigh_runtime::Instruction inserted_after_index;
    inserted_after_index.address = executable->start + 20U;
    inserted_after_index.length = 4U;
    inserted_after_index.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(inserted_after_index)));
    EXPECT_FALSE(context.add_data(DataObject{executable->start + 22U, 1U, "inside later code unit"}));
    EXPECT_EQ(context.instruction_overlap_query_count(), 3U);
}

/// Checks that the selected phase overrides ordinary priorities and cold/warm results match uncached analysis.
TEST(AnalyzerPhaseCacheTest, StoresSelectedPhaseAndRestoresEquivalentContext) {
    /// Captures the entity totals and relation identities that must remain equivalent across scheduler modes.
    struct RunSnapshot final {
        /// Whether all scheduled callbacks completed without an analysis error.
        bool completed{};
        /// Whether the current run published a complete cache checkpoint.
        bool cache_stored{};
        /// Whether the current run restored a compatible cache checkpoint.
        bool cache_restored{};
        /// Number of preferred callbacks represented by the checkpoint or warm restore.
        std::size_t cacheable_invocations{};
        /// Largest live cache count reported before or after the checkpoint boundary.
        std::size_t maximum_reported_cacheable_invocations{};
        /// Calls to the explicitly registered disabled no-op fixture analyzer.
        std::size_t disabled_callback_invocations{};
        /// Final number of retained instructions in the fixture context.
        std::size_t instructions{};
        /// Final number of selected functions in the fixture context.
        std::size_t functions{};
        /// Final number of canonical references in the fixture context.
        std::size_t references{};
        /// Stable reference fields sorted to ignore legal insertion-order differences between scheduler modes.
        std::vector<std::tuple<Address, Address, ReferenceKind, std::optional<std::size_t>, std::optional<std::int64_t>>>
            reference_identities;
        /// Callback order observed in this fresh manager instance.
        std::vector<std::string> callback_order;
        /// Joined diagnostic text, retained so failed setup or execution is visible in a normal assertion.
        std::string errors;
    };

    ScopedTemporaryDirectory cache_root;
    ScopedEnvironmentValue enabled{"RECODE_ANALYZER_PHASE_CACHE", std::string{"0"}};
    ScopedEnvironmentValue directory{"RECODE_ANALYZER_PHASE_CACHE_DIRECTORY", cache_root.path().string()};
    ScopedEnvironmentValue analyzers{"RECODE_ANALYZER_PHASE_CACHE_ANALYZERS", std::string{"Cache Preferred Fixture"}};

    const auto run_once = [&](bool enable_cache, std::int32_t preferred_priority,
                              std::int32_t deferred_priority, std::string_view configuration_identity,
                              bool register_disabled_fixture) {
        enabled.set(enable_cache ? std::optional<std::string>{"1"} : std::optional<std::string>{"0"});
        analyzers.set(register_disabled_fixture
                          ? std::optional<std::string>{"*"}
                          : std::optional<std::string>{"Cache Preferred Fixture"});
        auto context = load_shared_fixture("function_body");
        context.options().seed_provider_functions = false;
        context.options().non_returning_functions = false;
        context.options().known_non_returning_functions = false;
        context.set_analyzer_cache_configuration_identity(std::string{configuration_identity});

        const auto executable = std::ranges::find_if(context.image().memory_regions(),
                                                     [](const pe::MemoryRegion& region) {
                                                         return region.executable && region.size > 0x121U;
                                                     });
        if (executable == context.image().memory_regions().end()) {
            throw std::runtime_error("The cache fixture has no executable region covering both relation sources.");
        }
        const Address preferred_source = executable->start + 0x100U;
        const Address deferred_source = executable->start + 0x120U;
        std::vector<std::string> callback_order;
        std::size_t disabled_callback_invocations{};
        AutoAnalysisManager manager{context};
        if (register_disabled_fixture) {
            manager.register_analyzer(std::make_unique<CacheDisabledFixtureAnalyzer>(disabled_callback_invocations));
        }
        manager.register_analyzer(std::make_unique<CachePreferredFixtureAnalyzer>(
            callback_order, preferred_source, preferred_priority));
        manager.register_analyzer(std::make_unique<CacheDeferredFixtureAnalyzer>(
            callback_order, deferred_source, deferred_priority));
        std::size_t maximum_reported_cacheable_invocations{};
        /// Retains the greatest cache-call count exposed by scheduler progress for the parity assertions below.
        manager.set_progress_handler([&](const AnalysisProgressSnapshot& progress) {
            maximum_reported_cacheable_invocations =
                std::max(maximum_reported_cacheable_invocations, progress.phase_cache_invocation_count);
        });
        const AnalysisResult result = manager.analyze();

        RunSnapshot snapshot;
        snapshot.completed = result.completed;
        snapshot.cache_stored = result.cache_stored;
        snapshot.cache_restored = result.cache_restored;
        snapshot.cacheable_invocations = result.cacheable_invocations;
        snapshot.maximum_reported_cacheable_invocations = maximum_reported_cacheable_invocations;
        snapshot.disabled_callback_invocations = disabled_callback_invocations;
        snapshot.instructions = context.instructions().size();
        snapshot.functions = context.functions().size();
        snapshot.references = context.references().size();
        snapshot.callback_order = std::move(callback_order);
        for (const auto& error : result.errors) {
            if (!snapshot.errors.empty()) {
                snapshot.errors += "; ";
            }
            snapshot.errors += error;
        }
        for (const auto& reference : context.references()) {
            snapshot.reference_identities.emplace_back(reference.source, reference.target, reference.kind,
                                                        reference.operand_index, reference.stack_offset);
        }
        std::ranges::sort(snapshot.reference_identities);
        return snapshot;
    };

    // The selected callback naturally precedes ordinary work here and emits another selected event before the
    // checkpoint. Later ordinary work emits a fresh event that must run the selected callback after the boundary.
    const RunSnapshot uncached = run_once(false, 1, 200, "cache-safe-priority-fixture-v1", false);
    ASSERT_TRUE(uncached.completed) << uncached.errors;
    ASSERT_FALSE(uncached.callback_order.empty());
    EXPECT_EQ(uncached.callback_order.front(), "preferred");

    const RunSnapshot cold = run_once(true, 1, 200, "cache-safe-priority-fixture-v1", false);
    ASSERT_TRUE(cold.completed) << cold.errors;
    EXPECT_TRUE(cold.cache_stored);
    EXPECT_FALSE(cold.cache_restored);
    EXPECT_GE(cold.cacheable_invocations, 2U)
        << "The initial memory callback and its emitted reference callback must both run before the boundary.";
    EXPECT_EQ(cold.maximum_reported_cacheable_invocations, cold.cacheable_invocations);
    ASSERT_FALSE(cold.callback_order.empty());
    EXPECT_EQ(cold.callback_order.front(), "preferred")
        << "Selected work starts the checkpoint phase before ordinary callbacks.";
    const auto ordinary_position = std::ranges::find(cold.callback_order, "deferred");
    ASSERT_NE(ordinary_position, cold.callback_order.end());
    EXPECT_TRUE(std::ranges::all_of(cold.callback_order.begin(), ordinary_position,
                                    [](const std::string& name) { return name == "preferred"; }));
    EXPECT_EQ(cold.callback_order.back(), "preferred")
        << "A reference emitted by the deferred analyzer must schedule the preferred analyzer in ordinary phase.";

    const RunSnapshot warm = run_once(true, 1, 200, "cache-safe-priority-fixture-v1", false);
    ASSERT_TRUE(warm.completed) << warm.errors;
    EXPECT_FALSE(warm.cache_stored);
    EXPECT_TRUE(warm.cache_restored);
    EXPECT_EQ(warm.cacheable_invocations, cold.cacheable_invocations);
    EXPECT_EQ(warm.maximum_reported_cacheable_invocations, warm.cacheable_invocations);
    EXPECT_EQ(warm.callback_order, (std::vector<std::string>{"deferred", "preferred"}));
    EXPECT_EQ(cold.instructions, uncached.instructions);
    EXPECT_EQ(cold.functions, uncached.functions);
    EXPECT_EQ(cold.references, uncached.references);
    EXPECT_EQ(cold.reference_identities, uncached.reference_identities);
    EXPECT_EQ(warm.instructions, uncached.instructions);
    EXPECT_EQ(warm.functions, uncached.functions);
    EXPECT_EQ(warm.references, uncached.references);
    EXPECT_EQ(warm.reference_identities, uncached.reference_identities);

    // The selected callback has a numerically later legacy priority, but cache mode must still finish its phase first.
    // The later ordinary event then schedules a normal, uncached selected callback after the checkpoint.
    const RunSnapshot inverted_uncached = run_once(false, 200, 1, "cache-inverted-priority-fixture-v1", false);
    const RunSnapshot inverted_cold = run_once(true, 200, 1, "cache-inverted-priority-fixture-v1", false);
    const RunSnapshot inverted_warm = run_once(true, 200, 1, "cache-inverted-priority-fixture-v1", false);
    ASSERT_TRUE(inverted_uncached.completed) << inverted_uncached.errors;
    ASSERT_TRUE(inverted_cold.completed) << inverted_cold.errors;
    ASSERT_TRUE(inverted_warm.completed) << inverted_warm.errors;
    EXPECT_EQ(inverted_uncached.callback_order,
              (std::vector<std::string>{"deferred", "preferred", "preferred"}));
    EXPECT_TRUE(inverted_cold.cache_stored);
    EXPECT_FALSE(inverted_cold.cache_restored);
    EXPECT_FALSE(inverted_warm.cache_stored);
    EXPECT_TRUE(inverted_warm.cache_restored);
    EXPECT_GE(inverted_cold.cacheable_invocations, 2U)
        << "The selected memory callback and the reference callback it emits must both be checkpointed.";
    EXPECT_EQ(inverted_cold.maximum_reported_cacheable_invocations, inverted_cold.cacheable_invocations);
    EXPECT_EQ(inverted_warm.cacheable_invocations, inverted_cold.cacheable_invocations);
    EXPECT_EQ(inverted_warm.maximum_reported_cacheable_invocations, inverted_warm.cacheable_invocations);
    EXPECT_EQ(inverted_cold.callback_order,
              (std::vector<std::string>{"preferred", "preferred", "deferred", "preferred"}));
    EXPECT_EQ(inverted_warm.callback_order, (std::vector<std::string>{"deferred", "preferred"}));
    EXPECT_EQ(inverted_cold.reference_identities, inverted_uncached.reference_identities);
    EXPECT_EQ(inverted_warm.reference_identities, inverted_uncached.reference_identities);
    EXPECT_EQ(inverted_cold.instructions, inverted_uncached.instructions);
    EXPECT_EQ(inverted_cold.functions, inverted_uncached.functions);
    EXPECT_EQ(inverted_warm.instructions, inverted_uncached.instructions);
    EXPECT_EQ(inverted_warm.functions, inverted_uncached.functions);

    // Normal dispatch skips the option-disabled callback. Explicit phase-cache selection still runs it once while
    // creating the checkpoint, while a warm restore replays the checkpoint without invoking it again.
    const RunSnapshot disabled_uncached = run_once(
        false, 200, 400, "cache-explicit-disabled-priority-fixture-v1", true);
    const RunSnapshot disabled_cold = run_once(
        true, 200, 400, "cache-explicit-disabled-priority-fixture-v1", true);
    const RunSnapshot disabled_warm = run_once(
        true, 200, 400, "cache-explicit-disabled-priority-fixture-v1", true);
    ASSERT_TRUE(disabled_uncached.completed) << disabled_uncached.errors;
    ASSERT_TRUE(disabled_cold.completed) << disabled_cold.errors;
    ASSERT_TRUE(disabled_warm.completed) << disabled_warm.errors;
    EXPECT_EQ(disabled_uncached.disabled_callback_invocations, 0U);
    EXPECT_EQ(disabled_cold.disabled_callback_invocations, 1U);
    EXPECT_EQ(disabled_warm.disabled_callback_invocations, 0U);
    EXPECT_TRUE(disabled_cold.cache_stored);
    EXPECT_TRUE(disabled_warm.cache_restored);
    EXPECT_GT(disabled_cold.cacheable_invocations, 0U);
    EXPECT_EQ(disabled_cold.maximum_reported_cacheable_invocations, disabled_cold.cacheable_invocations);
    EXPECT_EQ(disabled_warm.maximum_reported_cacheable_invocations, disabled_warm.cacheable_invocations);
    EXPECT_EQ(disabled_cold.reference_identities, disabled_uncached.reference_identities);
    EXPECT_EQ(disabled_warm.reference_identities, disabled_uncached.reference_identities);
}

/// Alignment consumes only its requested undefined subrange and retains both neighboring fragments.
TEST(AnalysisContextAlignmentDataTest, SplitsUndefinedUnitAroundAlignment) {
    auto context = load_shared_fixture("function_body");
    const Address start = context.image().optional_header().image_base + context.image().optional_header().address_of_entry_point;
    ASSERT_TRUE(context.add_data(DataObject{start, 32U, "undefined"}));
    ASSERT_TRUE(context.add_alignment_data(DataObject{start + 8U, 8U, "alignment"}));

    ASSERT_TRUE(context.data().contains(start));
    EXPECT_EQ(context.data().at(start).size, 8U);
    EXPECT_EQ(context.data().at(start).type, "undefined");
    ASSERT_TRUE(context.data().contains(start + 8U));
    EXPECT_EQ(context.data().at(start + 8U).size, 8U);
    EXPECT_TRUE(context.data().at(start + 8U).alignment);
    ASSERT_TRUE(context.data().contains(start + 16U));
    EXPECT_EQ(context.data().at(start + 16U).size, 16U);
    EXPECT_EQ(context.data().at(start + 16U).type, "undefined");
}

/// A later defined-data conflict leaves earlier undefined units intact instead of partially clearing them.
TEST(AnalysisContextAlignmentDataTest, RejectsDefinedDataWithoutChangingUndefinedPrefix) {
    auto context = load_shared_fixture("function_body");
    const Address start = context.image().optional_header().image_base + context.image().optional_header().address_of_entry_point;
    ASSERT_TRUE(context.add_data(DataObject{start, 8U, "undefined"}));
    ASSERT_TRUE(context.add_data(DataObject{start + 8U, 8U, "pointer"}));
    const auto count = context.data().size();
    const auto sequence = context.latest_mutation_sequence();

    EXPECT_FALSE(context.add_alignment_data(DataObject{start, 16U, "alignment"}));
    EXPECT_EQ(context.data().size(), count);
    EXPECT_EQ(context.latest_mutation_sequence(), sequence);
    EXPECT_EQ(context.data().at(start).type, "undefined");
    EXPECT_EQ(context.data().at(start).size, 8U);
    EXPECT_EQ(context.data().at(start + 8U).type, "pointer");
}

/// Mapped bytes with no stored data are virtual undefined units; code and invalid extents remain protected.
TEST(AnalysisContextAlignmentDataTest, AcceptsImplicitUndefinedMemoryButRejectsCodeAndOverflow) {
    auto context = load_shared_fixture("function_body");
    const Address start = context.image().optional_header().image_base + context.image().optional_header().address_of_entry_point;
    ASSERT_TRUE(context.add_alignment_data(DataObject{start, 8U, "alignment"}));
    EXPECT_TRUE(context.data().at(start).alignment);

    sleigh_runtime::Instruction instruction;
    instruction.address = start + 0x40U;
    instruction.length = 1U;
    instruction.flow = {sleigh_runtime::FlowKind::return_op, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(instruction)));
    EXPECT_FALSE(context.add_alignment_data(DataObject{start + 0x40U, 1U, "alignment"}));
    EXPECT_FALSE(context.add_alignment_data(DataObject{std::numeric_limits<Address>::max(), 2U, "alignment"}));
    EXPECT_FALSE(context.add_alignment_data(DataObject{start + 0x80U, 0U, "alignment"}));
}

/// Java PE loading defines the DOS program, optional Rich table, NT datatype, and each complete section header.
TEST(AnalysisContextPeHeaderTest, SeedsHeaderStructuresIncludingDosStubBeforeAnalysis) {
    auto context = load_shared_fixture("function_body");
    const Address base = context.image().optional_header().image_base;
    const auto& rich = context.image().rich_header();
    const auto nt_offset = context.image().dos_header().e_lfanew;
    ASSERT_LT(nt_offset, 0x10000U);
    ASSERT_GT(nt_offset, 64U);
    const auto expected_dos_size = rich && rich->size != 0U ? rich->offset : nt_offset;
    ASSERT_TRUE(context.data().contains(base));
    EXPECT_EQ(context.data().at(base).type, "IMAGE_DOS_HEADER");
    EXPECT_EQ(context.data().at(base).size, expected_dos_size);
    if (rich && rich->size != 0U) {
        // The DOS program ends at the Rich offset; each structure occupies its own non-overlapping CodeUnit.
        ASSERT_TRUE(context.data().contains(base + rich->offset));
        EXPECT_EQ(context.data().at(base + rich->offset).type, "IMAGE_RICH_HEADER");
        EXPECT_EQ(context.data().at(base + rich->offset).size, rich->size);
    }
    const auto& optional = context.image().optional_header();
    ASSERT_TRUE(context.data().contains(base + nt_offset));
    EXPECT_EQ(context.data().at(base + nt_offset).type,
              optional.pe32_plus ? "IMAGE_NT_HEADERS64" : "IMAGE_NT_HEADERS32");
    EXPECT_EQ(context.data().at(base + nt_offset).size,
              24U + (optional.pe32_plus ? 112U : 96U) + std::min(optional.number_of_rva_and_sizes, 16U) * 8U);
    const Address sections = base + nt_offset + 24U + context.image().coff_header().size_of_optional_header;
    for (std::size_t index = 0U; index < context.image().sections().size(); ++index) {
        const Address address = sections + index * 40U;
        ASSERT_TRUE(context.data().contains(address));
        EXPECT_EQ(context.data().at(address).type, "IMAGE_SECTION_HEADER");
        EXPECT_EQ(context.data().at(address).size, 40U);
    }
}

/// Typed headers protect their bytes, but unused mapped header padding remains eligible as virtual undefined Data.
TEST(AnalysisContextPeHeaderTest, ProtectsDefinedHeadersWithoutExcludingUnusedHeaderPadding) {
    auto context = load_shared_fixture("function_body");
    const Address base = context.image().optional_header().image_base;
    EXPECT_FALSE(context.add_alignment_data(DataObject{base + 0x40U, 1U, "alignment"}));
    EXPECT_EQ(context.disassemble_flow(base + 0x4dU), 0U);

    const Address section_end = base + context.image().dos_header().e_lfanew + 24U +
                                context.image().coff_header().size_of_optional_header +
                                context.image().sections().size() * 40U;
    ASSERT_TRUE(context.image().find_memory_region(section_end, 1U).has_value());
    EXPECT_TRUE(context.add_alignment_data(DataObject{section_end, 1U, "alignment"}));
}

/// x86 PE defaults come from x86.pspec, so imm32 pushes consume five bytes and later code starts remain aligned.
TEST(AnalysisContextProcessorDefaultsTest, DecodesI386OperandsUsingProtectedMode32BitDefaults) {
    const auto fixture = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "windows_pe_x86_propagate_external_parameters" /
                         "tests" / "data" / "test_windows_pe_x86_propagate_external_parameters.exe";
    auto image = pe::PeLoader::load_file(fixture);
    ASSERT_TRUE(image.has_value());
    ASSERT_EQ(image->coff_header().machine, pe::Machine::i386);
    // The preserved runtime compiles x86-64.sla for both PE machine modes; longMode=0 selects i386 semantics.
    AnalysisContext context{std::move(*image), "x86-64.sla"};

    const auto first_address_argument = context.decode(0x401015U);
    ASSERT_TRUE(first_address_argument.has_value());
    EXPECT_EQ(first_address_argument->mnemonic, "PUSH");
    EXPECT_EQ(first_address_argument->length, 5U);
    const auto second_address_argument = context.decode(0x40101aU);
    ASSERT_TRUE(second_address_argument.has_value());
    EXPECT_EQ(second_address_argument->mnemonic, "PUSH");
    EXPECT_EQ(second_address_argument->length, 5U);
    const auto final_zero_argument = context.decode(0x40101fU);
    ASSERT_TRUE(final_zero_argument.has_value());
    EXPECT_EQ(final_zero_argument->mnemonic, "PUSH");
    EXPECT_EQ(final_zero_argument->length, 2U);
}

/// Loader-created export strings keep their raw CString extents instead of being scored/padded as new analyzer data.
TEST(AnalysisContextPeHeaderTest, SeedsExportNamesWithUnpaddedTerminatedCStringExtents) {
    const auto fixture = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "ascii_strings" / "tests" / "data" /
                         "test_ascii_strings.exe";
    auto image = pe::PeLoader::load_file(fixture);
    ASSERT_TRUE(image.has_value()) << (image ? "" : image.error().message);
    ASSERT_TRUE(image->exports().has_value());
    const Address dll_address = image->optional_header().image_base + image->exports()->name_rva;
    const auto expected_dll_size = image->exports()->name.size() + 1U;
    AnalysisContext context{std::move(*image), "x86-64.sla"};

    // The fresh Ghidra 12.3 fixture oracle contains nine imported CStrings plus five nested header char arrays.
    // Restrict this assertion to the supported CString family, leaving nested components as separately tracked work.
    EXPECT_EQ(std::ranges::count_if(context.strings(), [](const StringRecord& string) {
                  return string.type == "TerminatedCString";
              }),
              9);
    ASSERT_TRUE(context.data().contains(dll_address));
    EXPECT_EQ(context.data().at(dll_address).type, "TerminatedCString");
    EXPECT_EQ(context.data().at(dll_address).size, expected_dll_size);
    EXPECT_TRUE(context.data().at(dll_address).string_data);
    const auto exported_name = std::ranges::find_if(context.strings(), [](const StringRecord& string) {
        return string.value == "ascii_wide_text";
    });
    ASSERT_NE(exported_name, context.strings().end());
    EXPECT_EQ(exported_name->size, 16U);
    EXPECT_TRUE(exported_name->terminated);
    EXPECT_TRUE(exported_name->existing);
    EXPECT_FALSE(exported_name->aligned);
    const auto padding = context.image().read_memory_window(exported_name->address + 16U, 3U);
    ASSERT_TRUE(padding.has_value());
    ASSERT_EQ(padding->size(), 3U);
    EXPECT_TRUE(std::ranges::all_of(*padding, [](pe::Byte byte) { return byte == pe::Byte{}; }));
}

/// Ghidra's DefinedStringIterator includes signature/section fields without turning them into top-level CodeUnits.
TEST(AnalysisContextStringComponentTest, ResolvesHeaderFieldsWithoutShadowingListingOwners) {
    const auto fixture = std::filesystem::path{ANALYZER_FIXTURE_DIR} / "ascii_strings" / "tests" / "data" /
                         "test_ascii_strings.exe";
    auto image = pe::PeLoader::load_file(fixture);
    ASSERT_TRUE(image.has_value());
    const Address base = image->optional_header().image_base;
    const Address nt = base + image->dos_header().e_lfanew;
    AnalysisContext context{std::move(*image), "x86-64.sla"};
    const auto* mz = context.defined_string_at(base);
    ASSERT_NE(mz, nullptr);
    EXPECT_EQ(mz->type, "char[2]");
    EXPECT_EQ(mz->size, 2U);
    EXPECT_EQ(mz->value, "MZ");
    EXPECT_EQ(context.data().at(base).type, "IMAGE_DOS_HEADER");
    EXPECT_FALSE(context.data().at(base).string_data);
    EXPECT_EQ(context.defined_string_at(base + 1U), nullptr);
    ASSERT_NE(context.defined_string_at(nt), nullptr);
    EXPECT_EQ(context.defined_string_at(nt)->type, "char[4]");
    EXPECT_EQ(context.defined_string_at(nt)->value, "PE");
    std::size_t count{};
    std::size_t nested{};
    std::optional<Address> previous;
    context.for_each_defined_string([&](const DataObject& string) {
        if (previous) {
            EXPECT_LT(*previous, string.address);
        }
        previous = string.address;
        ++count;
        if (string.type.starts_with("char[")) {
            ++nested;
        }
    });
    EXPECT_EQ(nested, 5U);
    EXPECT_EQ(count, 14U); // Fresh Ghidra 12.3 import baseline: five fields plus nine export CStrings.
    EXPECT_EQ(context.strings().size(), 9U); // The legacy produced/loader StringRecord collection remains distinct.
}

/// Invalid field sets must not partially replace a valid owner's interpretation or alter top-level data counts.
TEST(AnalysisContextStringComponentTest, RejectsInvalidReplacementAndPreservesOtherOwners) {
    auto context = load_shared_fixture("function_body");
    const Address owner = context.image().optional_header().image_base + context.image().optional_header().address_of_entry_point;
    ASSERT_TRUE(context.add_data(DataObject{owner, 128U, "component_fixture"}));
    ASSERT_TRUE(context.add_data(DataObject{owner + 0x100U, 16U, "second_component_fixture"}));
    const DataObject field{owner + 4U, 4U, "char[4]", "TEST", false, false, true, 1U};
    const DataObject second{owner + 0x100U, 2U, "char[2]", "OK", false, false, true, 1U};
    const auto data_count = context.data().size();
    const auto strings_count = context.strings().size();
    ASSERT_TRUE(context.set_string_components(owner, {field}));
    ASSERT_TRUE(context.set_string_components(owner + 0x100U, {second}));
    ASSERT_TRUE(context.set_string_components(owner, {field}));
    EXPECT_EQ(context.string_components_of(owner).size(), 1U);
    const auto* retained = context.defined_string_at(field.address);
    ASSERT_NE(retained, nullptr);
    EXPECT_FALSE(context.set_string_components(owner, {field, field}));
    EXPECT_FALSE(context.set_string_components(owner, {second}));
    DataObject invalid = field;
    invalid.size = 0U;
    EXPECT_FALSE(context.set_string_components(owner, {invalid}));
    invalid = field;
    invalid.address = std::numeric_limits<Address>::max();
    invalid.size = 2U;
    EXPECT_FALSE(context.set_string_components(owner, {invalid}));
    EXPECT_EQ(context.defined_string_at(field.address), retained);
    EXPECT_EQ(context.data().size(), data_count);
    EXPECT_EQ(context.strings().size(), strings_count);

    // Same-start enlargement can change the structure type; clear that owner's fields, not a neighboring owner.
    ASSERT_TRUE(context.add_data(DataObject{owner, 192U, "replacement_fixture"}));
    EXPECT_EQ(context.defined_string_at(field.address), nullptr);
    ASSERT_NE(context.defined_string_at(second.address), nullptr);
    EXPECT_EQ(context.defined_string_at(second.address)->value, "OK");
}

/// Composite metadata is bounded per owner and compacts oversized caller buffers before retaining them.
TEST(AnalysisContextStringComponentTest, EnforcesFieldBudgetAndCompactsCallerStorage) {
    auto context = load_shared_fixture("function_body");
    const Address owner = context.image().optional_header().image_base + context.image().optional_header().address_of_entry_point;
    ASSERT_TRUE(context.add_data(DataObject{owner, 128U, "component_fixture"}));
    std::vector<DataObject> too_many;
    for (std::size_t index = 0U; index < 65U; ++index) {
        too_many.push_back(DataObject{owner + index, 1U, "char[1]", "X", false, false, true, 1U});
    }
    EXPECT_FALSE(context.set_string_components(owner, too_many));
    EXPECT_TRUE(context.string_components_of(owner).empty());
    std::vector<DataObject> field{DataObject{owner, 4U, "char[4]", "TEST", false, false, true, 1U}};
    field.reserve(4096U);
    field.front().value.reserve(1024U * 1024U);
    ASSERT_TRUE(context.set_string_components(owner, field));
    ASSERT_EQ(context.string_components_of(owner).size(), 1U);
    EXPECT_LT(context.string_components_of(owner).front().value.capacity(), 1024U * 1024U);
    EXPECT_EQ(context.defined_string_at(owner)->value, "TEST");
}

/// Checkpoint ownership round trips preserve component and indirect-branch indexes without inventing manager work.
TEST(AnalysisContextStringComponentTest, PreservesComponentsOnCheckpointAndFailedWrite) {
    auto context = load_shared_fixture("function_body");
    context.options().seed_provider_functions = false;
    ScopedEnvironmentValue phase_cache{"RECODE_ANALYZER_PHASE_CACHE", std::string{"0"}};
    const Address indirect_branch = 0x900000000000ULL;
    sleigh_runtime::Instruction indirect;
    indirect.address = indirect_branch;
    indirect.length = 2U;
    indirect.bytes = {0xFFU, 0xE0U};
    indirect.flow = {sleigh_runtime::FlowKind::indirect_branch, std::nullopt, false, true};
    ASSERT_TRUE(context.define_instruction(std::move(indirect)));
    AutoAnalysisManager drain{context};
    ASSERT_TRUE(drain.analyze().completed);
    const Address base = context.image().optional_header().image_base;
    std::vector<DataObject> before;
    context.for_each_defined_string([&](const DataObject& field) { before.push_back(field); });
    ScopedTemporaryDirectory directory;
    const auto path = directory.path() / "component-state.beve";
    ASSERT_NO_THROW(context.write_cache_checkpoint(path));
    ASSERT_NE(context.defined_string_at(base), nullptr);
    EXPECT_EQ(context.defined_string_at(base)->value, "MZ");
    // A directory is not a writable checkpoint file; the failure must restore moved live metadata.
    EXPECT_THROW(context.write_cache_checkpoint(directory.path()), std::runtime_error);
    ASSERT_NE(context.defined_string_at(base), nullptr);
    EXPECT_EQ(context.defined_string_at(base)->type, "char[2]");
    auto restored = load_shared_fixture("function_body");
    std::vector<Address> notified;
    restored.set_event_observer([&](const AnalysisContext& state, const AnalysisMutation& mutation) {
        if (mutation.kind == EventKind::data_added && state.defined_string_at(mutation.address)) {
            notified.push_back(mutation.address);
        }
    });
    ASSERT_NO_THROW(restored.read_cache_checkpoint(path));
    const std::array<AddressRange, 1> indirect_range{{{indirect_branch, indirect_branch + 1U}}};
    EXPECT_TRUE(restored.indirect_branch_index_complete());
    EXPECT_EQ(restored.indirect_branch_addresses_in_ranges(indirect_range),
              (std::vector<Address>{indirect_branch}));
    EXPECT_EQ(notified.size(), before.size());
    for (const auto& field : before) {
        const auto* actual = restored.defined_string_at(field.address);
        ASSERT_NE(actual, nullptr);
        EXPECT_EQ(actual->size, field.size);
        EXPECT_EQ(actual->type, field.type);
        EXPECT_EQ(actual->value, field.value);
    }
    // Exercise the public scheduler boundary: diagnostic reseeding must not enqueue virtual data work.
    restored.options().seed_provider_functions = false;
    std::vector<std::string> callbacks;
    AutoAnalysisManager manager{restored};
    manager.register_analyzer(std::make_unique<SchedulerProbeAnalyzer>(
        AnalyzerDescriptor{"Restored data observer", 100, {EventKind::data_added}, {}}, callbacks));
    ASSERT_TRUE(manager.analyze().completed);
    EXPECT_TRUE(callbacks.empty());
}

/// Switch analysis queries sparse indirect-branch starts in body ranges without enumerating unrelated instructions.
TEST(AnalysisContextIndirectBranchIndexTest, ReturnsExactSortedRangeMatchesAndIgnoresOtherFlowKinds) {
    auto context = load_shared_fixture("function_body");
    constexpr Address first_branch = 0x800000000000ULL;
    constexpr Address direct_return = first_branch + 0x100U;
    constexpr Address second_branch = first_branch + 0x2000U;
    const auto insert = [&](Address address, sleigh_runtime::FlowKind kind) {
        sleigh_runtime::Instruction instruction;
        instruction.address = address;
        instruction.length = 2U;
        instruction.bytes = {0xFFU, 0xE0U};
        instruction.flow = {kind, std::nullopt, false, true};
        return context.define_instruction(std::move(instruction));
    };
    ASSERT_TRUE(insert(second_branch, sleigh_runtime::FlowKind::indirect_branch));
    ASSERT_TRUE(insert(first_branch, sleigh_runtime::FlowKind::indirect_branch));
    ASSERT_TRUE(insert(direct_return, sleigh_runtime::FlowKind::return_op));

    const std::array<AddressRange, 2> ranges{{{first_branch, direct_return}, {second_branch, second_branch + 1U}}};

    ASSERT_TRUE(context.indirect_branch_index_complete());
    EXPECT_EQ(context.indirect_branch_addresses_in_ranges(ranges),
              (std::vector<Address>{first_branch, second_branch}));
    const std::array<AddressRange, 1> gap_only{{{direct_return, direct_return + 1U}}};
    EXPECT_TRUE(context.indirect_branch_addresses_in_ranges(gap_only).empty());
}

/// Ghidra FUNCTION_MODIFIERS notification remains separate from generic changes used by legacy consumers.
TEST(AnalysisContextFunctionModifierEventTest, EmitsTypedChangesForNoReturnFixupThunkAndPurge) {
    auto context = load_shared_fixture("function_body");
    const Address entry = context.image().optional_header().image_base +
                          context.image().optional_header().address_of_entry_point;
    ASSERT_TRUE(context.create_function_placeholder(entry, "modifier_fixture"));
    std::vector<EventKind> events;
    context.set_event_observer([&](const AnalysisContext&, const AnalysisMutation& mutation) {
        if (mutation.address == entry) {
            events.push_back(mutation.kind);
        }
    });

    ASSERT_TRUE(context.set_function_no_return(entry, true));
    ASSERT_TRUE(context.set_function_call_fixup(entry, "modifier_fixture_fixup", false));
    ASSERT_TRUE(context.set_function_thunk(entry, true));
    ASSERT_TRUE(context.set_function_stack_frame(entry, 16U, 8, "RBP"));

    EXPECT_EQ(std::ranges::count(events, EventKind::function_changed), 4U);
    EXPECT_EQ(std::ranges::count(events, EventKind::function_modifier_changed), 4U);
}

/// Persisted full instruction payloads remain query-backed while same-run decodes override duplicate starts.
TEST(AnalysisContextProjectListingViewTest, MergesPinnedRowsWithLocalOverlayInAddressOrder) {
    auto context = load_shared_fixture("function_body");
    const auto executable = std::find_if(
        context.image().memory_regions().begin(), context.image().memory_regions().end(),
        [](const auto& region) { return region.executable && region.size > 4U; });
    ASSERT_NE(executable, context.image().memory_regions().end());
    const Address overridden = executable->start + executable->size / 2U;
    ASSERT_GT(overridden, executable->start);
    ASSERT_LT(overridden, executable->start + executable->size - 1U);
    const Address first = overridden - 1U;
    const Address last = overridden + 1U;

    sleigh_runtime::Instruction local;
    local.address = overridden;
    local.length = 2U;
    local.mnemonic = "local-overlay";
    ASSERT_TRUE(context.define_instruction(std::move(local)));

    std::vector<recode::core::contracts::ListingQueryRecord> persisted_rows(3U);
    const std::array<Address, 3> addresses{first, overridden, last};
    for (std::size_t index = 0; index < addresses.size(); ++index) {
        auto& instruction = persisted_rows[index].instruction;
        instruction.key = recode::core::InstructionKey{
            recode::core::EntityId{"persisted-instruction-" + std::to_string(index)},
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, addresses[index]}};
        instruction.length = 1U;
        instruction.mnemonic = "persisted";
    }

    auto source = std::make_shared<ProjectModelReadSource>();
    source->visit_listing_record_batches =
        [persisted_rows](const ProjectListingRecordBatchVisitor& visitor) -> std::expected<void, std::string> {
        return visitor(persisted_rows);
    };
    source->references_from_pages =
        [overridden, last](std::span<const recode::core::Address> sources, std::size_t offset,
                           std::size_t limit) -> std::expected<std::vector<recode::core::ReferencePage>, std::string> {
        if (limit != 16U)
            return std::unexpected(std::string{"unexpected reference-page size"});
        std::vector<recode::core::ReferencePage> pages(sources.size());
        for (std::size_t index = 0; index < sources.size(); ++index) {
            auto& page = pages[index];
            page.offset = offset;
            page.total_count = sources[index].offset == overridden ? 1U : 0U;
            if (offset == 0U && page.total_count != 0U) {
                recode::core::Reference reference;
                reference.id = recode::core::EntityId{"persisted-reference"};
                reference.source = sources[index];
                reference.target = recode::core::Address{recode::core::AddressSpaceId{"ram"}, last};
                reference.kind = recode::core::ReferenceKind::data;
                page.references.push_back(std::move(reference));
            }
        }
        return pages;
    };
    context.set_project_model_read_source(std::move(source));

    struct ObservedInstruction final {
        Address address{};
        bool persisted{};
        bool local{};
        std::string mnemonic;
    };
    std::vector<ObservedInstruction> visited;
    const auto result = context.visit_project_listing_instruction_view_batches(
        [&](std::span<const ProjectListingInstructionView> batch) -> std::expected<void, std::string> {
            if (batch.size() > 512U)
                return std::unexpected(std::string{"view batch exceeded the shared bound"});
            for (const auto& view : batch) {
                visited.push_back(ObservedInstruction{
                    view.address, view.persisted != nullptr, view.local != nullptr,
                    view.local != nullptr ? view.local->instruction.mnemonic
                                          : view.persisted != nullptr ? view.persisted->mnemonic : std::string{}});
            }
            return {};
        });

    ASSERT_TRUE(result.has_value()) << (result ? "" : result.error());
    ASSERT_EQ(visited.size(), 3U);
    EXPECT_EQ(visited[0].address, first);
    EXPECT_TRUE(visited[0].persisted);
    EXPECT_FALSE(visited[0].local);
    EXPECT_EQ(visited[1].address, overridden);
    EXPECT_FALSE(visited[1].persisted);
    EXPECT_TRUE(visited[1].local);
    EXPECT_EQ(visited[1].mnemonic, "local-overlay");
    EXPECT_EQ(visited[2].address, last);
    EXPECT_TRUE(visited[2].persisted);
    EXPECT_FALSE(visited[2].local);

    std::vector<std::size_t> reference_instruction_indexes;
    std::vector<Address> reference_targets;
    std::vector<std::size_t> reference_page_offsets;
    std::vector<bool> reference_page_has_more;
    const auto joined_scan = context.visit_project_listing_instruction_reference_batches(
        [&](std::span<const ProjectListingInstructionView> instructions,
            std::span<const ProjectInstructionReference> references, std::size_t page_offset,
            bool has_more) -> std::expected<void, std::string> {
            if (instructions.size() != 3U || references.size() > 3U)
                return std::unexpected(std::string{"unexpected full Listing/reference batch shape"});
            reference_page_offsets.push_back(page_offset);
            reference_page_has_more.push_back(has_more);
            for (const auto& reference : references) {
                reference_instruction_indexes.push_back(reference.instruction_index);
                reference_targets.push_back(reference.reference.target->offset);
            }
            return {};
        });
    ASSERT_TRUE(joined_scan.has_value()) << (joined_scan ? "" : joined_scan.error());
    ASSERT_EQ(reference_instruction_indexes.size(), 1U);
    EXPECT_EQ(reference_instruction_indexes.front(), 1U);
    EXPECT_EQ(reference_targets.front(), last);
    ASSERT_EQ(reference_page_offsets.size(), 1U);
    EXPECT_EQ(reference_page_offsets.front(), 0U);
    EXPECT_FALSE(reference_page_has_more.front());
}

} // namespace
} // namespace recode::analyzer::tests
