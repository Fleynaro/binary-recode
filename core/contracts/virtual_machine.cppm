// Module purpose: This module defines a processor-neutral program, machine state, observation, hook, and execution
// contract. Concrete engines translate their own instruction vocabulary into these values so callers can run and
// debug machines without importing an instruction-set, disassembler, or operating-system implementation.
export module recode.core.contracts.virtual_machine;

import std;
import recode.core.address;
import recode.core.contracts.operation;
import recode.core.debugger;
import recode.core.diagnostics;

export namespace recode::core::contracts {

/// Distinguishes the storage class used to resolve an input or output value.
enum class VmOperandKind : std::uint8_t {
    /// Reads or writes one named register in the selected thread.
    register_value,
    /// Reads or writes session-local temporary storage owned by the selected thread.
    temporary,
    /// Reads or writes process-shared memory in the named address space.
    memory,
    /// Uses immutable bytes embedded in the operation.
    immediate,
};

/// Describes a typed location without assigning meaning to its bytes.
struct VmOperand {
    /// Storage class that determines which machine state owns this value.
    VmOperandKind kind{VmOperandKind::immediate};
    /// Stable address-space or register-bank name associated with the value.
    std::string space;
    /// Byte offset within the associated bank or memory address space.
    std::uint64_t offset{};
    /// Exact byte width of the value.
    std::uint32_t size{};
    /// Literal bytes used only when kind is immediate.
    std::vector<std::uint8_t> immediate;
};

/// Represents one operation in the engine-neutral instruction stream.
struct VmOperation {
    /// Engine-defined stable operation name interpreted by the concrete machine.
    std::string opcode;
    /// Optional address-space identity used by operations that access mapped memory.
    std::optional<std::string> address_space;
    /// Optional destination assigned after this operation completes successfully.
    std::optional<VmOperand> output;
    /// Ordered input values consumed by this operation.
    std::vector<VmOperand> inputs;
};

/// Associates a generic machine instruction with its source artifact location.
struct VmSourceLocation {
    /// Source artifact path or stable document identifier.
    std::string path;
    /// One-based source line associated with the instruction.
    std::uint32_t line{};
    /// One-based source column, or zero when the producer has no column information.
    std::uint32_t column{};
};

/// Groups ordered engine-defined operations under one source machine instruction.
struct VmInstructionGroup {
    /// Address at which this original machine instruction begins.
    Address address;
    /// Original instruction bytes retained for inspection and provenance.
    std::vector<std::uint8_t> bytes;
    /// Human-readable original instruction spelling.
    std::string mnemonic;
    /// Ordered operations that implement this instruction's semantics.
    std::vector<VmOperation> operations;
    /// Optional source mapping used by source-line stepping.
    std::optional<VmSourceLocation> source;
};

/// Owns a stable ordered program consumed by one virtual-machine implementation.
struct VmProgram {
    /// Display name used in diagnostics and debugger frames.
    std::string name;
    /// Address-ordered original instruction groups forming this program.
    std::vector<VmInstructionGroup> instructions;
};

/// Describes one initial process memory mapping.
struct VmMemoryMapping {
    /// First byte represented by this mapping.
    Address start;
    /// Bytes supplied by the caller for mapped memory.
    std::vector<std::uint8_t> bytes;
    /// Per-byte initialization state; an omitted mask means every supplied byte is initialized.
    std::vector<bool> initialized;
    /// Whether the program may read this mapping.
    bool readable{true};
    /// Whether the program may modify this mapping.
    bool writable{true};
    /// Whether the program may execute instructions from this mapping.
    bool executable{};
    /// Human-readable mapping name shown in inspection tools.
    std::string name;
};

/// Describes one initial register value for a virtual-machine thread.
struct VmRegisterValue {
    /// Stable register name understood by the selected machine implementation.
    std::string name;
    /// Address-space identity used by engine operations to access this register.
    std::string storage_space;
    /// Byte offset of this register inside its engine-defined register bank.
    std::uint64_t storage_offset{};
    /// Raw bytes stored in the register, in the machine's declared byte order.
    std::vector<std::uint8_t> bytes;
    /// Whether this register is available for general computation.
    bool general_purpose{true};
    /// Whether this register supplies the next program instruction address.
    bool instruction_pointer{};
    /// Whether this register supplies the active stack pointer.
    bool stack_pointer{};
    /// Whether this register supplies the active frame pointer.
    bool frame_pointer{};
};

/// Captures one active or suspended call frame in a thread.
struct VmCallFrame {
    /// Program address at which this frame will resume after its child returns.
    Address return_address;
    /// Program address associated with the function represented by this frame.
    Address function_address;
    /// Stack pointer captured when this frame was entered.
    std::uint64_t stack_pointer{};
    /// Frame pointer captured when this frame was entered, when available.
    std::optional<std::uint64_t> frame_pointer;
    /// Display name for the current function or call target.
    std::string function_name;
};

/// Describes the initial register and stack state for one virtual-machine thread.
struct VmThreadState {
    /// Stable machine-local thread identity.
    std::string id;
    /// Display name for debugger thread selection.
    std::string name;
    /// Initial register values owned exclusively by this thread.
    std::vector<VmRegisterValue> registers;
    /// Base address of the thread's stack mapping.
    std::uint64_t stack_base{};
    /// Byte capacity reserved for the thread's stack.
    std::uint64_t stack_size{};
    /// Initial stack pointer relative to the selected stack address space.
    std::uint64_t stack_pointer{};
    /// Initial nested call frames ordered from outermost to innermost.
    std::vector<VmCallFrame> call_stack;
};

/// Describes one process and the memory and threads it owns.
struct VmProcessState {
    /// Stable machine-local process identity.
    std::string id;
    /// Display name or image associated with the process.
    std::string image;
    /// Process-shared global and mapped memory visible to its threads.
    std::vector<VmMemoryMapping> memory;
    /// Threads whose register, temporary, and stack state belongs to this process.
    std::vector<VmThreadState> threads;
};

/// Provides the initial process set for a virtual-machine session.
struct VmInitialState {
    /// Independently identified processes loaded into the session.
    std::vector<VmProcessState> processes;
};

/// Selects the boundary at which one debugger step stops.
enum class VmStepGranularity : std::uint8_t {
    /// Stops after one engine-defined operation.
    operation,
    /// Stops after all operations belonging to one original instruction complete.
    instruction,
    /// Stops after execution leaves the current mapped source line.
    source_line,
};

/// Selects whether stepping enters, skips, or exits a call frame.
enum class VmStepAction : std::uint8_t {
    /// Executes the next operation and may enter a guest call target.
    into,
    /// Executes the current instruction and returns to the caller of a guest call.
    over,
    /// Executes until the current guest call frame returns.
    out,
};

/// Describes one operation cursor in the program and selected thread.
struct VmExecutionPosition {
    /// Process whose shared memory and threads own the execution cursor.
    std::string process_id;
    /// Thread whose registers and call stack own the execution cursor.
    std::string thread_id;
    /// Address of the original instruction containing the next operation.
    Address instruction;
    /// Zero-based operation index within the original instruction group.
    std::size_t operation_index{};
    /// Source location associated with the current instruction, when available.
    std::optional<VmSourceLocation> source;
    /// True when the program has no next operation to execute.
    bool completed{};
};

/// Describes a bounded read of process memory and preserves undefined-byte information.
struct VmMemoryInspection {
    /// First byte requested by the inspection.
    Address start;
    /// Bytes read, with undefined bytes represented as zero.
    std::vector<std::uint8_t> bytes;
    /// Per-byte initialization state aligned with bytes.
    std::vector<bool> initialized;
    /// Number of requested bytes that were present in a mapped region.
    std::size_t mapped_size{};
};

/// Classifies a machine observation delivered to an execution observer.
enum class VmExecutionEventKind : std::uint8_t {
    /// Reports that an operation is about to execute.
    operation_started,
    /// Reports that an operation has completed.
    operation_completed,
    /// Reports a read from process memory.
    memory_read,
    /// Reports a write to process memory.
    memory_written,
    /// Reports a branch decision and its destination.
    branch,
    /// Reports a call hook that replaced ordinary guest call execution.
    call_hook,
    /// Reports a recoverable condition such as a read from undefined memory.
    warning,
    /// Reports normal completion of one virtual-machine run.
    completed,
};

/// Carries bounded state about one virtual-machine execution event.
struct VmExecutionEvent {
    /// Event category used by observers to filter machine activity.
    VmExecutionEventKind kind{VmExecutionEventKind::operation_started};
    /// Instruction and operation cursor associated with this event.
    VmExecutionPosition position;
    /// Address of a memory access or branch target, when relevant.
    std::optional<Address> address;
    /// Number of bytes accessed or omitted from this event.
    std::size_t size{};
    /// Concise diagnostic text for warnings and hook outcomes.
    std::string message;
};

/// Bounds interpreter work and the amount of state that one session can allocate.
struct VmExecutionLimits {
    /// Maximum number of operations executed before a run returns a budget stop.
    std::uint64_t maximum_operations{10'000'000U};
    /// Maximum number of active nested call frames per thread.
    std::size_t maximum_call_depth{4096U};
    /// Maximum number of process-memory bytes represented by one session.
    std::size_t maximum_memory_bytes{256U * 1024U * 1024U};
    /// Maximum number of warning events retained for a session.
    std::size_t maximum_diagnostics{4096U};
};

/// Describes one byte write produced by a call hook.
struct VmMemoryWrite {
    /// First process-memory byte modified by this hook result.
    Address address;
    /// Bytes written at the selected process address.
    std::vector<std::uint8_t> bytes;
};

/// Describes one named register update produced by a call hook.
struct VmRegisterWrite {
    /// Stable register name resolved by the selected machine implementation.
    std::string name;
    /// Replacement bytes stored in the register.
    std::vector<std::uint8_t> bytes;
    /// Optional exact register-bank slice for ABI results narrower than the displayed parent register.
    std::optional<VmOperand> location;
};

/// Describes the result of replacing a guest call with a host-owned hook.
struct VmHookResult {
    /// Address at which guest execution resumes after the hook completes.
    std::optional<Address> continuation;
    /// Optional return value copied into the operation's designated result location.
    std::vector<std::uint8_t> return_value;
    /// Register values changed by the replaced guest call.
    std::vector<VmRegisterWrite> register_writes;
    /// Process-memory updates applied atomically with the hook outcome.
    std::vector<VmMemoryWrite> memory_writes;
};

/// Selects a named call site and supplies the behavior that replaces its guest body.
struct VmCallHook {
    /// Exact call-site address matched before the call operation executes.
    std::optional<Address> call_site;
    /// Human-readable hook name included in observation events.
    std::string name;
    /// Callback that computes the return value, memory effects, and resume address.
    std::function<Result<VmHookResult>(const VmExecutionPosition&)> invoke;
};

/// Receives operation, memory, branch, hook, completion, and warning observations. Implementations invoke observers synchronously at execution boundaries; callbacks must not re-enter the originating session, and observer exceptions are contained by the engine.
using VmExecutionObserver = std::function<void(const VmExecutionEvent&)>;

/// Describes a machine stop produced by a run, step, pause, or execution limit.
enum class VmStopKind : std::uint8_t {
    /// The requested step completed and left the machine stopped.
    step_complete,
    /// A registered instruction breakpoint stopped execution.
    breakpoint,
    /// A registered memory watchpoint stopped execution.
    watchpoint,
    /// The complete input program returned normally.
    completed,
    /// An operation budget ended execution before the program returned.
    budget_exhausted,
    /// The caller requested a cooperative pause.
    paused,
};

/// Selects the process-memory access that triggers a generic virtual-machine watchpoint.
enum class VmWatchpointAccess : std::uint8_t {
    /// Stops for reads from the watched byte range.
    read,
    /// Stops for writes to the watched byte range.
    write,
    /// Stops for both reads and writes to the watched byte range.
    read_write,
};

/// Describes one watched process-memory byte range.
struct VmWatchpoint {
    /// First byte whose accesses can stop execution.
    Address start;
    /// Number of bytes covered by the watchpoint.
    std::size_t size{};
    /// Access type that triggers the stop.
    VmWatchpointAccess access{VmWatchpointAccess::write};
};

/// Reports a bounded execution outcome and the final operation cursor.
struct VmStopReason {
    /// Stable stop category used by debuggers and run-mode callers.
    VmStopKind kind{VmStopKind::step_complete};
    /// Cursor at which the machine stopped or completed.
    VmExecutionPosition position;
    /// Number of operations executed by the completed request.
    std::uint64_t operations_executed{};
    /// Concise stop description suitable for debugger output.
    std::string description;
};

/// Owns one isolated generic virtual-machine session and exposes bounded execution and inspection.
class IVirtualMachineSession {
public:
    /// Releases process, thread, observer, and engine-owned session state.
    virtual ~IVirtualMachineSession() = default;

