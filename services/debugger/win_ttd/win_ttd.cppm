// Purpose: Adapt Microsoft's Windows Time Travel Debugging Replay API to ReCode's
// portable replay-debugger contracts. This module owns each native replay engine
// and cursor, translates recorded positions, stop events, threads, registers,
// memory, modules, and stack frames into core models, and keeps all TTD-specific
// types behind the service boundary. Replay is read-only: operations inspect a
// finalized trace and move cursors without changing the recorded process. Builds
// without the optional TTD Replay dependency retain the service shape but return
// a stable unsupported diagnostic. Session operations serialize cursor access;
// Windows DbgHelp calls additionally share a process-wide lock because that API
// keeps global state even when callers use distinct trace sessions.
module;

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
// DbgHelp declarations consume the Windows SDK types declared by Windows.h.
#include <DbgHelp.h>
#endif

#if defined(RECODE_HAS_TTD_REPLAY)
#include <TTD/ErrorReporting.h>
#include <TTD/IReplayEngineRegisters.h>
#include <TTD/IReplayEngineStl.h>
#endif

export module recode.service.debugger.win_ttd;

import std;
import recode.core;

// Implementation references:
// TEST/debugger/TTD/ReplayApi/TraceDebugger/TraceDebugger.cpp
// TEST/debugger/TTD/docs/IReplayEngine.h/interface-ICursorView.md
// dependencies/Microsoft.TimeTravelDebugging.Apis.0.9.5/CMake/Microsoft.TimeTravelDebugging.ApisConfig.cmake
// The service intentionally keeps all TTD interfaces behind this module.

export namespace recode::services::debugger::win_ttd {

namespace core = recode::core;
namespace api = recode::core::contracts;
namespace model = recode::core::debugger;
namespace replay = recode::core::replay;

namespace detail {

/// Checks that a path ends in the case-insensitive extension used for finalized TTD traces.
/// @param value Filesystem path whose final extension is to be checked; the path need not exist.
/// @return True when the final extension is `.run`, ignoring ASCII letter case.
[[nodiscard]] inline bool is_run_path(const std::filesystem::path& value) {
    auto extension = value.extension().string();
    for (char& character : extension)
        if (character >= 'A' && character <= 'Z')
            character = static_cast<char>(character - 'A' + 'a');
    return extension == ".run";
}

/// Converts a native API failure into the service's stable resource-unavailable diagnostic.
/// @param operation Short native operation name used to identify the failing boundary.
/// @param detail Native error text or a concise explanation of the unexpected result; moved into the message.
/// @return An actionable error that points callers toward the required Replay API/runtime and trace path.
[[nodiscard]] inline core::Error native_error(std::string_view operation, std::string detail) {
    return core::Error::make(core::DiagnosticCode::resource_unavailable,
                             "Windows TTD " + std::string(operation) + " failed: " + std::move(detail),
                             "Install the Microsoft TTD Replay API/runtime and verify the trace path.");
}

/// Builds the stable error returned when this adapter has no usable native backend.
/// @return An unsupported diagnostic that identifies the Windows and TTD runtime requirements.
[[nodiscard]] inline core::Error unsupported() {
    return core::Error::make(core::DiagnosticCode::unsupported, "Windows TTD Replay is unavailable in this build",
                             "Build on Windows with Microsoft.TimeTravelDebugging.Apis and TTD runtime DLLs.");
}

/// Builds the lifecycle error shared by operations that require an open trace.
/// @return A conflict diagnostic directing the caller to open a finalized trace first.
[[nodiscard]] inline core::Error not_open() {
    return core::Error::make(core::DiagnosticCode::conflict, "No TTD trace is open in this replay session",
                             "Call open_trace with a finalized .run file before querying replay state.");
}

#if defined(RECODE_HAS_TTD_REPLAY)
/// Captures Replay API diagnostics without writing to the process console.
/// The API can call this object while a session operation is reporting an error,
/// so the stored message is guarded independently from the session cursor state.
class ErrorReporting final : public TTD::ErrorReporting {
public:
    /// Formats one native diagnostic for inclusion in a later service error.
    /// @param format Native printf-style format string supplied by TTD.
    /// @param arguments Variadic values matching `format`; consumed synchronously while formatting.
    /// The callback does not print or retain the argument list, and replaces the prior diagnostic atomically.
    void __fastcall VPrintError(char const* const format, va_list arguments) override {
        std::scoped_lock lock(mutex_);
        char buffer[2048]{};
        std::vsnprintf(buffer, sizeof(buffer), format, arguments);
        last_error = buffer;
    }

    /// Returns a copy of the most recently formatted native diagnostic.
    /// @return The latest message, or an empty string if TTD has not reported an error.
    /// The lock protects the copy from overlapping Replay API callbacks; callers own the returned string.
    [[nodiscard]] std::string message() const {
        std::scoped_lock lock(mutex_);
        return last_error;
    }

private:
    /// Serializes native callbacks with reads of the diagnostic text.
    mutable std::mutex mutex_;
    /// Last formatted message; replaced on each callback and never exposed by reference.
    std::string last_error;
};

/// Converts the Replay API's sequence/step pair into the portable replay position.
/// @param value Native position returned by a TTD cursor.
/// @return The same sequence and step values represented with portable integer types.
/// The conversion preserves sentinel values as numeric values so validation remains at the service boundary.
[[nodiscard]] inline replay::Position position(const TTD::Replay::Position& value) noexcept {
    return {static_cast<std::uint64_t>(value.Sequence), static_cast<std::uint64_t>(value.Steps)};
}

/// Converts a portable position into the native TTD position.
/// @param value Portable sequence and step pair requested by a caller.
/// @return The native position value passed to TTD cursor methods.
/// Callers must validate trace bounds before conversion; this helper deliberately performs no clamping.
[[nodiscard]] inline TTD::Replay::Position native_position(replay::Position value) noexcept {
    return TTD::Replay::Position(static_cast<TTD::SequenceId>(value.sequence),
                                 static_cast<TTD::Replay::StepCount>(value.steps));
}
#endif

} // namespace detail

/// Implements read-only inspection and timeline navigation over one TTD trace.
/// The session is the ownership boundary for one Replay Engine and its active cursor;
/// a recursive mutex protects public operations while allowing a small number of
/// composed service calls to reuse the same guarded state. Native ownership is
/// released in cursor-before-engine order, and Windows symbol state is cleaned up
/// before either native object is replaced or destroyed.
class WinTtdReplaySession final : public api::IReplayDebugSession, public api::IDebugSnapshotExecutionControl {
public:
    /// Retains the session cursor lock until the recorder has finished every boundary and state read.
    class SnapshotExecutionLease final : public api::ISnapshotExecutionLease {
    public:
        /// Creates a lease from an already acquired recursive session lock and its release action.
        /// @param lock Unique lock transferred from `acquire_snapshot_lease`; it remains held for this object's life.
        /// @param release Callback that clears the provider's activation state before the lock is released.
        SnapshotExecutionLease(std::unique_lock<std::recursive_mutex> lock, std::function<void()> release)
            : lock_(std::move(lock)), release_(std::move(release)) {}

        /// Clears pinned execution state while still holding the cursor lock.
        ~SnapshotExecutionLease() override {
            if (release_)
                release_();
        }

    private:
        /// Keeps cursor movement and reads exclusive for the complete capture.
        std::unique_lock<std::recursive_mutex> lock_;
        /// Resets lease-owned activation state before `lock_` releases the session.
        std::function<void()> release_;
    };

    /// Creates an unopened replay session with a stable identity and caller options.
    /// @param id Identity allocated by the owning debugger and retained for the session lifetime.
    /// @param options Portable launch/session metadata retained for process descriptions.
    /// No native trace resources are acquired until `open_trace` succeeds.
    explicit WinTtdReplaySession(model::SessionId id, model::SessionOptions options)
        : id_(id), options_(std::move(options)) {}

    /// Closes the trace before releasing native replay objects.
    /// Destruction is best-effort and cannot report a close failure; explicit callers should use `close_trace`.
    ~WinTtdReplaySession() override {
        static_cast<void>(close_trace());
    }

    /// Prevents copying an object that uniquely owns native replay state.
    /// @param other Session whose engine and cursor must remain owned by their original instance.
    WinTtdReplaySession(const WinTtdReplaySession& other) = delete;
    /// Prevents assigning over an object that uniquely owns native replay state.
    /// @param other Session whose native resources cannot be transferred by copying.
    WinTtdReplaySession& operator=(const WinTtdReplaySession& other) = delete;

    /// Returns the stable session identity allocated at construction.
    /// @return This session's identity; it is unchanged by opening or closing traces.
    [[nodiscard]] model::SessionId identity() const noexcept override {
        return id_;
    }
    /// Returns the lifecycle state last committed by a successful open or close.
    /// @return A synchronized snapshot; native Replay API state is not queried by this accessor.
    [[nodiscard]] model::SessionState state() const noexcept override {
        std::scoped_lock lock(mutex_);
        return state_;
    }

    /// Exposes the optional provider-neutral snapshot execution capability implemented by this replay session.
    /// @return This session's borrowed execution facet; it remains valid until the replay session is destroyed.
    [[nodiscard]] api::IDebugSnapshotExecutionControl* snapshot_execution_control() noexcept override {
        return this;
    }

    /// Acquires exclusive cursor ownership for a complete schema-driven snapshot recording operation.
    /// @param thread Optional trace-stable thread identity; an empty value uses TTD's current thread.
    /// @return A lease that holds the recursive session mutex through all boundaries and reads.
    /// @errors Returns unsupported without the TTD runtime, conflict when the trace is closed or another lease is
    /// active, and resource_unavailable when the requested thread is not present at the current replay position.
    [[nodiscard]] core::Result<std::unique_ptr<api::ISnapshotExecutionLease>>
    acquire_snapshot_lease(std::optional<model::ThreadId> thread) override {
        std::unique_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        static_cast<void>(thread);
        return std::unexpected(detail::unsupported());
#else
        if (!cursor_)
            return std::unexpected(detail::not_open());
        if (snapshot_lease_active_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "A snapshot recording lease already owns this TTD session."));
        const std::string thread_id = thread ? thread->value
                                             : std::to_string(static_cast<std::uint64_t>(cursor_->GetThreadInfo().UniqueId));
        const auto native_thread = resolve_thread_id(model::ThreadId{thread_id});
        if (native_thread == TTD::ThreadId::Invalid ||
            cursor_->GetThreadInfo(native_thread).UniqueId == TTD::Replay::UniqueThreadId::Invalid)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "TTD cannot select the requested snapshot thread."));
        selected_thread_ = thread_id;
        selected_thread_native_ = native_thread;
        snapshot_thread_ = model::ThreadId{thread_id};
        snapshot_activation_.reset();
        snapshot_lease_active_ = true;
        return std::unique_ptr<api::ISnapshotExecutionLease>{
            new SnapshotExecutionLease{std::move(lock), [this] {
                snapshot_activation_.reset();
                snapshot_lease_active_ = false;
                snapshot_thread_ = {};
            }}};
#endif
    }

    /// Stops the selected replay thread at a target's first instruction and pins that activation's entry frame.
    /// @param entry Resolved target function entry address in the generic RAM address space.
    /// @param thread Optional required thread; it must match the lease's selected thread when supplied.
    /// @return A target-entry stop token with the thread, trace position, entry stack pointer, and return address bound.
    /// @errors Returns conflict for a mismatched lease/thread and resource_unavailable when the trace has no later
    /// matching invocation or its entry frame cannot be read exactly.
    [[nodiscard]] core::Result<core::SnapshotExecutionStop>
    start_snapshot_function(core::Address entry, std::optional<model::ThreadId> thread) override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        static_cast<void>(entry);
        static_cast<void>(thread);
        return std::unexpected(detail::unsupported());
