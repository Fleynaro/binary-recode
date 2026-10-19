/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve the source checked parse-conflict identity so ordinary
// bad bytes terminate one disassembly block instead of aborting the analyzer queue.
export module analyzers_new.model:UnknownInstructionException;
import std;
export namespace ghidra::program::model::lang {
/// Source invalid-instruction parse result; distinct from missing resources/infrastructure failures.
class UnknownInstructionException : public std::runtime_error {
public:
    /// Preserve the source default invalid-byte diagnostic.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/UnknownInstructionException.java (<init>())
    UnknownInstructionException() : std::runtime_error("Bytes do not form a legal instruction.") {}
    /// Retain a checked decoder diagnostic for the invalid bytes at a candidate address.
    /// @param message Sanitized parser description; not raw input bytes.
    /// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/lang/UnknownInstructionException.java (<init>(String))
    explicit UnknownInstructionException(std::string message) : std::runtime_error(std::move(message)) {}
};
}