    /// Returns the immutable program description used by this session.
    /// @return Ordered original instructions and engine-defined operations, or a structured session error.
    [[nodiscard]] virtual Result<VmProgram> program() const = 0;

    /// Returns the selected process and thread execution cursor.
    /// @return Current operation position or a structured error when the session is unavailable.
    [[nodiscard]] virtual Result<VmExecutionPosition> position() const = 0;

    /// Returns process and thread state owned by this session.
    /// @return A stable snapshot of every loaded process and its threads.
    [[nodiscard]] virtual Result<std::vector<VmProcessState>> processes() const = 0;

    /// Selects the process whose shared memory is used by inspection and execution.
    /// @param process_id Stable identity of the process to select.
    /// @return Success when the process is present, otherwise an invalid-argument error.
    [[nodiscard]] virtual Result<void> select_process(std::string_view process_id) = 0;

    /// Selects the thread whose registers, stack, and operation cursor are inspected.
    /// @param thread_id Stable identity of a thread in the selected process.
    /// @return Success when the thread is present, otherwise an invalid-argument error.
    [[nodiscard]] virtual Result<void> select_thread(std::string_view thread_id) = 0;

    /// Reads a named register from the selected or explicitly requested thread.
    /// @param name Stable register name understood by the engine.
    /// @param thread_id Optional thread identity; empty selects the current thread.
    /// @return Raw register bytes in the engine's declared byte order.
    [[nodiscard]] virtual Result<std::vector<std::uint8_t>>
    read_register(std::string_view name, std::optional<std::string_view> thread_id = std::nullopt) const = 0;

