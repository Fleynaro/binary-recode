/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: distinguish cooperative analyzer cancellation from analysis errors,
// preserving Ghidra's exact default message and null-aware message predicate.
export module analyzers_new.task:CancelledException;
import std;
export import :UsrException;

export namespace ghidra::util::exception {
/// User cancellation with the same nullable-message behavior as its Java source.
class CancelledException : public UsrException {
public:
    /// Literal used by Ghidra to distinguish ordinary cancellation from explanatory messages.
    static constexpr std::string_view DEFAULT_MESSAGE = "Operation cancelled";
    /// Create ordinary cooperative cancellation.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/exception/CancelledException.java
    CancelledException() : UsrException(std::string(DEFAULT_MESSAGE)) {}
    /// Create explanatory or null cancellation. @param msg Nullable message retained verbatim.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/exception/CancelledException.java
    explicit CancelledException(std::optional<std::string> msg) : UsrException(std::move(msg)) {}
    /// Identify the original default message. @return False for null and for any different text.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/exception/CancelledException.java
    bool isDefaultMessage() const { return getMessage() && *getMessage() == DEFAULT_MESSAGE; }
};
}