#else
        if (!snapshot_lease_active_ || !cursor_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Snapshot entry requires an active TTD execution lease."));
        if (entry.space.name() != "ram" || entry.offset == 0U || (thread && *thread != snapshot_thread_))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Snapshot entry must be a non-zero RAM address on the leased thread."));
        auto current = instruction_pointer(snapshot_thread_);
        if (!current)
            return std::unexpected(current.error());
        if (*current != entry) {
            const std::array target{entry};
            auto continued = continue_to_breakpoint(target, true);
            if (!continued)
                return std::unexpected(continued.error());
            if (continued->reason != replay::StopReason::watchpoint)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "TTD reached the end of the trace before another target invocation."));
            current = instruction_pointer(snapshot_thread_);
            if (!current)
                return std::unexpected(current.error());
            if (*current != entry)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "TTD execution breakpoint was reached by another thread."));
        }
        const auto stack_pointer = snapshot_register_value("rsp");
        if (!stack_pointer)
            return std::unexpected(stack_pointer.error());
        if (*stack_pointer > std::numeric_limits<std::uint64_t>::max() - sizeof(std::uint64_t))
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "TTD target entry stack pointer overflows its return-address slot."));
        auto return_bytes = read_memory(core::Address{core::AddressSpaceId{"ram"}, *stack_pointer}, sizeof(std::uint64_t));
        if (!return_bytes)
            return std::unexpected(return_bytes.error());
        if (!return_bytes->complete())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "TTD could not read the target's complete entry return address."));
        std::uint64_t return_address{};
        std::memcpy(&return_address, return_bytes->bytes.values().data(), sizeof(return_address));
        if (return_address == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "TTD target entry contains a null return address."));
        const auto position = this->position();
        if (!position)
            return std::unexpected(position.error());
        snapshot_activation_ = SnapshotActivation{*stack_pointer, return_address,
                                                   std::to_string(snapshot_thread_.value.size()) + ":" +
                                                       snapshot_thread_.value + ":" + std::to_string(entry.offset) + ":" +
                                                       std::to_string(position->sequence) + ":" +
                                                       std::to_string(position->steps)};
        return make_snapshot_stop(core::SnapshotExecutionBoundaryKind::target_entry, entry);
#endif
    }

    /// Continues the leased activation to a caller-supplied static CALL or its own static RET boundary.
    /// @param current Most recently issued stop token for this target activation.
    /// @param call_sites Caller-supplied CALL instruction addresses.
    /// @param return_sites Caller-supplied RET instruction addresses.
    /// @return A pre-instruction stop at a CALL or the selected activation's RET.
    /// @errors Returns conflict for stale tokens, resource_unavailable at trace end, and resource_mismatch if TTD
    /// reports a selected-thread stop outside the declared static boundaries.
    [[nodiscard]] core::Result<core::SnapshotExecutionStop>
    continue_snapshot_function(const core::SnapshotExecutionStopToken& current,
                               std::span<const core::Address> call_sites,
                               std::span<const core::Address> return_sites) override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        static_cast<void>(current);
        static_cast<void>(call_sites);
        static_cast<void>(return_sites);
        return std::unexpected(detail::unsupported());
#else
        auto valid = validate_snapshot_token(current);
        if (!valid)
            return std::unexpected(valid.error());
        std::vector<core::Address> boundaries;
        boundaries.reserve(call_sites.size() + return_sites.size());
        boundaries.insert(boundaries.end(), call_sites.begin(), call_sites.end());
        boundaries.insert(boundaries.end(), return_sites.begin(), return_sites.end());
        if (boundaries.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Snapshot continuation requires at least one declared CALL or RET."));
        for (std::size_t attempts = 0U; attempts < 100000U; ++attempts) {
            auto continued = continue_to_breakpoint(boundaries, true);
            if (!continued)
                return std::unexpected(continued.error());
            if (continued->reason != replay::StopReason::watchpoint)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "TTD reached a trace boundary before the next declared CALL or RET."));
            auto instruction = instruction_pointer(snapshot_thread_);
            if (!instruction)
                return std::unexpected(instruction.error());
            const auto call = std::ranges::find(call_sites, *instruction);
            if (call != call_sites.end())
                return make_snapshot_stop(core::SnapshotExecutionBoundaryKind::call_instruction, *instruction);
            const auto ret = std::ranges::find(return_sites, *instruction);
            if (ret == return_sites.end())
                continue;
            const auto stack_pointer = snapshot_register_value("rsp");
            if (!stack_pointer)
                return std::unexpected(stack_pointer.error());
            // Recursive invocations share the same static RET address; only the original entry RSP identifies this
            // activation, so inner returns are skipped while searching for the outer frame's boundary.
            if (*stack_pointer == snapshot_activation_->entry_stack_pointer)
                return make_snapshot_stop(core::SnapshotExecutionBoundaryKind::target_return, *instruction);
        }
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "TTD exceeded the bounded search for a declared snapshot boundary."));
#endif
    }

    /// Steps one selected-thread CALL activation and verifies its exact caller continuation.
    /// @param current Most recently issued pre-CALL stop token.
    /// @param call_site Declared CALL instruction that must match the current instruction pointer.
    /// @param continuation Exact caller instruction address immediately after this CALL.
    /// @return A call-return stop at the continuation, or a frame-complete stop when a tail call returned through the
    /// selected target activation to its original caller.
    /// @errors Returns conflict for stale tokens, resource_mismatch for wrong site/continuation, or provider errors for
    /// a trace gap, exception, or incomplete call.
    [[nodiscard]] core::Result<core::SnapshotExecutionStop>
    step_over_snapshot_call(const core::SnapshotExecutionStopToken& current, core::Address call_site,
                            core::Address continuation) override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        static_cast<void>(current);
        static_cast<void>(call_site);
        static_cast<void>(continuation);
        return std::unexpected(detail::unsupported());
#else
        auto valid = validate_snapshot_token(current);
        if (!valid)
            return std::unexpected(valid.error());
        auto instruction = instruction_pointer(snapshot_thread_);
        if (!instruction)
            return std::unexpected(instruction.error());
        if (*instruction != call_site || call_site.space.name() != "ram" || continuation.space.name() != "ram")
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "TTD call-step request does not match its stopped CALL site."));
        auto stepped = step_over();
        if (!stepped)
            return std::unexpected(stepped.error());
        if (stepped->reason != replay::StopReason::completed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "TTD could not complete the selected CALL activation."));
        instruction = instruction_pointer(snapshot_thread_);
        if (!instruction)
            return std::unexpected(instruction.error());
        if (*instruction != continuation) {
            // A tail JMP is represented as CALL in some decompiler graphs, but TTD's Step Over treats the JMP as one
            // instruction and lands at the callee entry. Follow that reused-stack activation until the original
            // target frame returns instead of mistaking the callee entry for a completed ordinary call.
            auto tail_return = follow_snapshot_tail_return();
            if (tail_return)
                return tail_return;
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "TTD CALL did not return to its supplied continuation or complete the selected frame through a tail call.",
                tail_return.error().message));
        }
        return make_snapshot_stop(core::SnapshotExecutionBoundaryKind::call_return, continuation);
#endif
    }

    /// Executes the selected activation's RET and confirms its original caller frame is restored.
    /// @param current Most recently issued target-return stop token.
    /// @param return_site Declared RET instruction that must match the current instruction pointer.
    /// @return A frame-complete stop at the saved return address after the exact RET has executed.
    /// @errors Returns conflict for stale tokens and resource_mismatch when the return address or restored RSP differs.
    [[nodiscard]] core::Result<core::SnapshotExecutionStop>
    finish_snapshot_function(const core::SnapshotExecutionStopToken& current, core::Address return_site) override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        static_cast<void>(current);
        static_cast<void>(return_site);
        return std::unexpected(detail::unsupported());
#else
        auto valid = validate_snapshot_token(current);
        if (!valid)
            return std::unexpected(valid.error());
        auto instruction = instruction_pointer(snapshot_thread_);
        if (!instruction)
            return std::unexpected(instruction.error());
        const auto stack_pointer = snapshot_register_value("rsp");
        if (!stack_pointer)
            return std::unexpected(stack_pointer.error());
        if (*instruction != return_site || *stack_pointer != snapshot_activation_->entry_stack_pointer ||
            snapshot_activation_->entry_stack_pointer > std::numeric_limits<std::uint64_t>::max() - sizeof(std::uint64_t))
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "TTD return boundary does not belong to the pinned target frame."));
        auto stepped = step_over();
        if (!stepped)
            return std::unexpected(stepped.error());
        if (stepped->reason != replay::StopReason::completed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "TTD could not execute the selected target RET."));
        instruction = instruction_pointer(snapshot_thread_);
        if (!instruction)
            return std::unexpected(instruction.error());
        const auto restored_stack_pointer = snapshot_register_value("rsp");
        if (!restored_stack_pointer)
            return std::unexpected(restored_stack_pointer.error());
        if (instruction->offset != snapshot_activation_->return_address ||
            *restored_stack_pointer != snapshot_activation_->entry_stack_pointer + sizeof(std::uint64_t)) {
            // High-Pcode can classify a tail JMP as a return boundary. In that case one-step replay reaches the
            // tail callee, and the saved target stack/return pair remains authoritative until that callee exits.
            auto tail_return = follow_snapshot_tail_return();
            if (tail_return)
                return tail_return;
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "TTD target RET did not restore its recorded caller continuation or complete through a tail call.",
                tail_return.error().message));
        }
        return make_snapshot_stop(core::SnapshotExecutionBoundaryKind::frame_complete, *instruction);
#endif
    }

    /// Opens a finalized trace and positions a newly owned cursor at its first event.
    /// @param trace Existing regular file whose final extension is `.run` (ASCII case-insensitive).
    /// @return Success after engine initialization and cursor creation, or a diagnostic describing validation/native
    /// failure. Once the path is valid, reopening first discards the old cursor and engine; a validation failure
    /// preserves the current trace, while later native initialization failure leaves no trace open. The operation also
    /// clears thread and breakpoint selections because they belong to the prior trace.
    [[nodiscard]] core::Result<void> open_trace(std::filesystem::path trace) override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        static_cast<void>(trace);
        return std::unexpected(detail::unsupported());
#else
        std::error_code filesystem_error;
        if (trace.empty() || !std::filesystem::is_regular_file(trace, filesystem_error))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "TTD trace path must name an existing .run file"));
        if (!detail::is_run_path(trace))
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "TTD replay requires a .run trace file"));
        // TTD cursors borrow their engine, so tear down the cursor before replacing its owner.
        // Reinitializing also invalidates DbgHelp's per-trace module cache and selections.
#if defined(_WIN32)
        cleanup_symbol_handler();
#endif
        cursor_.reset();
        engine_.reset();
        selected_thread_.reset();
        selected_thread_native_.reset();
        last_breakpoint_position_.reset();
        auto [engine, result] = TTD::Replay::MakeReplayEngine();
        if (result != 0 || engine == nullptr)
            return std::unexpected(detail::native_error("MakeReplayEngine", std::to_string(result)));
        engine->RegisterDebugModeAndLogging(TTD::Replay::DebugModeType::None, &error_reporting_);
        if (!engine->Initialize(trace.wstring().c_str()))
            return std::unexpected(detail::native_error(
                "Initialize", error_reporting_.message().empty() ? trace.string() : error_reporting_.message()));
        auto cursor = engine->NewCursor();
        if (cursor == nullptr)
            return std::unexpected(detail::native_error("NewCursor", "the engine returned a null cursor"));
        engine_ = std::move(engine);
        cursor_.reset(cursor);
        trace_ = std::move(trace);
        cursor_->SetPosition(engine_->GetFirstPosition());
        state_ = model::SessionState::stopped;
        return {};
#endif
    }

    /// Closes the active trace and resets all trace-derived session state.
    /// @return Success; this adapter's native close operations have no recoverable result to report.
    /// The session identity and constructor options survive so the same session object can open another trace.
    [[nodiscard]] core::Result<void> close_trace() override {
        std::scoped_lock lock(mutex_);
#if defined(RECODE_HAS_TTD_REPLAY)
#if defined(_WIN32)
        cleanup_symbol_handler();
#endif
        cursor_.reset();
        engine_.reset();
#endif
        trace_.clear();
        state_ = model::SessionState::created;
        selected_thread_.reset();
        last_breakpoint_position_.reset();
#if defined(RECODE_HAS_TTD_REPLAY)
        selected_thread_native_.reset();
#endif
        return {};
    }

    /// Returns immutable trace-wide metadata from the current Replay Engine.
    /// @return The first/last native trace positions and process/module/thread/event/keyframe counts, or an error if no
    /// trace is open. The counts describe the recorded trace as a whole; they are not filtered by the current cursor
    /// position.
    [[nodiscard]] core::Result<replay::TraceInfo> trace_info() const override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        return std::unexpected(detail::unsupported());
