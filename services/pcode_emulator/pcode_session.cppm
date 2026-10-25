// Module purpose: This module owns one isolated P-Code machine run over generic virtual-machine values. It interprets
// ordered operation groups, keeps memory process-local and registers/temporaries/call frames thread-local, and exposes
// bounded stepping and observation so both batch verification and debugger adapters share the same execution state.
export module recode.service.pcode_emulator.session;

import recode.core;
import recode.decompiler;
import recode.observability.telemetry;
import std;

export namespace recode::services::pcode_emulator {

namespace core = recode::core;
namespace contracts = recode::core::contracts;
namespace telemetry = recode::observability::telemetry;
using core::Address;

/// Executes a generic operation stream using P-Code scalar semantics and process/thread-owned state.
class PcodeSession final : public contracts::IVirtualMachineSession {
public:
    /// Constructs a session from already validated program, initial state, and resource limits.
    /// @param program Ordered instruction groups and engine-defined operations to execute.
    /// @param initial_state Process mappings, thread registers, stacks, and call frames to copy into this session.
    /// @param limits Maximum work, call depth, memory, and retained diagnostics for this session.
    /// @param observer Optional synchronous observer invoked at bounded operation and memory boundaries.
    PcodeSession(contracts::VmProgram program, contracts::VmInitialState initial_state,
                 contracts::VmExecutionLimits limits, contracts::VmExecutionObserver observer)
        : program_(std::move(program)), processes_(std::move(initial_state.processes)), limits_(limits),
          observer_(std::move(observer)) {
        for (std::size_t instruction_index = 0; instruction_index < program_.instructions.size();
             ++instruction_index) {
            instruction_by_address_.emplace(program_.instructions[instruction_index].address, instruction_index);
        }
        for (auto& process : processes_) {
            if (selected_process_id_.empty())
                selected_process_id_ = process.id;
            for (auto& mapping : process.memory) {
                if (mapping.initialized.empty())
                    mapping.initialized.assign(mapping.bytes.size(), true);
                if (mapping.name.empty())
                    mapping.name = "anonymous";
                memory_bytes_ += mapping.bytes.size();
            }
            for (auto& thread : process.threads) {
                if (selected_thread_id_.empty() && process.id == selected_process_id_)
                    selected_thread_id_ = thread.id;
                cursor_by_thread_.emplace(std::pair{process.id, thread.id}, Cursor{});
                for (auto& reg : thread.registers)
                    if (reg.storage_space.empty())
                        reg.storage_space = "register";
            }
        }
        initialize_behaviors();
    }

    /// Releases the operation behavior table owned by this session.
    ~PcodeSession() override = default;

    /// Checks that the copied program and process/thread state satisfy session invariants.
    /// @return Success or the first invalid program/state diagnostic.
    [[nodiscard]] core::Result<void> validate() const {
        const std::scoped_lock lock(mutex_);
        return validate_locked();
    }

    /// Returns a copy of the immutable operation stream for debugger adapters and provenance views.
    /// @return Ordered grouped program values or a structured session error.
    [[nodiscard]] core::Result<contracts::VmProgram> program() const override {
        const std::scoped_lock lock(mutex_);
        return program_;
    }

    /// Returns the current instruction and operation cursor for the selected process/thread.
    /// @return Current cursor or a structured error when no process/thread is available.
    [[nodiscard]] core::Result<contracts::VmExecutionPosition> position() const override {
        const std::scoped_lock lock(mutex_);
        if (selected_process_id_.empty() || selected_thread_id_.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                    "The virtual machine has no selected process and thread"));
        return position_locked();
    }

    /// Returns a copied view of every process, mapping, thread, and register in the session.
    /// @return Session-owned process state that callers may inspect without mutating the machine.
    [[nodiscard]] core::Result<std::vector<contracts::VmProcessState>> processes() const override {
        const std::scoped_lock lock(mutex_);
        return processes_;
    }

