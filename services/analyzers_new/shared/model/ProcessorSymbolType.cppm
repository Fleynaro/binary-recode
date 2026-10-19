/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve the processor-spec symbol classifications consumed by
// EntryPointAnalyzer; these two source names distinguish bytes already containing
// code from a memory slot containing a code pointer.
export module analyzers_new.model:ProcessorSymbolType;
import std;
export namespace ghidra::program::model::util {
/// Exact processor-spec vocabulary; absence is represented by optional values in AddressLabelInfo.
enum class ProcessorSymbolType {
    /// Address contains processor-declared executable code.
    CODE,
    /// Address contains a pointer to processor-declared executable code.
    CODE_PTR
};
/// Parse the source's two case-insensitive ASCII processor-spec keys.
/// @param value Nullable source spelling; non-ASCII case folding remains outside current PSPEC inputs.
/// @return Null for absent value, otherwise exact classification; unknown values throw.
/// Original: Ghidra/Framework/SoftwareModeling/src/main/java/ghidra/program/model/util/ProcessorSymbolType.java (getType)
inline std::optional<ProcessorSymbolType> getProcessorSymbolType(std::optional<std::string> value) {
    if (!value) return std::nullopt;
    for (char& c : *value) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + ('a' - 'A'));
    if (*value == "code") return ProcessorSymbolType::CODE;
    if (*value == "code_ptr") return ProcessorSymbolType::CODE_PTR;
    throw std::invalid_argument("unsupported symbol type: " + *value);
}
}