    /// Writes a named register in the selected or explicitly requested thread.
    /// @param name Stable register name understood by the engine.
    /// @param value Replacement bytes, whose width must match the register.
    /// @param thread_id Optional thread identity; empty selects the current thread.
    /// @return Success or an error when the thread/register/width is invalid.
    [[nodiscard]] virtual Result<void>
    write_register(std::string_view name, std::span<const std::uint8_t> value,
                   std::optional<std::string_view> thread_id = std::nullopt) = 0;

    /// Inspects mapped or undefined process bytes without changing machine state.
    /// @param address First byte to inspect.
    /// @param size Number of bytes requested; implementations must enforce a documented bound.
    /// @return Bytes and initialization metadata, with undefined bytes represented as zero.
    [[nodiscard]] virtual Result<VmMemoryInspection> read_memory(Address address, std::size_t size) const = 0;

    /// Writes bytes into process memory owned by this virtual-machine session.
    /// @param address First byte to modify.
    /// @param value Bytes copied into the writable mapping.
    /// @return Success or a mapped-memory/write-permission diagnostic.
    [[nodiscard]] virtual Result<void> write_memory(Address address, std::span<const std::uint8_t> value) = 0;

    /// Runs until program completion, a breakpoint, cancellation, or the configured work limit.
    /// @param context Operation identity and cancellation state for this request.
    /// @return The stop reason and operation count reached by this run request.
    [[nodiscard]] virtual Result<VmStopReason> continue_execution(OperationContext context) = 0;