#else
        if (!engine_)
            return std::unexpected(detail::not_open());
        return replay::TraceInfo{replay::PositionRange{detail::position(engine_->GetFirstPosition()),
                                                       detail::position(engine_->GetLastPosition())},
                                 engine_->GetSystemInfo().ProcessId,
                                 static_cast<std::uint64_t>(engine_->GetPebAddress()),
                                 engine_->GetThreadCount(),
                                 engine_->GetModuleInstanceCount(),
                                 engine_->GetExceptionEventCount(),
                                 engine_->GetKeyframeCount()};
#endif
    }

    /// Reads the active cursor's current timeline position.
    /// @return The current native position translated to portable sequence and step values, or an error if unavailable.
    [[nodiscard]] core::Result<replay::Position> position() const override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        return std::unexpected(detail::unsupported());
#else
        if (!cursor_)
            return std::unexpected(detail::not_open());
        return detail::position(cursor_->GetPosition());
#endif
    }

    /// Moves the active cursor to a position inside the trace lifetime.
    /// @param target Portable position to request; it must be a valid native position between the trace endpoints.
    /// @return Success only if TTD accepts the requested sequence; invalid sentinels, out-of-range values, and rejected
    /// positions are errors. Seeking clears the remembered breakpoint hit because resume-at-breakpoint behavior is tied
    /// to the old cursor position.
    [[nodiscard]] core::Result<void> seek(replay::Position target) override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        static_cast<void>(target);
        return std::unexpected(detail::unsupported());
#else
        if (!cursor_)
            return std::unexpected(detail::not_open());
        if (target.sequence == std::numeric_limits<std::uint64_t>::max())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "TTD rejected the invalid replay sequence"));
        const replay::Position first = detail::position(engine_->GetFirstPosition());
        const replay::Position last = detail::position(engine_->GetLastPosition());
        if (target < first || target > last)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "TTD replay position is outside the trace lifetime"));
        cursor_->SetPosition(detail::native_position(target));
        if (cursor_->GetPosition().Sequence == TTD::SequenceId::Invalid)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "TTD rejected the requested timeline position"));
        last_breakpoint_position_.reset();
        return {};
#endif
    }

    /// Replays forward by a bounded number of native replay steps.
    /// @param count Number of TTD steps to execute; zero and values outside the native count range are rejected.
    /// @return Portable stop reason, resulting positions, and executed step/instruction counts.
    /// Stops caused by trace boundaries, events, or native errors are returned as step outcomes rather than API errors.
    [[nodiscard]] core::Result<replay::StepResult> step_forward(std::uint64_t count) override {
        return step(count, true);
    }
    /// Replays backward by a bounded number of native replay steps.
    /// @param count Number of TTD steps to execute; zero and values outside the native count range are rejected.
    /// @return Portable stop reason, resulting positions, and executed step/instruction counts.
    /// Native stops remain successful operation results so the caller can distinguish trace boundaries from failures.
    [[nodiscard]] core::Result<replay::StepResult> step_backward(std::uint64_t count) override {
        return step(count, false);
    }

    /// Executes one selected-thread instruction and waits for the starting dynamic CALL activation to return.
    /// @return Replay position, stop reason, and work counts; replay failures return a diagnostic without claiming
    /// completion.
    /// @post On a completed CALL, the selected thread is positioned at that call's original fall-through in the
    /// caller frame; non-call instructions advance once.
    [[nodiscard]] core::Result<replay::StepResult> step_over() override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        return std::unexpected(detail::unsupported());
#else
        if (!cursor_)
            return std::unexpected(detail::not_open());
        last_breakpoint_position_.reset();

        const auto starting_position = cursor_->GetPosition();
        const auto selected_native_thread = selected_thread_native_.value_or(cursor_->GetThreadInfo().Id);
        auto query_cursor = TTD::Replay::UniqueCursor{cursor_->GetReplayEngine()->NewCursor()};
        if (!query_cursor)
            return std::unexpected(detail::native_error("NewCursor", "the step-over cursor was null"));
        query_cursor->SetPosition(starting_position);
        const auto selected_unique_thread = query_cursor->GetThreadInfo(selected_native_thread).UniqueId;
        const auto starting_instruction = query_cursor->GetProgramCounter(selected_native_thread);
        if (selected_unique_thread == TTD::Replay::UniqueThreadId::Invalid ||
            starting_instruction == TTD::GuestAddress{})
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "TTD could not identify the selected thread instruction"));

        std::optional<TTD::GuestAddress> return_address;
        std::size_t nested_calls{};
        bool selected_call_seen = false;
        bool returned_to_starting_frame = false;
        // Track only calls nested beneath the exact starting CALL; a repeated return PC alone is ambiguous in
        // recursion.
        auto observe_calls = [&](TTD::GuestAddress instruction, TTD::GuestAddress fall_through,
                                 const TTD::Replay::IThreadView* thread_view) {
            if (thread_view == nullptr || thread_view->GetThreadInfo().UniqueId != selected_unique_thread)
                return;
            if (fall_through != TTD::GuestAddress{}) {
                if (!selected_call_seen) {
                    // Replay starts at the selected cursor's current instruction, so its first selected-thread CALL
                    // callback is the requested call; the callback's instruction argument is not a reliable site PC.
                    selected_call_seen = true;
                    return_address = fall_through;
                    nested_calls = 1U;
                } else {
                    ++nested_calls;
                }
            } else if (selected_call_seen && nested_calls != 0U) {
                --nested_calls;
                // TTD reports the caller's return address on each RET; depth zero identifies this CALL's activation.
                if (nested_calls == 0U && return_address == instruction)
                    returned_to_starting_frame = true;
            }
        };
        constexpr std::uint64_t maximum_search_steps = 1'000'000U;
        const auto selected_start = detail::position(query_cursor->GetPosition(selected_native_thread));
        replay::StepResult first{};
        std::uint64_t first_steps_executed{};
        std::uint64_t first_instructions_executed{};
        bool advanced_selected_thread = false;
        bool reached_trace_stop = false;
        bool completed_step = false;
        query_cursor->SetEventMask(TTD::Replay::EventMask::None);
        query_cursor->SetCallReturnCallback(observe_calls);
        for (std::uint64_t attempt = 0; attempt < maximum_search_steps; ++attempt) {
            const auto native = query_cursor->ReplayForward(TTD::Replay::StepCount{1});
            first = make_step_result(native, *query_cursor);
            first_steps_executed += first.steps_executed;
            first_instructions_executed += first.instructions_executed;
            first.steps_executed = first_steps_executed;
            first.instructions_executed = first_instructions_executed;
            const auto selected_position = detail::position(query_cursor->GetPosition(selected_native_thread));
            advanced_selected_thread |= selected_position != selected_start;
            if (returned_to_starting_frame) {
                completed_step = true;
                break;
            }
            if (advanced_selected_thread && !selected_call_seen) {
                // A non-CALL instruction retains ordinary one-instruction Step Over behavior.
                completed_step = true;
                break;
            }
            if (first.reason == replay::StopReason::boundary || first.reason == replay::StopReason::error ||
                first.reason == replay::StopReason::exception) {
                reached_trace_stop = true;
                break;
            }
        }
        query_cursor->SetCallReturnCallback(nullptr, 0U);
        if (!completed_step) {
            if (!reached_trace_stop)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "TTD Step Over exceeded its 1,000,000 replay-step search "
                                                         "limit before the selected call returned"));
            first.position = detail::position(query_cursor->GetPosition());
            first.previous_position = detail::position(starting_position);
            first.steps_executed = first_steps_executed;
            first.instructions_executed = first_instructions_executed;
            cursor_->SetPosition(query_cursor->GetPosition());
            return first;
        }
        first.position = detail::position(query_cursor->GetPosition());
        first.previous_position = detail::position(starting_position);
        first.reason = replay::StopReason::completed;
        first.steps_executed = first_steps_executed;
        first.instructions_executed = first_instructions_executed;
        cursor_->SetPosition(query_cursor->GetPosition());
        return first;
#endif
    }

    /// Replays the selected thread until the current frame returns to its caller.
    /// @return Accumulated step counts and the final replay position, or an error if the thread cannot be identified or
    /// the bounded search cannot find its return. Calls nested inside the current frame are counted separately so their
    /// returns do not end the operation early. Replay proceeds on a temporary cursor; the session cursor is committed
    /// to that cursor's final position on a reported stop.
    [[nodiscard]] core::Result<replay::StepResult> step_out() override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        return std::unexpected(detail::unsupported());
#else
        if (!cursor_)
            return std::unexpected(detail::not_open());
        last_breakpoint_position_.reset();

        const auto thread_id =
            selected_thread_.value_or(std::to_string(static_cast<std::uint64_t>(cursor_->GetThreadInfo().UniqueId)));
        const auto native_thread = resolve_thread_id(model::ThreadId{thread_id});
        const auto unique_thread = cursor_->GetThreadInfo(native_thread).UniqueId;
        if (unique_thread == TTD::Replay::UniqueThreadId::Invalid)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "TTD could not identify the selected thread"));
        const auto starting_position = cursor_->GetPosition();
        auto query_cursor = TTD::Replay::UniqueCursor{cursor_->GetReplayEngine()->NewCursor()};
        if (!query_cursor)
            return std::unexpected(detail::native_error("NewCursor", "the step-out cursor was null"));
        query_cursor->SetPosition(starting_position);
        constexpr std::uint64_t maximum_search_steps = 1'000'000U;
        std::size_t nested_calls{};
        std::optional<TTD::GuestAddress> return_address;
        // Count calls for this thread only; other threads may interleave in the same trace timeline.
        /// @param instruction Instruction address for a return callback; retained as the caller return target when the
        /// starting frame returns.
        /// @param fall_through Nonzero for a call and zero for a return in the Replay API callback contract.
        /// @param thread_view Thread that produced the callback; callbacks from other threads do not affect nesting
        /// depth. The nesting count prevents a return from an inner call from being mistaken for the starting frame's
        /// return.
        auto observe_calls = [&](TTD::GuestAddress instruction, TTD::GuestAddress fall_through,
                                 const TTD::Replay::IThreadView* thread_view) {
            if (thread_view == nullptr || thread_view->GetThreadInfo().UniqueId != unique_thread)
                return;
            if (fall_through != TTD::GuestAddress{}) {
                ++nested_calls;
            } else if (nested_calls != 0U) {
                --nested_calls;
            } else if (instruction != TTD::GuestAddress{}) {
                return_address = instruction;
            }
        };
        query_cursor->SetEventMask(TTD::Replay::EventMask::None);
        // Step Out observes call/return callbacks and handles trace stops itself to preserve accumulated counts.
        query_cursor->SetCallReturnCallback(observe_calls);
        std::uint64_t steps_executed{};
        std::uint64_t instructions_executed{};
        replay::StepResult last{};
        bool returned_to_caller = false;
        bool reached_trace_stop = false;
        for (std::uint64_t attempt = 0; attempt < maximum_search_steps; ++attempt) {
            const auto native = query_cursor->ReplayForward(TTD::Replay::StepCount{1});
            last = make_step_result(native, *query_cursor);
            steps_executed += last.steps_executed;
            instructions_executed += last.instructions_executed;
            if (return_address.has_value() && query_cursor->GetProgramCounter(native_thread) == *return_address) {
                returned_to_caller = true;
                break;
            }
            if (last.reason == replay::StopReason::boundary || last.reason == replay::StopReason::error ||
                last.reason == replay::StopReason::exception) {
                reached_trace_stop = true;
                break;
            }
        }
        query_cursor->SetCallReturnCallback(nullptr, 0U);
        if (returned_to_caller) {
            last.position = detail::position(query_cursor->GetPosition());
            last.previous_position = detail::position(starting_position);
            last.reason = replay::StopReason::completed;
            last.steps_executed = steps_executed;
            last.instructions_executed = instructions_executed;
        } else if (!reached_trace_stop) {
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "TTD Step Out exceeded its 1,000,000 replay-step search limit before the selected frame returned"));
        } else {
            last.position = detail::position(query_cursor->GetPosition());
            last.previous_position = detail::position(starting_position);
            last.steps_executed = steps_executed;
            last.instructions_executed = instructions_executed;
        }
        cursor_->SetPosition(query_cursor->GetPosition());
        return last;
