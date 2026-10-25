// Module purpose: This module supplies a deterministic debugger session and activation-aware execution provider for
// recorder conformance tests. Scripted boundaries model provider observations while keeping test setup independent of
// TTD, DbgEng, runtime RPC, and instruction decoding.
export module recode.service.test_snapshots.tests.support;

import std;
import recode.core;
import recode.core.contracts.debugger;
import recode.core.contracts.debugger_execution;

export namespace recode::services::test_snapshots::tests {
namespace core = recode::core;
namespace debugger = recode::core::debugger;
namespace contracts = recode::core::contracts;

/// Describes one byte write performed by fixture execution between debugger stops.
struct MemoryWrite {
    /// First target address receiving the bytes.
    std::uint64_t address{};
    /// Exact bytes written at that target address.
    std::vector<core::Byte> bytes;
};

/// Supplies register and memory state established before one listed CALL or RET boundary.
struct ScriptedBoundary {
    /// Boundary kind returned by the provider after applying this state.
    core::SnapshotExecutionBoundaryKind kind{core::SnapshotExecutionBoundaryKind::call_instruction};
    /// Resolved symbol name of the CALL or RET instruction.
    std::string symbol;
    /// Memory changes made by target instructions since the prior stop.
    std::vector<MemoryWrite> memory_writes;
    /// Register values visible before the boundary instruction executes.
    std::map<std::string, std::vector<core::Byte>, std::less<>> registers;
};

/// Supplies the exact state visible after one original call activation returns.
struct ScriptedCallEffect {
    /// Resolved call-site symbol whose Step Over uses this effect.
    std::string call_symbol;
    /// Memory writes caused by the original callee body.
    std::vector<MemoryWrite> memory_writes;
    /// Register values visible at the exact caller continuation.
    std::map<std::string, std::vector<core::Byte>, std::less<>> registers;
};

/// Implements a reusable lease whose destruction releases the scripted session's exclusive execution ownership.
class FakeSnapshotLease final : public contracts::ISnapshotExecutionLease {
public:
    /// Creates one scoped lease over the supplied test session.
    /// @param owner Session whose acquisition flag is cleared when the lease is destroyed.
    explicit FakeSnapshotLease(bool& owner) : owner_(owner) {}

