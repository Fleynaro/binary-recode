// Module purpose: This module defines debugger snapshots and transient stop/event values as target-independent domain
// data, keeping Windows APIs and remote debugger protocols out of core.
export module recode.core.debugger;

import std;
import recode.core.address;
import recode.core.address_range;
import recode.core.bytes;

// Porting reference:
// Ghidra/Debug/Debugger-api/src/main/java/ghidra/debug/api/target/TargetObject.java
// and Ghidra/Debug/Debugger-api/src/main/java/ghidra/debug/api/tracemgr/DebuggerCoordinates.java
// provide the semantic debugger vocabulary.  This module deliberately keeps
// that vocabulary independent of a particular debugger protocol or operating
// system so local and remote implementations can share lifecycle, process-output,
// and execution-state events without exposing native handles or encodings.

export namespace recode::core::debugger {

/// Identifies a debugger-owned session without exposing a backend handle.
struct SessionId {
    /// Stable numeric identity of the debugger session.
    std::uint64_t value{};

    /// Compares session identities by their stable numeric value.
    friend auto operator<=>(const SessionId&, const SessionId&) = default;
};

/// Identifies a target process using the backend-independent process identity.
struct ProcessId {
    /// Opaque serialized identity of the debuggee process.
    std::string value;

    /// Constructs an empty identity for an unavailable process.
    ProcessId() = default;

    /// Constructs an opaque process identity from a serialized locator.
    /// @param identity Serialized locator that identifies the debuggee process.
    explicit ProcessId(std::string identity) : value(std::move(identity)) {}

    /// Compares process identities by value.
    friend auto operator<=>(const ProcessId&, const ProcessId&) = default;
};

/// Identifies a target thread using the backend-independent thread identity.
struct ThreadId {
    /// Opaque serialized identity of the debuggee thread.
    std::string value;

    /// Constructs an empty identity for an unavailable thread.
    ThreadId() = default;

    /// Constructs an opaque thread identity from a serialized locator.
    /// @param identity Serialized locator that identifies the debuggee thread.
    explicit ThreadId(std::string identity) : value(std::move(identity)) {}

    /// Compares thread identities by value.
    friend auto operator<=>(const ThreadId&, const ThreadId&) = default;
};

/// Identifies a user-visible code breakpoint.
struct BreakpointId {
    /// Stable numeric identity of the code breakpoint.
    std::uint64_t value{};

    /// Compares breakpoint identities by value.
    friend auto operator<=>(const BreakpointId&, const BreakpointId&) = default;
};

/// Identifies a user-visible data breakpoint/watchpoint.
struct WatchpointId {
    /// Stable numeric identity of the data watchpoint.
    std::uint64_t value{};

    /// Compares watchpoint identities by value.
    friend auto operator<=>(const WatchpointId&, const WatchpointId&) = default;
};

/// Describes the lifecycle state of one debugger session.
enum class SessionState : std::uint8_t {
    created,
    launching,
    attaching,
    running,
    stopped,
    exiting,
    exited,
    detached,
    failed,
};

/// Describes whether target execution is currently able to make progress.
enum class ExecutionState : std::uint8_t { unknown, running, stopped, exited };

/// Describes the state of a target process independently of its host platform.
enum class ProcessState : std::uint8_t { unknown, created, running, stopped, exited, detached };

/// Describes the state of one target thread.
enum class ThreadState : std::uint8_t { unknown, running, stopped, blocked, exited };

/// Describes the target process identity and current lifecycle state.
struct Process {
    /// Identity of the debuggee process.
    ProcessId id;
    /// Binary image associated with the selected process or project.
    std::string image;
    /// Command line used to launch the debuggee.
    std::string command_line;
    /// Lifecycle state currently observed for the target process.
    ProcessState state{ProcessState::unknown};
    /// Numeric exit code recorded for this process.
    std::optional<std::int64_t> exit_code;
    /// Human-readable description of the debugger target.
    std::string target_description;

    /// Compares process snapshots by their complete value state.
    friend bool operator==(const Process&, const Process&) = default;
};

/// Describes one target thread and its last known instruction address.
struct Thread {
    /// Identity of the debuggee thread.
    ThreadId id;
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Execution state currently observed for the target thread.
    ThreadState state{ThreadState::unknown};
    /// Whether the debugger currently has this thread selected.
    bool current{};
    /// Address of the selected thread's next instruction.
    std::optional<Address> instruction_pointer;