#endif
    }

    /// Replays to the next requested execution address, recorded exception, or trace boundary.
    /// @param addresses Requested instruction addresses; each must be a nonzero address in the `ram` space.
    /// @param forward True to search toward later trace positions; false to search backward.
    /// @return The first native stop translated to a portable replay result, including any initial step used to leave a
    /// reported breakpoint. An empty address set still allows exception and trace-boundary stops. Duplicate addresses
    /// are installed only once. A reported execution breakpoint is remembered with its thread and position so resuming
    /// there advances past the pre-instruction watchpoint once.
    [[nodiscard]] core::Result<replay::StepResult> continue_to_breakpoint(std::span<const core::Address> addresses,
                                                                          bool forward) override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        static_cast<void>(addresses);
        static_cast<void>(forward);
        return std::unexpected(detail::unsupported());
#else
        if (!cursor_)
            return std::unexpected(detail::not_open());
        const auto starting_position = cursor_->GetPosition();
        const std::string starting_thread =
            selected_thread_.value_or(std::to_string(static_cast<std::uint64_t>(cursor_->GetThreadInfo().UniqueId)));
        std::set<std::uint64_t> unique_addresses;
        // Validate addresses before creating a cursor watchpoint, so malformed input cannot leave a partial query
        // configured.
        for (const auto& address : addresses) {
            if (address.space.name() != "ram" || address.offset == 0)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "TTD execution breakpoints require non-zero ram addresses"));
            unique_addresses.insert(address.offset);
        }
        auto query_cursor = TTD::Replay::UniqueCursor{cursor_->GetReplayEngine()->NewCursor()};
        if (!query_cursor)
            return std::unexpected(detail::native_error("NewCursor", "the continue cursor was null"));
        query_cursor->SetPosition(starting_position);

        replay::StepResult skipped{};
        const auto current_instruction =
            static_cast<std::uint64_t>(query_cursor->GetProgramCounter(resolve_thread_id(std::nullopt)));
        const bool continuing_after_reported_breakpoint =
            last_breakpoint_position_ && last_breakpoint_position_->first == detail::position(starting_position) &&
            last_breakpoint_position_->second == starting_thread;
        if (continuing_after_reported_breakpoint && unique_addresses.contains(current_instruction)) {
            // TTD reports execute watchpoints before the instruction; a one-step skip avoids returning the same hit on
            // resume.
            query_cursor->SetEventMask(TTD::Replay::EventMask::None);
            const auto native_skip = forward ? query_cursor->ReplayForward(TTD::Replay::StepCount{1})
                                             : query_cursor->ReplayBackward(TTD::Replay::StepCount{1});
            skipped = make_step_result(native_skip, *query_cursor);
            const bool did_not_advance = query_cursor->GetPosition() == starting_position;
            if (did_not_advance || skipped.reason == replay::StopReason::boundary ||
                skipped.reason == replay::StopReason::error) {
                cursor_->SetPosition(query_cursor->GetPosition());
                skipped.previous_position = detail::position(starting_position);
                last_breakpoint_position_.reset();
                return skipped;
            }
        }
        // Continue must stop on either a requested execute watchpoint or a recorded exception.
        query_cursor->SetEventMask(TTD::Replay::EventMask::MemoryWatchpoint | TTD::Replay::EventMask::Exception);

        std::vector<TTD::Replay::MemoryWatchpointData> installed;
        installed.reserve(addresses.size());
        // Erasing each installed offset prevents duplicate caller entries from producing duplicate native watchpoints.
        for (const auto& address : addresses) {
            if (!unique_addresses.erase(address.offset))
                continue;
            TTD::Replay::MemoryWatchpointData watch{static_cast<TTD::GuestAddress>(address.offset), 1,
                                                    TTD::Replay::DataAccessMask::Execute};
            if (!query_cursor->AddMemoryWatchpoint(watch)) {
                // Roll back earlier additions so a partial installation never leaks into the temporary cursor.
                for (const auto& previous : installed)
                    query_cursor->RemoveMemoryWatchpoint(previous);
                return std::unexpected(
                    detail::native_error("AddMemoryWatchpoint", "an execution breakpoint was rejected"));
            }
            installed.push_back(watch);
        }

        const auto result = forward ? query_cursor->ReplayForward(TTD::Replay::Position::Max)
                                    : query_cursor->ReplayBackward(TTD::Replay::Position::Min);
        for (const auto& watch : installed)
            query_cursor->RemoveMemoryWatchpoint(watch);
        const auto position = query_cursor->GetPosition();
        cursor_->SetPosition(position);
        auto continued = make_step_result(result, *query_cursor);
        if (skipped.steps_executed != 0U || skipped.instructions_executed != 0U) {
            continued.previous_position = detail::position(starting_position);
            continued.steps_executed += skipped.steps_executed;
            continued.instructions_executed += skipped.instructions_executed;
        }
        if (continued.reason == replay::StopReason::watchpoint)
            last_breakpoint_position_ = std::pair{continued.position, starting_thread};
        else
            last_breakpoint_position_.reset();
        return continued;
#endif
    }

    /// Searches the trace for the next or previous access matching a memory watchpoint.
    /// @param address First guest byte watched; only nonzero addresses in the `ram` space are supported.
    /// @param size Number of consecutive bytes in the watched range; zero is invalid and the native API validates
    /// hardware/API limits.
    /// @param access Read, write, combined read/write, or execute access to match.
    /// @param forward True to search later trace positions; false to search earlier positions.
    /// @return The stop result from TTD with current and previous positions translated to the portable model.
    /// The watchpoint is attached only to a private cursor and removed immediately after replay, leaving no persistent
    /// breakpoint state.
    [[nodiscard]] core::Result<replay::StepResult>
    seek_watchpoint(core::Address address, std::size_t size, model::WatchpointAccess access, bool forward) override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        static_cast<void>(address);
        static_cast<void>(size);
        static_cast<void>(access);
        static_cast<void>(forward);
        return std::unexpected(detail::unsupported());
#else
        if (!cursor_)
            return std::unexpected(detail::not_open());
        if (address.space.name() != "ram" || address.offset == 0 || size == 0)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "TTD watchpoints require a non-zero ram address and size"));
        TTD::Replay::DataAccessMask mask = TTD::Replay::DataAccessMask::None;
        // Translate the portable access category into the exact native event mask before creating the temporary
        // watchpoint.
        switch (access) {
            case model::WatchpointAccess::read:
                mask = TTD::Replay::DataAccessMask::Read;
                break;
            case model::WatchpointAccess::write:
                mask = TTD::Replay::DataAccessMask::Write;
                break;
            case model::WatchpointAccess::read_write:
                mask = TTD::Replay::DataAccessMask::Read | TTD::Replay::DataAccessMask::Write;
                break;
            case model::WatchpointAccess::execute:
                mask = TTD::Replay::DataAccessMask::Execute;
                break;
        }
        auto query_cursor = TTD::Replay::UniqueCursor{cursor_->GetReplayEngine()->NewCursor()};
        if (!query_cursor)
            return std::unexpected(detail::native_error("NewCursor", "the watchpoint query returned a null cursor"));
        query_cursor->SetPosition(cursor_->GetPosition());
        query_cursor->SetEventMask(TTD::Replay::EventMask::MemoryWatchpoint);
        TTD::Replay::MemoryWatchpointData watch{static_cast<TTD::GuestAddress>(address.offset), size, mask};
        if (!query_cursor->AddMemoryWatchpoint(watch))
            return std::unexpected(detail::native_error("AddMemoryWatchpoint", "watchpoint was rejected"));
        const auto result = forward ? query_cursor->ReplayForward(TTD::Replay::Position::Max)
                                    : query_cursor->ReplayBackward(TTD::Replay::Position::Min);
        query_cursor->RemoveMemoryWatchpoint(watch);
        return make_step_result(result, *query_cursor);
#endif
    }

    /// Describes the single recorded process represented by the open trace.
    /// @return Process identity, trace-derived display name, stopped state, and retained target metadata; fails if the
    /// trace is closed. A TTD trace is bound to one recorded process, so this adapter does not synthesize attachable
    /// live-process entries.
    [[nodiscard]] core::Result<model::Process> process() const override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        return std::unexpected(detail::unsupported());
#else
        if (!engine_)
            return std::unexpected(detail::not_open());
        const auto& info = engine_->GetSystemInfo();
        return model::Process{model::ProcessId{std::to_string(info.ProcessId)},
                              trace_.stem().string(),
                              {},
                              model::ProcessState::stopped,
                              std::nullopt,
                              options_.target_description};
#endif
    }

    /// Returns the process list supported by this single-process trace adapter.
    /// @return A one-element list describing the trace process, or the same error as `process` when no trace is open.
    [[nodiscard]] core::Result<std::vector<model::Process>> processes() const override {
        auto current = process();
        if (!current)
            return std::unexpected(current.error());
        return std::vector<model::Process>{*current};
    }
    /// Validates a requested process selection against the trace's recorded identity.
    /// @param process_id Process identity to select; it must match the process encoded in the open trace.
    /// @return Success for the trace process, or an error if the trace is closed or the identity differs.
    /// Selection is validation-only because a trace cannot switch to another recorded process.
    [[nodiscard]] core::Result<void> select_process(model::ProcessId process_id) override {
        std::scoped_lock lock(mutex_);
        auto current = process();
        if (!current)
            return std::unexpected(current.error());
        if (process_id != current->id)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Process is not in this TTD trace"));
        return {};
    }
    /// Returns the identity of the process described by the open trace.
    /// @return The trace process identity, or the lifecycle/native error produced while describing that process.
    [[nodiscard]] core::Result<model::ProcessId> current_process_id() const override {
        auto current = process();
        if (!current)
            return std::unexpected(current.error());
        return current->id;
    }

    /// Enumerates threads that exist at the current trace position.
    /// @return Portable thread identities, stopped state, current-selection flags, and instruction pointers; fails if
    /// no trace is open. TTD thread instances may appear and disappear over time, so the list is derived from the
    /// cursor rather than cached for the trace lifetime.
    [[nodiscard]] core::Result<std::vector<model::Thread>> threads() const override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        return std::unexpected(detail::unsupported());
#else
        if (!cursor_)
            return std::unexpected(detail::not_open());
        std::vector<model::Thread> result;
        const auto current_thread =
            selected_thread_.value_or(std::to_string(static_cast<std::uint64_t>(cursor_->GetThreadInfo().UniqueId)));
        for (std::size_t index = 0; index < cursor_->GetThreadCount(); ++index) {
            const auto& active = cursor_->GetThreadList()[index];
            if (active.pThread == nullptr)
                continue;
            const auto id = std::to_string(static_cast<std::uint64_t>(active.pThread->UniqueId));
            result.push_back(model::Thread{
                model::ThreadId{id},
                {},
                model::ThreadState::stopped,
                current_thread == id,
                core::Address{core::AddressSpaceId{"ram"},
                              static_cast<std::uint64_t>(cursor_->GetProgramCounter(active.pThread->Id))}});
        }
        return result;
#endif
    }
    /// Selects a thread by its trace-stable unique identifier at the current cursor position.
    /// @param thread Portable unique-thread id previously returned by `threads` for an active thread.
    /// @return Success when the id is active now, or an error if the trace is closed or the id is absent at this
    /// position. The portable unique id is retained for API responses while the corresponding native id is cached for
    /// cursor operations.
    [[nodiscard]] core::Result<void> select_thread(model::ThreadId thread) override {
        std::scoped_lock lock(mutex_);
        auto all = threads();
        if (!all)
            return std::unexpected(all.error());
        // Validate against the live cursor snapshot because a recorded thread may have ended since it was last
        // selected.
        /// @param value One thread entry returned by `threads` at the current cursor position.
        /// @return True only for the requested portable unique-thread id.
        const auto matches_thread = [&](const model::Thread& value) { return value.id == thread; };
        if (!std::ranges::any_of(*all, matches_thread))
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Thread is not active at this TTD position"));
        selected_thread_ = thread.value;
        last_breakpoint_position_.reset();
#if defined(RECODE_HAS_TTD_REPLAY)
        selected_thread_native_.reset();
        for (std::size_t index = 0; index < cursor_->GetThreadCount(); ++index) {
            const auto& active = cursor_->GetThreadList()[index];
            if (active.pThread != nullptr &&
                std::to_string(static_cast<std::uint64_t>(active.pThread->UniqueId)) == thread.value) {
                selected_thread_native_ = active.pThread->Id;
                break;
            }
        }
#endif
        return {};
    }
    /// Returns the selected thread, falling back to TTD's current thread when no explicit selection exists.
    /// @return Portable unique-thread id for the active selection, or a lifecycle error if no trace is open.
    [[nodiscard]] core::Result<model::ThreadId> current_thread() const override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        return std::unexpected(detail::unsupported());
