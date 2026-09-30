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

/// Accepts Windows' case-insensitive spelling of a finalized `.run` trace.
[[nodiscard]] inline bool is_run_path(const std::filesystem::path& value) {
    auto extension = value.extension().string();
    for (char& character : extension)
        if (character >= 'A' && character <= 'Z')
            character = static_cast<char>(character - 'A' + 'a');
    return extension == ".run";
}

/// Creates a diagnostic for an unavailable or failed native TTD operation.
[[nodiscard]] inline core::Error native_error(std::string_view operation, std::string detail) {
    return core::Error::make(core::DiagnosticCode::resource_unavailable,
                             "Windows TTD " + std::string(operation) + " failed: " + std::move(detail),
                             "Install the Microsoft TTD Replay API/runtime and verify the trace path.");
}

/// Creates the stable diagnostic used for non-Windows and unconfigured builds.
[[nodiscard]] inline core::Error unsupported() {
    return core::Error::make(core::DiagnosticCode::unsupported, "Windows TTD Replay is unavailable in this build",
                             "Build on Windows with Microsoft.TimeTravelDebugging.Apis and TTD runtime DLLs.");
}

/// Creates a lifecycle conflict diagnostic for an unopened or closed trace.
[[nodiscard]] inline core::Error not_open() {
    return core::Error::make(core::DiagnosticCode::conflict, "No TTD trace is open in this replay session",
                             "Call open_trace with a finalized .run file before querying replay state.");
}

/// Converts a native position into the portable replay position.
#if defined(RECODE_HAS_TTD_REPLAY)
/// Captures Replay API diagnostics without writing to the process console.
class ErrorReporting final : public TTD::ErrorReporting {
public:
    /// Formats one native diagnostic for inclusion in a later service error.
    void __fastcall VPrintError(char const* const format, va_list arguments) override {
        std::scoped_lock lock(mutex_);
        char buffer[2048]{};
        std::vsnprintf(buffer, sizeof(buffer), format, arguments);
        last_error = buffer;
    }

    /// Returns the most recent diagnostic without racing a native callback.
    [[nodiscard]] std::string message() const {
        std::scoped_lock lock(mutex_);
        return last_error;
    }

private:
    mutable std::mutex mutex_;
    std::string last_error;
};

[[nodiscard]] inline replay::Position position(const TTD::Replay::Position& value) noexcept {
    return {static_cast<std::uint64_t>(value.Sequence), static_cast<std::uint64_t>(value.Steps)};
}

/// Converts a portable position into the native TTD position.
[[nodiscard]] inline TTD::Replay::Position native_position(replay::Position value) noexcept {
    return TTD::Replay::Position(static_cast<TTD::SequenceId>(value.sequence),
                                 static_cast<TTD::Replay::StepCount>(value.steps));
}
#endif

} // namespace detail

/// Implements read-only inspection and timeline navigation over one TTD trace.
class WinTtdReplaySession final : public api::IReplayDebugSession {
public:
    /// Creates an unopened replay session with a stable identity.
    explicit WinTtdReplaySession(model::SessionId id, model::SessionOptions options)
        : id_(id), options_(std::move(options)) {}

    /// Closes the trace before releasing native replay objects.
    ~WinTtdReplaySession() override {
        static_cast<void>(close_trace());
    }

    /// Prevents copying native cursor ownership.
    WinTtdReplaySession(const WinTtdReplaySession&) = delete;
    /// Prevents copying native cursor ownership.
    WinTtdReplaySession& operator=(const WinTtdReplaySession&) = delete;

    /// Returns the stable session identity.
    [[nodiscard]] model::SessionId identity() const noexcept override {
        return id_;
    }
    /// Returns the cached replay lifecycle state.
    [[nodiscard]] model::SessionState state() const noexcept override {
        std::scoped_lock lock(mutex_);
        return state_;
    }

    /// Opens and initializes a finalized .run trace with Microsoft's Replay API.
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
        // The Microsoft engine is initialized once; destroy the previous
        // cursor before replacing its owning engine when reopening.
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

    /// Releases the cursor and replay engine and returns to the created state.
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

    /// Reports trace lifetime and global metadata.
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

    /// Returns the cursor's current valid timeline position.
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

    /// Moves the cursor to a caller-supplied valid timeline position.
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