    /// Advances execution at the requested granularity and call policy.
    /// @param granularity Operation, original-instruction, or source-line boundary for the stop.
    /// @param action Whether the engine enters, skips, or exits guest calls.
    /// @param context Operation identity and cancellation state for this request.
    /// @return The stop reason and operation count reached by this step.
    [[nodiscard]] virtual Result<VmStopReason> step(VmStepGranularity granularity, VmStepAction action,
                                                    OperationContext context) = 0;

    /// Requests that a currently executing run stop at its next cooperative boundary.
    /// @return Success when a pause was requested.
    [[nodiscard]] virtual Result<void> pause() = 0;

    /// Terminates the virtual-machine session and prevents subsequent execution.
    /// @return Success when the session has entered its terminal state.
    [[nodiscard]] virtual Result<void> terminate() = 0;

    /// Registers a hook that replaces a named guest call site.
    /// @param hook Callback and optional exact call-site identity to install.
    /// @return Success or an error when the registration is invalid or duplicated.
    [[nodiscard]] virtual Result<void> add_call_hook(VmCallHook hook) = 0;

    /// Removes all instruction breakpoints owned by the session.
    /// @return Success after breakpoint state has been cleared.
    [[nodiscard]] virtual Result<void> clear_breakpoints() = 0;

    /// Installs an instruction breakpoint at an original instruction boundary.
    /// @param address Instruction address at which execution must stop before running.
    /// @return Success or an error when the address is not part of the program.
    [[nodiscard]] virtual Result<void> add_breakpoint(Address address) = 0;