#else
        if (!cursor_)
            return std::unexpected(detail::not_open());
        if (selected_thread_)
            return model::ThreadId{*selected_thread_};
        return model::ThreadId{std::to_string(static_cast<std::uint64_t>(cursor_->GetThreadInfo().UniqueId))};
#endif
    }

    /// Describes the fixed AMD64 register set exposed by this adapter.
    /// @param thread Optional thread whose values a later read may inspect; register metadata is architecture-wide and
    /// does not depend on this id.
    /// @return Descriptors for the scalar general-purpose, instruction-pointer, stack/frame-pointer, and flags
    /// registers. The descriptor list is available independently of a trace because it describes the adapter's
    /// supported register schema.
    [[nodiscard]] core::Result<std::vector<model::Register>>
    registers(std::optional<model::ThreadId> thread) const override {
        static_cast<void>(thread);
        static constexpr std::array names{"rax", "rbx", "rcx", "rdx", "rsi", "rdi", "rbp", "rsp", "rip",
                                          "r8",  "r9",  "r10", "r11", "r12", "r13", "r14", "r15", "rflags"};
        std::vector<model::Register> result;
        result.reserve(names.size() + 16U);
        for (const auto name : names)
            result.push_back(model::Register{std::string{name}, name == "rflags" ? 32U : 64U, true, name == "rip",
                                             name == "rsp", name == "rbp", name == "rflags", false});
        // Floating-point ABI values are read from XMM register prefixes; exposing the complete vector descriptors keeps
        // discovery and direct reads consistent for every register the snapshot schema builder may select.
        for (std::size_t index = 0U; index < 16U; ++index)
            result.push_back(model::Register{"xmm" + std::to_string(index), 128U, true, false, false, false, false,
                                             true});
        return result;
    }

    /// Reads one supported AMD64 scalar register from the selected recorded thread's context.
    /// @param name Lowercase portable register name from the descriptor list returned by `registers`.
    /// @param thread Optional portable unique-thread id; when absent, the explicit session selection or TTD current
    /// thread is used.
    /// @return Register metadata and a little-endian copy of the captured register bytes, or an error for unavailable
    /// context or an unsupported name. The returned byte storage owns its copy and is not tied to the lifetime of TTD's
    /// context object.
    [[nodiscard]] core::Result<model::RegisterValue>
    read_register(std::string_view name, std::optional<model::ThreadId> thread) const override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        static_cast<void>(name);
        return std::unexpected(detail::unsupported());
#else
        if (!cursor_)
            return std::unexpected(detail::not_open());
        const CROSS_PLATFORM_CONTEXT context = cursor_->GetCrossPlatformContext(resolve_thread_id(thread));
        const auto& value = context.Amd64Context;
        std::size_t byte_count{};
        const auto* bytes = register_bytes(value, name, byte_count);
        if (bytes == nullptr)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Unknown or unsupported TTD register"));
        model::Register descriptor{std::string{name},
                                   static_cast<std::uint32_t>(byte_count * 8U),
                                   true,
                                   name == "rip",
                                   name == "rsp",
                                   name == "rbp",
                                   name == "rflags",
                                   name.starts_with("xmm")};
        return model::RegisterValue{descriptor, core::Bytes{std::span<const core::Byte>(bytes, byte_count)},
                                    model::ByteOrder::little};
#endif
    }
    /// Reads every register described by this adapter for the requested recorded thread.
    /// @param thread Optional portable unique-thread id passed unchanged to each `read_register` call.
    /// @return Values in the adapter's stable descriptor order, or the first context/register read error.
    /// The operation is composed from the public descriptor and read helpers so its output uses the same semantics as
    /// individual reads.
    [[nodiscard]] core::Result<std::vector<model::RegisterValue>>
    read_registers(std::optional<model::ThreadId> thread) const override {
        auto descriptors = registers(thread);
        if (!descriptors)
            return std::unexpected(descriptors.error());
        std::vector<model::RegisterValue> result;
        for (const auto& descriptor : *descriptors) {
            auto value = read_register(descriptor.name, thread);
            if (!value)
                return std::unexpected(value.error());
            result.push_back(std::move(*value));
        }
        return result;
    }
    /// Reads the selected recorded thread's current program counter.
    /// @param thread Optional portable unique-thread id; absent uses the explicit selection or TTD current thread.
    /// @return Program counter represented in the generic `ram` address space, or a lifecycle/native availability
    /// error.
    [[nodiscard]] core::Result<core::Address>
    instruction_pointer(std::optional<model::ThreadId> thread) const override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        return std::unexpected(detail::unsupported());
#else
        if (!cursor_)
            return std::unexpected(detail::not_open());
        return core::Address{core::AddressSpaceId{"ram"},
                             static_cast<std::uint64_t>(cursor_->GetProgramCounter(resolve_thread_id(thread)))};
#endif
    }

    /// Reads guest memory as it existed at the current replay position.
    /// @param address Starting guest address; only the generic `ram` space is supported.
    /// @param size Requested byte count; must be nonzero and fit the bridge's 32-bit query limit.
    /// @return Requested range plus the bytes actually available and copied; a short trace-backed read is represented
    /// by a smaller byte count. Memory is read from the recorded address space and never written; the result owns its
    /// byte buffer.
    [[nodiscard]] core::Result<model::MemoryReadResult> read_memory(core::Address address,
                                                                    std::size_t size) const override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        static_cast<void>(address);
        static_cast<void>(size);
        return std::unexpected(detail::unsupported());
#else
        if (!cursor_)
            return std::unexpected(detail::not_open());
        if (address.space.name() != "ram" || size == 0 || size > std::numeric_limits<std::uint32_t>::max())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument,
                                  "TTD memory reads require a non-empty ram range within the bridge limit"));
        std::vector<core::Byte> bytes(size);
        const auto memory = cursor_->QueryMemoryBuffer(static_cast<TTD::GuestAddress>(address.offset),
                                                       TTD::BufferView{bytes.data(), bytes.size()});
        const auto copied = std::min<std::size_t>(size, memory.Memory.Size);
        bytes.resize(copied);
        return model::MemoryReadResult{address, size, core::Bytes{std::move(bytes)}, copied};
#endif
    }

    /// Derives conservative memory-region descriptions from modules loaded at the current position.
    /// @return One region per active module, marked readable/executable and not writable because replay exposes no
    /// permission history here. These flags describe the adapter's safe metadata approximation; they are not queried
    /// per-page access guarantees.
    [[nodiscard]] core::Result<std::vector<model::MemoryRegion>> memory_regions() const override {
        auto loaded = modules();
        if (!loaded)
            return std::unexpected(loaded.error());
        std::vector<model::MemoryRegion> result;
        for (const auto& module : *loaded)
            result.push_back(model::MemoryRegion{module.base, module.size, true, false, true, module.name});
        return result;
    }
    /// Walks a recorded AMD64 stack with DbgHelp backed by memory from the current replay position.
    /// @param thread Optional portable unique-thread id; absent uses the explicit session selection or TTD current
    /// thread.
    /// @param maximum_frames Upper bound on returned frames; zero requests an empty result without invoking DbgHelp.
    /// @return Frames ordered from the current instruction toward callers, possibly fewer than the limit when unwind
    /// data or stack bytes end; or an unsupported/lifecycle/native error when walking cannot be performed. DbgHelp's
    /// process-global state is serialized separately from the per-session cursor lock; if unwind metadata yields only
    /// the top frame, a bounded 64 KiB scan accepts only saved addresses inside loaded modules that follow a recognized
    /// x64 CALL.
    [[nodiscard]] core::Result<std::vector<model::StackFrame>> stack_trace(std::optional<model::ThreadId> thread,
                                                                           std::size_t maximum_frames) const override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY) || !defined(_WIN32)
        static_cast<void>(thread);
        static_cast<void>(maximum_frames);
        return std::unexpected(detail::unsupported());
#else
        if (!cursor_)
            return std::unexpected(detail::not_open());
        std::vector<model::StackFrame> result;
        if (maximum_frames == 0U)
            return result;
        const auto native_thread = resolve_thread_id(thread);
        const CROSS_PLATFORM_CONTEXT portable_context = cursor_->GetCrossPlatformContext(native_thread);
        const auto& context = portable_context.Amd64Context;
        const auto loaded_modules = modules();
        if (!loaded_modules)
            return std::unexpected(loaded_modules.error());
        const std::scoped_lock symbol_lock(symbol_api_mutex());
        initialize_symbol_handler(*loaded_modules);
        result.reserve(std::min<std::size_t>(maximum_frames, 64U));

        /// @param instruction Guest address represented by this frame's instruction pointer.
        /// @param stack_pointer Guest stack pointer captured for the frame; zero means unavailable.
        /// @param frame_pointer Guest frame pointer captured for the frame; zero means unavailable.
        /// @param level Zero for the current frame, increasing toward callers.
        /// @return A portable frame with module/symbol naming where DbgHelp can resolve it.
        /// This closure uses the module snapshot from the same cursor position to keep names and frame addresses
        /// consistent. Builds one portable frame from a cursor-position address and its available register/unwind
        /// values.
        const auto make_frame = [&](std::uint64_t instruction, std::uint64_t stack_pointer, std::uint64_t frame_pointer,
                                    std::uint32_t level) {
            std::string module_name;
            for (const auto& module : *loaded_modules) {
                if (instruction >= module.base.offset && instruction - module.base.offset < module.size) {
                    module_name = module.name;
                    break;
                }
            }
            const auto function = symbol_name(instruction);
            return model::StackFrame{
                level,
                core::Address{core::AddressSpaceId{"ram"}, instruction},
                stack_pointer == 0U ? std::nullopt
                                    : std::optional{core::Address{core::AddressSpaceId{"ram"}, stack_pointer}},
                frame_pointer == 0U ? std::nullopt
                                    : std::optional{core::Address{core::AddressSpaceId{"ram"}, frame_pointer}},
                function.empty() ? module_name : function,
                std::move(module_name),
                {}};
        };
        // A missing instruction pointer cannot identify even the current frame, so do not fabricate an address-zero
        // entry.
        if (context.Rip == 0U)
            return result;
        result.push_back(make_frame(context.Rip, context.Rsp, context.Rbp, 0U));

        CONTEXT native_context{};
        copy_context(context, native_context);
        STACKFRAME64 frame{};
        frame.AddrPC.Offset = context.Rip;
        frame.AddrPC.Mode = AddrModeFlat;
        frame.AddrStack.Offset = context.Rsp;
        frame.AddrStack.Mode = AddrModeFlat;
        frame.AddrFrame.Offset = context.Rbp;
        frame.AddrFrame.Mode = AddrModeFlat;
        for (std::size_t level = 1U; level < maximum_frames; ++level) {
            const auto previous_instruction = frame.AddrPC.Offset;
            // Stop when unwind metadata/read requests fail or DbgHelp cannot advance; repeated PCs must not create
            // duplicate frames.
            if (!StackWalk64(IMAGE_FILE_MACHINE_AMD64, symbol_handle(), symbol_thread_handle(native_thread), &frame,
                             &native_context, read_ttd_memory, SymFunctionTableAccess64, SymGetModuleBase64, nullptr))
                break;
            if (frame.AddrPC.Offset == 0U || frame.AddrPC.Offset == previous_instruction)
                break;
            result.push_back(make_frame(frame.AddrPC.Offset, frame.AddrStack.Offset, frame.AddrFrame.Offset,
                                        static_cast<std::uint32_t>(level)));
        }
        // TTD module images can expose stack memory without usable unwind metadata; the bounded fallback only accepts
        // candidate return slots that point into a loaded module and are preceded by a recognized CALL instruction.
        if (result.size() == 1U && result.size() < maximum_frames) {
            constexpr std::size_t maximum_stack_scan_bytes = 64U * 1024U;
            std::vector<std::uint8_t> stack_bytes(maximum_stack_scan_bytes);
            const auto available = cursor_->QueryMemoryBuffer(static_cast<TTD::GuestAddress>(context.Rsp),
                                                              TTD::BufferView{stack_bytes.data(), stack_bytes.size()});
            const auto readable_size = std::min<std::size_t>(available.Memory.Size, stack_bytes.size());
            for (std::size_t slot = 0U; slot + sizeof(std::uint64_t) <= readable_size && result.size() < maximum_frames;
                 slot += sizeof(std::uint64_t)) {
                std::uint64_t caller_instruction{};
                // Reconstruct the x64 stack slot in little-endian order before checking its address range.
                for (std::size_t byte = 0U; byte < sizeof(caller_instruction); ++byte)
                    caller_instruction |= static_cast<std::uint64_t>(stack_bytes[slot + byte]) << (byte * 8U);
                /// @param module One module in the snapshot from the same replay position.
                /// @return True when the candidate return address falls within that module's half-open image range.
                /// Tests the candidate against a module's half-open guest address range.
                const auto belongs_to_module = [&](const model::Module& module) {
                    return caller_instruction >= module.base.offset &&
                           caller_instruction - module.base.offset < module.size;
                };
                const bool belongs_to_loaded_module = std::ranges::any_of(*loaded_modules, belongs_to_module);
                if (!belongs_to_loaded_module || !is_call_return_address(caller_instruction))
                    continue;
                const auto frame_pointer = slot == 0U && context.Rbp != 0U ? context.Rbp : 0U;
                result.push_back(make_frame(caller_instruction, context.Rsp + slot + sizeof(std::uint64_t),
                                            frame_pointer, static_cast<std::uint32_t>(result.size())));
            }
        }
        return result;
