/* ###
 * IP: GHIDRA
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
// Module purpose: Preserve the original assertion exception category and message
// constructors so translated commands do not collapse assertions into ordinary
// range errors. C++ exception_ptr retains the original caught exception object.
export module analyzers_new.AssertException;
import std;
export namespace ghidra::util::exception {
/// Signals an invariant the original Ghidra implementation regards as impossible.
class AssertException : public std::runtime_error {
    /// Retained original cause, empty for the source message-only constructors.
    std::exception_ptr cause_;
    /// Extract the source cause message without consuming the exception object.
    /// @param cause Captured exception, possibly absent.
    /// @return Caught exception message, or a fallback category when it is not standard.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/exception/AssertException.java
    static std::string causeMessage(std::exception_ptr cause) {
        if (!cause) return "null";
        try { std::rethrow_exception(cause); }
        catch (const std::exception& error) { return error.what(); }
        catch (...) { return "Throwable"; }
    }
public:
    /// Preserve the exact original default assertion message.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/exception/AssertException.java
    AssertException() : std::runtime_error("Unexpected Error") {}
    /// Retain an explicit assertion diagnostic.
    /// @param msg Original message supplied by the invariant boundary.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/exception/AssertException.java
    explicit AssertException(std::string msg) : std::runtime_error(std::move(msg)) {}
    /// Preserve the cause-derived source message and retain that cause.
    /// @param cause Captured original exception, normally current_exception().
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/exception/AssertException.java
    explicit AssertException(std::exception_ptr cause)
        : std::runtime_error("Unexpected Error: " + causeMessage(cause)), cause_(std::move(cause)) {}
    /// Preserve an explicit message and the original cause independently.
    /// @param message Explicit assertion diagnostic.
    /// @param throwable Captured original exception.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/exception/AssertException.java
    AssertException(std::string message, std::exception_ptr throwable)
        : std::runtime_error(std::move(message)), cause_(std::move(throwable)) {}
    /// Expose retained causal identity for diagnostics without rethrowing it.
    /// @return Original exception pointer, or empty when no cause was supplied.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/exception/AssertException.java (inherited Throwable.getCause mapping)
    std::exception_ptr getCause() const noexcept { return cause_; }
};
}
