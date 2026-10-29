// Module purpose: TTD-specific transport for executed instruction addresses. It owns Replay API setup, indexed execute
// watchpoints, invocation-owned bounded worker batches, and cancellation/error translation; all statistics analysis
// stays in the independent trace-analysis service.
module;

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#endif

#if defined(RECODE_HAS_TTD_REPLAY)
#include <TTD/IReplayEngineStl.h>
#endif

export module recode.service.debugger.win_ttd.trace_analysis;

import std;
import recode.core.contracts.operation;
import recode.core.contracts.trace_analysis;
import recode.core.diagnostics;

export namespace recode::services::debugger::win_ttd {

namespace core = recode::core;
namespace contracts = recode::core::contracts;

namespace trace_detail {

/// Fixed upper bound for raw executed addresses retained by one Replay worker.
inline constexpr std::uint32_t maximum_worker_batch = 65'536U;

/// Returns an actionable unsupported error for builds without the native TTD Replay SDK/runtime.
[[nodiscard]] inline core::Error unsupported() {
    return core::Error::make(core::DiagnosticCode::unsupported, "Windows TTD Replay is unavailable in this build",
                             "Build on Windows with Microsoft.TimeTravelDebugging.Apis and TTD runtime DLLs.");
}

/// Converts a module path to a stable, case-folded spelling for Windows TTD image matching.
/// @param path Absolute or relative module path supplied by the project or replay cursor.
/// @return Lexically normalized generic path with ASCII case folded for Windows path components.
[[nodiscard]] inline std::string normalized_module_path(const std::filesystem::path& path) {
    auto spelling = path.lexically_normal().generic_u8string();
    std::string result{reinterpret_cast<const char*>(spelling.data()), spelling.size()};
    std::ranges::transform(result, result.begin(), [](unsigned char character) {
        return static_cast<char>(character >= 'A' && character <= 'Z' ? character - 'A' + 'a' : character);
    });
    return result;
}

/// Holds raw instruction addresses for one worker and one active replay segment.
struct WorkerBuffer {
    /// Raw absolute instruction addresses collected since the last bounded flush.
    std::vector<std::uint64_t> addresses;
    /// Remains true if any instruction in the current TTD segment was observed, even after a full-batch flush.
    bool segment_has_events{};
};

/// Caches the active run's worker buffer on each TTD callback thread.
struct ThreadBufferCache {
    /// Monotonic replay generation prevents stale TLS pointers from matching a later stack-allocated state.
    std::uint64_t generation{};
    /// State-owned buffer used by this worker while its generation is active.
    WorkerBuffer* buffer{};
};

/// Retains one already-open TTD engine/cursor for image resolution and its following scan.
struct ReplayHandle {
#if defined(RECODE_HAS_TTD_REPLAY)
    /// Initialized engine whose trace metadata has already been loaded.
    TTD::Replay::UniqueReplayEngine engine;
    /// Cursor positioned at the trace's first event and ready for executable-range watchpoints.
    TTD::Replay::UniqueCursor cursor;
    /// Engine initialization duration shared with the eventual scan summary.
    std::chrono::nanoseconds open_elapsed{};
#endif
    /// Lexically normalized trace path identifying the retained native replay session.
    std::filesystem::path trace;
};

#if defined(RECODE_HAS_TTD_REPLAY)
/// Opens one first-position replay session for either image lookup or an independent instruction scan.
/// @param trace Existing finalized TTD trace path.
/// @return Initialized engine/cursor with its setup time, or a Replay API diagnostic.
[[nodiscard]] inline core::Result<ReplayHandle> open_replay_handle(const std::filesystem::path& trace) {
    const auto open_started = std::chrono::steady_clock::now();
    auto [engine, create_result] = TTD::Replay::MakeReplayEngine();
    if (create_result != 0 || engine == nullptr)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Windows TTD MakeReplayEngine failed while opening the trace"));
    if (!engine->Initialize(trace.wstring().c_str()))
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Windows TTD could not initialize the selected trace"));
    TTD::Replay::UniqueCursor cursor{engine->NewCursor()};
    if (!cursor)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Windows TTD did not create a replay cursor"));
    cursor->SetPosition(engine->GetFirstPosition());

    ReplayHandle replay;
    replay.trace = trace.lexically_normal();
    replay.open_elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now() - open_started);
    replay.engine = std::move(engine);
    replay.cursor = std::move(cursor);
    return replay;
}
#endif

/// Reuses one lightweight run/buffer pair per native callback thread.
inline thread_local ThreadBufferCache thread_buffer_cache;
/// Assigns each replay invocation a distinct identity, even when its stack address is reused.
inline std::atomic<std::uint64_t> next_replay_generation{1U};

/// Stores error state and bounded worker buffers shared by callbacks for one provider invocation.
struct ReplayState {
    ReplayState() noexcept : generation{next_replay_generation.fetch_add(1U, std::memory_order_relaxed)} {}

