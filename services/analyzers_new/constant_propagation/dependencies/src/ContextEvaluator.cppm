// Module purpose: define the callbacks through which the source symbolic engine
// lets analyzers inspect pre/post instruction state and accept computed targets.
// Keeping policy outside the executor preserves X86Analyzer's precise LEA override.
export module analyzers_new.ContextEvaluator;
import std;
import analyzers_new.model;
import analyzers_new.VarnodeContext;
import analyzers_new.reference_types;

export namespace ghidra::program::util {
using namespace ghidra::program::model::address;
using namespace ghidra::program::model::listing;
using namespace ghidra::program::model::data;
using namespace ghidra::program::model::pcode;
using namespace ghidra::program::model::symbol;

/// Callback contract consulted around p-code instructions and computed destinations.
class ContextEvaluator {
public:
    /// Allow policy to stop before any p-code effect is applied.
    /// @param context Current path's register and memory facts.
    /// @param instruction Instruction about to be evaluated.
    /// @return True requests early termination of the current symbolic flow.
    virtual bool evaluateContextBefore(VarnodeContext& context, const InstructionPtr& instruction) = 0;
    /// Allow policy to stop after all supported instruction p-code has executed.
    /// @param context Updated path state.
    /// @param instruction Instruction whose effects have been applied.
    /// @return True requests early termination of the current symbolic flow.
    virtual bool evaluateContext(VarnodeContext& context, const InstructionPtr& instruction) = 0;
    /// Decide whether a computed constant can denote a useful target address.
    /// @param context Current path state.
    /// @param instruction Instruction producing the candidate.
    /// @param pcodeop Original p-code opcode number.
    /// @param constant Candidate in the selected instruction address space.
    /// @param size Memory access width, or zero for flow.
    /// @param dataType Known data type or null.
    /// @param refType Proposed reference semantics.
    /// @return Accepted/replaced address, or null when rejected.
    virtual AddressPtr evaluateConstant(VarnodeContext& context, const InstructionPtr& instruction,
        std::int32_t pcodeop, AddressPtr constant, std::int32_t size, DataTypePtr dataType,
        const RefType& refType) = 0;
    /// Decide whether a resolved destination should be recorded as a reference.
    /// @param context Current path state.
    /// @param instruction Source instruction.
    /// @param pcodeop Original p-code opcode number.
    /// @param address Resolved target address.
    /// @param size Access width or zero for control flow.
    /// @param dataType Optional known type associated with the value.
    /// @param refType Proposed reference semantics.
    /// @return True when the executor should record the candidate.
    virtual bool evaluateReference(VarnodeContext& context, const InstructionPtr& instruction,
        std::int32_t pcodeop, AddressPtr address, std::int32_t size,
        DataTypePtr dataType, const RefType& refType) = 0;
    /// Inspect an unresolved computed jump destination.
    /// @param context Current path state.
    /// @param instruction Jump with no known destination.
    /// @return True requests stopping the current flow.
    virtual bool evaluateDestination(VarnodeContext& context, const InstructionPtr& instruction) = 0;
    /// Inspect an explicit p-code return operand.
    /// @param returnNode Raw RETURN input node.
    /// @param context Current path state.
    /// @param instruction Returning instruction.
    /// @return True requests stopping the current flow.
    virtual bool evaluateReturn(const VarnodePtr& returnNode, VarnodeContext& context,
        const InstructionPtr& instruction) = 0;
    /// Supply an optional assumption for an otherwise unknown input.
    /// @param context Current path state.
    /// @param instruction Instruction requesting the assumption.
    /// @param node Unknown raw p-code input.
    /// @return Assumed signed value, or null to preserve unknown state.
    virtual std::optional<std::int64_t> unknownValue(VarnodeContext& context,
        const InstructionPtr& instruction, const VarnodePtr& node) = 0;
    /// Select whether a statically false conditional destination is still explored.
    /// @return True to explore both conditional outcomes.
    virtual bool followFalseConditionalBranches() const = 0;
    /// Decide whether an address in a symbolic/unknown space is a valid reference.
    /// @param context Current path state.
    /// @param instruction Source instruction.
    /// @param address Candidate symbolic target.
    /// @return True when the executor may record the symbolic destination.
    virtual bool evaluateSymbolicReference(VarnodeContext& context,
        const InstructionPtr& instruction, AddressPtr address) = 0;
    /// Decide whether scalar memory may be consulted for a path value.
    /// @param context Current path state.
    /// @param address Candidate memory byte.
    /// @return True when the read is permitted by analyzer policy.
    virtual bool allowAccess(VarnodeContext& context, const AddressPtr& address) = 0;
    /// Destroy policy implementations through the callback boundary.
    virtual ~ContextEvaluator() = default;
};
}
