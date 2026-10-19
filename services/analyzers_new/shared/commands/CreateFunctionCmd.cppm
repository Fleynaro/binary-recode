// Module purpose: preserve CreateFunctionCmd's function-body computation and
// creation/fixup decisions for the analyzer closure. The command computes bodies
// from actual instruction flow and delegates overlap validation and ownership to
// FunctionManager; it does not infer functions from guessed instruction lengths.
export module analyzers_new.CreateFunctionCmd;
import std;
import analyzers_new.model;
import analyzers_new.task;
import analyzers_new.command;
import analyzers_new.reference_types;
import analyzers_new.SourceType;
export import analyzers_new.OverlappingFunctionException;

export namespace ghidra::app::cmd::function {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::symbol;
using ghidra::program::database::function::OverlappingFunctionException;
using ghidra::util::task::TaskMonitor;
using ghidra::util::exception::CancelledException;
using ghidra::framework::cmd::BackgroundCommand;

/// Create functions or recompute an existing function body from instruction flow.
class CreateFunctionCmd final : public BackgroundCommand<Program> {
    /// Borrowed entry set retained for this synchronous command invocation.
    AddressSet entries_;
    /// Optional caller-provided body and source-selected naming policy.
    std::optional<AddressSet> body_;
    std::optional<std::string> name_;
    SourceType source_;
    bool findEntryPoint_ = false;
    bool recreateFunction_ = false;
    FunctionPtr newFunction_;

    /// Calculate a control-flow body without following calls or crossing address spaces.
    /// @param program Program whose decoded instruction/reference graph is traversed.
    /// @param entry Entry address.
    /// @param includeOtherFunctions Whether flow may cross existing function boundaries.
    /// @param monitor Optional cancellation/progress monitor.
    /// @return Inclusive instruction-address set; a missing entry instruction yields a singleton set.
    /// @throws CancelledException When the source monitor reports cancellation.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java (getFunctionBody)
    static AddressSet getFunctionBodyImpl(Program& program, AddressPtr const& entry,
        bool includeOtherFunctions, TaskMonitor* monitor) {
        AddressSet body;
        auto first = program.getListing().getInstructionAt(entry);
        if (!first) {
            body.addRange(entry, entry);
            return body;
        }
        std::deque<AddressPtr> pending{entry};
        while (!pending.empty()) {
            if (monitor) {
                monitor->checkCancelled();
            }
            auto address = pending.front();
            pending.pop_front();
            if (body.contains(address)) {
                continue;
            }
            auto instruction = program.getListing().getInstructionAt(address);
            if (!instruction) {
                continue;
            }
            body.addRange(instruction->getMinAddress(), instruction->getMaxAddress());
            for (auto const& reference : program.getReferenceManager().getFlowReferencesFrom(address)) {
                auto const& type = reference->getReferenceType();
                if (!type.isFlow() || type.isCall()) {
                    continue;
                }
                auto destination = reference->getToAddress();
                if (!destination || !destination->getAddressSpace().equals(entry->getAddressSpace())) {
                    continue;
                }
                if (!includeOtherFunctions) {
                    auto existing = program.getFunctionManager().getFunctionContaining(destination);
                    if (existing && !existing->getEntryPoint()->equals(entry)) {
                        continue;
                    }
                }
                if (!body.contains(destination)) {
                    pending.push_back(destination);
                }
            }
            // Decoders can provide flow targets before a Listing has materialized references.
            if (!instruction->getFlowType().isCall()) {
                for (auto const& destination : instruction->getFlows()) {
                    if (destination && destination->getAddressSpace().equals(entry->getAddressSpace()) &&
                        !body.contains(destination)) {
                        auto existing = includeOtherFunctions ? nullptr :
                            program.getFunctionManager().getFunctionContaining(destination);
                        if (!existing || existing->getEntryPoint()->equals(entry)) {
                            pending.push_back(destination);
                        }
                    }
                }
            }
            auto fallthrough = instruction->getFallThrough();
            if (instruction->hasFallthrough() && fallthrough &&
                fallthrough->getAddressSpace().equals(entry->getAddressSpace()) && !body.contains(fallthrough)) {
                auto existing = includeOtherFunctions ? nullptr :
                    program.getFunctionManager().getFunctionContaining(fallthrough);
                if (!existing || existing->getEntryPoint()->equals(entry)) {
                    pending.push_back(fallthrough);
                }
            }
        }
        return body;
    }

public:
    /// Construct a batch command whose bodies are computed from flow.
    /// @param entries Function entry candidates retained by value.
    /// @param findEntryPoint Whether a containing function should supply the real entry.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java
    explicit CreateFunctionCmd(AddressSetView const& entries, bool findEntryPoint = false)
        : BackgroundCommand<Program>("Create Function", true, true, false), entries_(entries),
          source_(SourceType::DEFAULT), findEntryPoint_(findEntryPoint) {}