    /// Requested callback consumer; remains valid until ReplayForward and its callbacks finish.
    contracts::ITraceInstructionBatchSink* sink{};
    /// Operation cancellation observation borrowed for the provider call.
    const contracts::OperationContext* context{};
    /// Native cursor used only for documented cross-thread replay interruption.
#if defined(RECODE_HAS_TTD_REPLAY)
    TTD::Replay::ICursorView* cursor{};
#endif
    /// Maximum raw addresses delivered in one sink callback.
    std::uint32_t batch_size{};
    /// Unique invocation identity associated with worker TLS caches.
    std::uint64_t generation{};
    /// Number of successfully delivered raw instruction addresses.
    std::atomic<std::uint64_t> delivered{};
    /// Number of TTD worker segments that contributed at least one instruction event.
    std::atomic<std::uint64_t> segments{};
    /// Signals that native replay should stop after the current callback returns.
    std::atomic_bool stopping{};
    /// Records cancellation requested by the owning operation.
    std::atomic_bool cancelled{};
    /// Protects first-use allocation of callback-worker buffers.
    std::mutex worker_buffers_mutex;
    /// One address buffer per active Replay worker; all storage is released when this pass completes.
    std::vector<std::unique_ptr<WorkerBuffer>> worker_buffers;
    /// Stores the first consumer/provider callback error.
    std::mutex error_mutex;
    std::optional<core::Error> error;
};

/// Saves the first callback error and requests that the TTD cursor stop.
/// @param state Shared replay state.
/// @param error Structured error produced by the sink or native callback.
void save_error(ReplayState& state, core::Error error) noexcept {
    {
        std::scoped_lock lock{state.error_mutex};
        if (!state.error)
            state.error = std::move(error);
    }
    state.stopping.store(true, std::memory_order_relaxed);
}

/// Returns a thread's buffer for this active invocation, reserving the bounded capacity once.
/// @param state Active trace provider call.
/// @return Reusable buffer owned by the current native replay worker.
WorkerBuffer& current_worker_buffer(ReplayState& state) {
    if (thread_buffer_cache.generation == state.generation && thread_buffer_cache.buffer != nullptr)
        return *thread_buffer_cache.buffer;
    auto worker = std::make_unique<WorkerBuffer>();
    worker->addresses.reserve(state.batch_size);
    auto* const buffer = worker.get();
    {
        std::scoped_lock lock{state.worker_buffers_mutex};
        state.worker_buffers.push_back(std::move(worker));
    }
    thread_buffer_cache = ThreadBufferCache{state.generation, buffer};
    return *buffer;
}

/// Delivers one worker's current address batch and clears its bounded storage.
/// @param state Shared replay state.
/// @param worker Current worker buffer.
/// @return True if the consumer accepted the batch and replay can continue.
bool flush_batch(ReplayState& state, WorkerBuffer& worker) noexcept {
    if (worker.addresses.empty())
        return !state.stopping.load(std::memory_order_relaxed);
    if (state.context->cancellation.stop_requested()) {
        state.cancelled.store(true, std::memory_order_relaxed);
        state.stopping.store(true, std::memory_order_relaxed);
        worker.addresses.clear();
        return false;
    }
    try {
        const auto batch_count = static_cast<std::uint64_t>(worker.addresses.size());
        const auto accepted = state.sink->on_batch(worker.addresses);
        if (!accepted) {
            save_error(state, accepted.error());
            worker.addresses.clear();
            return false;
        }
        const auto old_total = state.delivered.fetch_add(batch_count, std::memory_order_relaxed);
        if (old_total > std::numeric_limits<std::uint64_t>::max() - batch_count) {
            save_error(state, core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                "TTD instruction event count exceeded uint64 capacity"));
            worker.addresses.clear();
            return false;
        }
        worker.addresses.clear();
        return !state.stopping.load(std::memory_order_relaxed);
    } catch (const std::exception& exception) {
        save_error(state, core::Error::make(core::DiagnosticCode::resource_unavailable,
                                            "Trace instruction sink threw during TTD callback: " +
                                                std::string(exception.what())));
    } catch (...) {
        save_error(state, core::Error::make(core::DiagnosticCode::resource_unavailable,
                                            "Trace instruction sink threw an unknown exception during TTD callback"));
    }
    worker.addresses.clear();
    return false;
}