    /// Selects a process and keeps the previous thread when it belongs to the new selection.
    /// @param process_id Stable machine-local process identity to select.
    /// @return Success when the process exists, otherwise an invalid-argument diagnostic.
    [[nodiscard]] core::Result<void> select_process(std::string_view process_id) override {
        const std::scoped_lock lock(mutex_);
        const auto process = find_process_locked(process_id);
        if (process == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "The requested virtual-machine process does not exist"));
        selected_process_id_ = process->id;
        if (find_thread_locked(selected_process_id_, selected_thread_id_) == nullptr)
            selected_thread_id_ = process->threads.empty() ? std::string{} : process->threads.front().id;
        return {};
    }

    /// Selects a thread in the current process.
    /// @param thread_id Stable machine-local thread identity to select.
    /// @return Success when the thread exists, otherwise an invalid-argument diagnostic.
    [[nodiscard]] core::Result<void> select_thread(std::string_view thread_id) override {
        const std::scoped_lock lock(mutex_);
        if (find_thread_locked(selected_process_id_, thread_id) == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "The requested thread is not part of the selected process"));
        selected_thread_id_ = thread_id;
        return {};
    }

    /// Reads one named register from the selected or explicitly requested thread.
    /// @param name Stable register name supplied by the machine program or snapshot adapter.
    /// @param thread_id Optional thread identity; empty selects the current thread.
    /// @return The complete raw register byte sequence.
    [[nodiscard]] core::Result<std::vector<std::uint8_t>>
    read_register(std::string_view name, std::optional<std::string_view> thread_id = std::nullopt) const override {
        const std::scoped_lock lock(mutex_);
        const auto* thread = find_thread_locked(selected_process_id_, thread_id.value_or(selected_thread_id_));
        if (thread == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "The requested register thread does not exist"));
        const auto found = std::ranges::find_if(thread->registers, [&](const auto& reg) { return reg.name == name; });
        if (found == thread->registers.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The requested register is not initialized"));
        return found->bytes;
    }

    /// Writes one named register in the selected or explicitly requested thread.
    /// @param name Stable register name supplied by the machine program or snapshot adapter.
    /// @param value Replacement bytes; their width must match the register's existing width.
    /// @param thread_id Optional thread identity; empty selects the current thread.
    /// @return Success or a structured identity/width diagnostic.
    [[nodiscard]] core::Result<void>
    write_register(std::string_view name, std::span<const std::uint8_t> value,
                   std::optional<std::string_view> thread_id = std::nullopt) override {
        const std::scoped_lock lock(mutex_);
        auto* thread = find_thread_locked(selected_process_id_, thread_id.value_or(selected_thread_id_));
        if (thread == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "The requested register thread does not exist"));
        const auto found = std::ranges::find_if(thread->registers, [&](const auto& reg) { return reg.name == name; });
        if (found == thread->registers.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The requested register is not initialized"));
        if (found->bytes.size() != value.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "The supplied register value has the wrong width"));
        found->bytes.assign(value.begin(), value.end());
        return {};
    }

    /// Reads mapped or undefined process bytes and reports undefined reads through the observer.
    /// @param address First byte requested from the selected process.
    /// @param size Number of bytes to inspect, bounded by the session memory limit.
    /// @return Zero-filled bytes and a mask indicating which bytes were initialized.
    [[nodiscard]] core::Result<contracts::VmMemoryInspection> read_memory(Address address,
                                                                          std::size_t size) const override {
        const std::scoped_lock lock(mutex_);
        return read_memory_locked(address, size, true);
    }

    /// Writes a byte sequence into an existing writable mapping of the selected process.
    /// @param address First process byte to modify.
    /// @param value Bytes to copy into the mapping.
    /// @return Success or a mapped-memory, permission, or range diagnostic.
    [[nodiscard]] core::Result<void> write_memory(Address address,
                                                  std::span<const std::uint8_t> value) override {
        const std::scoped_lock lock(mutex_);
        return write_memory_locked(address, value, true);
    }

    /// Continues execution until the program stops, a breakpoint is reached, or a budget is exhausted.
    /// @param context Operation identity and cooperative cancellation signal for this run.
    /// @return Stop reason and operation count for the run request.
    [[nodiscard]] core::Result<contracts::VmStopReason> continue_execution(
        contracts::OperationContext context) override {
        telemetry::Span span{"pcode_emulator.run", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pcode_emulator"};
        const std::scoped_lock lock(mutex_);
        auto result = execute_locked(std::nullopt, contracts::VmStepAction::into, context, false);
        if (!result) {
            span.fail(result.error(), "execution");
            return result;
        }
        span.attribute("recode.pcode_emulator.operations", static_cast<std::int64_t>(result->operations_executed));
        span.result(stop_kind_name(result->kind));
        return result;
    }

    /// Advances the selected thread to one operation, instruction, source-line, call, or return boundary.
    /// @param granularity Operation, original-instruction, or source-line boundary for the stop.
    /// @param action Whether the step enters, skips, or exits guest calls.
    /// @param context Operation identity and cooperative cancellation signal for this step.
    /// @return Stop reason and operation count for the step request.
    [[nodiscard]] core::Result<contracts::VmStopReason> step(contracts::VmStepGranularity granularity,
                                                              contracts::VmStepAction action,
                                                              contracts::OperationContext context) override {
        telemetry::Span span{"pcode_emulator.step", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "pcode_emulator"};
        span.attribute("recode.pcode_emulator.step.granularity", granularity_name(granularity));
        span.attribute("recode.pcode_emulator.step.action", action_name(action));
        const std::scoped_lock lock(mutex_);
        auto result = execute_locked(granularity, action, context, true);
        if (!result) {
            span.fail(result.error(), "execution");
            return result;
        }
        span.attribute("recode.pcode_emulator.operations", static_cast<std::int64_t>(result->operations_executed));
        span.result(stop_kind_name(result->kind));
        return result;
    }

    /// Requests cooperative interruption at the next P-Code operation boundary.
    /// @return Success after the atomic pause flag is set.
    [[nodiscard]] core::Result<void> pause() override {
        pause_requested_.store(true, std::memory_order_release);
        return {};
    }

    /// Terminates the session and prevents later execution from mutating process state.
    /// @return Success after the terminal flag is set.
    [[nodiscard]] core::Result<void> terminate() override {
        terminated_.store(true, std::memory_order_release);
        return {};
    }

    /// Installs a named call hook that replaces calls at one address or at any call site.
    /// @param hook Hook identity and callback to invoke before entering a guest call target.
    /// @return Success or a validation/conflict diagnostic.
    [[nodiscard]] core::Result<void> add_call_hook(contracts::VmCallHook hook) override {
        if (hook.name.empty() || !hook.invoke)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A call hook requires a name and callback"));
        const std::scoped_lock lock(mutex_);
        const auto duplicate = std::ranges::find_if(call_hooks_, [&](const auto& current) {
            return current.call_site == hook.call_site && current.name == hook.name;
        });
        if (duplicate != call_hooks_.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "A call hook with the same site and name is already installed"));
        call_hooks_.push_back(std::move(hook));
        return {};
    }

    /// Removes every instruction breakpoint owned by the selected session.
    /// @return Success after the breakpoint set is empty.
    [[nodiscard]] core::Result<void> clear_breakpoints() override {
        const std::scoped_lock lock(mutex_);
        breakpoints_.clear();
        return {};
    }

    /// Installs an instruction breakpoint at a known original-instruction boundary.
    /// @param address Address that must match a program instruction group.
    /// @return Success or an invalid-address diagnostic.
    [[nodiscard]] core::Result<void> add_breakpoint(Address address) override {
        const std::scoped_lock lock(mutex_);
        if (!instruction_by_address_.contains(address))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "The breakpoint address is not in the virtual-machine program"));
        breakpoints_.insert(address);
        return {};
    }

    /// Removes one instruction breakpoint by original instruction address.
    /// @param address Address of the breakpoint to remove.
    /// @return Success when the breakpoint existed, otherwise an invalid-argument diagnostic.
    [[nodiscard]] core::Result<void> remove_breakpoint(Address address) override {
        const std::scoped_lock lock(mutex_);
        if (breakpoints_.erase(address) == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "The requested virtual-machine breakpoint does not exist"));
        return {};
    }

    /// Installs a watchpoint over a non-empty process-memory range.
    /// @param watchpoint Range and access type to observe.
    /// @return Success or an invalid-range diagnostic.
    [[nodiscard]] core::Result<void> add_watchpoint(contracts::VmWatchpoint watchpoint) override {
        if (watchpoint.size == 0U ||
            watchpoint.size > std::numeric_limits<std::uint64_t>::max() - watchpoint.start.offset)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A watchpoint must have a non-empty, non-overflowing range"));
        const std::scoped_lock lock(mutex_);
        watchpoints_.push_back(std::move(watchpoint));
        return {};
    }

    /// Removes one watchpoint whose start address matches exactly.
    /// @param address First byte of the watchpoint to remove.
    /// @return Success when a watchpoint was removed, otherwise an invalid-argument diagnostic.
    [[nodiscard]] core::Result<void> remove_watchpoint(Address address) override {
        const std::scoped_lock lock(mutex_);
        const auto found = std::ranges::find_if(watchpoints_, [&](const auto& item) { return item.start == address; });
        if (found == watchpoints_.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "The requested virtual-machine watchpoint does not exist"));
        watchpoints_.erase(found);
        return {};
    }

