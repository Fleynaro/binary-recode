// Module purpose: expose Ghidra's checked code-unit insertion failure as a distinct
// error type so commands can preserve insertion-versus-unsupported-operation paths.
export module analyzers_new.CodeUnitInsertionException;
import std;

export namespace ghidra::program::model::util {
/// A listing rejected creation of a code unit because of a conflict or invalid span.
/// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/util/CodeUnitInsertionException.java
class CodeUnitInsertionException : public std::runtime_error {
public:
    /// Retain the source diagnostic explaining why insertion was rejected.
    /// @param message Human-readable insertion failure.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/util/CodeUnitInsertionException.java
    explicit CodeUnitInsertionException(std::string message) : std::runtime_error(std::move(message)) {}
};
}