#endif
    }
    /// Enumerates module instances loaded at the current replay position.
    /// @return Portable module names, paths, base addresses, sizes, and trace-derived symbol status; fails if no trace
    /// is open. The result reflects active instances at the cursor position, so a module loaded later or already
    /// unloaded is omitted.
    [[nodiscard]] core::Result<std::vector<model::Module>> modules() const override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        return std::unexpected(detail::unsupported());
#else
        if (!cursor_)
            return std::unexpected(detail::not_open());
        std::vector<model::Module> result;
        for (std::size_t index = 0; index < cursor_->GetModuleCount(); ++index) {
            const auto& instance = cursor_->GetModuleList()[index];
            if (instance.pModule == nullptr)
                continue;
            const auto* module = instance.pModule;
            const std::wstring name(module->pName, module->NameLength);
            result.push_back(
                model::Module{std::filesystem::path{name}.filename().string(), std::filesystem::path{name}.string(),
                              core::Address{core::AddressSpaceId{"ram"}, static_cast<std::uint64_t>(module->Address)},
                              module->Size, false});
        }
        return result;
#endif
    }
    /// Resolves a symbol name through DbgHelp using the trace's loaded modules and configured symbol search behavior.
    /// @param name Symbol spelling accepted by DbgHelp, encoded as UTF-8 for this adapter boundary.
    /// @return The resolved guest address in `ram`, or an error if no trace is open, symbols are unsupported, or the
    /// name cannot be found. Resolution uses DbgHelp's process-global API lock and recorded-memory callback; it does
    /// not modify trace position.
    [[nodiscard]] core::Result<core::Address> resolve_symbol(std::string_view name) const override {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY) || !defined(_WIN32)
        static_cast<void>(name);
        return std::unexpected(detail::unsupported());
#else
        if (!cursor_)
            return std::unexpected(detail::not_open());
        const auto loaded_modules = modules();
        if (!loaded_modules)
            return std::unexpected(loaded_modules.error());
        const std::scoped_lock symbol_lock(symbol_api_mutex());
        initialize_symbol_handler(*loaded_modules);
        const std::wstring wide_name = std::filesystem::path{std::string{name}}.wstring();
        alignas(SYMBOL_INFOW) std::array<std::byte, sizeof(SYMBOL_INFOW) + 512U * sizeof(wchar_t)> storage{};
        auto* symbol = reinterpret_cast<PSYMBOL_INFOW>(storage.data());
        symbol->SizeOfStruct = sizeof(SYMBOL_INFOW);
        symbol->MaxNameLen = 511U;
        if (!SymFromNameW(symbol_handle(), wide_name.c_str(), symbol))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "TTD symbol was not found: " + std::string{name}));
        return core::Address{core::AddressSpaceId{"ram"}, static_cast<std::uint64_t>(symbol->Address)};
#endif
    }
    /// Reports that this adapter has no asynchronous event queue to poll.
    /// @return Always an unsupported diagnostic; replay stops are delivered synchronously in `StepResult` values.
    [[nodiscard]] core::Result<std::vector<model::DebugEvent>> poll_events() override {
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported, "Standalone TTD Replay event polling is not exposed by this adapter",
            "Use replay step results; callback-backed event delivery requires a dedicated event queue."));
    }
    /// Reports that this adapter cannot currently register an asynchronous event sink.
    /// @param sink Callback requested by the caller; accepted for interface compatibility but not retained or invoked.
    /// @return Always an unsupported diagnostic until callback-backed event delivery has a queue and lifetime contract.
    [[nodiscard]] core::Result<void> set_event_sink(api::DebugEventSink sink) override {
        static_cast<void>(sink);
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported, "Standalone TTD Replay event sinks are not available in this adapter",
            "Use replay step results until callback-backed event delivery is enabled."));
    }

private:
    /// Stores the entry frame facts used to distinguish this activation from recursion at the same static address.
    struct SnapshotActivation {
        /// Caller-visible stack pointer captured before the target's first instruction.
        std::uint64_t entry_stack_pointer{};
        /// Return PC read from the target's entry stack slot.
        std::uint64_t return_address{};
        /// Provider-private identity incorporating thread, entry address, and trace position.
        std::string identity;
    };

    /// Reads a numeric register value from the active snapshot thread.
    /// @param name Lowercase scalar register name supported by this TTD adapter.
    /// @return Little-endian register value, or the provider diagnostic when the context/register is unavailable.
    [[nodiscard]] core::Result<std::uint64_t> snapshot_register_value(std::string_view name) const {
        auto value = read_register(name, snapshot_thread_);
        if (!value)
            return std::unexpected(value.error());
        const auto scalar = value->unsigned_value();
        if (!scalar)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_mismatch,
                                                     "TTD snapshot execution requires a complete little-endian scalar register."));
        return *scalar;
    }

    /// Follows a reused target stack through a tail callee until the pinned caller PC is restored.
    /// @return Frame-complete stop at the target's original caller continuation.
    /// @errors Returns resource_unavailable at a trace boundary or after the bounded search, and propagates underlying
    /// register/replay diagnostics. Completion is accepted only at the original caller PC with its exact post-return
    /// stack pointer, even if a tail callee temporarily changes RSP.
    [[nodiscard]] core::Result<core::SnapshotExecutionStop> follow_snapshot_tail_return() {
#if defined(RECODE_HAS_TTD_REPLAY)
        if (!snapshot_activation_ || !cursor_ ||
            snapshot_activation_->entry_stack_pointer >
                std::numeric_limits<std::uint64_t>::max() - sizeof(std::uint64_t))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Tail-call completion lacks a valid target activation."));
        const auto target_stack_after_return = snapshot_activation_->entry_stack_pointer + sizeof(std::uint64_t);
        constexpr std::uint64_t maximum_search_steps = 1'000'000U;
        for (std::uint64_t attempt = 0U; attempt < maximum_search_steps; ++attempt) {
            auto instruction = instruction_pointer(snapshot_thread_);
            if (!instruction)
                return std::unexpected(instruction.error());
            auto stack_pointer = snapshot_register_value("rsp");
            if (!stack_pointer)
                return std::unexpected(stack_pointer.error());
            if (instruction->offset == snapshot_activation_->return_address &&
                *stack_pointer == target_stack_after_return)
                return make_snapshot_stop(core::SnapshotExecutionBoundaryKind::frame_complete, *instruction);
            // A tail callee may allocate its own frame before returning, so intermediate RSP values need not equal
            // the target entry value. Only the exact saved caller PC plus post-return RSP ends this bounded search.
            const auto native = cursor_->ReplayForward(TTD::Replay::StepCount{1});
            const auto step = make_step_result(native, *cursor_);
            if (step.reason == replay::StopReason::boundary || step.reason == replay::StopReason::error ||
                step.reason == replay::StopReason::exception)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "TTD reached a trace stop before the tail callee returned the selected target frame."));
        }
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::resource_unavailable,
            "TTD exceeded the bounded search for the tail callee to return the selected target frame."));
#else
        return std::unexpected(detail::unsupported());
#endif
    }

    /// Validates that a supplied stop token is the latest stop owned by this execution lease.
    /// @param token Opaque token provided to a prior snapshot execution operation.
    /// @return Empty success for the current token, or conflict if its session, epoch, thread, or activation is stale.
    [[nodiscard]] core::Result<void>
    validate_snapshot_token(const core::SnapshotExecutionStopToken& token) const {
        if (!snapshot_lease_active_ || !snapshot_activation_ ||
            token.session_identity != std::to_string(id_.value) || token.epoch != snapshot_execution_epoch_ ||
            token.thread != snapshot_thread_ || token.activation_identity != snapshot_activation_->identity)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "TTD snapshot stop token is stale or belongs to another activation."));
        return {};
    }

    /// Issues a fresh provider stop token after a verified cursor boundary.
    /// @param kind Exact boundary category established by the calling operation.
    /// @param instruction Current instruction address at that boundary.
    /// @return Stop value whose epoch invalidates the token consumed by the preceding execution operation.
    [[nodiscard]] core::SnapshotExecutionStop
    make_snapshot_stop(core::SnapshotExecutionBoundaryKind kind, core::Address instruction) {
        ++snapshot_execution_epoch_;
        return core::SnapshotExecutionStop{
            core::SnapshotExecutionStopToken{std::to_string(id_.value), snapshot_execution_epoch_, snapshot_thread_,
                                             snapshot_activation_->identity},
            kind, std::move(instruction)};
    }

#if defined(RECODE_HAS_TTD_REPLAY)
#endif

    /// Executes one bounded replay operation in the requested direction.
    /// @param count Number of native replay steps; must be nonzero and fit TTD's StepCount type.
    /// @param forward True selects ReplayForward; false selects ReplayBackward.
    /// @return Portable stop reason, positions, and execution counts, or a lifecycle/argument/native-backend error.
    /// The session lock protects cursor movement, and the remembered breakpoint-resume marker is cleared before
    /// stepping.
    [[nodiscard]] core::Result<replay::StepResult> step(std::uint64_t count, bool forward) {
        std::scoped_lock lock(mutex_);
#if !defined(RECODE_HAS_TTD_REPLAY)
        static_cast<void>(count);
        static_cast<void>(forward);
        return std::unexpected(detail::unsupported());
#else
        if (!cursor_)
            return std::unexpected(detail::not_open());
        last_breakpoint_position_.reset();
        if (count == 0 || count > static_cast<std::uint64_t>(TTD::Replay::StepCount::Max))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Replay step count must be non-zero and fit TTD StepCount"));
        const auto result = forward ? cursor_->ReplayForward(static_cast<TTD::Replay::StepCount>(count))
                                    : cursor_->ReplayBackward(static_cast<TTD::Replay::StepCount>(count));
        return make_step_result(result, *cursor_);
#endif
    }