    /// Replays forward and translates the native stop result.
    [[nodiscard]] core::Result<replay::StepResult> step_forward(std::uint64_t count) override {
        return step(count, true);
    }
    /// Replays backward and translates the native stop result.
    [[nodiscard]] core::Result<replay::StepResult> step_backward(std::uint64_t count) override {
        return step(count, false);
    }

    /// Executes one instruction on the selected thread, running through calls until their fall-through address.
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
        // Only use the selected thread's CALL callback; callbacks from concurrently replayed threads are ignored.
        auto capture_call = [&](TTD::GuestAddress, TTD::GuestAddress fall_through,
                                const TTD::Replay::IThreadView* thread_view) {
            if (thread_view != nullptr && fall_through != TTD::GuestAddress{} &&
                thread_view->GetThreadInfo().UniqueId == selected_unique_thread)
                return_address = fall_through;
        };
        constexpr std::uint64_t maximum_search_steps = 1'000'000U;
        const auto selected_start = detail::position(query_cursor->GetPosition(selected_native_thread));
        replay::StepResult first{};
        std::uint64_t first_steps_executed{};
        std::uint64_t first_instructions_executed{};
        bool advanced_selected_thread = false;
        bool reached_trace_stop = false;
        query_cursor->SetEventMask(TTD::Replay::EventMask::None);
        query_cursor->SetCallReturnCallback(capture_call);
        for (std::uint64_t attempt = 0; attempt < maximum_search_steps; ++attempt) {
            const auto native = query_cursor->ReplayForward(TTD::Replay::StepCount{1});
            first = make_step_result(native, *query_cursor);
            first_steps_executed += first.steps_executed;
            first_instructions_executed += first.instructions_executed;
            first.steps_executed = first_steps_executed;
            first.instructions_executed = first_instructions_executed;
            const auto selected_position = detail::position(query_cursor->GetPosition(selected_native_thread));
            if (selected_position != selected_start) {
                advanced_selected_thread = true;
                break;
            }
            if (first.reason == replay::StopReason::boundary || first.reason == replay::StopReason::error ||
                first.reason == replay::StopReason::exception) {
                reached_trace_stop = true;
                break;
            }
        }
        query_cursor->SetCallReturnCallback(nullptr, 0U);
        if (!advanced_selected_thread) {
            if (!reached_trace_stop)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "TTD Step Over exceeded its 1,000,000 replay-step search "
                                                         "limit before the selected thread advanced"));
            cursor_->SetPosition(query_cursor->GetPosition());
            return first;
        }
        first.position = detail::position(query_cursor->GetPosition());
        first.previous_position = detail::position(starting_position);
        first.reason = replay::StopReason::completed;
        if (!return_address) {
            cursor_->SetPosition(query_cursor->GetPosition());
            return first;
        }

        const auto continued = replay_to_thread_instruction(*query_cursor, *return_address, selected_unique_thread,
                                                            starting_position, first);
        if (!continued)
            return std::unexpected(continued.error());
        cursor_->SetPosition(query_cursor->GetPosition());
        return *continued;
