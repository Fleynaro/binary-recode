// Module purpose: This module declares backend-independent live and replay debugger session operations. It keeps shared
// callers independent of runtime infrastructure so implementations can be composed or replaced without changing the
// core interface.
export module recode.core.contracts.debugger;

import std;
import recode.core.debugger;
import recode.core.replay;
import recode.core.address;
import recode.core.bytes;
import recode.core.contracts.operation;
import recode.core.contracts.runtime_library_loader;
import recode.core.contracts.debugger_execution;
import recode.core.contracts.virtual_machine;
import recode.core.diagnostics;

// The contracts contain only portable values. Native DbgEng and TTD interfaces
// remain implementation details of their Windows service adapters.

export namespace recode::core::contracts {

namespace debugger = recode::core::debugger;
namespace replay = recode::core::replay;

/// Receives one translated debugger event after backend capture is complete.
using DebugEventSink = std::function<void(const debugger::DebugEvent&)>;

/// Defines inspection operations meaningful for both live and recorded targets.
class IBaseDebugSession {
public:
    /// Returns the optional engine-neutral operation stepping capability used by virtual-machine sessions.
    /// @return A borrowed capability valid for this session's lifetime, or null for native/replay sessions.
    [[nodiscard]] virtual IVirtualMachineDebugControl* virtual_machine_debug_control() noexcept {
        return nullptr;
    }
    /// Returns the optional activation-aware execution facet used by provider-independent snapshot capture.
    /// @return A borrowed capability valid for the lifetime of this session, or null when unsupported.
    [[nodiscard]] virtual IDebugSnapshotExecutionControl* snapshot_execution_control() noexcept {
        return nullptr;
    }
    /// Releases the session and backend resources.
    virtual ~IBaseDebugSession() = default;
    /// Returns the stable session identity.
    [[nodiscard]] virtual debugger::SessionId identity() const noexcept = 0;
    /// Returns the cached portable lifecycle state.
    [[nodiscard]] virtual debugger::SessionState state() const noexcept = 0;
    /// Returns the selected process snapshot.
    [[nodiscard]] virtual Result<debugger::Process> process() const = 0;
    /// Enumerates processes represented by the connection or trace.
    [[nodiscard]] virtual Result<std::vector<debugger::Process>> processes() const = 0;
    /// Selects a process context.
    /// @param process Target process to inspect or control.
    [[nodiscard]] virtual Result<void> select_process(debugger::ProcessId process) = 0;
    /// Returns the selected process identity.
    [[nodiscard]] virtual Result<debugger::ProcessId> current_process_id() const = 0;
    /// Enumerates threads in the selected process or trace position.
    [[nodiscard]] virtual Result<std::vector<debugger::Thread>> threads() const = 0;
    /// Selects a thread context.
    /// @param thread Identity of the thread to make current in this debugger session.
    [[nodiscard]] virtual Result<void> select_thread(debugger::ThreadId thread) = 0;
    /// Returns the selected thread identity.
    [[nodiscard]] virtual Result<debugger::ThreadId> current_thread() const = 0;
    /// Enumerates portable register descriptors.
    /// @param thread Optional target thread; an empty value selects the session current thread.
    [[nodiscard]] virtual Result<std::vector<debugger::Register>>
    registers(std::optional<debugger::ThreadId> thread = std::nullopt) const = 0;
    /// Reads one register value.
    /// @param name Name to resolve, look up, or assign.
    /// @param thread Optional target thread; an empty value selects the session current thread.
    [[nodiscard]] virtual Result<debugger::RegisterValue>
    read_register(std::string_view name, std::optional<debugger::ThreadId> thread = std::nullopt) const = 0;
    /// Reads all register values.
    /// @param thread Optional target thread; an empty value selects the session current thread.
    [[nodiscard]] virtual Result<std::vector<debugger::RegisterValue>>
    read_registers(std::optional<debugger::ThreadId> thread = std::nullopt) const = 0;
    /// Reads a thread instruction pointer.
    /// @param thread Optional target thread; an empty value selects the session current thread.
    [[nodiscard]] virtual Result<Address>
    instruction_pointer(std::optional<debugger::ThreadId> thread = std::nullopt) const = 0;
    /// Reads target virtual memory without modifying it.
    /// @param address Starting target address for the memory read.
    /// @param size Number of bytes to read from the target.
    [[nodiscard]] virtual Result<debugger::MemoryReadResult> read_memory(Address address, std::size_t size) const = 0;
    /// Enumerates visible memory mappings.
    [[nodiscard]] virtual Result<std::vector<debugger::MemoryRegion>> memory_regions() const = 0;
    /// Walks a target stack.
    /// @param thread Optional target thread; an empty value selects the session current thread.
    /// @param maximum_frames Maximum number of stack frames to include in the result.
    [[nodiscard]] virtual Result<std::vector<debugger::StackFrame>>
    stack_trace(std::optional<debugger::ThreadId> thread = std::nullopt, std::size_t maximum_frames = 64) const = 0;
    /// Enumerates modules visible at the current state.
    [[nodiscard]] virtual Result<std::vector<debugger::Module>> modules() const = 0;
    /// Resolves a backend-neutral symbol name.
    /// @param name Name to resolve, look up, or assign.
    [[nodiscard]] virtual Result<Address> resolve_symbol(std::string_view name) const = 0;
    /// Drains translated events in backend delivery order.
    [[nodiscard]] virtual Result<std::vector<debugger::DebugEvent>> poll_events() = 0;
    /// Installs a callback receiving translated events.
    /// @param sink Event sink callback that receives each debugger event.
    [[nodiscard]] virtual Result<void> set_event_sink(DebugEventSink sink) = 0;
};

/// Adds lifecycle and execution operations that require a live target.
class ILiveDebugSession : public IBaseDebugSession, public IRuntimeLibraryLoader {
public:
    /// Releases live-session resources.
    ~ILiveDebugSession() override = default;
    /// Resolves one-based native source coordinates to every matching runtime instruction.
    /// @param path Source path reported by a native source provider such as a PDB.
    /// @param line One-based source line requested by the debugger client.
    /// @param module_base Optional runtime module base that disambiguates identical source paths.
    [[nodiscard]] virtual Result<std::vector<debugger::NativeSourceAddress>>
    resolve_native_source_line(std::string_view path, std::uint32_t line,
                               std::optional<Address> module_base = std::nullopt) const = 0;
    /// Launches a target and stops at its initial event.
    /// @param request Typed request containing the caller's inputs for this operation.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    [[nodiscard]] virtual Task<Result<debugger::Process>> launch(debugger::LaunchRequest request,
                                                                 OperationContext context) = 0;
    /// Attaches to an existing target process.
    /// @param request Typed request containing the caller's inputs for this operation.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    [[nodiscard]] virtual Task<Result<debugger::Process>> attach(debugger::AttachRequest request,
                                                                 OperationContext context) = 0;
    /// Continues live execution until the next stop.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    [[nodiscard]] virtual Task<Result<debugger::StopReason>> continue_execution(OperationContext context) = 0;
    /// Interrupts live execution.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    [[nodiscard]] virtual Task<Result<debugger::StopReason>> pause(OperationContext context) = 0;
    /// Steps live execution into one instruction.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    [[nodiscard]] virtual Task<Result<debugger::StopReason>> step_into(OperationContext context) = 0;
    /// Steps live execution over one call/instruction.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    [[nodiscard]] virtual Task<Result<debugger::StopReason>> step_over(OperationContext context) = 0;
    /// Steps into or over one native source line using the active PDB's line table.
    /// @param step_into Whether source stepping enters the next called function.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    [[nodiscard]] virtual Task<Result<debugger::StopReason>> step_source_line(bool step_into,
                                                                              OperationContext context) = 0;
    /// Steps live execution out of the current frame.
    /// @param context Operation context carrying cancellation and logical identity into this work.
    [[nodiscard]] virtual Task<Result<debugger::StopReason>> step_out(OperationContext context) = 0;
    /// Reads local or argument values from a specific stopped native stack frame.
    /// @param thread Thread whose stack contains the requested frame.
    /// @param frame_level Zero-based frame depth returned by stack_trace for that thread.
    /// @param scope Selects local variables, arguments, or children of an expression.
    /// @param expression Parent expression required when scope selects children.
    [[nodiscard]] virtual Result<std::vector<debugger::NativeVariable>>
    native_frame_variables(debugger::ThreadId thread, std::uint32_t frame_level, debugger::NativeVariableScope scope,
                           std::optional<std::string> expression = std::nullopt) const = 0;
    /// Evaluates one native expression in a specific stopped stack frame.
    /// @param thread Thread whose stack contains the requested frame.
    /// @param frame_level Zero-based frame depth returned by stack_trace for that thread.
    /// @param expression C++ expression to evaluate in the selected frame's PDB scope.
    [[nodiscard]] virtual Result<debugger::NativeVariable>
    evaluate_native_expression(debugger::ThreadId thread, std::uint32_t frame_level,
                               std::string_view expression) const = 0;
    /// Detaches without terminating the target.
    [[nodiscard]] virtual Result<void> detach() = 0;
    /// Terminates the live target.
    [[nodiscard]] virtual Result<void> terminate() = 0;
    /// Writes live target memory.
    /// @param address Starting target address to modify.
    /// @param bytes Byte sequence to write to target memory.
    [[nodiscard]] virtual Result<void> write_memory(Address address, BytesView bytes) = 0;
    /// Installs a live code breakpoint.
    /// @param address Target address where the code breakpoint is installed.
    /// @param kind Breakpoint mechanism to install, such as software, hardware, or temporary.
    /// @param one_shot Whether the breakpoint should be removed after its first hit.
    [[nodiscard]] virtual Result<debugger::Breakpoint>
    add_breakpoint(Address address, debugger::BreakpointKind kind = debugger::BreakpointKind::software,
                   bool one_shot = false) = 0;
    /// Enables or disables a live code breakpoint.
    /// @param id Stable identity of the item to look up or change.
    /// @param enabled Whether the selected breakpoint or watchpoint should be enabled.
    [[nodiscard]] virtual Result<void> enable_breakpoint(debugger::BreakpointId id, bool enabled) = 0;
    /// Removes a live code breakpoint.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] virtual Result<void> remove_breakpoint(debugger::BreakpointId id) = 0;
    /// Installs a live data watchpoint.
    /// @param address Starting target address watched for data accesses.
    /// @param size Number of bytes in the watched memory range.
    /// @param access Memory access mode that selects matching watchpoint events.
    [[nodiscard]] virtual Result<debugger::Watchpoint> add_watchpoint(Address address, std::size_t size,
                                                                      debugger::WatchpointAccess access) = 0;
    /// Enables or disables a live data watchpoint.
    /// @param id Stable identity of the item to look up or change.
    /// @param enabled Whether the selected breakpoint or watchpoint should be enabled.
    [[nodiscard]] virtual Result<void> enable_watchpoint(debugger::WatchpointId id, bool enabled) = 0;
    /// Removes a live data watchpoint.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] virtual Result<void> remove_watchpoint(debugger::WatchpointId id) = 0;
};