#if defined(RECODE_HAS_TTD_REPLAY)
    /// Converts one native replay outcome into the portable stop/result model.
    /// @tparam NativeResult Native Replay API result type exposing StopReason, StepsExecuted, and InstructionsExecuted.
    /// @param result Native outcome returned by a cursor replay call.
    /// @param cursor Cursor whose current and previous positions correspond to `result`.
    /// @return Portable positions, stop category, and execution counts; unknown native events remain `unknown` rather
    /// than being guessed. This boundary keeps Microsoft event enumerators out of the public replay contract.
    template <class NativeResult>
    [[nodiscard]] replay::StepResult make_step_result(const NativeResult& result,
                                                      const TTD::Replay::ICursorView& cursor) const {
        replay::StopReason reason = replay::StopReason::unknown;
        // Translate only documented stop categories; leave future or uncommon native values visible as `unknown`.
        if (result.StopReason == TTD::Replay::EventType::MemoryWatchpoint)
            reason = replay::StopReason::watchpoint;
        else if (result.StopReason == TTD::Replay::EventType::Exception)
            reason = replay::StopReason::exception;
        else if (result.StopReason == TTD::Replay::EventType::Thread)
            reason = replay::StopReason::thread_event;
        else if (result.StopReason == TTD::Replay::EventType::StepCount)
            reason = replay::StopReason::completed;
        else if (result.StopReason == TTD::Replay::EventType::Position ||
                 result.StopReason == TTD::Replay::EventType::Process)
            reason = replay::StopReason::boundary;
        else if (result.StopReason == TTD::Replay::EventType::Interrupted)
            reason = replay::StopReason::error;
        else if (result.StopReason == TTD::Replay::EventType::Error)
            reason = replay::StopReason::error;
        // Native stop reasons carry no payload through the portable contract; positions and counts remain available
        // separately.
        return {detail::position(cursor.GetPosition()), detail::position(cursor.GetPreviousPosition()), reason,
                static_cast<std::uint64_t>(result.StepsExecuted),
                static_cast<std::uint64_t>(result.InstructionsExecuted)};
    }

#if defined(_WIN32)
    /// Returns the process-wide lock required around DbgHelp's global symbol state.
    /// @return Shared mutex used by every TTD session before calling DbgHelp APIs.
    /// Callers must keep a consistent lock order: acquire their session mutex first, then this mutex.
    [[nodiscard]] static std::mutex& symbol_api_mutex() noexcept {
        static std::mutex value;
        return value;
    }

    /// Produces a stable per-session token for DbgHelp's process-keyed APIs.
    /// @return Opaque handle derived from this object's address; it is not an operating-system process handle.
    /// DbgHelp state must be cleaned up before the session object is destroyed so the token cannot outlive its owner.
    [[nodiscard]] HANDLE symbol_handle() const noexcept {
        return reinterpret_cast<HANDLE>(const_cast<WinTtdReplaySession*>(this));
    }

    /// Encodes a native trace thread id as a non-null DbgHelp thread token.
    /// @param thread Native thread id recorded in the trace.
    /// @return Stable opaque token distinct from the session token; adding one reserves null as the invalid handle.
    [[nodiscard]] static HANDLE symbol_thread_handle(TTD::ThreadId thread) noexcept {
        return reinterpret_cast<HANDLE>(static_cast<std::uintptr_t>(thread) + 1U);
    }

    /// Releases DbgHelp state associated with this session before its trace resources are replaced.
    /// DbgHelp cleanup is process-global, so this helper takes the shared symbol lock and is called while the session
    /// lock is held. If initialization never succeeded, it is a no-op; cleanup errors are intentionally not surfaced
    /// during teardown.
    void cleanup_symbol_handler() noexcept {
        if (!symbol_handler_initialized_)
            return;
        const std::scoped_lock symbol_lock(symbol_api_mutex());
        static_cast<void>(SymCleanup(symbol_handle()));
        symbol_handler_initialized_ = false;
    }

    /// Initializes DbgHelp for this session and registers modules active at the current trace position.
    /// @param loaded_modules Module snapshot whose bases, sizes, paths, and names are registered for stack walking and
    /// symbol lookup. The caller must hold both this session's mutex and `symbol_api_mutex`; the registered memory
    /// callback reads this session's current cursor. DbgHelp initialization is cached for the session, while module
    /// registrations are refreshed from each supplied snapshot. Failure leaves symbol-dependent helpers in their
    /// empty/not-found fallback state.
    void initialize_symbol_handler(const std::vector<model::Module>& loaded_modules) const {
        if (!symbol_handler_initialized_) {
            SymSetOptions(SymGetOptions() | SYMOPT_DEFERRED_LOADS | SYMOPT_UNDNAME | SYMOPT_LOAD_LINES);
            symbol_handler_initialized_ = SymInitializeW(symbol_handle(), nullptr, FALSE) != FALSE;
            // Without the recorded-memory callback, DbgHelp cannot safely read unwind metadata from the trace cursor.
            if (symbol_handler_initialized_ &&
                SymRegisterCallbackW64(symbol_handle(), read_ttd_symbol_memory,
                                       reinterpret_cast<ULONG64>(const_cast<WinTtdReplaySession*>(this))) == FALSE) {
                static_cast<void>(SymCleanup(symbol_handle()));
                symbol_handler_initialized_ = false;
            }
        }
        if (!symbol_handler_initialized_)
            return;
        for (const auto& module : loaded_modules) {
            const std::wstring path = std::filesystem::path{module.path}.wstring();
            const std::wstring name = std::filesystem::path{module.name}.wstring();
            static_cast<void>(SymLoadModuleExW(
                symbol_handle(), nullptr, path.c_str(), name.c_str(), static_cast<DWORD64>(module.base.offset),
                static_cast<DWORD>(std::min<std::uint64_t>(module.size, MAXDWORD)), nullptr, 0U));
        }
    }

    /// Looks up the nearest DbgHelp symbol name for a guest address and converts it to UTF-8.
    /// @param address Guest virtual address represented in DbgHelp's registered trace-module address space.
    /// @return UTF-8 symbol name, or an empty string when DbgHelp is unavailable, lookup fails, or the name cannot be
    /// converted. The caller must serialize the lookup with `symbol_api_mutex`; returned text owns its storage.
    [[nodiscard]] std::string symbol_name(std::uint64_t address) const {
        if (!symbol_handler_initialized_)
            return {};
        alignas(SYMBOL_INFOW) std::array<std::byte, sizeof(SYMBOL_INFOW) + 512U * sizeof(wchar_t)> storage{};
        auto* symbol = reinterpret_cast<PSYMBOL_INFOW>(storage.data());
        symbol->SizeOfStruct = sizeof(SYMBOL_INFOW);
        symbol->MaxNameLen = 511U;
        DWORD64 displacement{};
        if (!SymFromAddrW(symbol_handle(), static_cast<DWORD64>(address), &displacement, symbol))
            return {};
        const auto name = std::wstring_view{symbol->Name, symbol->NameLen};
        const int required = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, name.data(),
                                                 static_cast<int>(name.size()), nullptr, 0, nullptr, nullptr);
        if (required <= 0)
            return {};
        std::string result(static_cast<std::size_t>(required), '\0');
        const int written =
            WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, name.data(), static_cast<int>(name.size()),
                                result.data(), required, nullptr, nullptr);
        return written == required ? result : std::string{};
    }

    /// Copies the recorded AMD64 register subset required by DbgHelp's stack walker.
    /// @param source TTD cross-platform AMD64 context captured at the current replay position.
    /// @param destination Windows CONTEXT populated for StackWalk64; unrelated register fields are left
    /// zero-initialized by the caller. The copy preserves the instruction, stack, frame, general-purpose, flags, and
    /// segment values used by this x64 walk.
    static void copy_context(const AMD64_CONTEXT& source, CONTEXT& destination) noexcept {
        destination.ContextFlags = CONTEXT_FULL;
        destination.Rax = source.Rax;
        destination.Rbx = source.Rbx;
        destination.Rcx = source.Rcx;
        destination.Rdx = source.Rdx;
        destination.Rsi = source.Rsi;
        destination.Rdi = source.Rdi;
        destination.Rbp = source.Rbp;
        destination.Rsp = source.Rsp;
        destination.R8 = source.R8;
        destination.R9 = source.R9;
        destination.R10 = source.R10;
        destination.R11 = source.R11;
        destination.R12 = source.R12;
        destination.R13 = source.R13;
        destination.R14 = source.R14;
        destination.R15 = source.R15;
        destination.Rip = source.Rip;
        destination.EFlags = source.EFlags;
        destination.SegCs = source.SegCs;
        destination.SegSs = source.SegSs;
    }

    /// Supplies StackWalk64 with bounded reads from the current recorded address space.
    /// @param session_handle Opaque session token previously returned by `symbol_handle`.
    /// @param address Guest virtual address requested by StackWalk64.
    /// @param buffer Writable destination buffer owned by DbgHelp.
    /// @param size Maximum byte count requested by DbgHelp; zero is rejected.
    /// @param transferred Receives the number of bytes copied, including short reads on failure.
    /// @return TRUE only when the complete requested memory range was available at this replay cursor.
    /// The callback runs synchronously while the caller owns the session and symbol locks; direct cursor access avoids
    /// recursively entering a public method.
    static BOOL CALLBACK read_ttd_memory(HANDLE session_handle, DWORD64 address, PVOID buffer, DWORD size,
                                         LPDWORD transferred) {
        auto* session = reinterpret_cast<WinTtdReplaySession*>(session_handle);
        if (session == nullptr || buffer == nullptr || transferred == nullptr || size == 0U)
            return FALSE;
        if (!session->cursor_) {
            *transferred = 0U;
            return FALSE;
        }
        const auto memory =
            session->cursor_->QueryMemoryBuffer(static_cast<TTD::GuestAddress>(address), TTD::BufferView{buffer, size});
        const auto count = std::min<std::size_t>(memory.Memory.Size, size);
        *transferred = static_cast<DWORD>(count);
        return count == size;
    }

    /// Supplies DbgHelp's symbol-handler reads from the recorded address space for AMD64 unwind metadata.
    /// @param process_handle DbgHelp's private symbol-session token; this callback identifies the session through
    /// `user_context` instead.
    /// @param action Symbol-handler request kind; only `CBA_READ_MEMORY` has a supported payload here.
    /// @param callback_data Address of DbgHelp's `IMAGEHLP_CBA_READ_MEMORY` request when `action` is `CBA_READ_MEMORY`.
    /// @param user_context Session pointer registered with `SymRegisterCallbackW64`; valid for the synchronous callback
    /// lifetime.
    /// @return TRUE only when the entire requested range is available; unsupported actions and short reads return FALSE
    /// and report zero/partial bytes as appropriate. The callback runs synchronously while the calling symbol
    /// operation owns the session and symbol locks and must not reenter DbgHelp.
    static BOOL CALLBACK read_ttd_symbol_memory(HANDLE process_handle, ULONG action, ULONG64 callback_data,
                                                ULONG64 user_context) {
        static_cast<void>(process_handle);
        if (action != CBA_READ_MEMORY || callback_data == 0U || user_context == 0U)
            return FALSE;
        auto* session = reinterpret_cast<WinTtdReplaySession*>(user_context);
        auto* request = reinterpret_cast<PIMAGEHLP_CBA_READ_MEMORY>(callback_data);
        if (session == nullptr || request == nullptr || request->bytesread == nullptr || request->buf == nullptr ||
            request->bytes == 0U || !session->cursor_) {
            if (request != nullptr && request->bytesread != nullptr)
                *request->bytesread = 0U;
            return FALSE;
        }
        *request->bytesread = 0U;
        const auto memory = session->cursor_->QueryMemoryBuffer(static_cast<TTD::GuestAddress>(request->addr),
                                                                TTD::BufferView{request->buf, request->bytes});
        const auto count = std::min<std::size_t>(memory.Memory.Size, request->bytes);
        *request->bytesread = static_cast<DWORD>(count);
        return count == request->bytes;
    }

    /// Checks whether recorded instruction bytes immediately before an address encode a supported x64 CALL.
    /// @param return_address Candidate saved return address found in the recorded stack range.
    /// @return True when a complete near-relative `E8` or ModRM `FF /2` CALL encoding ends exactly at the candidate
    /// address; false for unreadable bytes or other encodings. The caller must hold the session lock and have an open
    /// cursor. This conservative recognizer is used only to reject implausible stack-scan candidates; it is not a
    /// general x64 instruction decoder.
    [[nodiscard]] bool is_call_return_address(std::uint64_t return_address) const noexcept {
        constexpr std::size_t call_window_size = 15U;
        if (return_address < call_window_size)
            return false;
        std::array<std::uint8_t, call_window_size> instruction_bytes{};
        const auto memory =
            cursor_->QueryMemoryBuffer(static_cast<TTD::GuestAddress>(return_address - call_window_size),
                                       TTD::BufferView{instruction_bytes.data(), instruction_bytes.size()});
        if (memory.Memory.Size != instruction_bytes.size())
            return false;

        // Include legacy and REX prefixes so an instruction is accepted only when its full encoding ends at the
        // candidate address.
        /// @param value Byte inspected at a possible prefix position.
        /// @return True for the legacy or REX prefix bytes recognized by the x64 encodings checked below.
        /// Prefix handling is kept local because this fallback recognizes only CALL forms needed for stack validation.
        const auto is_prefix = [](std::uint8_t value) {
            return value == 0xF0U || value == 0xF2U || value == 0xF3U || value == 0x2EU || value == 0x36U ||
                   value == 0x3EU || value == 0x26U || value == 0x64U || value == 0x65U || value == 0x66U ||
                   value == 0x67U || (value >= 0x40U && value <= 0x4FU);
        };
        for (std::size_t start = 0U; start < instruction_bytes.size(); ++start) {
            std::size_t opcode = start;
            while (opcode < instruction_bytes.size() && is_prefix(instruction_bytes[opcode]))
                ++opcode;
            if (opcode >= instruction_bytes.size())
                continue;
            const auto operation = instruction_bytes[opcode];
            // E8 is the five-byte near-relative form; exact remaining length means it ends at the candidate return
            // address.
            if (operation == 0xE8U && instruction_bytes.size() - opcode == 5U)
                return true;
            if (operation != 0xFFU || opcode + 1U >= instruction_bytes.size())
                continue;
            const auto mod_rm = instruction_bytes[opcode + 1U];
            // Within the FF opcode group, ModRM.reg == 2 selects CALL; other group operations are not return sites.
            if (((mod_rm >> 3U) & 0x07U) != 0x02U)
                continue;
            const auto mode = static_cast<std::uint8_t>(mod_rm >> 6U);
            const auto base = static_cast<std::uint8_t>(mod_rm & 0x07U);
            std::size_t end = opcode + 2U;
            std::uint8_t sib_base = 0U;
            if (mode != 0x03U && base == 0x04U) {
                if (end >= instruction_bytes.size())
                    continue;
                sib_base = static_cast<std::uint8_t>(instruction_bytes[end] & 0x07U);
                ++end;
            }
            if (mode == 0U && base == 0x05U)
                end += 4U;
            else if (mode == 0U && base == 0x04U && sib_base == 0x05U)
                end += 4U;
            else if (mode == 1U)
                ++end;
            else if (mode == 2U)
                end += 4U;
            if (end == instruction_bytes.size())
                return true;
        }
        return false;
    }