#endif
    }

    /// Replays the selected thread through nested calls until the current frame executes a return.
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
        // Track this thread's nested calls so only a return from the starting frame ends Step Out.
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

    /// Replays to the nearest requested instruction address, recorded exception, or trace boundary.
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
            // Execution watchpoints trigger before their instruction; advance once so resume does not re-hit it.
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
        query_cursor->SetEventMask(TTD::Replay::EventMask::MemoryWatchpoint | TTD::Replay::EventMask::Exception);

        std::vector<TTD::Replay::MemoryWatchpointData> installed;
        installed.reserve(addresses.size());
        for (const auto& address : addresses) {
            if (!unique_addresses.erase(address.offset))
                continue;
            TTD::Replay::MemoryWatchpointData watch{static_cast<TTD::GuestAddress>(address.offset), 1,
                                                    TTD::Replay::DataAccessMask::Execute};
            if (!query_cursor->AddMemoryWatchpoint(watch)) {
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

    /// Replays to the next or previous matching memory access.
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

    /// Returns the process represented by the trace.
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

    /// Returns a singleton process list for the recorded process.
    [[nodiscard]] core::Result<std::vector<model::Process>> processes() const override {
        auto current = process();
        if (!current)
            return std::unexpected(current.error());
        return std::vector<model::Process>{*current};
    }
    /// Accepts only the process identity encoded in the trace.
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
    /// Returns the recorded process identity.
    [[nodiscard]] core::Result<model::ProcessId> current_process_id() const override {
        auto current = process();
        if (!current)
            return std::unexpected(current.error());
        return current->id;
    }

    /// Enumerates active threads at the current cursor position.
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
    /// Selects a thread by its recorded unique identifier.
    [[nodiscard]] core::Result<void> select_thread(model::ThreadId thread) override {
        std::scoped_lock lock(mutex_);
        auto all = threads();
        if (!all)
            return std::unexpected(all.error());
        if (!std::ranges::any_of(*all, [&](const model::Thread& value) { return value.id == thread; }))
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
    /// Returns the selected thread or the cursor's current thread.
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

    /// Returns the x64 register descriptors exposed by the current API adapter.
    [[nodiscard]] core::Result<std::vector<model::Register>> registers(std::optional<model::ThreadId>) const override {
        static constexpr std::array names{"rax", "rbx", "rcx", "rdx", "rsi", "rdi", "rbp", "rsp", "rip",
                                          "r8",  "r9",  "r10", "r11", "r12", "r13", "r14", "r15", "rflags"};
        std::vector<model::Register> result;
        for (const auto name : names)
            result.push_back(model::Register{std::string{name}, name == "rflags" ? 32U : 64U, true, name == "rip",
                                             name == "rsp", name == "rbp", name == "rflags", false});
        return result;
    }

    /// Reads one x64 register from the TTD cross-platform context.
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
                                   false};
        return model::RegisterValue{descriptor, core::Bytes{std::span<const core::Byte>(bytes, byte_count)},
                                    model::ByteOrder::little};
#endif
    }
    /// Reads all portable register values exposed by this x64 adapter.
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
    /// Reads the current program counter as a generic ram address.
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

    /// Reads immutable guest memory at the cursor position.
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

    /// Reports module-backed memory regions as conservative read/execute mappings.
    [[nodiscard]] core::Result<std::vector<model::MemoryRegion>> memory_regions() const override {
        auto loaded = modules();
        if (!loaded)
            return std::unexpected(loaded.error());
        std::vector<model::MemoryRegion> result;
        for (const auto& module : *loaded)
            result.push_back(model::MemoryRegion{module.base, module.size, true, false, true, module.name});
        return result;
    }
    /// Walks the recorded thread using DbgHelp with memory reads served by the current TTD cursor.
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
            if (!StackWalk64(IMAGE_FILE_MACHINE_AMD64, symbol_handle(), symbol_thread_handle(native_thread), &frame,
                             &native_context, read_ttd_memory, SymFunctionTableAccess64, SymGetModuleBase64, nullptr))
                break;
            if (frame.AddrPC.Offset == 0U || frame.AddrPC.Offset == previous_instruction)
                break;
            result.push_back(make_frame(frame.AddrPC.Offset, frame.AddrStack.Offset, frame.AddrFrame.Offset,
                                        static_cast<std::uint32_t>(level)));
        }
        // TTD module images can expose stack memory without exposing usable unwind metadata to DbgHelp.
        // In that case, recover only stack slots that contain a loaded-module address after a real CALL opcode.
        if (result.size() == 1U && result.size() < maximum_frames) {
            constexpr std::size_t maximum_stack_scan_bytes = 64U * 1024U;
            std::vector<std::uint8_t> stack_bytes(maximum_stack_scan_bytes);
            const auto available = cursor_->QueryMemoryBuffer(static_cast<TTD::GuestAddress>(context.Rsp),
                                                              TTD::BufferView{stack_bytes.data(), stack_bytes.size()});
            const auto readable_size = std::min<std::size_t>(available.Memory.Size, stack_bytes.size());
            for (std::size_t slot = 0U; slot + sizeof(std::uint64_t) <= readable_size && result.size() < maximum_frames;
                 slot += sizeof(std::uint64_t)) {
                std::uint64_t caller_instruction{};
                for (std::size_t byte = 0U; byte < sizeof(caller_instruction); ++byte)
                    caller_instruction |= static_cast<std::uint64_t>(stack_bytes[slot + byte]) << (byte * 8U);
                const bool belongs_to_loaded_module = std::ranges::any_of(*loaded_modules, [&](const auto& module) {
                    return caller_instruction >= module.base.offset &&
                           caller_instruction - module.base.offset < module.size;
                });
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
    /// Enumerates module instances currently active at the cursor position.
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
    /// Resolves a symbol from the trace's module files and their configured PDB search path.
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
    /// Replay events are returned as step results; no asynchronous event queue exists.
    [[nodiscard]] core::Result<std::vector<model::DebugEvent>> poll_events() override {
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported, "Standalone TTD Replay event polling is not exposed by this adapter",
            "Use replay step results; callback-backed event delivery requires a dedicated event queue."));
    }
    /// Stores a sink for future translated replay-event delivery.
    [[nodiscard]] core::Result<void> set_event_sink(api::DebugEventSink sink) override {
        static_cast<void>(sink);
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported, "Standalone TTD Replay event sinks are not available in this adapter",
            "Use replay step results until callback-backed event delivery is enabled."));
    }

