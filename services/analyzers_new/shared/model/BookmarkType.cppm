/* Licensed under the Apache License, Version 2.0. See http://www.apache.org/licenses/LICENSE-2.0. */
// Module purpose: preserve the exact serialized bookmark type keys used by
// analyzer diagnostics and error cleanup. GUI marker/icon configuration is
// outside the headless analyzer call path and is not represented as fake state.
export module analyzers_new.model:BookmarkType;
import std;
export namespace ghidra::program::model::listing {
/// Source bookmark category vocabulary; constants are persisted entity type names.
class BookmarkType {
public:
    /// Original user-authored note category.
    static constexpr std::string_view NOTE = "Note";
    /// Original informational category.
    static constexpr std::string_view INFO = "Info";
    /// Original error category used by disassembly cleanup.
    static constexpr std::string_view ERROR = "Error";
    /// Original warning category.
    static constexpr std::string_view WARNING = "Warning";
    /// Original analysis-result category used by patterns and reference discovery.
    static constexpr std::string_view ANALYSIS = "Analysis";
};
}
