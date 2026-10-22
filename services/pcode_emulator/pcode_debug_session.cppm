// Module purpose: This adapter exposes a generic virtual-machine session through ReCode's existing live-debugger
// contract. It translates process, thread, register, memory, stack, stepping, and event values at the service boundary,
// leaving VM execution policy in the emulator and debugger lifecycle ownership in the RPC session registry.
export module recode.service.pcode_emulator.debug_session;

import recode.core;
import recode.core.contracts.debugger;
import recode.core.contracts.virtual_machine;
import recode.core.contracts.runtime_library_loader;
import std;

export namespace recode::services::pcode_emulator {
namespace core = recode::core;
namespace contracts = recode::core::contracts;
namespace debugger = recode::core::debugger;

/// Buffers synchronous VM observations until the engine releases its execution lock.
class VmObservationBuffer final {
public:
    /// Appends one bounded event emitted during VM execution.
    /// @param event Observation to deliver after the execution boundary returns.
    void append(const contracts::VmExecutionEvent& event) {
        const std::scoped_lock lock(mutex_);
        events_.push_back(event);
    }
    /// Takes pending observations in their original order.
    /// @return All events accumulated since the previous drain.
    [[nodiscard]] std::vector<contracts::VmExecutionEvent> drain() {
        const std::scoped_lock lock(mutex_);
        std::vector<contracts::VmExecutionEvent> result;
        result.reserve(events_.size());
        while (!events_.empty()) {
            result.push_back(std::move(events_.front()));
            events_.pop_front();
        }
        return result;
    }
private:
    /// Protects the callback queue shared with the machine execution thread.
    std::mutex mutex_;
    /// Pending events; the VM itself limits retained diagnostic events.
    std::deque<contracts::VmExecutionEvent> events_;
};

/// Creates the event callback supplied to a VM when a snapshot-backed debugger session is built.
/// @param buffer Shared queue whose lifetime covers the machine session.
[[nodiscard]] inline contracts::VmExecutionObserver make_pcode_observer(
    const std::shared_ptr<VmObservationBuffer>& buffer) {
    return [buffer](const contracts::VmExecutionEvent& event) { buffer->append(event); };
}

/// Adapts VM state to the established live debugger contract used by DAP and RPC.
class PcodeLiveDebugSession final : public contracts::ILiveDebugSession,
                                    public contracts::IVirtualMachineDebugControl {
public:
    /// Constructs a debugger view over one validated virtual-machine session.
    /// @param id Stable identity assigned by the shared debugger session registry.
    /// @param vm Isolated machine state owned by this debugger session.
    /// @param image Display name used for process and module inspection.
    /// @param observations Optional queue of execution events to deliver after VM calls return.
    PcodeLiveDebugSession(debugger::SessionId id, std::shared_ptr<contracts::IVirtualMachineSession> vm,
                          std::string image, std::shared_ptr<VmObservationBuffer> observations = {},
                          std::function<std::optional<std::string>(const contracts::IVirtualMachineSession&)> completion_check = {},
                          std::optional<debugger::Module> image_module = std::nullopt)
        : id_(id), vm_(std::move(vm)), image_(std::move(image)), observations_(std::move(observations)),
          completion_check_(std::move(completion_check)), image_module_(std::move(image_module)) {}

    /// Returns the optional generic VM stepping facet.
    [[nodiscard]] contracts::IVirtualMachineDebugControl* virtual_machine_debug_control() noexcept override {
        return this;
    }
    /// Returns the stable identity owned by the shared debugger service.
    [[nodiscard]] debugger::SessionId identity() const noexcept override { return id_; }
    /// Returns the atomically cached session lifecycle state.
    [[nodiscard]] debugger::SessionState state() const noexcept override {
        return state_.load(std::memory_order_acquire);
    }
    /// Reports no native PDB addresses because VM source coordinates are stored in generic instruction groups.
    /// @param path Native source path requested by a DAP client.
    /// @param line One-based PDB line requested by the debugger.
    /// @param module_base Optional native image base used to disambiguate PDB locations.
    [[nodiscard]] core::Result<std::vector<debugger::NativeSourceAddress>>
    resolve_native_source_line(std::string_view path, std::uint32_t line,
        std::optional<core::Address> module_base = std::nullopt) const override {
        static_cast<void>(path); static_cast<void>(line); static_cast<void>(module_base);
        return std::vector<debugger::NativeSourceAddress>{};
    }
    /// Returns the selected process snapshot.
    [[nodiscard]] core::Result<debugger::Process> process() const override {
        auto position = vm_->position();
        if (!position) return std::unexpected(position.error());
        return make_process(position->process_id);
    }
    /// Enumerates process snapshots represented by the VM.
    [[nodiscard]] core::Result<std::vector<debugger::Process>> processes() const override {
        auto states = vm_->processes();
        if (!states) return std::unexpected(states.error());
        std::vector<debugger::Process> result;
        result.reserve(states->size());
        for (const auto& item : *states) result.push_back(make_process(item.id));
        return result;
    }
    /// Selects process memory and the process's default thread.
    /// @param process_id Existing VM process identity to select.
    [[nodiscard]] core::Result<void> select_process(debugger::ProcessId process_id) override {
        return vm_->select_process(process_id.value);
    }
    /// Returns the currently selected process identity.
    [[nodiscard]] core::Result<debugger::ProcessId> current_process_id() const override {
        auto position = vm_->position();
        if (!position) return std::unexpected(position.error());
        return debugger::ProcessId{position->process_id};
    }
    /// Enumerates threads in the selected process with their current instruction pointers.
    [[nodiscard]] core::Result<std::vector<debugger::Thread>> threads() const override {
        auto position = vm_->position();
        auto states = vm_->processes();
        if (!position) return std::unexpected(position.error());
        if (!states) return std::unexpected(states.error());
        const auto* selected = find_process(*states, position->process_id);
        if (!selected) return std::unexpected(unavailable("The selected P-Code process is unavailable"));
        std::vector<debugger::Thread> result;
        for (const auto& thread : selected->threads) {
            std::optional<core::Address> ip;
            if (thread.id == position->thread_id && !position->completed) ip = position->instruction;
            result.push_back(debugger::Thread{debugger::ThreadId{thread.id}, thread.name,
                debugger::ThreadState::stopped, thread.id == position->thread_id, ip});
        }
        return result;
    }
    /// Selects a thread in the active process.
    /// @param thread Existing VM thread identity to select.
    [[nodiscard]] core::Result<void> select_thread(debugger::ThreadId thread) override {
        return vm_->select_thread(thread.value);
    }
    /// Returns the currently selected thread identity.
    [[nodiscard]] core::Result<debugger::ThreadId> current_thread() const override {
        auto position = vm_->position();
        if (!position) return std::unexpected(position.error());
        return debugger::ThreadId{position->thread_id};
    }
    /// Lists registers declared in the selected thread state.
    /// @param thread Optional thread to inspect; empty selects the current thread.
    [[nodiscard]] core::Result<std::vector<debugger::Register>>
    registers(std::optional<debugger::ThreadId> thread = std::nullopt) const override {
        auto selected = thread_state(thread);
        if (!selected) return std::unexpected(selected.error());
        std::vector<debugger::Register> result;
        for (const auto& reg : selected->registers) result.push_back(describe_register(reg));
        return result;
    }
    /// Reads one raw register value.
    /// @param name Register name from the machine specification.
    /// @param thread Optional owning thread; empty selects the current thread.
    [[nodiscard]] core::Result<debugger::RegisterValue>
    read_register(std::string_view name, std::optional<debugger::ThreadId> thread = std::nullopt) const override {
        auto id = thread_id(thread);
        if (!id) return std::unexpected(id.error());
        auto bytes = vm_->read_register(name, *id);
        auto selected = thread_state(thread);
        if (!bytes) return std::unexpected(bytes.error());
        if (!selected) return std::unexpected(selected.error());
        const auto found = std::ranges::find_if(selected->registers, [&](const auto& item) { return item.name == name; });
        if (found == selected->registers.end())
            return std::unexpected(unavailable("The requested P-Code register is unavailable"));
        return debugger::RegisterValue{describe_register(*found), core::Bytes{std::move(*bytes)},
                                       debugger::ByteOrder::little};
    }
    /// Reads every initialized register in a selected thread.
    /// @param thread Optional owning thread; empty selects the current thread.
    [[nodiscard]] core::Result<std::vector<debugger::RegisterValue>>
    read_registers(std::optional<debugger::ThreadId> thread = std::nullopt) const override {
        auto descriptors = registers(thread);
        if (!descriptors) return std::unexpected(descriptors.error());
        std::vector<debugger::RegisterValue> result;
        for (const auto& item : *descriptors) {
            auto value = read_register(item.name, thread);
            if (!value) return std::unexpected(value.error());
            result.push_back(std::move(*value));
        }
        return result;
    }
    /// Returns the selected VM instruction address.
    /// @param thread Optional thread whose cursor should be inspected.
    [[nodiscard]] core::Result<core::Address>
    instruction_pointer(std::optional<debugger::ThreadId> thread = std::nullopt) const override {
        auto position = vm_position(thread);
        if (!position) return std::unexpected(position.error());
        return position->instruction;
    }
    /// Reads mapped or undefined bytes through the VM's memory inspection contract.
    /// @param address First guest byte requested.
    /// @param size Number of bytes requested.
    [[nodiscard]] core::Result<debugger::MemoryReadResult> read_memory(core::Address address,
                                                                       std::size_t size) const override {
        auto value = vm_->read_memory(address, size);
        if (!value) return std::unexpected(value.error());
        return debugger::MemoryReadResult{address, size, core::Bytes{std::move(value->bytes)}, value->mapped_size};
    }
    /// Lists mappings owned by the selected process.
    [[nodiscard]] core::Result<std::vector<debugger::MemoryRegion>> memory_regions() const override {
        auto position = vm_->position();
        auto states = vm_->processes();
        if (!position) return std::unexpected(position.error());
        if (!states) return std::unexpected(states.error());
        const auto* selected = find_process(*states, position->process_id);
        if (!selected) return std::unexpected(unavailable("The selected P-Code process is unavailable"));
        std::vector<debugger::MemoryRegion> result;
        for (const auto& item : selected->memory)
            result.push_back(debugger::MemoryRegion{item.start, item.bytes.size(), item.readable, item.writable,
                                                    item.executable, item.name});
        return result;
    }
    /// Builds a stack view from the current cursor and explicit VM call frames.
    /// @param thread Optional thread whose frames should be inspected.
    /// @param maximum_frames Maximum number of frames to return.
    [[nodiscard]] core::Result<std::vector<debugger::StackFrame>>
    stack_trace(std::optional<debugger::ThreadId> thread = std::nullopt,
                std::size_t maximum_frames = 64) const override {
        auto selected = thread_state(thread);
        auto position = vm_position(thread);
        if (!selected) return std::unexpected(selected.error());
        if (!position) return std::unexpected(position.error());
        std::vector<debugger::StackFrame> result;
        if (maximum_frames == 0U) return result;
        result.push_back(debugger::StackFrame{0, position->instruction,
            core::Address{core::AddressSpaceId{"ram"}, selected->stack_pointer}, std::nullopt,
            image_, image_, {}, std::nullopt, std::nullopt, std::nullopt});
        for (auto frame = selected->call_stack.rbegin();
             frame != selected->call_stack.rend() && result.size() < maximum_frames; ++frame) {
            result.push_back(debugger::StackFrame{static_cast<std::uint32_t>(result.size()), frame->return_address,
                core::Address{core::AddressSpaceId{"ram"}, frame->stack_pointer},
                frame->frame_pointer ? std::optional<core::Address>{core::Address{
                    core::AddressSpaceId{"ram"}, *frame->frame_pointer}} : std::nullopt,
                frame->function_name, image_, {}, std::nullopt, std::nullopt, std::nullopt});
        }
        return result;
    }
    /// Returns the P-Code program as one synthetic module.
    [[nodiscard]] core::Result<std::vector<debugger::Module>> modules() const override {
        if (image_module_)
            return std::vector<debugger::Module>{*image_module_};
        auto program = vm_->program();
        if (!program) return std::unexpected(program.error());
        if (program->instructions.empty()) return std::vector<debugger::Module>{};
        const auto base = program->instructions.front().address;
        const auto last = program->instructions.back().address.offset;
        return std::vector<debugger::Module>{debugger::Module{image_, image_, base, last - base.offset + 1, false}};
    }
    /// Resolves the program's display name to its entry instruction.
    /// @param name Requested program or symbol name.
    [[nodiscard]] core::Result<core::Address> resolve_symbol(std::string_view name) const override {
        auto program = vm_->program();
        if (!program) return std::unexpected(program.error());
        if (name != program->name || program->instructions.empty())
            return std::unexpected(unavailable("The requested symbol is not available in this P-Code session"));
        return program->instructions.front().address;
    }
    /// Drains pending debugger notifications in publication order.
    [[nodiscard]] core::Result<std::vector<debugger::DebugEvent>> poll_events() override {
        const std::scoped_lock lock(mutex_);
        std::vector<debugger::DebugEvent> result;
        while (!events_.empty()) { result.push_back(std::move(events_.front())); events_.pop_front(); }
        return result;
    }
    /// Installs the central RPC event relay.
    /// @param sink Callback receiving portable debugger events after VM calls return.
    [[nodiscard]] core::Result<void> set_event_sink(contracts::DebugEventSink sink) override {
        const std::scoped_lock lock(mutex_);
        sink_ = std::move(sink);
        return {};
    }
    /// Rejects native launch requests because VM sessions require prepared snapshot state.
    /// @param request Unsupported native process launch request.
    /// @param context Operation cancellation and lifecycle state.
    [[nodiscard]] contracts::Task<core::Result<debugger::Process>>
    launch(debugger::LaunchRequest request, contracts::OperationContext context) override {
        static_cast<void>(request);
        return ready_task<debugger::Process>(std::unexpected(unsupported("P-Code sessions are initialized from snapshots")), context);
    }
    /// Rejects attachment to operating-system processes.
    /// @param request Unsupported native process identity.
    /// @param context Operation cancellation and lifecycle state.
    [[nodiscard]] contracts::Task<core::Result<debugger::Process>>
    attach(debugger::AttachRequest request, contracts::OperationContext context) override {
        static_cast<void>(request);
        return ready_task<debugger::Process>(std::unexpected(unsupported("P-Code sessions do not attach to native processes")), context);
    }
    /// Continues VM execution until a natural stop, breakpoint, cancellation, or budget boundary.
    /// @param context Operation identity and cancellation signal.
    [[nodiscard]] contracts::Task<core::Result<debugger::StopReason>>
    continue_execution(contracts::OperationContext context) override {
        if (context.cancellation.stop_requested())
            return ready_task<debugger::StopReason>(std::unexpected(cancelled("P-Code execution was cancelled")), context);
        auto result = vm_->continue_execution(context);
        if (!result) return ready_task<debugger::StopReason>(std::unexpected(result.error()), context);
        return ready_task<debugger::StopReason>(publish_stop(*result), context);
    }
    /// Requests a pause at the next VM operation boundary.
    /// @param context Operation identity and cancellation signal.
    [[nodiscard]] contracts::Task<core::Result<debugger::StopReason>>
    pause(contracts::OperationContext context) override {
        auto result = vm_->pause();
        if (!result) return ready_task<debugger::StopReason>(std::unexpected(result.error()), context);
        debugger::StopReason reason{debugger::StopReasonKind::pause};
        reason.description = "P-Code execution pause requested";
        return ready_task<debugger::StopReason>(std::move(reason), context);
    }
    /// Steps one generic operation through DAP's legacy step-into entry point.
    /// @param context Operation identity and cancellation signal.
    [[nodiscard]] contracts::Task<core::Result<debugger::StopReason>>
    step_into(contracts::OperationContext context) override {
        return step_vm(contracts::VmStepGranularity::operation, contracts::VmStepAction::into, std::move(context));
    }
    /// Steps one original instruction through DAP's legacy step-over entry point.
    /// @param context Operation identity and cancellation signal.
    [[nodiscard]] contracts::Task<core::Result<debugger::StopReason>>
    step_over(contracts::OperationContext context) override {
        return step_vm(contracts::VmStepGranularity::instruction, contracts::VmStepAction::over, std::move(context));
    }
    /// Steps one source line and applies the requested call policy.
    /// @param step_into Whether a call on the line should be entered.
    /// @param context Operation identity and cancellation signal.
    [[nodiscard]] contracts::Task<core::Result<debugger::StopReason>>
    step_source_line(bool step_into, contracts::OperationContext context) override {
        return step_vm(contracts::VmStepGranularity::source_line,
            step_into ? contracts::VmStepAction::into : contracts::VmStepAction::over, std::move(context));
    }
    /// Runs until the active VM call frame returns.
    /// @param context Operation identity and cancellation signal.
    [[nodiscard]] contracts::Task<core::Result<debugger::StopReason>>
    step_out(contracts::OperationContext context) override {
        return step_vm(contracts::VmStepGranularity::instruction, contracts::VmStepAction::out, std::move(context));
    }
    /// Rejects PDB local inspection for the emulated process.
    /// @param thread Thread owning the requested stack frame.
    /// @param frame_level Zero-based frame index.
    /// @param scope Requested local, argument, or child scope.
    /// @param expression Optional parent expression for expansion.
    [[nodiscard]] core::Result<std::vector<debugger::NativeVariable>>
    native_frame_variables(debugger::ThreadId thread, std::uint32_t frame_level,
        debugger::NativeVariableScope scope, std::optional<std::string> expression = std::nullopt) const override {
        static_cast<void>(thread); static_cast<void>(frame_level); static_cast<void>(scope); static_cast<void>(expression);
        return std::unexpected(unsupported("P-Code snapshots do not provide native PDB variables"));
    }
    /// Rejects native expression evaluation.
    /// @param thread Thread owning the requested frame.
    /// @param frame_level Zero-based frame index.
    /// @param expression Native expression unsupported by the VM.
    [[nodiscard]] core::Result<debugger::NativeVariable>
    evaluate_native_expression(debugger::ThreadId thread, std::uint32_t frame_level,
                               std::string_view expression) const override {
        static_cast<void>(thread); static_cast<void>(frame_level); static_cast<void>(expression);
        return std::unexpected(unsupported("P-Code snapshots do not evaluate native expressions"));
    }
    /// Marks this VM session detached without terminating its owned state.
    [[nodiscard]] core::Result<void> detach() override {
        state_.store(debugger::SessionState::detached, std::memory_order_release);
        return {};
    }
    /// Terminates further VM execution and marks the process exited.
    [[nodiscard]] core::Result<void> terminate() override {
        auto result = vm_->terminate();
        if (!result) return result;
        state_.store(debugger::SessionState::exited, std::memory_order_release);
        return {};
    }
    /// Writes guest memory through the VM mapping permission checks.
    /// @param address First target byte to modify.
    /// @param bytes Bytes copied into process memory.
    [[nodiscard]] core::Result<void> write_memory(core::Address address, core::BytesView bytes) override {
        return vm_->write_memory(address, bytes.span());
    }
    /// Installs a VM instruction breakpoint.
    /// @param address Original instruction address to stop at.
    /// @param kind Portable breakpoint label; the VM implements software stops.
    /// @param one_shot Whether to remove the breakpoint on its first hit.
    [[nodiscard]] core::Result<debugger::Breakpoint>
    add_breakpoint(core::Address address, debugger::BreakpointKind kind = debugger::BreakpointKind::software,
                   bool one_shot = false) override {
        auto result = vm_->add_breakpoint(address);
        if (!result) return std::unexpected(result.error());
        const debugger::Breakpoint item{debugger::BreakpointId{next_breakpoint_++}, kind, address, true,
                                        one_shot, 0, {}};
        const std::scoped_lock lock(mutex_);
        breakpoints_.emplace(item.id.value, item);
        return item;
    }
    /// Enables or disables an installed VM instruction breakpoint.
    /// @param id Public identity returned by add_breakpoint.
    /// @param enabled Desired stop behavior.
    [[nodiscard]] core::Result<void> enable_breakpoint(debugger::BreakpointId id, bool enabled) override {
        const std::scoped_lock lock(mutex_);
        const auto found = breakpoints_.find(id.value);
        if (found == breakpoints_.end()) return std::unexpected(unavailable("The P-Code breakpoint does not exist"));
        if (found->second.enabled == enabled) return {};
        auto result = enabled ? vm_->add_breakpoint(found->second.location) : vm_->remove_breakpoint(found->second.location);
        if (!result) return result;
        found->second.enabled = enabled;
        return {};
    }
    /// Removes an installed VM instruction breakpoint.
    /// @param id Public identity returned by add_breakpoint.
    [[nodiscard]] core::Result<void> remove_breakpoint(debugger::BreakpointId id) override {
        const std::scoped_lock lock(mutex_);
        const auto found = breakpoints_.find(id.value);
        if (found == breakpoints_.end()) return std::unexpected(unavailable("The P-Code breakpoint does not exist"));
        if (found->second.enabled) {
            auto result = vm_->remove_breakpoint(found->second.location);
            if (!result) return result;
        }
        breakpoints_.erase(found);
        return {};
    }
    /// Installs a process-memory watchpoint.
    /// @param address First watched guest byte.
    /// @param size Number of bytes in the watched range.
    /// @param access Access mode which triggers the watchpoint.
    [[nodiscard]] core::Result<debugger::Watchpoint>
    add_watchpoint(core::Address address, std::size_t size, debugger::WatchpointAccess access) override {
        const auto generic = access == debugger::WatchpointAccess::read ? contracts::VmWatchpointAccess::read
            : access == debugger::WatchpointAccess::write ? contracts::VmWatchpointAccess::write
                                                          : contracts::VmWatchpointAccess::read_write;
        auto result = vm_->add_watchpoint(contracts::VmWatchpoint{address, size, generic});
        if (!result) return std::unexpected(result.error());
        const debugger::Watchpoint item{debugger::WatchpointId{next_watchpoint_++}, address, size, access, true, 0};
        const std::scoped_lock lock(mutex_);
        watchpoints_.emplace(item.id.value, item);
        return item;
    }
    /// Enables or disables an installed VM memory watchpoint.
    /// @param id Public identity returned by add_watchpoint.
    /// @param enabled Desired stop behavior.
    [[nodiscard]] core::Result<void> enable_watchpoint(debugger::WatchpointId id, bool enabled) override {
        const std::scoped_lock lock(mutex_);
        const auto found = watchpoints_.find(id.value);
        if (found == watchpoints_.end()) return std::unexpected(unavailable("The P-Code watchpoint does not exist"));
        if (found->second.enabled == enabled) return {};
        auto result = enabled ? vm_->add_watchpoint(to_vm_watchpoint(found->second))
                              : vm_->remove_watchpoint(found->second.location);
        if (!result) return result;
        found->second.enabled = enabled;
        return {};
    }
    /// Removes an installed VM memory watchpoint.
    /// @param id Public identity returned by add_watchpoint.
    [[nodiscard]] core::Result<void> remove_watchpoint(debugger::WatchpointId id) override {
        const std::scoped_lock lock(mutex_);
        const auto found = watchpoints_.find(id.value);
        if (found == watchpoints_.end()) return std::unexpected(unavailable("The P-Code watchpoint does not exist"));
        if (found->second.enabled) {
            auto result = vm_->remove_watchpoint(found->second.location);
            if (!result) return result;
        }
        watchpoints_.erase(found);
        return {};
    }
    /// Returns the current engine-neutral grouped program cursor.
    [[nodiscard]] core::Result<contracts::VmExecutionPosition> execution_position() const override {
        return vm_->position();
    }
    /// Steps at a generic operation, instruction, or source-line boundary.
    /// @param granularity Requested engine-neutral stop boundary.
    /// @param action Whether to enter, skip, or exit guest calls.
    /// @param context Cancellation and operation identity.
    [[nodiscard]] contracts::Task<core::Result<debugger::StopReason>> step_at_granularity(
        contracts::VmStepGranularity granularity, contracts::VmStepAction action,
        contracts::OperationContext context) override {
        return step_vm(granularity, action, std::move(context));
    }
    /// Rejects loading a host runtime library into a virtual process.
    /// @param request Native library to load into a host process.
    /// @param context Operation identity and cancellation state.
    [[nodiscard]] contracts::Task<core::Result<core::RuntimeLibraryLoadOutcome>>
    load_runtime_library(core::RuntimeLibraryLoadRequest request, contracts::OperationContext context) override {
        static_cast<void>(request);
        core::RuntimeLibraryLoadOutcome outcome{std::unexpected(core::RuntimeLibraryLoadFailure{
            core::RuntimeLibraryLoadErrorCode::unsupported, "P-Code sessions cannot load native libraries",
            "Use a native debugger session to load a runtime library."})};
        return ready_task<core::RuntimeLibraryLoadOutcome>(core::Result<core::RuntimeLibraryLoadOutcome>{std::move(outcome)}, context);
    }

private:
    /// Creates a completed task for this adapter's synchronous execution boundary.
    /// @param result Value or structured error to make available to task consumers.
    /// @param context Caller operation state whose terminal status must be updated.
    template <class T> [[nodiscard]] static contracts::Task<core::Result<T>>
    ready_task(core::Result<T> result, contracts::OperationContext& context) {
        auto control = context.operation ? context.operation : std::make_shared<contracts::OperationControl>();
        std::promise<core::Result<T>> promise;
        promise.set_value(std::move(result));
        control->set_status(control->cancellation().stop_requested() ? contracts::OperationStatus::cancelled
                                                                     : contracts::OperationStatus::completed);
        return contracts::Task<core::Result<T>>{promise.get_future().share(), std::move(control)};
    }
    /// Produces a resource-unavailable diagnostic for missing VM state.
    /// @param message Concise user-facing explanation of the unavailable value.
    [[nodiscard]] static core::Error unavailable(std::string message) {
        return core::Error::make(core::DiagnosticCode::resource_unavailable, std::move(message));
    }
    /// Produces an unsupported diagnostic for native-only operations.
    /// @param message Explanation of the VM capability boundary.
    [[nodiscard]] static core::Error unsupported(std::string message) {
        return core::Error::make(core::DiagnosticCode::unsupported, std::move(message));
    }
    /// Produces a cancellation diagnostic.
    /// @param message Explanation of the cancelled request.
    [[nodiscard]] static core::Error cancelled(std::string message) {
        return core::Error::make(core::DiagnosticCode::cancelled, std::move(message));
    }
    /// Finds a process in a copied machine-state snapshot.
    /// @param states Owned view of all machine processes.
    /// @param id Stable process identity to find.
    [[nodiscard]] static const contracts::VmProcessState* find_process(
        const std::vector<contracts::VmProcessState>& states, std::string_view id) {
        const auto found = std::ranges::find_if(states, [&](const auto& item) { return item.id == id; });
        return found == states.end() ? nullptr : &*found;
    }
    /// Synthesizes a portable process record for one VM process.
    /// @param id Process identity supplied by the virtual machine.
    [[nodiscard]] debugger::Process make_process(std::string id) const {
        return debugger::Process{debugger::ProcessId{std::move(id)}, image_, {}, debugger::ProcessState::stopped,
                                 std::nullopt, "P-Code virtual process"};
    }
    /// Resolves a selected thread state without changing the VM's active thread.
    /// @param thread Optional thread identity; empty selects the current one.
    [[nodiscard]] core::Result<contracts::VmThreadState>
    thread_state(std::optional<debugger::ThreadId> thread) const {
        auto position = vm_->position();
        auto states = vm_->processes();
        if (!position) return std::unexpected(position.error());
        if (!states) return std::unexpected(states.error());
        const auto* process = find_process(*states, position->process_id);
        if (!process) return std::unexpected(unavailable("The selected P-Code process is unavailable"));
        const auto id = thread ? thread->value : position->thread_id;
        const auto found = std::ranges::find_if(process->threads, [&](const auto& item) { return item.id == id; });
        if (found == process->threads.end()) return std::unexpected(unavailable("The P-Code thread is unavailable"));
        return *found;
    }
    /// Resolves the selected thread identity for register access.
    /// @param thread Optional explicit debugger thread.
    [[nodiscard]] core::Result<std::string> thread_id(std::optional<debugger::ThreadId> thread) const {
        if (thread) return thread->value;
        auto position = vm_->position();
        if (!position) return std::unexpected(position.error());
        return position->thread_id;
    }
    /// Reads a VM cursor for a selected thread while restoring the original thread afterwards.
    /// @param thread Optional thread identity; empty preserves and uses the current selection.
    [[nodiscard]] core::Result<contracts::VmExecutionPosition>
    vm_position(std::optional<debugger::ThreadId> thread) const {
        auto original = vm_->position();
        if (!original) return std::unexpected(original.error());
        if (!thread || thread->value == original->thread_id) return original;
        auto selected = vm_->select_thread(thread->value);
        if (!selected) return std::unexpected(selected.error());
        auto result = vm_->position();
        auto restored = vm_->select_thread(original->thread_id);
        if (!result) return std::unexpected(result.error());
        if (!restored) return std::unexpected(restored.error());
        return result;
    }
    /// Converts machine register metadata to a portable debugger descriptor.
    /// @param value Register from a copied VM thread state.
    [[nodiscard]] static debugger::Register describe_register(const contracts::VmRegisterValue& value) {
        return debugger::Register{value.name, static_cast<std::uint32_t>(value.bytes.size() * 8U),
            value.general_purpose, value.instruction_pointer, value.stack_pointer, value.frame_pointer, false, false};
    }
    /// Converts a public watchpoint back to a generic VM range.
    /// @param item Watchpoint to register or restore.
    [[nodiscard]] static contracts::VmWatchpoint to_vm_watchpoint(const debugger::Watchpoint& item) {
        const auto access = item.access == debugger::WatchpointAccess::read ? contracts::VmWatchpointAccess::read
            : item.access == debugger::WatchpointAccess::write ? contracts::VmWatchpointAccess::write
                                                              : contracts::VmWatchpointAccess::read_write;
        return contracts::VmWatchpoint{item.location, static_cast<std::size_t>(item.size), access};
    }
    /// Executes one VM step, publishes warnings and a portable stop event, then returns a ready task.
    /// @param granularity Generic boundary at which to stop.
    /// @param action Guest-call policy for this step.
    /// @param context Cancellation and operation identity.
    [[nodiscard]] contracts::Task<core::Result<debugger::StopReason>> step_vm(
        contracts::VmStepGranularity granularity, contracts::VmStepAction action,
        contracts::OperationContext context) {
        if (context.cancellation.stop_requested())
            return ready_task<debugger::StopReason>(std::unexpected(cancelled("P-Code stepping was cancelled")), context);
        auto result = vm_->step(granularity, action, context);
        if (!result) return ready_task<debugger::StopReason>(std::unexpected(result.error()), context);
        return ready_task<debugger::StopReason>(publish_stop(*result), context);
    }
    /// Translates a VM outcome and delivers observations after the engine call has returned.
    /// @param result Stop kind, cursor, and description returned by the VM.
    [[nodiscard]] core::Result<debugger::StopReason> publish_stop(const contracts::VmStopReason& result) {
        debugger::StopReason reason;
        reason.thread = debugger::ThreadId{result.position.thread_id};
        reason.kind = result.kind == contracts::VmStopKind::breakpoint ? debugger::StopReasonKind::breakpoint
            : result.kind == contracts::VmStopKind::watchpoint ? debugger::StopReasonKind::watchpoint
            : result.kind == contracts::VmStopKind::completed ? debugger::StopReasonKind::process_exit
            : result.kind == contracts::VmStopKind::paused ? debugger::StopReasonKind::pause
                                                           : debugger::StopReasonKind::step_complete;
        reason.description = result.description;
        state_.store(result.kind == contracts::VmStopKind::completed ? debugger::SessionState::exited
                                                                      : debugger::SessionState::stopped,
                     std::memory_order_release);
        if (result.kind == contracts::VmStopKind::breakpoint) {
            const std::scoped_lock lock(mutex_);
            for (auto& [id, item] : breakpoints_) {
                static_cast<void>(id);
                if (item.enabled && item.location == result.position.instruction) {
                    ++item.hit_count; reason.breakpoint = item.id; break;
                }
            }
        }
        if (observations_) for (const auto& item : observations_->drain()) {
            if (item.kind == contracts::VmExecutionEventKind::warning)
                dispatch_event(debugger::DebugEvent{0, debugger::EventKind::process_output,
                    debugger::ProcessOutputEvent{debugger::OutputStream::stderr_stream,
                                                  "[P-Code VM] " + item.message + "\n"}});
        }
        if (result.kind == contracts::VmStopKind::completed && completion_check_) {
            try {
                if (const auto mismatch = completion_check_(*vm_); mismatch && !mismatch->empty())
                    dispatch_event(debugger::DebugEvent{0, debugger::EventKind::process_output,
                        debugger::ProcessOutputEvent{debugger::OutputStream::stderr_stream,
                            "[P-Code Snapshot Mismatch] " + *mismatch + "\n"}});
            } catch (const std::exception& error) {
                dispatch_event(debugger::DebugEvent{0, debugger::EventKind::process_output,
                    debugger::ProcessOutputEvent{debugger::OutputStream::stderr_stream,
                        "[P-Code Snapshot Mismatch] Comparison failed: " + std::string{error.what()} + "\n"}});
            } catch (...) {
                dispatch_event(debugger::DebugEvent{0, debugger::EventKind::process_output,
                    debugger::ProcessOutputEvent{debugger::OutputStream::stderr_stream,
                        "[P-Code Snapshot Mismatch] Comparison failed with a non-standard error\n"}});
            }
        }
        const auto execution_state = result.kind == contracts::VmStopKind::completed
                                         ? debugger::ExecutionState::exited : debugger::ExecutionState::stopped;
        dispatch_event(debugger::DebugEvent{0, debugger::EventKind::execution_stopped,
                                             debugger::ExecutionStoppedEvent{reason, execution_state}});
        return reason;
    }
    /// Queues one event and invokes the registry subscriber after releasing the adapter lock.
    /// @param event Portable event being published.
    void dispatch_event(debugger::DebugEvent event) {
        contracts::DebugEventSink sink;
        {
            const std::scoped_lock lock(mutex_);
            event.sequence = next_sequence_++;
            events_.push_back(event);
            sink = sink_;
        }
        if (sink) sink(event);
    }
    /// Public identity used by the central debugger registry.
    debugger::SessionId id_;
    /// VM execution and state owner.
    std::shared_ptr<contracts::IVirtualMachineSession> vm_;
    /// Process and module display name.
    std::string image_;
    /// Protects event and breakpoint metadata.
    mutable std::mutex mutex_;
    /// Notifications awaiting RPC polling.
    std::deque<debugger::DebugEvent> events_;
    /// Event relay installed by the registry.
    contracts::DebugEventSink sink_;
    /// User-visible breakpoints keyed by identity.
    std::map<std::uint64_t, debugger::Breakpoint> breakpoints_;
    /// User-visible watchpoints keyed by identity.
    std::map<std::uint64_t, debugger::Watchpoint> watchpoints_;
    /// Next debugger-owned breakpoint identity.
    std::uint64_t next_breakpoint_{1};
    /// Next debugger-owned watchpoint identity.
    std::uint64_t next_watchpoint_{1};
    /// Monotonic event sequence.
    std::uint64_t next_sequence_{1};
    /// Cached session lifecycle state.
    std::atomic<debugger::SessionState> state_{debugger::SessionState::stopped};
    /// VM observations retained for post-call delivery.
    std::shared_ptr<VmObservationBuffer> observations_;
    /// Checks snapshot expectations after normal completion without interrupting the debugger session.
    std::function<std::optional<std::string>(const contracts::IVirtualMachineSession&)> completion_check_;
    /// Identity mapping for analyzed image addresses in snapshot-backed VM sessions.
    std::optional<debugger::Module> image_module_;
};

/// Creates a VM session with observation buffering and wraps it in the debugger contract.
/// @param id Stable debugger session identity.

/// @param machine Factory for one isolated concrete VM.
    /// @param program Grouped generic instructions to execute.
    /// @param initial Initial process, memory, thread, register, and stack state.
    /// @param image Display name shown by debugger inspection.
    /// @param limits VM execution and allocation limits.
    [[nodiscard]] inline core::Result<std::shared_ptr<PcodeLiveDebugSession>> create_live_debug_session(
        debugger::SessionId id, std::shared_ptr<contracts::IVirtualMachine> machine,
        contracts::VmProgram program, contracts::VmInitialState initial, std::string image,
        contracts::VmExecutionLimits limits = {},
        std::function<std::optional<std::string>(const contracts::IVirtualMachineSession&)> completion_check = {}) {
        auto observations = std::make_shared<VmObservationBuffer>();
        auto vm = machine->create_session(std::move(program), std::move(initial), limits,
                                          make_pcode_observer(observations));
        if (!vm) return std::unexpected(vm.error());
        return std::make_shared<PcodeLiveDebugSession>(id, std::move(*vm), std::move(image),
                                                       std::move(observations), std::move(completion_check));
    }


/// Wraps an already configured VM session so snapshot call hooks and execution state survive DAP adoption.
/// @param id Stable debugger identity used by the shared session registry.
/// @param vm Fully initialized VM whose hooks and observer are already installed.
/// @param image Display name used by debugger process and module DTOs.
/// @param observations Queue drained after each VM operation boundary.
/// @param completion_check Optional snapshot-oracle callback invoked after normal completion.
/// @return Live debugger adapter owning the supplied VM session.
[[nodiscard]] inline std::shared_ptr<PcodeLiveDebugSession> wrap_live_debug_session(
    debugger::SessionId id, std::shared_ptr<contracts::IVirtualMachineSession> vm, std::string image,
    std::shared_ptr<VmObservationBuffer> observations = {},
    std::function<std::optional<std::string>(const contracts::IVirtualMachineSession&)> completion_check = {},
    std::optional<debugger::Module> image_module = std::nullopt) {
    return std::make_shared<PcodeLiveDebugSession>(id, std::move(vm), std::move(image),
                                                   std::move(observations), std::move(completion_check), std::move(image_module));
}

} // namespace recode::services::pcode_emulator