    /// Releases the session's exclusive test execution ownership.
    ~FakeSnapshotLease() override { owner_ = false; }

private:
    /// Borrowed acquisition flag owned by the session and outliving the lease.
    bool& owner_;
};

/// Implements the portable debugger inspection API and optional snapshot facet from scripted target state.
class FakeDebuggerSession final : public contracts::IBaseDebugSession,
                                 public contracts::IDebugSnapshotExecutionControl {
public:
    /// Creates a stopped fake session with one address space, target module, and stable thread identity.
    FakeDebuggerSession() : space_("ram"), thread_{"thread-1"} {
        modules_.push_back(debugger::Module{"fixture.exe", "fixture.exe", core::Address{space_, 0x100000U},
                                            0x1000000U, true});
    }

    /// Removes the constructor's placeholder image before a scenario installs its compiled fixture module range.
    void clear_modules() { modules_.clear(); }

    /// Configures the runtime module range used to validate symbol selectors.
    /// @param name Loaded image basename accepted by module-qualified selectors.
    /// @param base First mapped byte in the fake target address space.
    /// @param size Nonzero image size containing every registered symbol for the module.
    void add_module(std::string name, std::uint64_t base, std::uint64_t size) {
        modules_.push_back(debugger::Module{name, name, core::Address{space_, base}, size, true});
    }

    /// Registers a stable provider-visible symbol at a runtime address.
    /// @param name Exact symbol selector accepted by the recorder.
    /// @param address Address returned when the symbol is resolved.
    void add_symbol(std::string name, std::uint64_t address) { symbols_.insert_or_assign(std::move(name), address); }

    /// Stores a little-endian unsigned register value with an explicit byte width.
    /// @param name Register name used by schemas and ABI bindings.
    /// @param value Unsigned bit pattern stored in the register.
    /// @param width Number of low bytes retained in the register value.
    void set_register(std::string name, std::uint64_t value, std::size_t width = 8U) {
        std::vector<core::Byte> bytes(width);
        for (std::size_t index = 0U; index < width; ++index)
            bytes[index] = static_cast<core::Byte>((value >> (index * 8U)) & 0xffU);
        registers_.insert_or_assign(std::move(name), std::move(bytes));
    }

    /// Stores an exact register byte vector such as an XMM scalar slice.
    /// @param name Register name used by the schema.
    /// @param bytes Raw register bytes in the declared target byte order.
    void set_register_bytes(std::string name, std::vector<core::Byte> bytes) {
        registers_.insert_or_assign(std::move(name), std::move(bytes));
    }

    /// Seeds target memory before a recording begins.
    /// @param address First target address receiving the bytes.
    /// @param bytes Exact byte sequence installed in fake target memory.
    void set_memory(std::uint64_t address, std::span<const core::Byte> bytes) {
        for (std::size_t index = 0U; index < bytes.size(); ++index)
            memory_.insert_or_assign(address + index, bytes[index]);
    }

    /// Seeds target memory from a temporary or named contiguous byte container during scenario setup.
    /// @tparam Range Contiguous byte container such as vector or array.
    /// @param address First target address receiving the bytes.
    /// @param bytes Exact byte sequence installed before the call returns.
    template <std::ranges::contiguous_range Range>
        requires std::same_as<std::remove_cv_t<std::ranges::range_value_t<Range>>, core::Byte>
    void set_memory(std::uint64_t address, Range&& bytes) {
        set_memory(address, std::span<const core::Byte>{std::ranges::data(bytes), std::ranges::size(bytes)});
    }

    /// Seeds target memory from a short brace-enclosed byte list.
    /// @param address First target address receiving the bytes.
    /// @param bytes Exact byte values installed in target memory.
    void set_memory(std::uint64_t address, std::initializer_list<core::Byte> bytes) {
        set_memory(address, std::span<const core::Byte>{bytes.begin(), bytes.size()});
    }

    /// Adds a future caller-supplied CALL or RET boundary and its pre-instruction state.
    /// @param boundary State applied when Continue reaches the listed instruction.
    void queue_boundary(ScriptedBoundary boundary) { boundaries_.push_back(std::move(boundary)); }

    /// Adds the state returned by Step Over for one exact call instruction.
    /// @param effect Memory and registers observable at the supplied continuation.
    void add_call_effect(ScriptedCallEffect effect) {
        auto key = effect.call_symbol;
        call_effects_.insert_or_assign(std::move(key), std::move(effect));
    }

    /// Makes the next target memory read intentionally incomplete for exact-read failure coverage.
    void make_next_memory_read_partial() noexcept { partial_read_next_ = true; }

    /// Disables the optional execution facet for capability-absence coverage.
    void disable_snapshot_execution() noexcept { snapshot_execution_enabled_ = false; }

    /// Exposes the optional provider-independent execution facet implemented by this test session.
    /// @return Borrowed execution facet valid until this session is destroyed.
    [[nodiscard]] contracts::IDebugSnapshotExecutionControl* snapshot_execution_control() noexcept override {
        return snapshot_execution_enabled_ ? this : nullptr;
    }

    /// Returns this test session's stable portable identity.
    /// @return Nonempty debugger session identity.
    [[nodiscard]] debugger::SessionId identity() const noexcept override { return debugger::SessionId{1U}; }

    /// Returns the lifecycle state of the deterministic stopped test target.
    /// @return Stopped state while scripted inspection is available.
    [[nodiscard]] debugger::SessionState state() const noexcept override { return debugger::SessionState::stopped; }

    /// Returns the one deterministic fake process.
    /// @return Process identity and target image.
    [[nodiscard]] core::Result<debugger::Process> process() const override {
        return debugger::Process{debugger::ProcessId{"fixture-process"}, "fixture.exe", {},
                                 debugger::ProcessState::stopped, std::nullopt, "snapshot recorder tests"};
    }

    /// Enumerates the one process represented by this fake session.
    /// @return One stable process descriptor.
    [[nodiscard]] core::Result<std::vector<debugger::Process>> processes() const override {
        const auto value = process();
        return value ? std::vector<debugger::Process>{*value} : core::Result<std::vector<debugger::Process>>{
            std::unexpected(value.error())};
    }

    /// Accepts the sole fake process selection.
    /// @param process_id Process identity selected by the caller.
    /// @return Empty success for the matching process, or an invalid identity error.
    [[nodiscard]] core::Result<void> select_process(debugger::ProcessId process_id) override {
        return process_id.value == "fixture-process" ? core::Result<void>{}
            : core::Result<void>{std::unexpected(error(core::DiagnosticCode::resource_mismatch, "Unknown fake process."))};
    }

    /// Returns the selected fake process identity.
    /// @return Stable process ID.
    [[nodiscard]] core::Result<debugger::ProcessId> current_process_id() const override {
        return debugger::ProcessId{"fixture-process"};
    }

    /// Enumerates the one selected fake thread.
    /// @return One stopped thread associated with the fixture process.
    [[nodiscard]] core::Result<std::vector<debugger::Thread>> threads() const override {
        return std::vector<debugger::Thread>{debugger::Thread{thread_, "snapshot-test-thread",
                                                              debugger::ThreadState::stopped, true,
                                                              current_stop_.instruction}};
    }

    /// Accepts the sole fake thread selection.
    /// @param thread_id Thread identity selected by the caller.
    /// @return Empty success for the matching test thread, or a resource mismatch.
    [[nodiscard]] core::Result<void> select_thread(debugger::ThreadId thread_id) override {
        return thread_id == thread_ ? core::Result<void>{}
            : core::Result<void>{std::unexpected(error(core::DiagnosticCode::resource_mismatch, "Unknown fake thread."))};
    }

    /// Returns the fake session's selected thread.
    /// @return Stable test thread identity.
    [[nodiscard]] core::Result<debugger::ThreadId> current_thread() const override { return thread_; }

    /// Describes available fake registers at the current boundary.
    /// @param thread Optional thread whose register file is requested.
    /// @return Register metadata for each configured value.
    [[nodiscard]] core::Result<std::vector<debugger::Register>>
    registers(std::optional<debugger::ThreadId> thread = std::nullopt) const override {
        if (thread && *thread != thread_)
            return std::unexpected(error(core::DiagnosticCode::resource_mismatch, "Unknown fake thread."));
        std::vector<debugger::Register> result;
        for (const auto& [name, bytes] : registers_)
            result.push_back(debugger::Register{name, static_cast<std::uint32_t>(bytes.size() * 8U)});
        return result;
    }

    /// Reads a named fake register exactly as configured for the active boundary.
    /// @param name Register name requested by the schema or ABI.
    /// @param thread Optional owner thread; empty selects the fake thread.
    /// @return Register metadata and exact raw bytes.
    [[nodiscard]] core::Result<debugger::RegisterValue>
    read_register(std::string_view name, std::optional<debugger::ThreadId> thread = std::nullopt) const override {
        if (thread && *thread != thread_)
            return std::unexpected(error(core::DiagnosticCode::resource_mismatch, "Unknown fake thread."));
        const auto found = registers_.find(name);
        if (found == registers_.end())
            return std::unexpected(error(core::DiagnosticCode::resource_unavailable, "Fake register is not configured."));
        debugger::Register info;
        info.name = std::string{name};
        info.bit_width = static_cast<std::uint32_t>(found->second.size() * 8U);
        return debugger::RegisterValue{std::move(info), core::Bytes{found->second}, debugger::ByteOrder::little};
    }

    /// Reads every configured register value.
    /// @param thread Optional owner thread; empty selects the fake thread.
    /// @return Register/value pairs in deterministic name order.
    [[nodiscard]] core::Result<std::vector<debugger::RegisterValue>>
    read_registers(std::optional<debugger::ThreadId> thread = std::nullopt) const override {
        std::vector<debugger::RegisterValue> result;
        for (const auto& [name, ignored] : registers_) {
            static_cast<void>(ignored);
            auto value = read_register(name, thread);
            if (!value)
                return std::unexpected(value.error());
            result.push_back(std::move(*value));
        }
        return result;
    }

    /// Reports the instruction address from the most recently returned execution stop.
    /// @param thread Optional owner thread; empty selects the fake thread.
    /// @return Current scripted instruction pointer.
    [[nodiscard]] core::Result<core::Address>
    instruction_pointer(std::optional<debugger::ThreadId> thread = std::nullopt) const override {
        if (thread && *thread != thread_)
            return std::unexpected(error(core::DiagnosticCode::resource_mismatch, "Unknown fake thread."));
        return current_stop_.instruction;
    }

    /// Reads exactly one configured target memory range, optionally simulating a short provider transfer.
    /// @param address First target byte requested by the recorder.
    /// @param size Number of bytes requested from target memory.
    /// @return Transfer metadata and bytes; missing bytes or a simulated partial read is reported explicitly.
    [[nodiscard]] core::Result<debugger::MemoryReadResult> read_memory(core::Address address,
                                                                       std::size_t size) const override {
        if (address.space != space_)
            return std::unexpected(error(core::DiagnosticCode::resource_mismatch, "Unexpected fake address space."));
        std::vector<core::Byte> bytes;
        bytes.reserve(size);
        for (std::size_t index = 0U; index < size; ++index) {
            const auto found = memory_.find(address.offset + index);
            if (found == memory_.end())
                return std::unexpected(error(core::DiagnosticCode::resource_unavailable, "Fake memory byte is not seeded."));
            bytes.push_back(found->second);
        }
        if (partial_read_next_ && size > 0U) {
            partial_read_next_ = false;
            bytes.pop_back();
            return debugger::MemoryReadResult{address, size, core::Bytes{std::move(bytes)}, size - 1U};
        }
        return debugger::MemoryReadResult{address, size, core::Bytes{std::move(bytes)}, size};
    }

    /// Enumerates configured target module ranges as readable regions.
    /// @return One memory region for each loaded fake module.
    [[nodiscard]] core::Result<std::vector<debugger::MemoryRegion>> memory_regions() const override {
        std::vector<debugger::MemoryRegion> result;
        for (const auto& module : modules_)
            result.push_back(debugger::MemoryRegion{module.base, module.size, true, true, true, module.name});
        return result;
    }

    /// Provides one synthetic frame at the active scripted stop.
    /// @param thread Optional thread whose stack is requested.
    /// @param maximum_frames Caller frame cap; zero produces an empty list.
    /// @return A one-frame stack when requested capacity permits.
    [[nodiscard]] core::Result<std::vector<debugger::StackFrame>>
    stack_trace(std::optional<debugger::ThreadId> thread = std::nullopt,
                std::size_t maximum_frames = 64U) const override {
        if (thread && *thread != thread_)
            return std::unexpected(error(core::DiagnosticCode::resource_mismatch, "Unknown fake thread."));
        if (maximum_frames == 0U)
            return std::vector<debugger::StackFrame>{};
        return std::vector<debugger::StackFrame>{debugger::StackFrame{0U, current_stop_.instruction}};
    }

    /// Enumerates loaded target modules.
    /// @return Deterministic module descriptors used to validate symbols and relative addresses.
    [[nodiscard]] core::Result<std::vector<debugger::Module>> modules() const override { return modules_; }

    /// Resolves a provider-visible symbol registered by test setup.
    /// @param name Exact symbol selector requested by the recorder.
    /// @return Symbol address in the fake target address space.
    [[nodiscard]] core::Result<core::Address> resolve_symbol(std::string_view name) const override {
        const auto found = symbols_.find(name);
        if (found == symbols_.end())
            return std::unexpected(error(core::DiagnosticCode::resource_mismatch, "Fake symbol is not registered."));
        return core::Address{space_, found->second};
    }

    /// Returns no pending translated events because the scripted provider drives exact stops directly.
    /// @return Empty event list.
    [[nodiscard]] core::Result<std::vector<debugger::DebugEvent>> poll_events() override {
        return std::vector<debugger::DebugEvent>{};
    }

    /// Accepts an event sink without emitting incidental events during deterministic snapshot tests.
    /// @param sink Callback that would receive translated debugger events.
    /// @return Empty success because the fake provider has no asynchronous event source.
    [[nodiscard]] core::Result<void> set_event_sink(contracts::DebugEventSink sink) override {
        static_cast<void>(sink);
        return {};
    }

    /// Acquires exclusive control over the fake session for one recording.
    /// @param thread Optional selected thread; empty uses the provider's fake thread.
    /// @return RAII lease, or conflict when a second recording attempts to own the same session.
    [[nodiscard]] core::Result<std::unique_ptr<contracts::ISnapshotExecutionLease>>
    acquire_snapshot_lease(std::optional<debugger::ThreadId> thread) override {
        if (thread && *thread != thread_)
            return std::unexpected(error(core::DiagnosticCode::resource_mismatch, "Unknown fake thread."));
        if (lease_held_)
            return std::unexpected(error(core::DiagnosticCode::conflict, "Fake snapshot lease is already held."));
        lease_held_ = true;
        return std::unique_ptr<contracts::ISnapshotExecutionLease>{std::make_unique<FakeSnapshotLease>(lease_held_)};
    }

    /// Stops at the requested target entry before the scripted instruction sequence advances.
    /// @param entry Resolved target function entry selected by the request.
    /// @param thread Optional thread that must own the invocation.
    /// @return Target-entry stop token with a stable session, thread, and activation identity.
    [[nodiscard]] core::Result<core::SnapshotExecutionStop>
    start_snapshot_function(core::Address entry, std::optional<debugger::ThreadId> thread) override {
        if (!lease_held_ || (thread && *thread != thread_))
            return std::unexpected(error(core::DiagnosticCode::conflict, "Target entry requires the active fake lease."));
        boundary_cursor_ = 0U;
        active_ = true;
        return update_stop(core::SnapshotExecutionBoundaryKind::target_entry, entry);
    }

    /// Applies the next scripted state and stops at its supplied CALL or RET instruction.
    /// @param current Current valid stop token belonging to this fake lease.
    /// @param call_sites All CALL instruction addresses accepted by the request.
    /// @param return_sites All RET instruction addresses accepted by the request.
    /// @return Next exact pre-instruction stop, or a typed error when the script is exhausted or malformed.
    [[nodiscard]] core::Result<core::SnapshotExecutionStop>
    continue_snapshot_function(const core::SnapshotExecutionStopToken& current,
                               std::span<const core::Address> call_sites,
                               std::span<const core::Address> return_sites) override {
        if (!owns(current) || boundary_cursor_ >= boundaries_.size())
            return std::unexpected(error(core::DiagnosticCode::resource_unavailable,
                                         "No next scripted target boundary is available."));
        const auto& next = boundaries_[boundary_cursor_++];
        const auto address = symbols_.find(next.symbol);
        if (address == symbols_.end())
            return std::unexpected(error(core::DiagnosticCode::resource_mismatch, "Scripted boundary symbol is missing."));
        const core::Address instruction{space_, address->second};
        const auto accepted = next.kind == core::SnapshotExecutionBoundaryKind::call_instruction
                                  ? std::ranges::find(call_sites, instruction) != call_sites.end()
                                  : std::ranges::find(return_sites, instruction) != return_sites.end();
        if (!accepted)
            return std::unexpected(error(core::DiagnosticCode::resource_mismatch,
                                         "Scripted boundary is not in the request's supplied site set."));
        apply(next.memory_writes, next.registers);
        return update_stop(next.kind, instruction);
    }

    /// Applies the configured callee result and stops at the exact supplied continuation.
    /// @param current Current pre-instruction CALL token.
    /// @param call_site Address of the selected CALL instruction.
    /// @param continuation Caller continuation from the prepared call-site schema.
    /// @return Exact call-return stop after applying the scripted callee effect.
    [[nodiscard]] core::Result<core::SnapshotExecutionStop>
    step_over_snapshot_call(const core::SnapshotExecutionStopToken& current, core::Address call_site,
                            core::Address continuation) override {
        if (!owns(current) || current_stop_.kind != core::SnapshotExecutionBoundaryKind::call_instruction ||
            current_stop_.instruction != call_site)
            return std::unexpected(error(core::DiagnosticCode::conflict, "Step Over did not start at the current fake CALL."));
        const auto symbol = std::ranges::find_if(symbols_, [&](const auto& pair) { return pair.second == call_site.offset; });
        if (symbol == symbols_.end())
            return std::unexpected(error(core::DiagnosticCode::resource_mismatch, "Fake CALL symbol is missing."));
        const auto effect = call_effects_.find(symbol->first);
        if (effect != call_effects_.end())
            apply(effect->second.memory_writes, effect->second.registers);
        return update_stop(core::SnapshotExecutionBoundaryKind::call_return, continuation);
    }

    /// Confirms the selected frame returned normally after its declared RET instruction.
    /// @param current Current pre-instruction RET token.
    /// @param return_site Address of the target RET instruction.
    /// @return Frame-complete stop preserving the selected activation identity.
    [[nodiscard]] core::Result<core::SnapshotExecutionStop>
    finish_snapshot_function(const core::SnapshotExecutionStopToken& current, core::Address return_site) override {
        if (!owns(current) || current_stop_.kind != core::SnapshotExecutionBoundaryKind::target_return ||
            current_stop_.instruction != return_site)
            return std::unexpected(error(core::DiagnosticCode::conflict, "Return confirmation is not at the fake target RET."));
        active_ = false;
        return update_stop(core::SnapshotExecutionBoundaryKind::frame_complete, return_site);
    }

private:
    /// Creates one stable portable diagnostic for fake provider contract failures.
    /// @param code Diagnostic category describing the scripted failure.
    /// @param message Short explanation safe for test output.
    /// @return Typed error value returned by the test provider.
    [[nodiscard]] static core::Error error(core::DiagnosticCode code, std::string message) {
        return core::Error::make(code, std::move(message));
    }

    /// Applies an ordered group of memory and register changes to the fake target state.
    /// @param writes Memory ranges changed by the simulated instruction sequence.
    /// @param registers Register values visible after the simulated instruction sequence.
    void apply(std::span<const MemoryWrite> writes,
               const std::map<std::string, std::vector<core::Byte>, std::less<>>& registers) {
        for (const auto& write : writes)
            set_memory(write.address, write.bytes);
        for (const auto& [name, bytes] : registers)
            set_register_bytes(name, bytes);
    }

    /// Verifies that an opaque stop token still owns the active lease and dynamic target activation.
    /// @param token Provider token supplied by a previous stop operation.
    /// @return True only when session, epoch, thread, and activation all match the current stop.
    [[nodiscard]] bool owns(const core::SnapshotExecutionStopToken& token) const noexcept {
        return lease_held_ && active_ && token.session_identity == "fake-session" &&
               token.epoch == current_stop_.token.epoch && token.thread == thread_ &&
               token.activation_identity == "fixture-activation";
    }

    /// Advances the provider epoch and stores one stop for subsequent token validation.
    /// @param kind Exact semantic phase of the current scripted instruction.
    /// @param instruction Current instruction address.
    /// @return Current stop token with the fixture activation identity.
    [[nodiscard]] core::SnapshotExecutionStop update_stop(core::SnapshotExecutionBoundaryKind kind,
                                                          core::Address instruction) {
        ++epoch_;
        current_stop_ = core::SnapshotExecutionStop{
            core::SnapshotExecutionStopToken{"fake-session", epoch_, thread_, "fixture-activation"}, kind,
            instruction};
        return current_stop_;
    }

    /// Address space shared by all fake modules and target memory addresses.
    core::AddressSpaceId space_;
    /// Sole selected thread owning the scripted activation.
    debugger::ThreadId thread_;
    /// Loaded module ranges used during selector validation.
    std::vector<debugger::Module> modules_;
    /// Provider-visible symbol table keyed by exact user selector.
    std::map<std::string, std::uint64_t, std::less<>> symbols_;
    /// Current target register bytes.
    std::map<std::string, std::vector<core::Byte>, std::less<>> registers_;
    /// Sparse target memory indexed by absolute address within the fake address space.
    std::map<std::uint64_t, core::Byte> memory_;
    /// Ordered future CALL and RET boundaries.
    std::vector<ScriptedBoundary> boundaries_;
    /// Exact callee results keyed by the CALL symbol used by Step Over.
    std::map<std::string, ScriptedCallEffect, std::less<>> call_effects_;
    /// Current execution token and stop phase.
    core::SnapshotExecutionStop current_stop_;
    /// Next boundary index consumed by Continue.
    std::size_t boundary_cursor_{};
    /// Monotonic stop generation invalidating prior tokens after every resume.
    std::uint64_t epoch_{};
    /// Whether a caller currently owns execution through a scoped lease.
    bool lease_held_{};
    /// Whether the target activation remains active.
    bool active_{};
    /// Whether this test session advertises its optional execution-control facet.
    bool snapshot_execution_enabled_{true};
    /// Whether the next memory read returns a reported short transfer.
    mutable bool partial_read_next_{};
};

} // namespace recode::services::test_snapshots::tests