private:
    /// Keeps the next instruction and operation for one process/thread pair.
    struct Cursor final {
        /// Index of the original instruction group containing the next operation.
        std::size_t instruction_index{};
        /// Zero-based operation index inside the current group.
        std::size_t operation_index{};
        /// Whether this thread's program has reached its end.
        bool completed{};
    };

    /// Validates the user-supplied program and initial state before execution starts.
    /// @return Success when addresses, mappings, process identities, and threads are consistent.
    [[nodiscard]] core::Result<void> validate_locked() const {
        if (program_.instructions.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "The P-Code program contains no instruction groups"));
        if (processes_.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "The virtual machine requires at least one process"));
        if (limits_.maximum_operations == 0U || limits_.maximum_call_depth == 0U ||
            limits_.maximum_memory_bytes == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Virtual-machine execution limits must be greater than zero"));
        if (memory_bytes_ > limits_.maximum_memory_bytes)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Initial process mappings exceed the configured memory limit"));
        std::set<Address> instruction_addresses;
        for (const auto& group : program_.instructions) {
            if (group.operations.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Every instruction group must contain at least one operation"));
            if (!instruction_addresses.insert(group.address).second)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Two instruction groups use the same address"));
        }
        std::set<std::string> process_ids;
        for (const auto& process : processes_) {
            if (process.id.empty() || !process_ids.insert(process.id).second)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Process identities must be non-empty and unique"));
            if (process.threads.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Each virtual-machine process requires at least one thread"));
            std::set<std::string> thread_ids;
            for (const auto& thread : process.threads)
                if (thread.id.empty() || !thread_ids.insert(thread.id).second)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "Thread identities must be non-empty and unique"));
            for (const auto& mapping : process.memory) {
                if (!mapping.initialized.empty() && mapping.initialized.size() != mapping.bytes.size())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "A memory initialization mask must match its mapping"));
                if (mapping.bytes.size() >
                    std::numeric_limits<std::uint64_t>::max() - mapping.start.offset)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "A process memory mapping overflows its address space"));
            }
        }
        return {};
    }

    /// Initializes the imported scalar behavior table once for this isolated session.
    void initialize_behaviors() {
        std::vector<ghidra::OpBehavior*> raw_behaviors;
        ghidra::OpBehavior::registerInstructions(raw_behaviors, nullptr);
        behaviors_.reserve(raw_behaviors.size());
        for (auto* behavior : raw_behaviors)
            behaviors_.emplace_back(behavior);
    }

    /// Returns an immutable process by its stable session identity.
    /// @param process_id Identity of the requested process.
    /// @return Borrowed process pointer or null when no process matches.
    [[nodiscard]] const contracts::VmProcessState* find_process_locked(std::string_view process_id) const {
        const auto found = std::ranges::find_if(processes_, [&](const auto& process) {
            return process.id == process_id;
        });
        return found == processes_.end() ? nullptr : &*found;
    }

    /// Returns a mutable process by its stable session identity.
    /// @param process_id Identity of the requested process.
    /// @return Borrowed process pointer or null when no process matches.
    [[nodiscard]] contracts::VmProcessState* find_process_locked(std::string_view process_id) {
        return const_cast<contracts::VmProcessState*>(
            std::as_const(*this).find_process_locked(process_id));
    }

    /// Returns an immutable thread from one selected process.
    /// @param process_id Identity of the owning process.
    /// @param thread_id Identity of the requested thread.
    /// @return Borrowed thread pointer or null when no thread matches.
    [[nodiscard]] const contracts::VmThreadState* find_thread_locked(std::string_view process_id,
                                                                     std::string_view thread_id) const {
        const auto* process = find_process_locked(process_id);
        if (process == nullptr)
            return nullptr;
        const auto found =
            std::ranges::find_if(process->threads, [&](const auto& thread) { return thread.id == thread_id; });
        return found == process->threads.end() ? nullptr : &*found;
    }

    /// Returns a mutable thread from one selected process.
    /// @param process_id Identity of the owning process.
    /// @param thread_id Identity of the requested thread.
    /// @return Borrowed thread pointer or null when no thread matches.
    [[nodiscard]] contracts::VmThreadState* find_thread_locked(std::string_view process_id,
                                                               std::string_view thread_id) {
        const auto* thread = std::as_const(*this).find_thread_locked(process_id, thread_id);
        return const_cast<contracts::VmThreadState*>(thread);
    }

    /// Returns the selected thread's mutable execution cursor.
    /// @return Cursor record for the currently selected process and thread.
    [[nodiscard]] Cursor& current_cursor_locked() {
        return cursor_by_thread_.at(std::pair{selected_process_id_, selected_thread_id_});
    }

    /// Builds an engine-neutral position from the selected cursor.
    /// @return Address, operation index, source location, and completion state at the current boundary.
    [[nodiscard]] contracts::VmExecutionPosition position_locked() const {
        const auto found = cursor_by_thread_.find(std::pair{selected_process_id_, selected_thread_id_});
        if (found == cursor_by_thread_.end() || found->second.completed ||
            found->second.instruction_index >= program_.instructions.size()) {
            const auto last = program_.instructions.empty() ? Address{} : program_.instructions.back().address;
            return contracts::VmExecutionPosition{selected_process_id_, selected_thread_id_, last, 0U, std::nullopt,
                                                  true};
        }
        const auto& group = program_.instructions[found->second.instruction_index];
        return contracts::VmExecutionPosition{selected_process_id_, selected_thread_id_, group.address,
                                              found->second.operation_index, group.source, false};
    }

    /// Resolves the current instruction group or returns null when the cursor has completed.
    /// @return Borrowed group containing the next operation.
    [[nodiscard]] const contracts::VmInstructionGroup* current_group_locked() const {
        const auto position = position_locked();
        if (position.completed)
            return nullptr;
        const auto found = instruction_by_address_.find(position.instruction);
        return found == instruction_by_address_.end() ? nullptr : &program_.instructions[found->second];
    }

    /// Resolves the selected thread's active call stack.
    /// @return Mutable stack owned by the selected thread, or an empty stand-in for an invalid selection.
    [[nodiscard]] std::vector<contracts::VmCallFrame>* current_call_stack_locked() {
        auto* thread = find_thread_locked(selected_process_id_, selected_thread_id_);
        return thread == nullptr ? nullptr : &thread->call_stack;
    }

    /// Emits one bounded observer event while isolating callback failures from machine execution.
    /// @param event Observation describing the current operation or state transition.
    void emit_locked(contracts::VmExecutionEvent event) const noexcept {
        if (!observer_)
            return;
        try {
            observer_(event);
        } catch (const std::exception& error) {
            telemetry::log(telemetry::Severity::warning, "pcode_emulator",
                           "A virtual-machine observer failed; execution continues",
                           std::array{telemetry::Field{"recode.vm.observer_error_type", "std.exception"},
                                      telemetry::Field{"recode.vm.observer_error", error.what()}});
        } catch (...) {
            telemetry::log(telemetry::Severity::warning, "pcode_emulator",
                           "A virtual-machine observer failed with a non-standard exception");
        }
    }

    /// Emits one diagnostic warning without exceeding the session's retention budget.
    /// @param message Sanitized warning that contains no raw register or binary payload.
    /// @param address Optional guest address associated with the warning.
    /// @param size Number of bytes affected by the warning.
    void warn_locked(std::string message, std::optional<Address> address = std::nullopt,
                     std::size_t size = 0U) const {
        if (diagnostics_emitted_ >= limits_.maximum_diagnostics)
            return;
        ++diagnostics_emitted_;
        emit_locked(contracts::VmExecutionEvent{contracts::VmExecutionEventKind::warning, position_locked(),
                                                address, size, std::move(message)});
        telemetry::log(telemetry::Severity::warning, "pcode_emulator", "Virtual-machine execution warning",
                       std::array{telemetry::Field{"recode.vm.warning_count",
                                                   static_cast<std::int64_t>(diagnostics_emitted_)},
                                  telemetry::Field{"recode.vm.instruction",
                                                   core::format_address(position_locked().instruction)},
                                  telemetry::Field{"recode.vm.operation_index",
                                                   static_cast<std::int64_t>(position_locked().operation_index)}});
    }

    /// Reads one bounded memory range while preserving uninitialized-byte metadata.
    /// @param address First byte requested from the selected process.
    /// @param size Number of bytes to read.
    /// @param observe Whether to publish read and undefined-byte events to the observer.
    /// @return Zero-filled bytes and initialization mask, or a permission/size diagnostic.
    [[nodiscard]] core::Result<contracts::VmMemoryInspection> read_memory_locked(Address address, std::size_t size,
                                                                                 bool observe) const {
        if (size > limits_.maximum_memory_bytes)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A memory read exceeds the configured session limit"));
        contracts::VmMemoryInspection result{address, std::vector<std::uint8_t>(size, 0U),
                                             std::vector<bool>(size, false), 0U};
        const auto* process = find_process_locked(selected_process_id_);
        if (process == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The selected virtual-machine process is unavailable"));
        std::size_t undefined{};
        for (std::size_t index = 0; index < size; ++index) {
            if (index > std::numeric_limits<std::uint64_t>::max() - address.offset)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "A memory read overflows its address space"));
            const auto offset = address.offset + index;
            const auto mapping = std::ranges::find_if(process->memory, [&](const auto& candidate) {
                return candidate.start.space == address.space && offset >= candidate.start.offset &&
                       offset - candidate.start.offset < candidate.bytes.size();
            });
            if (mapping == process->memory.end()) {
                ++undefined;
                continue;
            }
            if (!mapping->readable)
                return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                         "The requested process mapping is not readable"));
            const auto mapping_index = static_cast<std::size_t>(offset - mapping->start.offset);
            ++result.mapped_size;
            result.initialized[index] = mapping->initialized[mapping_index];
            if (result.initialized[index])
                result.bytes[index] = mapping->bytes[mapping_index];
            else
                ++undefined;
        }
        if (observe) {
            emit_locked(contracts::VmExecutionEvent{contracts::VmExecutionEventKind::memory_read, position_locked(),
                                                    address, size, {}});
            if (undefined != 0U)
                warn_locked("Undefined process memory was read as zero", address, undefined);
        }
        return result;
    }

    /// Validates every byte of a write before mutating any process mapping.
    /// @param address First process byte to modify.
    /// @param value Bytes to write.
    /// @return Success when the complete range exists in writable mappings.
    [[nodiscard]] core::Result<void> validate_memory_write_locked(Address address,
                                                                  std::span<const std::uint8_t> value) const {
        const auto* process = find_process_locked(selected_process_id_);
        if (process == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The selected virtual-machine process is unavailable"));
        for (std::size_t index = 0; index < value.size(); ++index) {
            if (index > std::numeric_limits<std::uint64_t>::max() - address.offset)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "A memory write overflows its address space"));
            const auto offset = address.offset + index;
            const auto mapping = std::ranges::find_if(process->memory, [&](const auto& candidate) {
                return candidate.start.space == address.space && offset >= candidate.start.offset &&
                       offset - candidate.start.offset < candidate.bytes.size();
            });
            if (mapping == process->memory.end() || !mapping->writable)
                return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                         "The memory write is outside a writable process mapping"));
        }
        return {};
    }

    /// Writes one complete range and reports any matching watchpoint after the bytes are committed.
    /// @param address First process byte to modify.
    /// @param value Bytes to write.
    /// @param observe Whether to publish a memory-written event.
    /// @return Success or a validation diagnostic.
    [[nodiscard]] core::Result<void> write_memory_locked(Address address, std::span<const std::uint8_t> value,
                                                         bool observe) {
        const auto validated = validate_memory_write_locked(address, value);
        if (!validated)
            return validated;
        auto* process = find_process_locked(selected_process_id_);
        for (std::size_t index = 0; index < value.size(); ++index) {
            const auto offset = address.offset + index;
            const auto mapping = std::ranges::find_if(process->memory, [&](const auto& candidate) {
                return candidate.start.space == address.space && offset >= candidate.start.offset &&
                       offset - candidate.start.offset < candidate.bytes.size();
            });
            const auto mapping_index = static_cast<std::size_t>(offset - mapping->start.offset);
            mapping->bytes[mapping_index] = value[index];
            mapping->initialized[mapping_index] = true;
        }
        if (observe)
            emit_locked(contracts::VmExecutionEvent{contracts::VmExecutionEventKind::memory_written,
                                                    position_locked(), address, value.size(), {}});
        if (observe && watchpoint_matches_locked(address, value.size(), contracts::VmWatchpointAccess::write))
            watchpoint_hit_ = true;
        return {};
    }

    /// Determines whether one access overlaps a watchpoint with a compatible access mode.
    /// @param address First byte accessed by the operation.
    /// @param size Number of accessed bytes.
    /// @param access Access mode requested by the operation.
    /// @return True when at least one installed watchpoint should stop execution.
    [[nodiscard]] bool watchpoint_matches_locked(Address address, std::size_t size,
                                                 contracts::VmWatchpointAccess access) const {
        if (size == 0U)
            return false;
        const auto end = address.offset + size;
        return std::ranges::any_of(watchpoints_, [&](const auto& watchpoint) {
            const auto watch_end = watchpoint.start.offset + watchpoint.size;
            const bool access_matches =
                watchpoint.access == contracts::VmWatchpointAccess::read_write || watchpoint.access == access ||
                access == contracts::VmWatchpointAccess::read_write;
            return access_matches && watchpoint.start.space == address.space &&
                   address.offset < watch_end && watchpoint.start.offset < end;
        });
    }

    /// Reads one engine-defined operand into an exact-width byte vector.
    /// @param operand Generic location or immediate value to resolve.
    /// @return Operand bytes, with missing temporaries initialized to zero.
    [[nodiscard]] core::Result<std::vector<std::uint8_t>> read_operand_locked(const contracts::VmOperand& operand) {
        if (operand.size == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A P-Code operand has zero width"));
        if (operand.kind == contracts::VmOperandKind::immediate) {
            if (operand.immediate.size() != operand.size)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "An immediate operand's bytes do not match its width"));
            return operand.immediate;
        }
        if (operand.kind == contracts::VmOperandKind::temporary) {
            const auto key = temporary_key_locked(operand);
            const auto found = temporaries_.find(key);
            return found == temporaries_.end() ? std::vector<std::uint8_t>(operand.size, 0U) : found->second;
        }
        if (operand.kind == contracts::VmOperandKind::register_value)
            return read_register_location_locked(operand.space, operand.offset, operand.size);
        auto memory = read_memory_locked(Address{core::AddressSpaceId{operand.space}, operand.offset}, operand.size,
                                         true);
        if (!memory)
            return std::unexpected(memory.error());
        return std::move(memory->bytes);
    }

    /// Writes one P-Code output location after its operation has completed.
    /// @param operand Destination whose width and storage kind define the write.
    /// @param value Bytes to store; the destination width must match exactly.
    /// @return Success or a register/memory range diagnostic.
    [[nodiscard]] core::Result<void> write_operand_locked(const contracts::VmOperand& operand,
                                                          std::span<const std::uint8_t> value) {
        if (operand.size != value.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "An operation output width does not match its result"));
        if (operand.kind == contracts::VmOperandKind::immediate)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "P-Code cannot write to an immediate value"));
        if (operand.kind == contracts::VmOperandKind::temporary) {
            temporaries_[temporary_key_locked(operand)] = {value.begin(), value.end()};
            return {};
        }
        if (operand.kind == contracts::VmOperandKind::register_value)
            return write_register_location_locked(operand.space, operand.offset, value);
        return write_memory_locked(Address{core::AddressSpaceId{operand.space}, operand.offset}, value, true);
    }

    /// Reads a subrange of a named register bank using the widest initialized register that contains it.
    /// @param space Register-bank address-space name carried by the operation.
    /// @param offset First register-bank byte requested.
    /// @param size Number of bytes requested.
    /// @return Exact-width register bytes or an unavailable-register diagnostic.
    [[nodiscard]] core::Result<std::vector<std::uint8_t>> read_register_location_locked(std::string_view space,
                                                                                       std::uint64_t offset,
                                                                                       std::uint32_t size) const {
        const auto* thread = find_thread_locked(selected_process_id_, selected_thread_id_);
        if (thread == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The selected register thread is unavailable"));
        const contracts::VmRegisterValue* best = nullptr;
        for (const auto& reg : thread->registers) {
            const auto bank = reg.storage_space.empty() ? std::string_view{"register"} : std::string_view{reg.storage_space};
            if (bank != space || offset < reg.storage_offset)
                continue;
            const auto displacement = offset - reg.storage_offset;
            if (displacement > reg.bytes.size() || size > reg.bytes.size() - displacement)
                continue;
            if (best == nullptr || reg.bytes.size() < best->bytes.size())
                best = &reg;
        }
        if (best == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "A P-Code register location was not initialized"));
        const auto start = static_cast<std::size_t>(offset - best->storage_offset);
        return std::vector<std::uint8_t>(best->bytes.begin() + static_cast<std::ptrdiff_t>(start),
                                         best->bytes.begin() + static_cast<std::ptrdiff_t>(start + size));
    }

    /// Writes a subrange of the selected thread's register bank and keeps overlapping aliases coherent.
    /// @param space Register-bank address-space name carried by the operation.
    /// @param offset First register-bank byte modified.
    /// @param value Replacement bytes.
    /// @return Success when at least one initialized register contains the complete range.
    [[nodiscard]] core::Result<void> write_register_location_locked(std::string_view space, std::uint64_t offset,
                                                                    std::span<const std::uint8_t> value) {
        auto* thread = find_thread_locked(selected_process_id_, selected_thread_id_);
        if (thread == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The selected register thread is unavailable"));
        bool written{};
        for (auto& reg : thread->registers) {
            const auto bank = reg.storage_space.empty() ? std::string_view{"register"} : std::string_view{reg.storage_space};
            if (bank != space || offset < reg.storage_offset)
                continue;
            const auto displacement = offset - reg.storage_offset;
            if (displacement > reg.bytes.size() || value.size() > reg.bytes.size() - displacement)
                continue;
            const auto start = static_cast<std::size_t>(displacement);
            std::ranges::copy(value, reg.bytes.begin() + static_cast<std::ptrdiff_t>(start));
            written = true;
        }
        if (!written)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "A P-Code register output was not initialized"));
        return {};
    }

    /// Produces a stable composite key for one thread-owned temporary location.
    /// @param operand Temporary location whose process/thread/address identity is encoded.
    /// @return Opaque key used only inside this session.
    [[nodiscard]] std::string temporary_key_locked(const contracts::VmOperand& operand) const {
        return selected_process_id_ + '\0' + selected_thread_id_ + '\0' + operand.space + '\0' +
               std::to_string(operand.offset) + ':' + std::to_string(operand.size);
    }

    /// Decodes one little-endian value no wider than the imported scalar evaluator.
    /// @param bytes Operand bytes to convert.
    /// @return Unsigned scalar value, or an unsupported-width diagnostic.
    [[nodiscard]] static core::Result<std::uint64_t> decode_scalar(std::span<const std::uint8_t> bytes) {
        if (bytes.empty() || bytes.size() > sizeof(std::uint64_t))
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "The imported P-Code scalar evaluator supports widths from one "
                                                     "through eight bytes"));
        std::uint64_t value{};
        for (std::size_t index = 0; index < bytes.size(); ++index)
            value |= static_cast<std::uint64_t>(bytes[index]) << (index * 8U);
        return value;
    }

    /// Encodes an unsigned scalar into a little-endian value of the requested width.
    /// @param value Scalar result returned by the native behavior.
    /// @param width Exact output width in bytes.
    /// @return Encoded bytes or an unsupported-width diagnostic.
    [[nodiscard]] static core::Result<std::vector<std::uint8_t>> encode_scalar(std::uint64_t value,
                                                                               std::uint32_t width) {
        if (width == 0U || width > sizeof(std::uint64_t))
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "The imported P-Code scalar evaluator supports widths from one "
                                                     "through eight bytes"));
        std::vector<std::uint8_t> bytes(width);
        for (std::size_t index = 0; index < width; ++index)
            bytes[index] = static_cast<std::uint8_t>(value >> (index * 8U));
        return bytes;
    }

    /// Parses the stable decimal opcode spelling emitted by the Low-P-Code adapter.
    /// @param operation Engine-defined operation whose opcode names an imported P-Code value.
    /// @return Numeric opcode or an unsupported-operation diagnostic.
    [[nodiscard]] static core::Result<std::uint16_t> parse_opcode(const contracts::VmOperation& operation) {
        std::uint16_t opcode{};
        const auto parsed = std::from_chars(operation.opcode.data(),
                                            operation.opcode.data() + operation.opcode.size(), opcode);
        if (parsed.ec != std::errc{} || parsed.ptr != operation.opcode.data() + operation.opcode.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "The P-Code operation has an unknown opcode spelling"));
        return opcode;
    }

    /// Advances the selected operation cursor to the following operation or instruction.
    void advance_locked() {
        auto& cursor = current_cursor_locked();
        if (cursor.completed)
            return;
        const auto& group = program_.instructions[cursor.instruction_index];
        if (cursor.operation_index + 1U < group.operations.size()) {
            ++cursor.operation_index;
            return;
        }
        ++cursor.instruction_index;
        cursor.operation_index = 0U;
        cursor.completed = cursor.instruction_index >= program_.instructions.size();
    }

    /// Selects a target original-instruction boundary for a branch or call return.
    /// @param target Program address encoded by the branch operation.
    /// @return Success when the target exists or equals the sequential program end.
    [[nodiscard]] core::Result<void> set_cursor_address_locked(Address target) {
        const auto found = instruction_by_address_.find(target);
        if (found != instruction_by_address_.end()) {
            auto& cursor = current_cursor_locked();
            cursor.instruction_index = found->second;
            cursor.operation_index = 0U;
            cursor.completed = false;
            return {};
        }
        if (!program_.instructions.empty()) {
            const auto& last = program_.instructions.back();
            const auto end = last.address.add(last.bytes.size());
            if (end && *end == target) {
                auto& cursor = current_cursor_locked();
                cursor.instruction_index = program_.instructions.size();
                cursor.operation_index = 0U;
                cursor.completed = true;
                return {};
            }
        }
        // Stop when a branch or return escapes the imported body instead of silently skipping unknown instructions.
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported,
            std::format("P-Code control-flow target 0x{:X} is outside the loaded program", target.offset)));
    }

    /// Reads an operation operand as an unsigned scalar without accepting wider inputs.
    /// @param operand Generic operation value to resolve.
    /// @return Numeric scalar value or the operand/read error.
    [[nodiscard]] core::Result<std::uint64_t> read_scalar_locked(const contracts::VmOperand& operand) {
        auto bytes = read_operand_locked(operand);
        if (!bytes)
            return std::unexpected(bytes.error());
        return decode_scalar(*bytes);
    }

    /// Resolves a target operand as a program address without reading direct code-space locations as data.
    /// @param operand Immediate, register, temporary, or address-space location carrying the target.
    /// @param direct_location True when a direct P-Code transfer encodes its target as a code-space location.
    /// @return Address in the same space used by program instruction groups.
    [[nodiscard]] core::Result<Address> read_target_locked(const contracts::VmOperand& operand,
                                                           bool direct_location = false) {
        // Sleigh represents direct BRANCH, CBRANCH, and CALL targets as code-space varnodes; their offsets are
        // destinations, while the same memory-shaped operand on an indirect transfer must still be dereferenced.
        if (direct_location && operand.kind == contracts::VmOperandKind::memory)
            return Address{core::AddressSpaceId{operand.space}, operand.offset};
        auto offset = read_scalar_locked(operand);
        if (!offset)
            return std::unexpected(offset.error());
        return Address{program_.instructions.front().address.space, *offset};
    }

    /// Executes one operation and updates its process/thread cursor only after a successful result.
    /// @param context Cancellation source observed before and after the operation.
    /// @return Success when the operation completed or a structured semantic/memory error.
    [[nodiscard]] core::Result<void> execute_operation_locked(const contracts::OperationContext& context) {
        if (terminated_.load(std::memory_order_acquire))
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                     "The virtual-machine session has been terminated"));
        if (context.cancellation.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Virtual-machine execution was cancelled"));
        const auto position = position_locked();
        const auto* group = current_group_locked();
        if (position.completed || group == nullptr)
            return {};
        const auto& operation = group->operations.at(position.operation_index);
        emit_locked(contracts::VmExecutionEvent{contracts::VmExecutionEventKind::operation_started, position,
                                                std::nullopt, 0U, operation.opcode});
        const auto parsed_opcode = parse_opcode(operation);
        if (!parsed_opcode)
            return std::unexpected(parsed_opcode.error());
        const auto opcode = static_cast<core::PcodeOpcode>(*parsed_opcode);
        bool control_transferred{};
        core::Result<void> result;

        // LOAD and STORE use an explicit operation address space and a pointer value; the space selector carried
        // by native P-Code is metadata, so the adapter removes it from the generic operand list.
        if (opcode == core::PcodeOpcode::load) {
            if (!operation.output || operation.inputs.size() != 1U || !operation.address_space)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "LOAD requires one pointer, an output, and an address space"));
            auto pointer = read_scalar_locked(operation.inputs.front());
            if (!pointer)
                return std::unexpected(pointer.error());
            auto memory = read_memory_locked(
                Address{core::AddressSpaceId{*operation.address_space}, *pointer}, operation.output->size, true);
            if (!memory)
                return std::unexpected(memory.error());
            result = write_operand_locked(*operation.output, memory->bytes);
            control_transferred = false;
        } else if (opcode == core::PcodeOpcode::store) {
            if (operation.inputs.size() != 2U || !operation.address_space)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "STORE requires a pointer, value, and address space"));
            auto pointer = read_scalar_locked(operation.inputs[0]);
            if (!pointer)
                return std::unexpected(pointer.error());
            auto value = read_operand_locked(operation.inputs[1]);
            if (!value)
                return std::unexpected(value.error());
            result = write_memory_locked(
                Address{core::AddressSpaceId{*operation.address_space}, *pointer}, *value, true);
            control_transferred = false;
        } else if (opcode == core::PcodeOpcode::branch || opcode == core::PcodeOpcode::branch_ind) {
            if (operation.inputs.size() != 1U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "BRANCH requires exactly one target operand"));
            auto target = read_target_locked(operation.inputs.front(), opcode == core::PcodeOpcode::branch);
            if (!target)
                return std::unexpected(target.error());
            result = set_cursor_address_locked(*target);
            if (!result)
                return result;
            emit_locked(contracts::VmExecutionEvent{contracts::VmExecutionEventKind::branch, position, *target, 0U,
                                                    "unconditional"});
            control_transferred = true;
        } else if (opcode == core::PcodeOpcode::cbranch) {
            if (operation.inputs.size() != 2U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "CBRANCH requires a target and a condition"));
            auto condition = read_scalar_locked(operation.inputs[1]);
            if (!condition)
                return std::unexpected(condition.error());
            if (*condition != 0U) {
                auto target = read_target_locked(operation.inputs[0], true);
                if (!target)
                    return std::unexpected(target.error());
                result = set_cursor_address_locked(*target);
                if (!result)
                    return result;
                emit_locked(contracts::VmExecutionEvent{contracts::VmExecutionEventKind::branch, position, *target,
                                                        0U, "taken"});
                control_transferred = true;
            } else {
                emit_locked(contracts::VmExecutionEvent{contracts::VmExecutionEventKind::branch, position,
                                                        std::nullopt, 0U, "not_taken"});
            }
        } else if (opcode == core::PcodeOpcode::call || opcode == core::PcodeOpcode::call_ind) {
            result = execute_call_locked(operation, position, opcode == core::PcodeOpcode::call);
            if (!result)
                return result;
            control_transferred = true;
        } else if (opcode == core::PcodeOpcode::return_op) {
            auto* call_stack = current_call_stack_locked();
            if (call_stack == nullptr)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "The selected call stack is unavailable"));
            if (call_stack->empty()) {
                auto& cursor = current_cursor_locked();
                cursor.completed = true;
                emit_locked(contracts::VmExecutionEvent{contracts::VmExecutionEventKind::completed, position,
                                                        std::nullopt, 0U, "top_level_return"});
            } else {
                const auto frame = call_stack->back();
                call_stack->pop_back();
                result = set_cursor_address_locked(frame.return_address);
                if (!result)
                    return result;
                control_transferred = true;
            }
        } else {
            result = execute_scalar_locked(operation, opcode);
            if (!result)
                return result;
        }

        if (!result)
            return result;
        if (!control_transferred)
            advance_locked();
        if (context.cancellation.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Virtual-machine execution was cancelled"));
        emit_locked(contracts::VmExecutionEvent{contracts::VmExecutionEventKind::operation_completed, position,
                                                std::nullopt, 0U, operation.opcode});
        return {};
    }

    /// Executes a direct or indirect call, applying an installed hook before entering guest code.
    /// @param operation Call operation carrying its target and optional arguments.
    /// @param position Call-site instruction/operation identity used for hook lookup and return frames.
    /// @param direct_target True when the target is a direct code-space location instead of an indirect value.
    /// @return Success when the call was hooked or entered, or a diagnostic for an unresolved target.
    [[nodiscard]] core::Result<void> execute_call_locked(const contracts::VmOperation& operation,
                                                         const contracts::VmExecutionPosition& position,
                                                         bool direct_target) {
        if (operation.inputs.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "CALL requires a target operand"));
        auto target = read_target_locked(operation.inputs.front(), direct_target);
        if (!target)
            return std::unexpected(target.error());
        const auto hook = std::ranges::find_if(call_hooks_, [&](const auto& item) {
            return !item.call_site || *item.call_site == position.instruction;
        });
        if (hook != call_hooks_.end()) {
            core::Result<contracts::VmHookResult> hooked =
                std::unexpected(core::Error::make(core::DiagnosticCode::unknown, "Call hook did not run"));
            try {
                hooked = hook->invoke(position);
            } catch (const std::exception& error) {
                return std::unexpected(core::Error::make(core::DiagnosticCode::unknown,
                                                         "Call hook failed: " + std::string{error.what()}));
            } catch (...) {
                return std::unexpected(core::Error::make(core::DiagnosticCode::unknown,
                                                         "Call hook failed with a non-standard exception"));
            }
            if (!hooked)
                return std::unexpected(hooked.error());
            for (const auto& write : hooked->memory_writes) {
                const auto valid = validate_memory_write_locked(write.address, write.bytes);
                if (!valid)
                    return valid;
            }
            for (const auto& write : hooked->register_writes) {
                const auto valid = write.location ? validate_register_location_write_locked(*write.location, write.bytes)
                                                  : validate_register_write_locked(write.name, write.bytes);
                if (!valid)
                    return valid;
            }
            if (operation.output && !hooked->return_value.empty() &&
                operation.output->size != hooked->return_value.size())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "A call hook return value has the wrong output width"));
            for (const auto& write : hooked->register_writes)
                if (write.location)
                    static_cast<void>(write_register_location_locked(write.location->space, write.location->offset, write.bytes));
                else
                    write_named_register_locked(write.name, write.bytes);
            for (const auto& write : hooked->memory_writes) {
                const auto applied = write_memory_locked(write.address, write.bytes, true);
                if (!applied)
                    return applied;
            }
            if (operation.output && !hooked->return_value.empty()) {
                const auto written = write_operand_locked(*operation.output, hooked->return_value);
                if (!written)
                    return written;
            }
            if (hooked->continuation) {
                const auto resumed = set_cursor_address_locked(*hooked->continuation);
                if (!resumed)
                    return resumed;
            } else {
                advance_locked();
            }
            emit_locked(contracts::VmExecutionEvent{contracts::VmExecutionEventKind::call_hook, position, *target,
                                                    0U, hook->name});
            return {};
        }

        const auto target_index = instruction_by_address_.find(*target);
        if (target_index == instruction_by_address_.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "An external P-Code call has no installed hook"));
        auto* call_stack = current_call_stack_locked();
        if (call_stack == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The selected call stack is unavailable"));
        if (call_stack->size() >= limits_.maximum_call_depth)
            return std::unexpected(core::Error::make(core::DiagnosticCode::timeout,
                                                     "The virtual-machine call-depth limit was reached"));
        auto& cursor = current_cursor_locked();
        auto return_cursor = cursor;
        ++return_cursor.instruction_index;
        return_cursor.operation_index = 0U;
        const auto return_address =
            return_cursor.instruction_index < program_.instructions.size()
                ? program_.instructions[return_cursor.instruction_index].address
                : end_address_locked();
        const auto* thread = find_thread_locked(selected_process_id_, selected_thread_id_);
        const auto stack_pointer = thread == nullptr ? 0U : thread->stack_pointer;
        call_stack->push_back(contracts::VmCallFrame{return_address, *target, stack_pointer, std::nullopt,
                                                     program_.instructions[target_index->second].mnemonic});
        cursor.instruction_index = target_index->second;
        cursor.operation_index = 0U;
        cursor.completed = false;
        emit_locked(contracts::VmExecutionEvent{contracts::VmExecutionEventKind::branch, position, *target, 0U,
                                                "guest_call"});
        return {};
    }

    /// Returns the sequential end address used for top-level return frames.
    /// @return Address immediately after the final original instruction when arithmetic is representable.
    [[nodiscard]] Address end_address_locked() const {
        if (program_.instructions.empty())
            return {};
        const auto& last = program_.instructions.back();
        const auto end = last.address.add(last.bytes.size());
        return end ? *end : last.address;
    }

    /// Checks a named register write without changing register state.
    /// @param name Stable register name that must exist on the selected thread.
    /// @param value Replacement bytes whose width must match the named register.
    /// @return Success or a register/width diagnostic.
    [[nodiscard]] core::Result<void> validate_register_write_locked(std::string_view name,
                                                                    std::span<const std::uint8_t> value) const {
        const auto* thread = find_thread_locked(selected_process_id_, selected_thread_id_);
        if (thread == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The selected register thread is unavailable"));
        const auto found = std::ranges::find_if(thread->registers, [&](const auto& reg) { return reg.name == name; });
        if (found == thread->registers.end() || found->bytes.size() != value.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A call hook register write does not match an initialized register"));
        return {};
    }

    /// Checks that a generic hook register slice lies inside initialized register storage.
    /// @param location Register-bank slice identifying the exact bytes to update.
    /// @param value Replacement bytes whose length must match the declared slice.
    /// @return Success or an invalid-register/range diagnostic.
    [[nodiscard]] core::Result<void> validate_register_location_write_locked(
        const contracts::VmOperand& location, std::span<const std::uint8_t> value) const {
        if (location.kind != contracts::VmOperandKind::register_value || location.size != value.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A hook register slice must match its replacement width"));
        const auto* thread = find_thread_locked(selected_process_id_, selected_thread_id_);
        if (thread == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The selected register thread is unavailable"));
        for (const auto& reg : thread->registers) {
            const auto bank = reg.storage_space.empty() ? std::string_view{"register"} : std::string_view{reg.storage_space};
            if (bank == location.space && location.offset >= reg.storage_offset &&
                location.offset - reg.storage_offset <= reg.bytes.size() &&
                value.size() <= reg.bytes.size() - (location.offset - reg.storage_offset))
                return {};
        }
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "A hook register slice is outside initialized register storage"));
    }

    /// Applies a prevalidated hook register value to the selected thread.
    /// @param name Stable register name that was checked before hook mutations began.
    /// @param value Replacement bytes from the call hook.
    void write_named_register_locked(std::string_view name, const std::vector<std::uint8_t>& value) {
        auto* thread = find_thread_locked(selected_process_id_, selected_thread_id_);
        const auto found = std::ranges::find_if(thread->registers, [&](const auto& reg) { return reg.name == name; });
        found->bytes = value;
    }

    /// Executes scalar or pointer arithmetic through the imported native behavior implementation.
    /// @param operation Operation whose output and ordered inputs are evaluated.
    /// @param opcode Parsed stable P-Code opcode value.
    /// @return Success after writing the output, or an explicit unsupported/width error.
    [[nodiscard]] core::Result<void> execute_scalar_locked(const contracts::VmOperation& operation,
                                                           core::PcodeOpcode opcode) {
        if (!operation.output)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "A value-producing P-Code operation requires an output"));
        std::vector<std::vector<std::uint8_t>> input_bytes;
        input_bytes.reserve(operation.inputs.size());
        for (const auto& input : operation.inputs) {
            auto value = read_operand_locked(input);
            if (!value)
                return std::unexpected(value.error());
            input_bytes.push_back(std::move(*value));
        }
        std::uint64_t result_value{};
        if (opcode == core::PcodeOpcode::ptradd) {
            if (input_bytes.size() != 3U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "PTRADD requires a base, index, and element size"));
            auto base = decode_scalar(input_bytes[0]);
            auto index = decode_scalar(input_bytes[1]);
            auto scale = decode_scalar(input_bytes[2]);
            if (!base)
                return std::unexpected(base.error());
            if (!index)
                return std::unexpected(index.error());
            if (!scale)
                return std::unexpected(scale.error());
            result_value = *base + *index * *scale;
        } else if (opcode == core::PcodeOpcode::insert || opcode == core::PcodeOpcode::zpull ||
                   opcode == core::PcodeOpcode::spull || opcode == core::PcodeOpcode::multiequal ||
                   opcode == core::PcodeOpcode::indirect || opcode == core::PcodeOpcode::cast ||
                   opcode == core::PcodeOpcode::segment_op || opcode == core::PcodeOpcode::cpool_ref ||
                   opcode == core::PcodeOpcode::new_op) {
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "This special P-Code operation is not implemented by the emulator"));
        } else {
            if (opcode >= core::PcodeOpcode::float_equal && opcode <= core::PcodeOpcode::float_round)
                return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                         "Floating-point P-Code requires an architecture translator"));
            if (operation.output->size > sizeof(std::uint64_t))
                return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                         "The imported P-Code scalar evaluator is limited to 64 bits"));
            const auto numeric_opcode = std::to_underlying(opcode);
            if (numeric_opcode >= behaviors_.size() || behaviors_[numeric_opcode] == nullptr)
                return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                         "No scalar behavior is registered for this P-Code opcode"));
            const auto* behavior = behaviors_[numeric_opcode].get();
            if (behavior->isSpecial())
                return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                         "The special P-Code operation has no scalar evaluation path"));
            if (input_bytes.empty() || input_bytes.size() > 2U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "A scalar operation requires one or two inputs"));
            if (std::ranges::any_of(input_bytes, [](const auto& bytes) { return bytes.size() > 8U; }))
                return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                         "P-Code scalar inputs wider than 64 bits are unsupported"));
            auto first = decode_scalar(input_bytes[0]);
            if (!first)
                return std::unexpected(first.error());
            if (behavior->isUnary()) {
                if (input_bytes.size() != 1U)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "The unary P-Code operation has the wrong input count"));
                result_value = behavior->evaluateUnary(static_cast<ghidra::int4>(operation.output->size),
                                                       static_cast<ghidra::int4>(input_bytes[0].size()), *first);
            } else {
                // SUBPIECE's second varnode is a byte offset and may be narrower than the value it slices.
                if (input_bytes.size() != 2U ||
                    (opcode != core::PcodeOpcode::subpiece && input_bytes[0].size() != input_bytes[1].size()))
                    return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                             "The binary P-Code operation requires equal-width inputs"));
                auto second = decode_scalar(input_bytes[1]);
                if (!second)
                    return std::unexpected(second.error());
                result_value = behavior->evaluateBinary(static_cast<ghidra::int4>(operation.output->size),
                                                        static_cast<ghidra::int4>(input_bytes[0].size()), *first,
                                                        *second);
            }
        }
        auto encoded = encode_scalar(result_value, operation.output->size);
        if (!encoded)
            return std::unexpected(encoded.error());
        return write_operand_locked(*operation.output, *encoded);
    }

    /// Executes until the next requested boundary, stop condition, or operation budget.
    /// @param granularity Optional step boundary; absent means continue to a natural stop.
    /// @param action Call policy applied by the requested step.
    /// @param context Cancellation source checked before every operation.
    /// @param stepping Whether this request should stop after a step boundary.
    /// @return Stop reason and operation count or a structured operation failure.
    [[nodiscard]] core::Result<contracts::VmStopReason> execute_locked(
        std::optional<contracts::VmStepGranularity> granularity, contracts::VmStepAction action,
        const contracts::OperationContext& context, bool stepping) {
        pause_requested_.store(false, std::memory_order_release);
        watchpoint_hit_ = false;
        if (terminated_.load(std::memory_order_acquire))
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                     "The virtual-machine session has been terminated"));
        if (selected_process_id_.empty() || selected_thread_id_.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The virtual machine has no selected process or thread"));
        const auto start_position = position_locked();
        if (start_position.completed)
            return contracts::VmStopReason{contracts::VmStopKind::completed, start_position, 0U,
                                           "Virtual-machine program is already complete"};
        const auto* start_group = current_group_locked();
        const auto start_source = start_group == nullptr ? std::optional<contracts::VmSourceLocation>{}
                                                         : start_group->source;
        auto* call_stack = current_call_stack_locked();
        if (call_stack == nullptr)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The selected call stack is unavailable"));
        const auto starting_call_depth = call_stack->size();
        if (action == contracts::VmStepAction::out && stepping && starting_call_depth == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Step Out is unavailable at the top-level frame"));
        bool stepping_over_call{};
        if (stepping && action == contracts::VmStepAction::over) {
            const auto* group = current_group_locked();
            if (group != nullptr) {
                const auto& operation = group->operations.at(start_position.operation_index);
                auto opcode = parse_opcode(operation);
                stepping_over_call = opcode && (*opcode == std::to_underlying(core::PcodeOpcode::call) ||
                                                *opcode == std::to_underlying(core::PcodeOpcode::call_ind));
            }
        }
        std::uint64_t executed{};
        bool ignore_initial_breakpoint = stepping;
        while (executed < limits_.maximum_operations) {
            if (terminated_.load(std::memory_order_acquire))
                return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                         "The virtual-machine session was terminated"));
            if (context.cancellation.stop_requested())
                return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                         "Virtual-machine execution was cancelled"));
            if (pause_requested_.load(std::memory_order_acquire))
                return contracts::VmStopReason{contracts::VmStopKind::paused, position_locked(), executed,
                                               "Virtual-machine execution paused"};
            const auto before = position_locked();
            if (before.completed)
                return contracts::VmStopReason{contracts::VmStopKind::completed, before, executed,
                                               "Virtual-machine program completed"};
            if (!ignore_initial_breakpoint && breakpoints_.contains(before.instruction))
                return contracts::VmStopReason{contracts::VmStopKind::breakpoint, before, executed,
                                               "Virtual-machine instruction breakpoint hit"};
            ignore_initial_breakpoint = false;
            const auto previous_instruction = before.instruction;
            const auto previous_operation = before.operation_index;
            const auto previous_call_depth = call_stack->size();
            const auto previous_source = before.source;
            auto operation = execute_operation_locked(context);
            if (!operation)
                return std::unexpected(operation.error());
            ++executed;
            const auto after = position_locked();
            if (watchpoint_hit_)
                return contracts::VmStopReason{contracts::VmStopKind::watchpoint, after, executed,
                                               "Virtual-machine memory watchpoint hit"};
            if (after.completed)
                return contracts::VmStopReason{contracts::VmStopKind::completed, after, executed,
                                               "Virtual-machine program completed"};
            if (!stepping)
                continue;
            if (action == contracts::VmStepAction::out && call_stack->size() < starting_call_depth)
                return contracts::VmStopReason{contracts::VmStopKind::step_complete, after, executed,
                                               "Virtual-machine step-out completed"};
            if (stepping_over_call && call_stack->size() <= starting_call_depth &&
                (after.instruction != start_position.instruction || after.operation_index != previous_operation))
                return contracts::VmStopReason{contracts::VmStopKind::step_complete, after, executed,
                                               "Virtual-machine call step-over completed"};
            if (action == contracts::VmStepAction::over && call_stack->size() > starting_call_depth)
                continue;
            if (granularity == contracts::VmStepGranularity::operation)
                return contracts::VmStopReason{contracts::VmStopKind::step_complete, after, executed,
                                               "One virtual-machine operation completed"};
            if (granularity == contracts::VmStepGranularity::instruction &&
                (after.instruction != previous_instruction || after.completed))
                return contracts::VmStopReason{contracts::VmStopKind::step_complete, after, executed,
                                               "One original instruction completed"};
            if (granularity == contracts::VmStepGranularity::source_line &&
                (source_changed(after.source, previous_source) ||
                 (!after.source && after.instruction != previous_instruction)))
                return contracts::VmStopReason{contracts::VmStopKind::step_complete, after, executed,
                                               "Virtual-machine source-line step completed"};
        }
        return contracts::VmStopReason{contracts::VmStopKind::budget_exhausted, position_locked(), executed,
                                       "Virtual-machine operation budget exhausted"};
    }

    /// Converts a stop category to a bounded telemetry result value.
    /// @param kind Stop category returned by the execution contract.
    /// @return Stable low-cardinality result string.
    [[nodiscard]] static std::string_view stop_kind_name(contracts::VmStopKind kind) noexcept {
        switch (kind) {
            case contracts::VmStopKind::step_complete:
                return "step_complete";
            case contracts::VmStopKind::breakpoint:
                return "breakpoint";
            case contracts::VmStopKind::watchpoint:
                return "watchpoint";
            case contracts::VmStopKind::completed:
                return "completed";
            case contracts::VmStopKind::budget_exhausted:
                return "budget_exhausted";
            case contracts::VmStopKind::paused:
                return "paused";
        }
        return "unknown";
    }

    /// Converts a step granularity to a bounded telemetry label.
    /// @param granularity Boundary selected by the debugger client.
    /// @return Stable low-cardinality label.
    [[nodiscard]] static std::string_view granularity_name(contracts::VmStepGranularity granularity) noexcept {
        switch (granularity) {
            case contracts::VmStepGranularity::operation:
                return "operation";
            case contracts::VmStepGranularity::instruction:
                return "instruction";
            case contracts::VmStepGranularity::source_line:
                return "source_line";
        }
        return "unknown";
    }

    /// Converts a call action to a bounded telemetry label.
    /// @param action Call-entry policy selected by the debugger client.
    /// @return Stable low-cardinality label.
    [[nodiscard]] static std::string_view action_name(contracts::VmStepAction action) noexcept {
        switch (action) {
            case contracts::VmStepAction::into:
                return "into";
            case contracts::VmStepAction::over:
                return "over";
            case contracts::VmStepAction::out:
                return "out";
        }
        return "unknown";
    }

    /// Detects a source-line transition without depending on optional-column equality.
    /// @param current Source location after the operation.
    /// @param previous Source location before the operation.
    /// @return True when the source path or one-based line changed.
    [[nodiscard]] static bool source_changed(const std::optional<contracts::VmSourceLocation>& current,
                                             const std::optional<contracts::VmSourceLocation>& previous) noexcept {
        if (current.has_value() != previous.has_value())
            return true;
        if (!current)
            return false;
        return current->path != previous->path || current->line != previous->line;
    }

    /// Ordered P-Code groups and generic operation operands executed by this session.
    contracts::VmProgram program_;
    /// Mutable process memory and thread registers owned exclusively by this session.
    std::vector<contracts::VmProcessState> processes_;
    /// Resource ceilings copied from the caller's session request.
    contracts::VmExecutionLimits limits_;
    /// Optional synchronous observer for instruction, memory, branch, hook, and warning events.
    mutable contracts::VmExecutionObserver observer_;
    /// Direct instruction-address lookup for branch, call, breakpoint, and source mapping operations.
    std::map<Address, std::size_t> instruction_by_address_;
    /// Current program position for every process/thread pair.
    std::map<std::pair<std::string, std::string>, Cursor> cursor_by_thread_;
    /// Imported Ghidra scalar behaviors indexed by their stable numeric opcode.
    std::vector<std::unique_ptr<ghidra::OpBehavior>> behaviors_;
    /// Thread-local temporary values keyed by process, thread, address space, offset, and width.
    std::unordered_map<std::string, std::vector<std::uint8_t>> temporaries_;
    /// Call-site callbacks that replace guest call execution.
    std::vector<contracts::VmCallHook> call_hooks_;
    /// Original-instruction boundaries at which continue execution stops.
    std::set<Address> breakpoints_;
    /// Process-memory ranges that stop execution after a matching read or write.
    std::vector<contracts::VmWatchpoint> watchpoints_;
    /// Process identity used by inspection and execution.
    std::string selected_process_id_;
    /// Thread identity used by register, stack, and cursor inspection.
    std::string selected_thread_id_;
    /// Total initial mapped bytes counted against the session memory ceiling.
    std::size_t memory_bytes_{};
    /// Number of observer warning events emitted before the diagnostic cap.
    mutable std::size_t diagnostics_emitted_{};
    /// Signals a memory access that matched an installed watchpoint.
    bool watchpoint_hit_{};
    /// Cooperative stop flag observed between P-Code operations.
    std::atomic_bool pause_requested_{};
    /// Terminal session flag checked before state mutation.
    std::atomic_bool terminated_{};
    /// Protects mutable process, register, memory, cursor, hook, and breakpoint state.
    mutable std::mutex mutex_;
};

} // namespace recode::services::pcode_emulator