    /// Construct a command that discovers the body for one entry address.
    /// @param entry Candidate function entry.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java
    explicit CreateFunctionCmd(AddressPtr entry)
        : CreateFunctionCmd(AddressSet(entry, entry), false) {}

    /// Construct a single-entry command with optional explicit body and source identity.
    /// @param name Optional explicit function name.
    /// @param entry Candidate function entry.
    /// @param body Optional complete body; absent selects flow computation.
    /// @param source Name provenance assigned by FunctionManager.
    /// @param findEntryPoint Whether to promote a location within an existing function.
    /// @param recreateFunction Whether to recompute an existing function body.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java
    CreateFunctionCmd(std::optional<std::string> name, AddressPtr entry, AddressSetView const* body,
        SourceType source, bool findEntryPoint = false, bool recreateFunction = false)
        : BackgroundCommand<Program>("Create Function", true, true, false),
          entries_(entry, entry), name_(std::move(name)), source_(source),
          findEntryPoint_(findEntryPoint), recreateFunction_(recreateFunction) {
        if (body) {
            body_.emplace(*body);
        }
    }

    /// Construct a single-entry command with a supplied body value.
    /// @param name Optional explicit function name.
    /// @param entry Function entry.
    /// @param body Complete function body.
    /// @param source Function name provenance.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java
    CreateFunctionCmd(std::optional<std::string> name, AddressPtr entry, AddressSet const& body,
        SourceType source)
        : CreateFunctionCmd(std::move(name), std::move(entry), std::addressof(body), source) {}

    /// Preserve Java callsites that pass null for the optional command name.
    /// @param name Null denotes source-generated naming.
    /// @param entry Candidate function entry.
    /// @param body Optional complete body.
    /// @param source Function name provenance.
    /// @param findEntryPoint Whether to promote a body location to its function entry.
    /// @param recreateFunction Whether to recompute an existing function body.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java
    CreateFunctionCmd(std::nullptr_t, AddressPtr entry, AddressSetView const* body,
        SourceType source, bool findEntryPoint = false, bool recreateFunction = false)
        : CreateFunctionCmd(std::nullopt, std::move(entry), body, source,
              findEntryPoint, recreateFunction) {}

    /// Preserve explicit-body callsites that pass a null function name.
    /// @param name Null denotes source-generated naming.
    /// @param entry Candidate function entry.
    /// @param body Complete caller-supplied function body.
    /// @param source Function name provenance.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java
    CreateFunctionCmd(std::nullptr_t, AddressPtr entry, AddressSetView const& body, SourceType source)
        : CreateFunctionCmd(std::nullopt, std::move(entry), std::addressof(body), source) {}

    /// Return the last function created by this command.
    /// @return Created function identity or null when none was created.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java
    FunctionPtr getFunction() const { return newFunction_; }