private:
#if defined(RECODE_HAS_TTD_REPLAY)
    /// Replays to a thread-filtered execute watchpoint and folds any initial single-step counts into the result.
    [[nodiscard]] core::Result<replay::StepResult>
    replay_to_thread_instruction(TTD::Replay::ICursorView& replay_cursor, TTD::GuestAddress address,
                                 TTD::Replay::UniqueThreadId thread_id, const TTD::Replay::Position& starting_position,
                                 const replay::StepResult& prefix) {
        if (address == TTD::GuestAddress{} || thread_id == TTD::Replay::UniqueThreadId::Invalid)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "TTD step target and selected thread must be valid"));
        replay_cursor.SetEventMask(TTD::Replay::EventMask::MemoryWatchpoint | TTD::Replay::EventMask::Exception);
        const TTD::Replay::MemoryWatchpointData watch{address, 1U, TTD::Replay::DataAccessMask::Execute, thread_id};
        if (!replay_cursor.AddMemoryWatchpoint(watch))
            return std::unexpected(
                detail::native_error("AddMemoryWatchpoint", "the thread-filtered step target was rejected"));
        const auto native = replay_cursor.ReplayForward(TTD::Replay::Position::Max);
        replay_cursor.RemoveMemoryWatchpoint(watch);
        auto result = make_step_result(native, replay_cursor);
        // This watchpoint is the private completion signal for a debugger step, not a user breakpoint hit.
        if (result.reason == replay::StopReason::watchpoint)
            result.reason = replay::StopReason::completed;
        result.previous_position = detail::position(starting_position);
        result.steps_executed += prefix.steps_executed;
        result.instructions_executed += prefix.instructions_executed;
        return result;
    }
#endif

    /// Executes one bounded replay operation and maps its result.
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
    /// Maps a native replay result without leaking its event enumeration.
    template <class NativeResult>
    [[nodiscard]] replay::StepResult make_step_result(const NativeResult& result,
                                                      const TTD::Replay::ICursorView& cursor) const {
        replay::StopReason reason = replay::StopReason::unknown;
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
        return {detail::position(cursor.GetPosition()), detail::position(cursor.GetPreviousPosition()), reason,
                static_cast<std::uint64_t>(result.StepsExecuted),
                static_cast<std::uint64_t>(result.InstructionsExecuted)};
    }

