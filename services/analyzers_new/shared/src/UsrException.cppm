/*
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy at http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software distributed
 * under the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS.
 */
// Module purpose: retain Ghidra's checked-exception message/cause contract at native
// analyzer boundaries. C++ does not have checked exceptions; the nullable Java
// message remains observable independently of the nonnull std::exception::what().
export module analyzers_new.task:UsrException;
import std;

export namespace ghidra::util::exception {
/// Base for translated user/cancellation exceptions; owns its nullable message and cause.
class UsrException : public std::exception {
    /// Java null and an empty message are distinct values.
    std::optional<std::string> message_;
    /// Retains the native cause without extending a caller's stack lifetime.
    std::exception_ptr cause_;
public:
    /// Construct the Java no-message form.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/exception/UsrException.java
    UsrException() = default;
    /// Construct a nullable-message exception. @param msg Java message, including null.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/exception/UsrException.java
    explicit UsrException(std::optional<std::string> msg) : message_(std::move(msg)) {}
    /// Preserve the causal exception. @param msg Nullable message. @param cause Owning exception handle.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/exception/UsrException.java
    UsrException(std::optional<std::string> msg, std::exception_ptr cause)
        : message_(std::move(msg)), cause_(std::move(cause)) {}
    /// Release owned exception metadata through the polymorphic native base.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/exception/UsrException.java
    ~UsrException() override = default;
    /// Read the nullable Java message. @return Reference valid for this exception's lifetime.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/exception/UsrException.java (inherited Exception.getMessage)
    const std::optional<std::string>& getMessage() const noexcept { return message_; }
    /// Read the causal handle. @return Null handle when the original constructor had no cause.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/exception/UsrException.java (inherited Throwable.getCause)
    const std::exception_ptr& getCause() const noexcept { return cause_; }
    /// Bridge native diagnostics. @return Empty C string for Java null; getMessage preserves the distinction.
    /// Original: Ghidra/Framework/Utility/src/main/java/ghidra/util/exception/UsrException.java
    const char* what() const noexcept override { return message_ ? message_->c_str() : ""; }
};
}
