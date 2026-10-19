// Module purpose: translate the directly used thunk-recognition and thunk-creation
// path from Ghidra. It recognizes a single terminal jump/call destination, rejects
// self-reference, creates a real destination function when necessary, then records
// thunk identity through the existing Function model.
export module analyzers_new.CreateThunkFunctionCmd;
import std;
import analyzers_new.model;
import analyzers_new.task;
import analyzers_new.command;
import analyzers_new.reference_types;
import analyzers_new.SourceType;
import analyzers_new.CreateFunctionCmd;
export import analyzers_new.OverlappingFunctionException;

export namespace ghidra::app::cmd::function {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::symbol;
using ghidra::program::database::function::OverlappingFunctionException;
using ghidra::util::task::TaskMonitor;
using ghidra::framework::cmd::BackgroundCommand;

/// Create or convert one function into a thunk to a resolved destination function.
class CreateThunkFunctionCmd final : public BackgroundCommand<Program> {
    /// Entry and explicit flow destination supplied by the caller or detector.
    AddressPtr entry_;
    AddressPtr target_;
    /// Optional caller-provided body; absent uses the original one-instruction thunk span.
    std::optional<AddressSet> body_;
    /// Side-effect checking distinguishes default discovery from explicit target creation.
    bool checkForSideEffects_ = true;
    FunctionPtr thunkFunction_;
    FunctionPtr referencedFunction_;

public:
    /// Construct source auto-detection with optional side-effect validation.
    /// @param entry Candidate thunk start.
    /// @param checkForSideEffects Whether discovery should reject apparent side effects.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateThunkFunctionCmd.java
    CreateThunkFunctionCmd(AddressPtr entry, bool checkForSideEffects)
        : BackgroundCommand<Program>("Create Thunk Function", false, false, false),
          entry_(std::move(entry)), checkForSideEffects_(checkForSideEffects) {}

    /// Construct explicit-target thunk creation.
    /// @param entry Thunk entry.
    /// @param body Optional complete body; null computes the direct-flow instruction span.
    /// @param referencedFunctionAddr Destination function address.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateThunkFunctionCmd.java
    CreateThunkFunctionCmd(AddressPtr entry, AddressSetView const* body, AddressPtr referencedFunctionAddr)
        : BackgroundCommand<Program>("Create Thunk Function", false, false, false),
          entry_(std::move(entry)), target_(std::move(referencedFunctionAddr)) {
        if (body) {
            body_.emplace(*body);
        }
    }

    /// Construct explicit-target thunk creation from an owned body value.
    /// @param entry Thunk entry.
    /// @param body Complete source body.
    /// @param referencedFunctionAddr Destination function address.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateThunkFunctionCmd.java
    CreateThunkFunctionCmd(AddressPtr entry, AddressSet const& body, AddressPtr referencedFunctionAddr)
        : CreateThunkFunctionCmd(std::move(entry), std::addressof(body), std::move(referencedFunctionAddr)) {}

    /// Apply a detected or explicit thunk target and update a real function record.
    /// @param program Program whose function manager owns source functions.
    /// @param monitor Cancellation monitor for destination creation.
    /// @return True when an existing or new function has been marked as a thunk.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateThunkFunctionCmd.java
    bool applyTo(Program& program, TaskMonitor& monitor) override {
        if (!entry_) {
            setStatusMsg("Thunk entry is null");
            return false;
        }
        if (!target_) {
            target_ = getThunkedAddr(program, entry_, checkForSideEffects_);
        }
        if (!target_ || target_->equals(entry_)) {
            setStatusMsg("Unable to resolve a non-circular thunk destination");
            return false;
        }
        auto& functions = program.getFunctionManager();
        thunkFunction_ = functions.getFunctionAt(entry_);
        referencedFunction_ = functions.getFunctionAt(target_);
        if (!referencedFunction_) {
            auto targetInstruction = program.getListing().getInstructionAt(target_);
            if (!targetInstruction) {
                setStatusMsg("Referenced function entry has no decoded instruction");
                return false;
            }
            CreateFunctionCmd createTarget(target_);
            if (!createTarget.applyTo(program, monitor)) {
                setStatusMsg(createTarget.getStatusMsg());
                return false;
            }
            referencedFunction_ = createTarget.getFunction();
        }
        if (!referencedFunction_ || referencedFunction_->getEntryPoint()->equals(entry_)) {
            setStatusMsg("Invalid circular thunk target");
            return false;
        }
        if (!thunkFunction_) {
            auto instruction = program.getListing().getInstructionAt(entry_);
            if (!instruction) {
                setStatusMsg("Thunk entry has no decoded instruction");
                return false;
            }
            auto body = body_ ? AddressSet(*body_) :
                AddressSet(instruction->getMinAddress(), instruction->getMaxAddress());
            if (!body.contains(entry_) || body.contains(target_)) {
                setStatusMsg("Thunk body is invalid or contains its destination");
                return false;
            }
            thunkFunction_ = functions.createFunction(std::nullopt, entry_, body, SourceType::DEFAULT);
            if (!thunkFunction_) {
                setStatusMsg("Function manager rejected thunk creation");
                return false;
            }
        }
        thunkFunction_->setThunkedFunction(referencedFunction_);
        setStatusMsg(std::nullopt);
        return true;
    }

    /// Return the function created or converted by this command.
    /// @return Thunk function or null before successful application.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateThunkFunctionCmd.java
    FunctionPtr getThunkFunction() const { return thunkFunction_; }

    /// Return the destination function resolved by this command.
    /// @return Referenced function or null before successful application.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateThunkFunctionCmd.java
    FunctionPtr getReferencedFunction() const { return referencedFunction_; }

    /// Identify a single unconditional jump or terminal call destination.
    /// @param program Program containing decoded instructions and references.
    /// @param entry Candidate thunk address.
    /// @return Destination address or null when control flow is not a simple thunk.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateThunkFunctionCmd.java
    static AddressPtr getThunkedAddr(Program& program, AddressPtr const& entry) {
        return getThunkedAddr(program, entry, true);
    }

    /// Resolve the direct flow used by the source simple-thunk fast path.
    /// @param program Program containing the candidate code.
    /// @param entry Candidate thunk address.
    /// @param checkForSideEffects True requires a nonconditional terminal jump/call.
    /// @return Its sole direct flow target, or null when side-effect policy rejects it.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateThunkFunctionCmd.java
    static AddressPtr getThunkedAddr(Program& program, AddressPtr const& entry, bool checkForSideEffects) {
        auto instruction = program.getListing().getInstructionAt(entry);
        if (!instruction) {
            return nullptr;
        }
        auto const& flow = instruction->getFlowType();
        if (!(flow.isJump() || flow.isCall()) || flow.isConditional()) {
            return nullptr;
        }
        if (checkForSideEffects && (!flow.isTerminal() || instruction->getDelaySlotDepth() != 0)) {
            return nullptr;
        }
        auto destinations = instruction->getFlows();
        if (destinations.size() != 1 || !destinations.front() || destinations.front()->equals(entry)) {
            return nullptr;
        }
        return destinations.front();
    }

    /// Test whether source thunk detection can identify an outgoing target.
    /// @param program Program containing the function.
    /// @param function Function whose entry is tested.
    /// @return True when the source direct-flow recognizer accepts its entry.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/cmd/function/CreateThunkFunctionCmd.java
    static bool isThunk(Program& program, FunctionPtr const& function) {
        return function && static_cast<bool>(getThunkedAddr(program, function->getEntryPoint()));
    }
};
}
