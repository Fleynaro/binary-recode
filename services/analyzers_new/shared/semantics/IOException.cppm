// Module purpose: Keep Java's checked I/O exception category distinct from model,
// insertion, and assertion failures while transferring the string-model parser.
// The native resource adapter throws this category at its original Java I/O boundaries.
export module analyzers_new.IOException;
import std;
export namespace java::io {
/// Source-language I/O failure carrying a stable diagnostic and optional cause.
class IOException : public std::runtime_error {
    /// Original resource/parser cause, empty for message-only failures.
    std::exception_ptr cause_;
public:
    /// Construct the explicit message produced by the original resource/parser branch.
    /// @param message Original English I/O diagnostic.
    /// Original dependency: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/NGramUtils.java (java.io.IOException)
    explicit IOException(std::string message) : std::runtime_error(std::move(message)) {}
    /// Retain a native resource failure as the source I/O cause.
    /// @param message Original parser/resource diagnostic.
    /// @param cause Captured underlying exception.
    /// Original dependency: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/NGramUtils.java (java.io.IOException)
    IOException(std::string message, std::exception_ptr cause)
        : std::runtime_error(std::move(message)), cause_(std::move(cause)) {}
    /// Expose the retained I/O cause for correlated diagnostics.
    /// @return Original exception pointer, or empty for a source message-only error.
    /// Original dependency: Ghidra/Features/Base/src/main/java/ghidra/app/plugin/core/string/NGramUtils.java (inherited Throwable.getCause mapping)
    std::exception_ptr getCause() const noexcept { return cause_; }
};
}
