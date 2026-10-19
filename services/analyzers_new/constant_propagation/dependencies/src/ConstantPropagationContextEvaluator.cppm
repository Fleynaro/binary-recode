// Module purpose: implement the shared constant-reference acceptance policy used
// by ConstantPropagationAnalyzer and specialized processor evaluators. It screens
// speculative constants and delegates final reference storage to SymbolicPropogator.
export module analyzers_new.ConstantPropagationContextEvaluator;
import std;
import analyzers_new.model;
import analyzers_new.task;
import analyzers_new.ContextEvaluatorAdapter;
import analyzers_new.VarnodeContext;
import analyzers_new.reference_types;

export namespace ghidra::app::plugin::core::analysis {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::data;
using namespace ghidra::program::model::pcode;
using namespace ghidra::program::model::symbol;
using ghidra::program::util::ContextEvaluatorAdapter;
using ghidra::program::util::VarnodeContext;
using ghidra::util::task::TaskMonitor;

/// Source-policy evaluator for speculative constants and computed references.
class ConstantPropagationContextEvaluator : public ContextEvaluatorAdapter {
    /// Monitor retained from the analyzer operation for source-compatible construction.
    TaskMonitor& monitor_;
    /// Whether reads from writable blocks may contribute a trusted value.
    bool trustMemoryWrite_;
    /// Whether analyzer policy permits pointed-to complex data creation.
    bool createDataFromPointers_ = false;
    /// Lower bound for speculative constants from the start of a space.
    std::int64_t minSpeculativeOffset_ = 1024;
    /// Exclusion distance from the maximum address of a space.
    std::int64_t maxSpeculativeOffset_ = 256;
    /// Minimum computed load/store offset unless the reference is known/direct.
    std::int64_t minStoreLoadOffset_ = 4;
    /// Unresolved computed jump sites retained for downstream switch analysis.
    AddressSet destinationSet_;

    /// Compute a signed-safe distance between two address offsets.
    /// @param left First signed offset bit pattern.
    /// @param right Second signed offset bit pattern.
    /// @return Unsigned absolute distance without signed-overflow behavior.
    static std::uint64_t distance(std::int64_t left, std::int64_t right) {
        auto a = static_cast<std::uint64_t>(left);
        auto b = static_cast<std::uint64_t>(right);
        return left >= right ? a - b : b - a;
    }

public:
    /// Bind source analysis policy to the active task monitor.
    /// @param monitor Cancellation/progress monitor from the analyzer callback.
    /// @param trustMemoryWrite True to permit potentially writable memory reads.
    explicit ConstantPropagationContextEvaluator(TaskMonitor& monitor, bool trustMemoryWrite = false)
        : monitor_(monitor), trustMemoryWrite_(trustMemoryWrite) {}

    /// Update the writable-memory read policy.
    /// @param trustWritableMemory True to trust values from writable memory.
    /// @return This evaluator for source-style fluent option setup.
    ConstantPropagationContextEvaluator& setTrustWritableMemory(bool trustWritableMemory) {
        trustMemoryWrite_ = trustWritableMemory;
        return *this;
    }

    /// Set the speculative address floor used for constant candidates.
    /// @param minimum Minimum acceptable nonnegative offset for ordinary spaces.
    /// @return This evaluator for fluent configuration.
    ConstantPropagationContextEvaluator& setMinSpeculativeOffset(std::int64_t minimum) {
        minSpeculativeOffset_ = minimum;
        return *this;
    }

    /// Set the distance from the address-space maximum that remains suspect.
    /// @param maximumDistance Excluded distance from the space end.
    /// @return This evaluator for fluent configuration.
    ConstantPropagationContextEvaluator& setMaxSpeculativeOffset(std::int64_t maximumDistance) {
        maxSpeculativeOffset_ = maximumDistance;
        return *this;
    }

    /// Set the minimum non-direct load/store reference offset.
    /// @param minimum Minimum offset at either end of an ordinary address space.
    /// @return This evaluator for fluent configuration.
    ConstantPropagationContextEvaluator& setMinStoreLoadOffset(std::int64_t minimum) {
        minStoreLoadOffset_ = minimum;
        return *this;
    }

    /// Enable or disable data-type-guided creation from pointer candidates.
    /// @param enabled Source option state retained for policy consumers.
    /// @return This evaluator for fluent configuration.
    ConstantPropagationContextEvaluator& setCreateComplexDataFromPointers(bool enabled) {
        createDataFromPointers_ = enabled;
        return *this;
    }

    /// Read potential computed-jump sites whose target was not resolved.
    /// @return Evaluator-owned destination set valid for its lifetime.
    const AddressSet& getDestinationSet() const { return destinationSet_; }