    /// Removes one previously installed instruction breakpoint.
    /// @param address Instruction address of the breakpoint to remove.
    /// @return Success when a breakpoint was removed, or an invalid-argument error.
    [[nodiscard]] virtual Result<void> remove_breakpoint(Address address) = 0;

    /// Installs a process-memory watchpoint.
    /// @param watchpoint Non-empty byte range and access mode to observe.
    /// @return Success or an error when the range is invalid.
    [[nodiscard]] virtual Result<void> add_watchpoint(VmWatchpoint watchpoint) = 0;

    /// Removes one process-memory watchpoint.
    /// @param address First byte of the exact watchpoint range to remove.
    /// @return Success when a matching watchpoint was removed, or an invalid-argument error.
    [[nodiscard]] virtual Result<void> remove_watchpoint(Address address) = 0;
};

/// Exposes generic operation-level execution control to a debugger without exposing its engine vocabulary.
class IVirtualMachineDebugControl {
public:
    /// Releases the optional execution-control capability.
    virtual ~IVirtualMachineDebugControl() = default;

    /// Returns the engine-neutral operation cursor for the selected thread.
    /// @return Current grouped instruction/operation position or a structured error.
    [[nodiscard]] virtual Result<VmExecutionPosition> execution_position() const = 0;

    /// Advances the selected thread at one generic machine boundary.
    /// @param granularity Operation, original-instruction, or source-line stop boundary.
    /// @param action Whether the step enters, skips, or exits a guest call.
    /// @param context Operation identity and cancellation state for this request.
    /// @return A portable debugger stop reason after the requested boundary is reached, or a structured execution error.
    [[nodiscard]] virtual Result<recode::core::debugger::StopReason> step_at_granularity(
        VmStepGranularity granularity, VmStepAction action, OperationContext context) = 0;
};

/// Creates concrete virtual-machine sessions from generic programs and initial process state.
class IVirtualMachine {
public:
    /// Releases the machine factory and any shared engine resources.
    virtual ~IVirtualMachine() = default;

    /// Creates an isolated machine session for the supplied program and initial process state.
    /// @param program Ordered instruction groups supplied by the engine-neutral caller.
    /// @param initial_state Process, thread, memory, register, and stack state for the session.
    /// @param limits Work, call-depth, memory, and diagnostic bounds applied to execution.
    /// @param observer Optional callback for bounded execution observations and warnings.
    /// @return An owning session or a structured error when the program or state is invalid.
    [[nodiscard]] virtual Result<std::shared_ptr<IVirtualMachineSession>> create_session(
        VmProgram program, VmInitialState initial_state, VmExecutionLimits limits = {},
        VmExecutionObserver observer = {}) = 0;
};

} // namespace recode::core::contracts