    /// Compares thread snapshots by their complete value state.
    friend bool operator==(const Thread&, const Thread&) = default;
};

/// Describes byte order used when a register value is interpreted numerically.
enum class ByteOrder : std::uint8_t { unknown, little, big };

/// Describes one architecture register without exposing a native register file.
struct Register {
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Width of the register value, in bits.
    std::uint32_t bit_width{};
    /// Whether the register is available for general-purpose computation.
    bool general_purpose{};
    /// Program address of the selected thread next instruction.
    bool instruction_pointer{};
    /// Stack address captured from the selected thread.
    bool stack_pointer{};
    /// Frame address captured from the selected thread.
    bool frame_pointer{};
    /// Whether the register contains processor condition flags.
    bool flags{};
    /// Similarity vector calculated from the function features.
    bool vector{};

    /// Compares register descriptors by their semantic fields.
    friend bool operator==(const Register&, const Register&) = default;
};

/// Carries a register descriptor and its opaque, endian-preserving value bytes.
struct RegisterValue {
    /// The register info associated with this register value.
    Register register_info;
    /// Uninterpreted value captured from the target or decoder.
    Bytes raw_value;
    /// Byte order required to interpret the captured register bytes.
    ByteOrder byte_order{ByteOrder::unknown};

    /// Returns a numeric value only when the target byte order is explicitly known and little-endian.
    [[nodiscard]] std::optional<std::uint64_t> unsigned_value() const {
        if (byte_order != ByteOrder::little || raw_value.size() == 0 || raw_value.size() > sizeof(std::uint64_t))
            return std::nullopt;
        std::uint64_t value{};
        for (std::size_t index = 0; index < raw_value.size(); ++index)
            value |= static_cast<std::uint64_t>(raw_value.values()[index]) << (index * 8U);
        return value;
    }

    /// Compares register snapshots by descriptor and raw bytes.
    friend bool operator==(const RegisterValue&, const RegisterValue&) = default;
};

/// Describes a loaded image/module in the target address space.
struct Module {
    /// Name used to identify, display, or resolve this value.
    std::string name;
    /// Filesystem path used by the operation.
    std::string path;
    /// Base address at which the image or region is mapped.
    Address base;
    /// Size of the mapped module, in bytes.
    std::uint64_t size{};
    /// Whether symbol information has been loaded for the module.
    bool symbols_loaded{};

    /// Compares module snapshots by their complete value state.
    friend bool operator==(const Module&, const Module&) = default;
};

/// Identifies the native PDB provider that supplied a source location.
enum class NativeSourceProvider : std::uint8_t {
    /// Microsoft DbgEng resolved the location through loaded CodeView/PDB line tables.
    pdb
};

/// Associates a native instruction location with its PDB source file and one-based coordinates.
struct NativeSourceLocation {
    /// Provider that resolved the native source location.
    NativeSourceProvider provider{NativeSourceProvider::pdb};
    /// Source file path reported by DbgEng and the loaded PDB.
    std::string path;
    /// One-based source line reported by CodeView symbols.
    std::uint32_t line{};
    /// One-based source column, or zero when PDB data omits it.
    std::uint32_t column{};

    /// Compares source locations by provider, path, and coordinates.
    friend bool operator==(const NativeSourceLocation&, const NativeSourceLocation&) = default;
};

/// Identifies one runtime instruction and the module identity that owns it.
struct NativeSourceAddress {
    /// Runtime instruction selected by DbgEng for the requested source line.
    Address instruction;
    /// Runtime base address of the owning module, used to distinguish duplicate source paths.
    Address module_base;
    /// Loaded module path associated with the instruction.
    std::string module_path;

    /// Compares source addresses by instruction and module identity.
    friend bool operator==(const NativeSourceAddress&, const NativeSourceAddress&) = default;
};

/// Selects native PDB symbols or children of an evaluated native expression.
enum class NativeVariableScope : std::uint8_t {
    /// Locals visible at the selected machine instruction and frame.
    locals,
    /// Parameters visible at the selected function entry and frame.
    arguments,
    /// Direct children of an expression expanded in the selected frame.
    children
};

/// Carries one PDB-backed local, argument, or child value without exposing DbgEng handles.
struct NativeVariable {
    /// Display name of the local, argument, or child member.
    std::string name;
    /// PDB type name, or an empty string when no type information is available.
    std::string type;
    /// DbgEng-rendered current value, which may explain an unavailable optimized-out value.
    std::string value;
    /// Expression accepted by DbgEng to reevaluate or expand this value in its owning frame.
    std::string expression;
    /// Number of expandable direct children exposed by the PDB symbol group.
    std::uint32_t child_count{};
    /// Runtime storage address when DbgEng reports an addressable symbol.
    std::optional<Address> address;