/// Flushes and releases the current worker's segment buffer at a TTD continuity boundary.
/// @param state Active provider invocation.
void finish_current_segment(ReplayState& state) noexcept {
    if (thread_buffer_cache.generation != state.generation || thread_buffer_cache.buffer == nullptr)
        return;
    auto& worker = *thread_buffer_cache.buffer;
    if (worker.segment_has_events)
        state.segments.fetch_add(1U, std::memory_order_relaxed);
    worker.segment_has_events = false;
    static_cast<void>(flush_batch(state, worker));
}

/// Flushes every worker's final partial batch after ReplayForward has joined its callback workers.
/// @param state Completed replay invocation whose worker buffers are no longer being mutated.
void finish_all_workers(ReplayState& state) noexcept {
    for (const auto& worker : state.worker_buffers) {
        if (worker->segment_has_events) {
            state.segments.fetch_add(1U, std::memory_order_relaxed);
            worker->segment_has_events = false;
        }
        if (!flush_batch(state, *worker))
            break;
    }
}

/// Executes the TTD trace scan using only the Replay API event collection and bounded raw-address buffers.
[[nodiscard]] inline core::Result<contracts::TraceInstructionScanSummary>
enumerate_native(contracts::TraceInstructionScanRequest request, contracts::OperationContext& context,
                 contracts::ITraceInstructionBatchSink& sink, ReplayHandle replay) {
    if (request.trace.empty() || request.ranges.empty())
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "TTD analysis requires a trace path and executable ranges"));
    if (request.maximum_batch_instructions == 0U || request.maximum_batch_instructions > maximum_worker_batch)
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "TTD analysis batch size must be between 1 and 65,536 instructions"));
    std::error_code filesystem_error;
    if (!std::filesystem::is_regular_file(request.trace, filesystem_error))
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "TTD analysis trace path must name an existing regular file"));
    auto extension = request.trace.extension().string();
    for (char& character : extension)
        if (character >= 'A' && character <= 'Z')
            character = static_cast<char>(character - 'A' + 'a');
    if (extension != ".run")
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                 "Windows TTD trace analysis requires a finalized .run file"));
    for (std::size_t index = 0U; index < request.ranges.size(); ++index) {
        const auto& range = request.ranges[index];
        if (range.start_address >= range.end_address ||
            (index != 0U && range.start_address < request.ranges[index - 1U].end_address))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "TTD analysis ranges must be sorted, non-empty, and non-overlapping"));
    }

    if (context.cancellation.stop_requested())
        return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                 "Trace analysis was cancelled before TTD replay started"));

#if !defined(RECODE_HAS_TTD_REPLAY)
    static_cast<void>(sink);
    static_cast<void>(replay);
    return std::unexpected(unsupported());
