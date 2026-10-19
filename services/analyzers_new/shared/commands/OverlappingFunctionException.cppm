// Module purpose: distinguish source function-body overlap failures from generic
// listing errors so create/fixup commands can apply the original retry policy.
export module analyzers_new.OverlappingFunctionException;
import std;

export namespace ghidra::program::database::function {
/// Function body mutation conflicts with another function body.
/// Original: Ghidra/Features/Base/src/main/java/ghidra/program/database/function/OverlappingFunctionException.java
class OverlappingFunctionException : public std::runtime_error {
public:
    /// Retain a source-compatible overlap diagnostic.
    /// @param message Human-readable conflicting-body explanation.
    /// Original: Ghidra/Features/Base/src/main/java/ghidra/program/database/function/OverlappingFunctionException.java
    explicit OverlappingFunctionException(std::string message) : std::runtime_error(std::move(message)) {}
};
}