    /// Compares native variables by their complete value state.
    friend bool operator==(const NativeVariable&, const NativeVariable&) = default;
};

/// Describes one readable/writable/executable target memory region.
struct MemoryRegion {
    /// Starting address of the represented range.
    Address start;
    /// Size of the mapped memory region, in bytes.
    std::uint64_t size{};
    /// Whether the target permits reads from this region.
    bool readable{};
    /// Whether the target permits writes to this region.
    bool writable{};
    /// Whether the target permits instruction execution from this region.
    bool executable{};
    /// Name used to identify, display, or resolve this value.
    std::string name;

    /// Reports whether the region contains a half-open address range.
    /// @param address Address tested against this mapped region.
    [[nodiscard]] bool contains(Address address) const noexcept {
        return address.space == start.space && address.offset >= start.offset && address.offset - start.offset < size;
    }
};

/// Preserves completeness information for a target memory read.
struct MemoryReadResult {
    /// Starting address of the represented range.
    Address start;
    /// Number of bytes requested by the memory read.
    std::size_t requested_size{};
    /// Instruction or memory bytes supplied as input.
    Bytes bytes;
    /// Number of bytes successfully transferred by the memory read.
    std::size_t transferred_size{};

    /// Reports whether every requested byte was transferred.
    [[nodiscard]] bool complete() const noexcept {
        return transferred_size == requested_size;
    }
};

/// Describes one frame returned by a target stack walk.
struct StackFrame {
    /// Zero-based depth of this frame in the stack trace.
    std::uint32_t level{};
    /// The instruction associated with this stack frame.
    Address instruction;
    /// Stack address captured from the selected thread.
    std::optional<Address> stack_pointer;
    /// Frame address captured from the selected thread.
    std::optional<Address> frame_pointer;
    /// Function identity or snapshot to which this value applies.
    std::string function;
    /// Text representing the module in this stack frame.
    std::string module;
    /// Source location associated with this stack frame.
    std::string source;
    /// PDB source location resolved for this frame's actual instruction pointer.
    std::optional<NativeSourceLocation> native_source;
    /// Runtime module base that owns this frame, kept explicit for source identity.
    std::optional<Address> module_base;
    /// Loaded module path that owns this frame, when DbgEng can resolve it.
    std::optional<std::string> module_path;

