// Module purpose: provide the original ContextEvaluator default policy so a
// processor specialization overrides only relevant callbacks. These defaults are
// deliberately not used as a substitute for the constant-propagation evaluator.
export module analyzers_new.ContextEvaluatorAdapter;
import std;
import analyzers_new.model;
import analyzers_new.ContextEvaluator;
import analyzers_new.VarnodeContext;
import analyzers_new.reference_types;

export namespace ghidra::program::util {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::data;
using namespace ghidra::program::model::pcode;
using namespace ghidra::program::model::symbol;

/// Source-compatible no-policy callback adapter; concrete analyzers supply actual behavior.
class ContextEvaluatorAdapter : public ContextEvaluator {
public:
    /// Continue before p-code execution.
    /// @param context Current path state.
    /// @param instruction Instruction being evaluated.
    /// @return False; the adapter has no stopping policy.
    bool evaluateContextBefore(VarnodeContext&, const InstructionPtr&) override { return false; }
    /// Continue after p-code execution.
    /// @param context Updated path state.
    /// @param instruction Evaluated instruction.
    /// @return False; the adapter has no stopping policy.
    bool evaluateContext(VarnodeContext&, const InstructionPtr&) override { return false; }
    /// Reject unclassified candidate constants by default.
    /// @param context Current path state. @param instruction Source instruction.
    /// @param pcodeop Original opcode. @param constant Candidate target.
    /// @param size Candidate width. @param dataType Optional known datatype.
    /// @param refType Proposed reference type.
    /// @return Null; the adapter creates no references by itself.
    AddressPtr evaluateConstant(VarnodeContext&, const InstructionPtr&, std::int32_t,
        AddressPtr, std::int32_t, DataTypePtr, const RefType&) override { return nullptr; }
    /// Reject candidate references by default.
    /// @param context Current path state. @param instruction Source instruction.
    /// @param pcodeop Original opcode. @param address Resolved candidate.
    /// @param size Candidate width. @param dataType Optional known datatype.
    /// @param refType Proposed reference type.
    /// @return False; derived evaluators decide explicitly.
    bool evaluateReference(VarnodeContext&, const InstructionPtr&, std::int32_t,
        AddressPtr, std::int32_t, DataTypePtr, const RefType&) override { return false; }
    /// Continue after an unknown destination by default.
    /// @param context Current path state. @param instruction Unresolved jump.
    /// @return False; the adapter does not stop traversal.
    bool evaluateDestination(VarnodeContext&, const InstructionPtr&) override { return false; }
    /// Continue after a return operand by default.
    /// @param returnNode Raw RETURN input. @param context Current path state.
    /// @param instruction Returning instruction.
    /// @return False; the adapter does not stop traversal.
    bool evaluateReturn(const VarnodePtr&, VarnodeContext&, const InstructionPtr&) override { return false; }
    /// Preserve unknown state in the absence of an analyzer assumption.
    /// @param context Current path state. @param instruction Requesting instruction.
    /// @param node Unresolved p-code input.
    /// @return Null, indicating no synthetic value.
    std::optional<std::int64_t> unknownValue(VarnodeContext&, const InstructionPtr&, const VarnodePtr&) override { return std::nullopt; }
    /// Explore both conditional outcomes unless a derived policy says otherwise.
    /// @return True, matching the original adapter default.
    bool followFalseConditionalBranches() const override { return true; }
    /// Reject symbolic destinations absent a policy-specific trust rule.
    /// @param context Current path state. @param instruction Source instruction.
    /// @param address Symbolic target.
    /// @return False; symbolic destinations are not accepted by default.
    bool evaluateSymbolicReference(VarnodeContext&, const InstructionPtr&, AddressPtr) override { return false; }
    /// Reject external memory reads absent an explicit trust policy.
    /// @param context Current path state. @param address Candidate memory location.
    /// @return False; the adapter makes no trust assertion.
    bool allowAccess(VarnodeContext&, const AddressPtr&) override { return false; }
};
}