#endif

    /// Resolves a portable unique-thread identifier to the native id required by TTD.
    /// @param requested Optional trace-stable thread id; when present, it is matched against threads active at the
    /// current cursor position.
    /// @return Matching native thread id, otherwise the session's selected native id or TTD's `Invalid` sentinel.
    /// The caller is responsible for checking the invalid sentinel before issuing operations that require a real
    /// thread.
    [[nodiscard]] TTD::ThreadId resolve_thread_id(std::optional<model::ThreadId> requested) const noexcept {
        if (requested.has_value()) {
            for (std::size_t index = 0; index < cursor_->GetThreadCount(); ++index) {
                const auto& active = cursor_->GetThreadList()[index];
                if (active.pThread != nullptr &&
                    std::to_string(static_cast<std::uint64_t>(active.pThread->UniqueId)) == requested->value)
                    return active.pThread->Id;
            }
        }
        return selected_thread_native_.value_or(TTD::ThreadId::Invalid);
    }

    /// Maps one portable AMD64 register spelling to its bytes in TTD's native context.
    /// @param context Context snapshot whose register storage is borrowed for the duration of the caller's read.
    /// @param name Lowercase supported register name; unsupported names return null.
    /// @param byte_count Output set to the register storage width when found, or left at the default 64-bit width for
    /// an unsupported name.
    /// @return Pointer to context-owned bytes, or null when the name is outside the adapter's scalar register set; the
    /// pointer must not outlive `context`.
    [[nodiscard]] static const std::uint8_t* register_bytes(const AMD64_CONTEXT& context, std::string_view name,
                                                            std::size_t& byte_count) noexcept {
        byte_count = sizeof(std::uint64_t);
        if (name == "rax")
            return reinterpret_cast<const std::uint8_t*>(&context.Rax);
        if (name == "rbx")
            return reinterpret_cast<const std::uint8_t*>(&context.Rbx);
        if (name == "rcx")
            return reinterpret_cast<const std::uint8_t*>(&context.Rcx);
        if (name == "rdx")
            return reinterpret_cast<const std::uint8_t*>(&context.Rdx);
        if (name == "rsi")
            return reinterpret_cast<const std::uint8_t*>(&context.Rsi);
        if (name == "rdi")
            return reinterpret_cast<const std::uint8_t*>(&context.Rdi);
        if (name == "r8")
            return reinterpret_cast<const std::uint8_t*>(&context.R8);
        if (name == "r9")
            return reinterpret_cast<const std::uint8_t*>(&context.R9);
        if (name == "r10")
            return reinterpret_cast<const std::uint8_t*>(&context.R10);
        if (name == "r11")
            return reinterpret_cast<const std::uint8_t*>(&context.R11);
        if (name == "r12")
            return reinterpret_cast<const std::uint8_t*>(&context.R12);
        if (name == "r13")
            return reinterpret_cast<const std::uint8_t*>(&context.R13);
        if (name == "r14")
            return reinterpret_cast<const std::uint8_t*>(&context.R14);
        if (name == "r15")
            return reinterpret_cast<const std::uint8_t*>(&context.R15);
        if (name == "rbp")
            return reinterpret_cast<const std::uint8_t*>(&context.Rbp);
        if (name == "rsp")
            return reinterpret_cast<const std::uint8_t*>(&context.Rsp);
        if (name == "rip")
            return reinterpret_cast<const std::uint8_t*>(&context.Rip);
        if (name == "rflags") {
            byte_count = sizeof(context.EFlags);
            return reinterpret_cast<const std::uint8_t*>(&context.EFlags);
        }
        // The Windows x64 calling convention returns floating-point values in XMM0 and may pass floating arguments in
        // XMM0-XMM3; exposing the full vector registers lets the provider-neutral recorder capture only the declared
        // scalar-width prefix while preserving the register storage contract.
        static constexpr std::array<std::string_view, 16U> xmm_names{
            "xmm0", "xmm1", "xmm2", "xmm3", "xmm4", "xmm5", "xmm6", "xmm7",
            "xmm8", "xmm9", "xmm10", "xmm11", "xmm12", "xmm13", "xmm14", "xmm15"};
        for (std::size_t index = 0U; index < xmm_names.size(); ++index) {
            if (name != xmm_names[index])
                continue;
            byte_count = sizeof(M128BIT);
            switch (index) {
                case 0U: return reinterpret_cast<const std::uint8_t*>(&context.Xmm0);
                case 1U: return reinterpret_cast<const std::uint8_t*>(&context.Xmm1);
                case 2U: return reinterpret_cast<const std::uint8_t*>(&context.Xmm2);
                case 3U: return reinterpret_cast<const std::uint8_t*>(&context.Xmm3);
                case 4U: return reinterpret_cast<const std::uint8_t*>(&context.Xmm4);
                case 5U: return reinterpret_cast<const std::uint8_t*>(&context.Xmm5);
                case 6U: return reinterpret_cast<const std::uint8_t*>(&context.Xmm6);
                case 7U: return reinterpret_cast<const std::uint8_t*>(&context.Xmm7);
                case 8U: return reinterpret_cast<const std::uint8_t*>(&context.Xmm8);
                case 9U: return reinterpret_cast<const std::uint8_t*>(&context.Xmm9);
                case 10U: return reinterpret_cast<const std::uint8_t*>(&context.Xmm10);
                case 11U: return reinterpret_cast<const std::uint8_t*>(&context.Xmm11);
                case 12U: return reinterpret_cast<const std::uint8_t*>(&context.Xmm12);
                case 13U: return reinterpret_cast<const std::uint8_t*>(&context.Xmm13);
                case 14U: return reinterpret_cast<const std::uint8_t*>(&context.Xmm14);
                case 15U: return reinterpret_cast<const std::uint8_t*>(&context.Xmm15);
            }
        }
        return nullptr;
    }
#endif

    /// Stable portable identity assigned by the debugger that created this session.
    model::SessionId id_;
    /// Constructor metadata copied into process descriptions; it does not own native replay resources.
    model::SessionOptions options_;
    /// Last committed lifecycle state; guarded by `mutex_` for reads and writes.
    model::SessionState state_{model::SessionState::created};
    /// Path from the last successful open; close clears it and replacement open writes it only after native
    /// initialization succeeds.
    std::filesystem::path trace_;
    /// Portable unique id explicitly selected by the caller; absent means use TTD's current thread.
    std::optional<std::string> selected_thread_;
    /// Position/thread pair of the most recent reported execution breakpoint, used to skip its pre-instruction hit on
    /// resume.
    std::optional<std::pair<replay::Position, std::string>> last_breakpoint_position_;
    /// Serializes all state and native cursor access; recursive because composed session methods call other guarded
    /// methods.
    mutable std::recursive_mutex mutex_;
    /// Whether a snapshot lease currently owns cursor movement and reads.
    bool snapshot_lease_active_{};
    /// Leased thread whose call/return boundaries belong to the active target activation.
    model::ThreadId snapshot_thread_;
    /// Monotonic epoch that invalidates every token after an execution transition.
    std::uint64_t snapshot_execution_epoch_{};
    /// Entry stack and return-address identity retained until the exclusive lease is released.
    std::optional<SnapshotActivation> snapshot_activation_;
#if defined(RECODE_HAS_TTD_REPLAY)
    /// Native id cached when `selected_thread_` was chosen; cursor movement can make that thread inactive, so explicit
    /// selection or reopen refreshes it.
    std::optional<TTD::ThreadId> selected_thread_native_;
    /// Captures Microsoft Replay API diagnostics for conversion into portable service errors.
    detail::ErrorReporting error_reporting_;
    /// Unique owner of the native replay engine; the cursor must be destroyed before this object.
    TTD::Replay::UniqueReplayEngine engine_;
    /// Unique active replay cursor borrowing `engine_`; all access is protected by `mutex_`.
    TTD::Replay::UniqueCursor cursor_;
#if defined(_WIN32)
    /// Whether this session's DbgHelp token has been initialized and must receive `SymCleanup` before
    /// reuse/destruction.
    mutable bool symbol_handler_initialized_{};
#endif
#endif
};

/// Owns replay-session identity allocation and creates independent trace sessions.
/// The atomic counter makes identities unique among concurrent creations by this debugger instance;
/// each returned session then owns its own engine, cursor, and lifecycle state.
class WinTtdReplayDebugger final : public api::IReplayDebugger {
public:
    /// Creates an empty replay service whose first session id starts at one.
    WinTtdReplayDebugger() = default;
    /// Creates one isolated session with a process-unique id from this debugger instance.
    /// @param options Session metadata retained by the new replay session.
    /// @return Shared interface handle to a new unopened session; native trace resources are acquired only by that
    /// session's `open_trace`.
    [[nodiscard]] core::Result<std::shared_ptr<api::IReplayDebugSession>>
    create_session(model::SessionOptions options = {}) override {
        return std::shared_ptr<api::IReplayDebugSession>{
            std::make_shared<WinTtdReplaySession>(model::SessionId{next_id_++}, std::move(options))};
    }

private:
    /// Monotonically allocates distinct session ids without requiring a debugger-wide creation lock.
    inline static std::atomic_uint64_t next_id_{1};
};

/// Constructs the Windows TTD replay service behind its portable interface.
/// @return Shared debugger interface; native dependency availability is checked when session operations are invoked.
/// Construction does not open a trace or initialize Microsoft Replay/DbgHelp state.
[[nodiscard]] inline core::Result<std::shared_ptr<api::IReplayDebugger>> create_win_ttd() {
    return std::shared_ptr<api::IReplayDebugger>{std::make_shared<WinTtdReplayDebugger>()};
}

} // namespace recode::services::debugger::win_ttd