    /// Compares stack-frame snapshots by their complete value state.
    friend bool operator==(const StackFrame&, const StackFrame&) = default;
};

/// Selects the semantic kind of a code breakpoint.
enum class BreakpointKind : std::uint8_t { software, hardware, temporary };

/// Describes an installed code breakpoint.
struct Breakpoint {
    /// Identity of this code breakpoint.
    BreakpointId id;
    /// Kind discriminator for the represented value.
    BreakpointKind kind{BreakpointKind::software};
    /// Address or storage location represented by this value.
    Address location;
    /// Whether the code breakpoint is active.
    bool enabled{};
    /// Whether the code breakpoint is removed after its first hit.
    bool one_shot{};
    /// Number of times the code breakpoint has been hit.
    std::uint64_t hit_count{};
    /// Text representing the symbol in this breakpoint.
    std::string symbol;
};

/// Selects which data access should stop execution.
enum class WatchpointAccess : std::uint8_t { execute, read, write, read_write };

/// Describes an installed data breakpoint/watchpoint.
struct Watchpoint {
    /// Identity of this data watchpoint.
    WatchpointId id;
    /// Address or storage location represented by this value.
    Address location;
    /// Number of bytes watched by this data breakpoint.
    std::uint64_t size{};
    /// Memory access type that triggers this watchpoint.
    WatchpointAccess access{WatchpointAccess::write};
    /// Whether the data watchpoint is active.
    bool enabled{};
    /// Number of times the data watchpoint has been hit.
    std::uint64_t hit_count{};
};

/// Carries an exception without exposing a platform exception-record type.
struct DebugException {
    /// Platform-independent numeric code identifying the exception.
    std::uint64_t code{};
    /// Address or storage location represented by this value.
    Address location;
    /// Whether the debugger observed the exception before application handlers ran.
    bool first_chance{};
    /// Human-readable explanation of this value.
    std::string description;
};

/// Explains why a wait-for-stop operation completed.
enum class StopReasonKind : std::uint8_t {
    initial_stop,
    breakpoint,
    watchpoint,
    exception,
    pause,
    step_complete,
    thread_event,
    process_exit,
    module_event,
    unknown,
};

/// Provides a stable semantic result for continue, pause, and stepping tasks.
struct StopReason {
    /// Kind discriminator for the represented value.
    StopReasonKind kind{StopReasonKind::unknown};
    /// Breakpoint selected for inspection or mutation.
    std::optional<BreakpointId> breakpoint;
    /// Watchpoint selected for inspection or mutation.
    std::optional<WatchpointId> watchpoint;
    /// Thread selected for debugger inspection or control.
    std::optional<ThreadId> thread;
    /// Exception state captured from the debuggee.
    std::optional<DebugException> exception;
    /// Human-readable explanation of this value.
    std::string description;
};

/// Identifies the kind of event retained by the session event queue.
enum class EventKind : std::uint8_t {
    /// Reports bytes written to a launched target's standard output or error stream.
    process_output,
    process_created,
    process_exited,
    thread_created,
    thread_exited,
    module_loaded,
    module_unloaded,
    breakpoint_hit,
    watchpoint_hit,
    exception,
    execution_stopped,
};

/// Identifies the redirected standard stream that produced one process-output event.
enum class OutputStream : std::uint8_t {
    /// Carries bytes written through the debuggee's standard-output handle.
    stdout_stream,
    /// Carries bytes written through the debuggee's standard-error handle.
    stderr_stream,
};

/// Carries one decoded text chunk from a launched target's redirected standard streams.
struct ProcessOutputEvent {
    /// Identifies whether the chunk came from stdout or stderr.
    OutputStream stream{OutputStream::stdout_stream};
    /// Stores UTF-8 text with malformed input bytes replaced before RPC serialization.
    std::string text;
};

/// Describes a process creation event.
struct ProcessCreatedEvent {
    /// Process snapshot reported by the process-created event.
    Process process;
};

/// Describes a process termination event.
struct ProcessExitedEvent {
    /// Identity of the process that terminated.
    ProcessId process;
    /// Exit code returned by the terminated process.
    std::int64_t exit_code{};
};

/// Describes a thread creation event.
struct ThreadCreatedEvent {
    /// Process identity that owns the created thread.
    ProcessId process;
    /// Snapshot of the thread that was created.
    Thread thread;
};

/// Describes a thread termination event.
struct ThreadExitedEvent {
    /// Process identity that owns the terminated thread.
    ProcessId process;
    /// Identity of the thread that terminated.
    ThreadId thread;
    /// Exit code reported when the thread terminated, if the platform provides one.
    std::int64_t exit_code{};
};

/// Describes a module load event.
struct ModuleLoadedEvent {
    /// Process identity into which the module was loaded.
    ProcessId process;
    /// Module snapshot reported by the load event.
    Module module;
};

/// Describes a module unload event.
struct ModuleUnloadedEvent {
    /// Process identity from which the module was unloaded.
    ProcessId process;
    /// Load base address of the unloaded module.
    Address base;
    /// Name of the module that was unloaded.
    std::string name;
};

/// Describes a code breakpoint hit event.
struct BreakpointHitEvent {
    /// Breakpoint selected for inspection or mutation.
    Breakpoint breakpoint;
    /// Thread selected for debugger inspection or control.
    ThreadId thread;
};

/// Describes a data breakpoint/watchpoint hit event.
struct WatchpointHitEvent {
    /// Watchpoint selected for inspection or mutation.
    Watchpoint watchpoint;
    /// Thread selected for debugger inspection or control.
    ThreadId thread;
};

/// Describes an exception event.
struct ExceptionEvent {
    /// Process identity where the exception occurred.
    ProcessId process;
    /// Thread identity where the exception occurred.
    ThreadId thread;
    /// Exception state captured from the debuggee.
    DebugException exception;
};

/// Describes an execution stop after the backend has returned from its wait call.
struct ExecutionStoppedEvent {
    /// Reason the operation or state transition occurred.
    StopReason reason;
    /// Target execution state after the stop event.
    ExecutionState state{ExecutionState::stopped};
};

using EventPayload = std::variant<std::monostate, ProcessOutputEvent, ProcessCreatedEvent, ProcessExitedEvent,
                                  ThreadCreatedEvent, ThreadExitedEvent, ModuleLoadedEvent, ModuleUnloadedEvent,
                                  BreakpointHitEvent, WatchpointHitEvent, ExceptionEvent, ExecutionStoppedEvent>;

/// Owns one translated debugger event and its monotonically increasing order.
struct DebugEvent {
    /// Monotonic sequence number in the event or replay stream.
    std::uint64_t sequence{};
    /// Kind discriminator for the represented value.
    EventKind kind{EventKind::execution_stopped};
    /// Serialized event data needed to rebuild projected state.
    EventPayload payload;
};

/// Supplies immutable launch parameters to any debugger backend.
struct LaunchRequest {
    /// Filesystem path of the executable to launch.
    std::filesystem::path program;
    /// Command-line arguments supplied to the debuggee.
    std::vector<std::string> arguments;
    /// Working directory used when launching the debuggee.
    std::filesystem::path working_directory;
    /// Environment variables supplied to the debuggee.
    std::map<std::string, std::string> environment;
    /// Whether the debuggee inherits the backend environment at launch.
    bool inherit_environment{true};
};

/// Supplies a process identity for an attach operation.
struct AttachRequest {
    /// Process identity targeted by the attach request.
    ProcessId process;
};

/// Configures session-level policies shared by local and remote backends.
struct SessionOptions {
    /// Human-readable description of the debugger target.
    std::string target_description;
    /// Whether the session stops when a shared-library event occurs.
    bool stop_on_shared_library_events{};
    /// Whether the session stops on first-chance exceptions.
    bool stop_on_first_chance_exceptions{true};
    /// Whether the session stops when a thread event occurs.
    bool stop_on_thread_events{};
    /// Maximum duration allowed for one debugger operation.
    std::chrono::milliseconds operation_timeout{std::chrono::seconds(30)};
};

} // namespace recode::core::debugger