/// Keeps the historical live-session name source-compatible for existing users.
using IDebugSession = ILiveDebugSession;

/// Creates live debugger sessions.
class IDebugger {
public:
    /// Releases the live debugger service.
    virtual ~IDebugger() = default;
    /// Creates an isolated live session.
    /// @param options Options that configure how this operation runs.
    [[nodiscard]] virtual Result<std::shared_ptr<ILiveDebugSession>>
    create_session(debugger::SessionOptions options = {}) = 0;
};

/// Defines replay-only timeline lifecycle and navigation operations.
class IReplayDebugSession : public IBaseDebugSession {
public:
    /// Releases the trace engine and cursor.
    ~IReplayDebugSession() override = default;
    /// Opens a replayable trace and positions its cursor at the first point.
    /// @param trace Trace file to open for replay or use as a recording destination.
    [[nodiscard]] virtual Result<void> open_trace(std::filesystem::path trace) = 0;
    /// Closes the trace and releases all replay resources.
    [[nodiscard]] virtual Result<void> close_trace() = 0;
    /// Returns trace metadata and lifetime boundaries.
    [[nodiscard]] virtual Result<replay::TraceInfo> trace_info() const = 0;
    /// Returns the current opaque timeline position.
    [[nodiscard]] virtual Result<replay::Position> position() const = 0;
    /// Seeks to a valid trace position.
    /// @param position Replay or source position at which the operation begins.
    [[nodiscard]] virtual Result<void> seek(replay::Position position) = 0;
    /// Replays forward by a bounded number of positions/instructions.
    /// @param count Maximum number of replay steps or instruction positions to advance.
    [[nodiscard]] virtual Result<replay::StepResult> step_forward(std::uint64_t count = 1) = 0;
    /// Replays backward by a bounded number of positions/instructions.
    /// @param count Maximum number of replay steps or instruction positions to reverse.
    [[nodiscard]] virtual Result<replay::StepResult> step_backward(std::uint64_t count = 1) = 0;
    /// Steps one instruction, running through a call on the selected thread until its return address.
    [[nodiscard]] virtual Result<replay::StepResult> step_over() = 0;
    /// Replays the selected thread through nested calls until the current frame's return event completes.
    [[nodiscard]] virtual Result<replay::StepResult> step_out() = 0;
    /// Continues in one direction until an enabled instruction address, exception, or trace boundary is reached.
    /// @param addresses Program addresses that stop replay when reached.
    /// @param forward Whether replay searches toward increasing rather than decreasing trace positions.
    [[nodiscard]] virtual Result<replay::StepResult>
    continue_to_breakpoint(std::span<const recode::core::Address> addresses, bool forward) = 0;
    /// Finds the next or previous matching memory access without mutating the trace.
    /// @param address Starting address of the memory range whose accesses are searched.
    /// @param size Number of bytes in the searched memory range.
    /// @param access Memory access mode that selects matching watchpoint events.
    /// @param forward Whether replay searches toward later events rather than earlier events.
    [[nodiscard]] virtual Result<replay::StepResult>
    seek_watchpoint(Address address, std::size_t size, debugger::WatchpointAccess access, bool forward) = 0;
};

/// Creates replay debugger sessions without exposing TTD implementation types.
class IReplayDebugger {
public:
    /// Releases the replay service.
    virtual ~IReplayDebugger() = default;
    /// Creates an isolated replay session.
    /// @param options Options that configure how this operation runs.
    [[nodiscard]] virtual Result<std::shared_ptr<IReplayDebugSession>>
    create_session(debugger::SessionOptions options = {}) = 0;
};

} // namespace recode::core::contracts
