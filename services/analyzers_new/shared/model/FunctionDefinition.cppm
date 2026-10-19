/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: retain function-prototype datatype identity and source mutation
// contracts for pointer classification. The selected operand analyzer only tests
// this polymorphic identity; a complete FunctionSignature/ABI implementation is
// not manufactured by this abstract partial interface.
export module analyzers_new.model:FunctionDefinition;
import std;
export import :DataType;
import analyzers_new.SourceType;
export namespace ghidra::program::model::data {
/// Source parameter-definition identity; full signature materialization is not on the current cast path.
class ParameterDefinition;
/// Original deprecated convention vocabulary, defined by a future signature port.
enum class GenericCallingConvention;
/// Abstract function-prototype datatype used to distinguish code pointers from ordinary data pointers.
class FunctionDefinition : public DataType {
public:
    /// Replace the complete source argument definition array.
    /// @param args Retained parameter definitions in ordinal order.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/FunctionDefinition.java (setArguments)
    virtual void setArguments(const std::vector<std::shared_ptr<ParameterDefinition>>& args) = 0;
    /// Set fixed-length return storage type.
    /// @param type Fixed-length datatype; concrete implementations reject variable-size returns.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/FunctionDefinition.java (setReturnType)
    virtual void setReturnType(const DataTypePtr& type) = 0;
    /// Set nullable signature comment.
    /// @param comment Null clears the source comment.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/FunctionDefinition.java (setComment)
    virtual void setComment(std::optional<std::string> comment) = 0;
    /// Set variable argument semantics.
    /// @param hasVarArgs Whether callers may supply arguments beyond the declared list.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/FunctionDefinition.java (setVarArgs)
    virtual void setVarArgs(bool hasVarArgs) = 0;
    /// Set source no-return signature attribute.
    /// @param hasNoReturn Whether function execution cannot return normally.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/FunctionDefinition.java (setNoReturn)
    virtual void setNoReturn(bool hasNoReturn) = 0;
    /// Apply deprecated source generic convention.
    /// @param genericCallingConvention Original enum identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/FunctionDefinition.java (setGenericCallingConvention)
    virtual void setGenericCallingConvention(GenericCallingConvention genericCallingConvention) = 0;
    /// Apply compiler-associated calling convention.
    /// @param conventionName Nullable source name; unknown unsupported names are invalid input.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/FunctionDefinition.java (setCallingConvention)
    virtual void setCallingConvention(std::optional<std::string> conventionName) = 0;
    /// Replace one argument definition with source metadata/provenance.
    /// @param ordinal Zero-based argument. @param name Nullable name. @param dt Fixed storage datatype.
    /// @param comment Nullable description. @param source Exact source precedence identity.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/data/FunctionDefinition.java (replaceArgument)
    virtual void replaceArgument(int ordinal, std::optional<std::string> name, const DataTypePtr& dt,
        std::optional<std::string> comment, const symbol::SourceType& source) = 0;
};
}