    /// Apply the source entry loop, preserving existing-function repair and cancellation behavior.
    /// @param program Program whose function manager receives real entities.
    /// @param monitor Progress/cancellation monitor.
    /// @return True only when every requested entry was created or already valid.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java
    bool applyTo(Program& program, TaskMonitor& monitor) override {
        monitor.initialize(entries_.getNumAddresses());
        std::int64_t count = 0;
        bool allSucceeded = true;
        auto iterator = entries_.getAddresses(true);
        while (iterator.hasNext() && !monitor.isCancelled()) {
            auto entry = iterator.next();
            monitor.setProgress(++count);
            auto existing = program.getFunctionManager().getFunctionAt(entry);
            if (findEntryPoint_) {
                auto containing = program.getFunctionManager().getFunctionContaining(entry);
                if (containing) {
                    if (!recreateFunction_ && containing->getBody().getNumAddresses() != 1) {
                        newFunction_ = containing;
                        continue;
                    }
                    entry = containing->getEntryPoint();
                    existing = containing;
                }
            }
            if (existing && !recreateFunction_ && existing->getBody().getNumAddresses() > 1) {
                newFunction_ = existing;
                continue;
            }
            try {
                if (existing) {
                    if (fixupFunctionBody(program, existing, monitor)) {
                        newFunction_ = existing;
                    }
                    else {
                        allSucceeded = false;
                    }
                    continue;
                }
                auto body = body_ ? AddressSet(*body_) : getFunctionBodyImpl(program, entry, false, &monitor);
                if (body.isEmpty() || !body.contains(entry)) {
                    allSucceeded = false;
                    continue;
                }
                auto codeUnit = program.getListing().getCodeUnitAt(entry);
                if (!codeUnit) {
                    allSucceeded = false;
                    continue;
                }
                newFunction_ = program.getFunctionManager().createFunction(name_, entry, body, source_);
                if (!newFunction_) {
                    allSucceeded = false;
                }
            }
            catch (OverlappingFunctionException const& error) {
                setStatusMsg(error.what());
                allSucceeded = false;
            }
            catch (std::exception const& error) {
                setStatusMsg(error.what());
                allSucceeded = false;
            }
        }
        return allSucceeded && !monitor.isCancelled();
    }

    /// Compute a function body with the source default of following non-call flow.
    /// @param program Program whose decoded instruction graph is traversed.
    /// @param entry Function entry.
    /// @return Computed body or singleton for an undecoded entry.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java
    static AddressSet getFunctionBody(Program& program, AddressPtr const& entry) {
        return getFunctionBodyImpl(program, entry, true, nullptr);
    }

    /// Compute a function body with monitored cancellation.
    /// @param monitor Progress/cancellation monitor.
    /// @param program Program whose decoded instruction graph is traversed.
    /// @param entry Function entry.
    /// @return Computed body or singleton for an undecoded entry.
    /// @throws CancelledException When cancellation is requested.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java
    static AddressSet getFunctionBody(TaskMonitor& monitor, Program& program, AddressPtr const& entry) {
        return getFunctionBodyImpl(program, entry, true, std::addressof(monitor));
    }

    /// Recompute a function body while excluding calls and other function boundaries.
    /// @param program Program containing the function.
    /// @param function Existing function whose entry/body will be repaired.
    /// @param monitor Progress/cancellation monitor.
    /// @return True when a nonempty changed body is installed or already valid.
    /// @throws CancelledException When cancellation is requested.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateFunctionCmd.java
    static bool fixupFunctionBody(Program& program, FunctionPtr const& function, TaskMonitor& monitor) {
        if (!function || function->isExternal()) {
            return false;
        }
        auto body = getFunctionBodyImpl(program, function->getEntryPoint(), false, std::addressof(monitor));
        if (body.isEmpty()) {
            return false;
        }
        if (function->getBody().hasSameAddresses(body)) {
            return true;
        }
        function->setBody(body);
        return true;
    }
};
}