#if defined(_WIN32)
    /// Serializes DbgHelp process-global state across independent trace sessions.
    [[nodiscard]] static std::mutex& symbol_api_mutex() noexcept {
        static std::mutex value;
        return value;
    }

    /// Uses this session as DbgHelp's isolated process key without exposing a Windows process handle.
    [[nodiscard]] HANDLE symbol_handle() const noexcept {
        return reinterpret_cast<HANDLE>(const_cast<WinTtdReplaySession*>(this));
    }

    /// Uses a stable DbgHelp thread token distinct from the session token for each recorded native thread.
    [[nodiscard]] static HANDLE symbol_thread_handle(TTD::ThreadId thread) noexcept {
        return reinterpret_cast<HANDLE>(static_cast<std::uintptr_t>(thread) + 1U);
    }

    /// Releases this session's DbgHelp module cache before its trace engine or cursor is replaced.
    void cleanup_symbol_handler() noexcept {
        if (!symbol_handler_initialized_)
            return;
        const std::scoped_lock symbol_lock(symbol_api_mutex());
        static_cast<void>(SymCleanup(symbol_handle()));
        symbol_handler_initialized_ = false;
    }

    /// Initializes DbgHelp once and registers trace modules for unwind metadata and optional PDB symbols.
    void initialize_symbol_handler(const std::vector<model::Module>& loaded_modules) const {
        if (!symbol_handler_initialized_) {
            SymSetOptions(SymGetOptions() | SYMOPT_DEFERRED_LOADS | SYMOPT_UNDNAME | SYMOPT_LOAD_LINES);
            symbol_handler_initialized_ = SymInitializeW(symbol_handle(), nullptr, FALSE) != FALSE;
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

    /// Returns a UTF-8 symbol name when DbgHelp can resolve the address, otherwise an empty string.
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

    /// Copies the recorded AMD64 register state into the native context layout expected by StackWalk64.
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

    /// Supplies StackWalk64 with bounded cursor reads while the caller already owns the replay mutex.
    /// @param session_handle Private session identity used by DbgHelp callbacks.
    /// @param address Guest virtual address requested by StackWalk64.
    /// @param buffer Destination buffer owned by DbgHelp.
    /// @param size Maximum byte count requested by DbgHelp.
    /// @param transferred Receives the number of recorded bytes copied.
    /// @return TRUE only when the complete memory range was available at this replay cursor.
    /// Direct cursor access avoids recursively acquiring the session mutex through read_memory.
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
    /// @param process_handle DbgHelp's private symbol-session token; the session is carried in user_context.
    /// @param action Symbol-handler callback action; only CBA_READ_MEMORY is serviced.
    /// @param callback_data Pointer to DbgHelp's IMAGEHLP_CBA_READ_MEMORY request for CBA_READ_MEMORY.
    /// @param user_context Session pointer registered with SymRegisterCallbackW64.
    /// @return TRUE only when the complete requested range was available at the current trace position.
    /// The callback runs synchronously while stack_trace owns the replay mutex and must not reenter DbgHelp.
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

    /// Checks whether recorded instruction bytes immediately before an address encode a near or indirect CALL.
    /// @param return_address Candidate saved return address found in the recorded stack range.
    /// @return True only when a complete x64 CALL instruction ends exactly at the candidate address.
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

        // Include legacy and REX prefixes so operand encoding remains part of CALL instruction validation.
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
            if (operation == 0xE8U && instruction_bytes.size() - opcode == 5U)
                return true;
            if (operation != 0xFFU || opcode + 1U >= instruction_bytes.size())
                continue;
            const auto mod_rm = instruction_bytes[opcode + 1U];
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

    /// Resolves an optional portable unique-thread selection to a native thread id.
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

    /// Returns the address of a supported x64 scalar register in the native context.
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
        return nullptr;
    }
#endif

    model::SessionId id_;
    model::SessionOptions options_;
    model::SessionState state_{model::SessionState::created};
    std::filesystem::path trace_;
    std::optional<std::string> selected_thread_;
    std::optional<std::pair<replay::Position, std::string>> last_breakpoint_position_;
    mutable std::recursive_mutex mutex_;
#if defined(RECODE_HAS_TTD_REPLAY)
    std::optional<TTD::ThreadId> selected_thread_native_;
    detail::ErrorReporting error_reporting_;
    TTD::Replay::UniqueReplayEngine engine_;
    TTD::Replay::UniqueCursor cursor_;
#if defined(_WIN32)
    mutable bool symbol_handler_initialized_{};
#endif
#endif
};

/// Owns replay-session identity allocation and creates independent sessions.
class WinTtdReplayDebugger final : public api::IReplayDebugger {
public:
    /// Creates an empty replay service.
    WinTtdReplayDebugger() = default;
    /// Creates one isolated replay session.
    [[nodiscard]] core::Result<std::shared_ptr<api::IReplayDebugSession>>
    create_session(model::SessionOptions options = {}) override {
        return std::shared_ptr<api::IReplayDebugSession>{
            std::make_shared<WinTtdReplaySession>(model::SessionId{next_id_++}, std::move(options))};
    }

private:
    inline static std::atomic_uint64_t next_id_{1};
};

/// Creates the Windows TTD replay service without exposing native setup.
[[nodiscard]] inline core::Result<std::shared_ptr<api::IReplayDebugger>> create_win_ttd() {
    return std::shared_ptr<api::IReplayDebugger>{std::make_shared<WinTtdReplayDebugger>()};
}

} // namespace recode::services::debugger::win_ttd