    /// Reject low, near-end, and common sign-extension constant sentinels.
    /// @param context Current path state, used to access the owning Program.
    /// @param instruction Instruction producing the candidate.
    /// @param pcodeop Original opcode that consumed the value.
    /// @param constant Candidate address in its resolved address space.
    /// @param size Access width, zero for control flow.
    /// @param dataType Optional data type evidence.
    /// @param refType Candidate reference semantics.
    /// @return The unchanged accepted address or null when the value is speculative noise.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationContextEvaluator.java
    AddressPtr evaluateConstant(VarnodeContext&, const InstructionPtr&, std::int32_t,
        AddressPtr constant, std::int32_t, DataTypePtr, const RefType&) override {
        if (!constant) return nullptr;
        auto& space = constant->getAddressSpace();
        auto offset = constant->getAddressableWordOffset();
        if (!space.isExternalSpace()) {
            auto maximum = space.getMaxAddress()->getAddressableWordOffset();
            if (((offset >= 0 && offset < minSpeculativeOffset_) ||
                    distance(maximum, offset) < static_cast<std::uint64_t>(std::max<std::int64_t>(0, maxSpeculativeOffset_))) ||
                offset == 0xffffffffLL || offset == 0xffffLL || offset == -1LL)
                return nullptr;
        }
        return constant;
    }

    /// Apply the original minimum-distance rule before reference creation.
    /// @param context Current path state.
    /// @param instruction Instruction producing the candidate.
    /// @param pcodeop Original opcode number; COPY preserves the source direct-copy exception.
    /// @param address Resolved destination address.
    /// @param size Referenced item width.
    /// @param dataType Optional inferred data type.
    /// @param refType Candidate flow/data semantics.
    /// @return True when the source operation is eligible for a reference.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationContextEvaluator.java
    bool evaluateReference(VarnodeContext&, const InstructionPtr& instruction, std::int32_t pcodeop,
        AddressPtr address, std::int32_t, DataTypePtr, const RefType& refType) override {
        if (!address) return false;
        if (refType.isCall() && !refType.isComputed() && pcodeop == 0) return true;
        auto& space = address->getAddressSpace();
        if (space.isExternalSpace()) return true;
        auto offset = address->getAddressableWordOffset();
        auto maximum = space.getMaxAddress()->getAddressableWordOffset();
        if (pcodeop != 1 && ((offset >= 0 && offset < minStoreLoadOffset_) ||
                distance(maximum, offset) < static_cast<std::uint64_t>(std::max<std::int64_t>(0, minStoreLoadOffset_)))) {
            // Ghidra accepts known (non-constant-space) near targets only for one-op instructions.
            auto isConstantAddress = address->isConstantAddress();
            auto isMultiOperation = instruction && instruction->getPcode().size() > 1U;
            if (isConstantAddress || isMultiOperation) return false;
        }
        return true;
    }

    /// Record unresolved jump sites when no meaningful outgoing flow reference exists.
    /// @param context Current path state.
    /// @param instruction Candidate instruction with an unresolved destination.
    /// @return False; destination collection is advisory and does not abort propagation.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/analysis/ConstantPropagationContextEvaluator.java
    bool evaluateDestination(VarnodeContext&, const InstructionPtr& instruction) override {
        if (!instruction || !instruction->getFlowType().isJump()) return false;
        auto refs = instruction->getReferencesFrom();
        if (refs.empty() || (refs.size() == 1U && refs.front()->getReferenceType().isData()))
            destinationSet_.addRange(instruction->getMinAddress(), instruction->getMinAddress());
        return false;
    }

    /// Preserve the source evaluator's non-stopping return default.
    /// @param returnNode RETURN operand inspected by processor-specific policies.
    /// @param context Current path state.
    /// @param instruction Returning instruction.
    /// @return False; no return-specific stop condition is installed.
    bool evaluateReturn(const VarnodePtr&, VarnodeContext&, const InstructionPtr&) override { return false; }

    /// Avoid synthesizing assumptions for unmodeled processor inputs.
    /// @param context Current path state.
    /// @param instruction Requesting instruction.
    /// @param node Unknown p-code input.
    /// @return Null so an unmodeled register remains unknown.
    std::optional<std::int64_t> unknownValue(VarnodeContext&, const InstructionPtr&, const VarnodePtr&) override {
        return std::nullopt;
    }

    /// Preserve the source default of exploring both conditional outcomes.
    /// @return True even when the path condition was evaluated as false.
    bool followFalseConditionalBranches() const override { return true; }

    /// Reject symbolic references until the corresponding symbolic-space model exists.
    /// @param context Current path state.
    /// @param instruction Source instruction.
    /// @param address Candidate symbolic destination.
    /// @return False; only concrete addresses are accepted by this slice.
    bool evaluateSymbolicReference(VarnodeContext&, const InstructionPtr&, AddressPtr) override { return false; }

    /// Enforce the configured writable-memory trust option.
    /// @param context Current path state.
    /// @param address Candidate memory address.
    /// @return True only when writable memory reads were explicitly enabled.
    bool allowAccess(VarnodeContext&, const AddressPtr&) override { return trustMemoryWrite_; }
};
}