#else
    // The normal service path already opened the trace while resolving its image base. Direct contract callers may
    // enumerate an address filter independently, in which case initialize a scan-only replay session here.
    if (!replay.engine || !replay.cursor) {
        auto opened = open_replay_handle(request.trace);
        if (!opened)
            return std::unexpected(opened.error());
        replay = std::move(*opened);
    }
    if (replay.trace != request.trace.lexically_normal() || !replay.engine || !replay.cursor)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::conflict,
            "TTD scan received a replay handle for a different trace"));
    auto engine = std::move(replay.engine);
    auto cursor = std::move(replay.cursor);
    const auto open_elapsed = replay.open_elapsed;

    ReplayState state;
    state.sink = &sink;
    state.context = &context;
    state.cursor = cursor.get();
    state.batch_size = request.maximum_batch_instructions;

    for (const auto& range : request.ranges) {
        const auto size = range.end_address - range.start_address;
        const TTD::Replay::MemoryWatchpointData watchpoint{static_cast<TTD::GuestAddress>(range.start_address), size,
                                                            TTD::Replay::DataAccessMask::Execute};
        if (!cursor->AddMemoryWatchpoint(watchpoint))
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Windows TTD could not install an executable-range watchpoint"));
    }
    cursor->SetEventMask(TTD::Replay::EventMask::MemoryWatchpoint);
    auto watchpoint_callback =
        [](uintptr_t opaque, const TTD::Replay::ICursorView::MemoryWatchpointResult& result,
           const TTD::Replay::IThreadView* thread) noexcept -> bool {
            auto* callback_state = reinterpret_cast<ReplayState*>(opaque);
            if (callback_state == nullptr)
                return true;
            static_cast<void>(thread);
            if (callback_state->stopping.load(std::memory_order_relaxed))
                return true;
            try {
                auto& worker = current_worker_buffer(*callback_state);
                worker.addresses.push_back(static_cast<std::uint64_t>(result.Address));
                worker.segment_has_events = true;
                if (worker.addresses.size() >= callback_state->batch_size)
                    return !flush_batch(*callback_state, worker);
                return false;
            } catch (const std::exception& exception) {
                save_error(*callback_state, core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Could not buffer a TTD instruction address: " + std::string(exception.what())));
            } catch (...) {
                save_error(*callback_state, core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                              "Could not buffer a TTD instruction address"));
            }
            return true;
        };
    cursor->SetMemoryWatchpointCallback(watchpoint_callback, reinterpret_cast<uintptr_t>(&state));
    auto continuity_callback = [](uintptr_t opaque) noexcept {
            auto* callback_state = reinterpret_cast<ReplayState*>(opaque);
            if (callback_state != nullptr)
                finish_current_segment(*callback_state);
        };
    cursor->SetThreadContinuityBreakCallback(continuity_callback, reinterpret_cast<uintptr_t>(&state));
    auto progress_callback = [](uintptr_t opaque, const TTD::Replay::Position&) noexcept {
            auto* callback_state = reinterpret_cast<ReplayState*>(opaque);
            if (callback_state == nullptr)
                return;
            if (callback_state->context->cancellation.stop_requested()) {
                callback_state->cancelled.store(true, std::memory_order_relaxed);
                callback_state->stopping.store(true, std::memory_order_relaxed);
            }
            if (callback_state->stopping.load(std::memory_order_relaxed))
                callback_state->cursor->InterruptReplay();
        };
    cursor->SetReplayProgressCallback(progress_callback, reinterpret_cast<uintptr_t>(&state));

    const auto replay_started = std::chrono::steady_clock::now();
    const auto replay_result = cursor->ReplayForward(TTD::Replay::Position::Max);
    finish_all_workers(state);
    const auto replay_elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now() - replay_started);

    if (state.cancelled.load(std::memory_order_relaxed) || context.cancellation.stop_requested())
        return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                 "Trace analysis was cancelled during TTD replay"));
    {
        std::scoped_lock lock{state.error_mutex};
        if (state.error)
            return std::unexpected(*state.error);
    }
    if (replay_result.StopReason == TTD::Replay::EventType::Error ||
        replay_result.StopReason == TTD::Replay::EventType::Gap)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Windows TTD replay stopped before the requested trace ranges completed"));
    if (replay_result.StopReason != TTD::Replay::EventType::Position &&
        replay_result.StopReason != TTD::Replay::EventType::Process)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Windows TTD replay ended without reaching the trace boundary"));

    return contracts::TraceInstructionScanSummary{
        state.delivered.load(std::memory_order_relaxed), state.segments.load(std::memory_order_relaxed), open_elapsed,
        replay_elapsed};
#endif
}

} // namespace trace_detail