export namespace std {

/// Hashes session identities for backend-independent lookup tables.
template <> struct hash<recode::core::debugger::SessionId> {
    /// Returns a hash value for the supplied strongly typed identifier.
    /// @param value Debugger identity value to hash or look up.
    [[nodiscard]] std::size_t operator()(recode::core::debugger::SessionId value) const noexcept {
        return std::hash<std::uint64_t>{}(value.value);
    }
};

/// Provides hash-table lookup for the strongly typed process identifier.
template <> struct hash<recode::core::debugger::ProcessId> {
    /// Returns a hash value for the supplied strongly typed identifier.
    /// @param value Debugger identity value to hash or look up.
    [[nodiscard]] std::size_t operator()(recode::core::debugger::ProcessId value) const noexcept {
        return std::hash<std::string>{}(value.value);
    }
};

/// Provides hash-table lookup for the strongly typed thread identifier.
template <> struct hash<recode::core::debugger::ThreadId> {
    /// Returns a hash value for the supplied strongly typed identifier.
    /// @param value Debugger identity value to hash or look up.
    [[nodiscard]] std::size_t operator()(recode::core::debugger::ThreadId value) const noexcept {
        return std::hash<std::string>{}(value.value);
    }
};

/// Provides hash-table lookup for the strongly typed breakpoint identifier.
template <> struct hash<recode::core::debugger::BreakpointId> {
    /// Returns a hash value for the supplied strongly typed identifier.
    /// @param value Debugger identity value to hash or look up.
    [[nodiscard]] std::size_t operator()(recode::core::debugger::BreakpointId value) const noexcept {
        return std::hash<std::uint64_t>{}(value.value);
    }
};

/// Provides hash-table lookup for the strongly typed watchpoint identifier.
template <> struct hash<recode::core::debugger::WatchpointId> {
    /// Returns a hash value for the supplied strongly typed identifier.
    /// @param value Watchpoint identity whose hash value is requested.
    [[nodiscard]] std::size_t operator()(recode::core::debugger::WatchpointId value) const noexcept {
        return std::hash<std::uint64_t>{}(value.value);
    }
};

} // namespace std
