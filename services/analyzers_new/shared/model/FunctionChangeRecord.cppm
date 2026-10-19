/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve the exact distinction between function signature and
// modifier changes. The scheduler routes these to different analyzer families;
// collapsing them into generic function changes would change runtime ordering.
export module analyzers_new.model:FunctionChangeRecord;
import std;
export import :ProgramChangeRecord;
import :Function;

export namespace ghidra::program::util {
/// Function-change event with the original independent signature/modifier predicates.
class FunctionChangeRecord final : public ProgramChangeRecord {
public:
    /// Original stable declaration order; UNSPECIFIED belongs to neither specialized category.
    enum class FunctionChangeType {
        /// Function purge amount changed.
        PURGE_CHANGED,
        /// Function inline flag changed.
        INLINE_CHANGED,
        /// Function no-return flag changed.
        NO_RETURN_CHANGED,
        /// Function compiler call-fixup changed.
        CALL_FIXUP_CHANGED,
        /// Return type changed, requiring signature analysis.
        RETURN_TYPE_CHANGED,
        /// Parameters changed, requiring signature analysis.
        PARAMETERS_CHANGED,
        /// Thunk state changed, requiring modifier analysis.
        THUNK_CHANGED,
        /// No specific change was supplied.
        UNSPECIFIED
    };
private:
    /// Effective source change type after null-to-UNSPECIFIED normalization.
    FunctionChangeType changeType;
protected:
    /// @return Dynamic record class name used by the original inherited toString.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/FunctionChangeRecord.java
    std::string_view className() const override { return "FunctionChangeRecord"; }
public:
    /// Capture the original function reference at its entry. @param function Nonnull changed function.
    /// @param changeType Nullable specific change; null becomes UNSPECIFIED.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/FunctionChangeRecord.java
    FunctionChangeRecord(const model::listing::FunctionPtr& function, std::optional<FunctionChangeType> changeType)
        : ProgramChangeRecord(ProgramEvent::FUNCTION_CHANGED, function->getEntryPoint(), function->getEntryPoint(),
            function, {}, {}), changeType(changeType.value_or(FunctionChangeType::UNSPECIFIED)) {}
    /// @return Effective original specific change type.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/FunctionChangeRecord.java
    FunctionChangeType getSpecificChangeType() const { return changeType; }
    /// @return Same affected function identity stored by the constructor.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/FunctionChangeRecord.java
    model::listing::FunctionPtr getFunction() const { return std::any_cast<model::listing::FunctionPtr>(getObject()); }
    /// @return True only for parameter or return-type changes.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/FunctionChangeRecord.java
    bool isFunctionSignatureChange() const {
        return changeType == FunctionChangeType::PARAMETERS_CHANGED || changeType == FunctionChangeType::RETURN_TYPE_CHANGED;
    }
    /// @return True only for the five source modifier categories, including purge and thunk state.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/util/FunctionChangeRecord.java
    bool isFunctionModifierChange() const {
        return changeType == FunctionChangeType::THUNK_CHANGED || changeType == FunctionChangeType::INLINE_CHANGED ||
            changeType == FunctionChangeType::NO_RETURN_CHANGED || changeType == FunctionChangeType::CALL_FIXUP_CHANGED ||
            changeType == FunctionChangeType::PURGE_CHANGED;
    }
};
}