/// Implements the provider-neutral instruction stream contract with a dedicated Windows TTD Replay cursor.
class WinTtdTraceInstructionProvider final : public contracts::ITraceInstructionProvider {
public:
    /// Finds the module instance that corresponds to the analyzed project image in the selected trace.
    /// @param request Trace path, project image locator, and static preferred base.
    /// @param context Cancellation observation for the image lookup.
    /// @return Runtime module base recorded in TTD or a structured unsupported/missing/ambiguous diagnostic.
    [[nodiscard]] core::Result<std::uint64_t>
    resolve_image_base(const contracts::TraceImageResolutionRequest& request,
                       contracts::OperationContext context) override {
#if defined(RECODE_HAS_TTD_REPLAY)
        // A reused provider must never let a failed second resolution reuse the first trace's engine or base mapping.
        replay_.cursor.reset();
        replay_.engine.reset();
        replay_.trace.clear();
        replay_.open_elapsed = std::chrono::nanoseconds{};
#endif
        if (context.cancellation.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Trace image resolution was cancelled before TTD opened"));
#if !defined(RECODE_HAS_TTD_REPLAY)
        static_cast<void>(request);
        return std::unexpected(trace_detail::unsupported());
#else
        if (request.trace.empty() || request.image_path.empty() || request.preferred_image_base == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Trace image resolution requires trace, image, and preferred-base inputs"));
        auto replay = trace_detail::open_replay_handle(request.trace);
        if (!replay)
            return std::unexpected(replay.error());
        auto& engine = replay->engine;
        auto& cursor = replay->cursor;

        const auto expected_path = trace_detail::normalized_module_path(request.image_path);
        const auto expected_filename = trace_detail::normalized_module_path(request.image_path.filename());
        std::optional<std::uint64_t> exact_match;
        std::optional<std::uint64_t> filename_match;
        bool duplicate_exact{};
        bool duplicate_filename{};
        for (std::size_t index{}; index < cursor->GetModuleCount(); ++index) {
            const auto& instance = cursor->GetModuleList()[index];
            if (instance.pModule == nullptr)
                continue;
            const auto* module = instance.pModule;
            const std::filesystem::path module_path{std::wstring{module->pName, module->NameLength}};
            const auto candidate_path = trace_detail::normalized_module_path(module_path);
            const auto base = static_cast<std::uint64_t>(module->Address);
            if (candidate_path == expected_path) {
                duplicate_exact = exact_match.has_value() && *exact_match != base;
                exact_match = base;
            }
            if (trace_detail::normalized_module_path(module_path.filename()) == expected_filename) {
                duplicate_filename = filename_match.has_value() && *filename_match != base;
                filename_match = base;
            }
        }
        if (context.cancellation.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Trace image resolution was cancelled during module lookup"));
        if (exact_match && !duplicate_exact) {
            replay_ = std::move(*replay);
            return *exact_match;
        }
        if (exact_match && duplicate_exact)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "The trace contains multiple runtime instances of the selected image"));
        if (filename_match && !duplicate_filename) {
            replay_ = std::move(*replay);
            return *filename_match;
        }
        if (filename_match && duplicate_filename)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "The trace contains multiple modules with the selected image filename"));
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::resource_mismatch,
            "The selected trace does not contain the project's analyzed image at its initial replay position",
            "Use a trace recorded from this exact executable and ensure its main module is present at trace start."));
#endif
    }

    /// Streams every executed instruction address matching the request's ranges in bounded concurrent batches.
    /// @param request Finalized `.run` path, absolute executable ranges, and maximum batch size.
    /// @param context Cancellation and operation identity for this offline pass.
    /// @param sink Generic consumer owned by the trace-analysis service.
    [[nodiscard]] core::Result<contracts::TraceInstructionScanSummary>
    enumerate(contracts::TraceInstructionScanRequest request, contracts::OperationContext context,
              contracts::ITraceInstructionBatchSink& sink) override {
        return trace_detail::enumerate_native(std::move(request), context, sink, std::move(replay_));
    }

private:
    /// Cached from image resolution so replay initialization occurs only once for a single analysis operation.
    trace_detail::ReplayHandle replay_;
};

} // namespace recode::services::debugger::win_ttd
