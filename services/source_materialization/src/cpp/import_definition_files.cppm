// Module purpose: Converts imported function records captured by runtime into deterministic Windows module-definition files.
// This pure formatter has no database or filesystem access, so runtime can keep project queries and one-time publication
// on its lifecycle boundary while this module owns path normalization and DEF syntax.
export module recode.services.source_materialization.import_definition_files;

import std;

export namespace recode::services::source_materialization {

/// One imported function's original DLL spelling and exact PE export name.
struct ImportedFunctionExport final {
    /// Original Ghidra library namespace, such as `KERNEL32_DLL` or `KERNEL32.DLL`.
    std::string library_name;
    /// Export name from the imported function record; ordinal-only imports are not represented by this contract.
    std::string function_name;
};

/// A project-relative path and its complete deterministic `.def` file contents.
struct ImportDefinitionFile final {
    /// Relative path adjacent to the generated DLL header, under `recode/libs/`.
    std::filesystem::path relative_path;
    /// Windows module-definition file body with one unique export per line.
    std::string content;
};

/// Groups imported function records by DLL and emits safe, deterministic module-definition text.
/// @param functions Imported function library and export names supplied from the project database.
/// @return One `.def` file per DLL, or an error when an input cannot be represented safely in DEF syntax.
[[nodiscard]] std::expected<std::vector<ImportDefinitionFile>, std::string>
render_import_definition_files(std::span<const ImportedFunctionExport> functions) {
    std::map<std::string, std::set<std::string>, std::less<>> exports_by_library;
    constexpr std::string_view namespace_suffix{"_dll"};
    constexpr std::string_view dll_suffix{".dll"};
    for (const auto& function : functions) {
        if (function.library_name.empty() || function.function_name.empty())
            return std::unexpected("An imported function is missing its DLL or export name.");
        if (function.function_name.find_first_of("\r\n=,") != std::string::npos ||
            std::ranges::any_of(function.function_name, [](unsigned char value) { return value < 0x20U; }))
            return std::unexpected("An imported export name contains characters that are unsafe in a DEF file.");
        auto library = function.library_name;
        std::ranges::transform(library, library.begin(), [](unsigned char value) {
            return static_cast<char>(std::tolower(value));
        });
        if (library.ends_with(namespace_suffix))
            library.replace(library.size() - namespace_suffix.size(), namespace_suffix.size(), dll_suffix);
        else if (!library.ends_with(dll_suffix))
            library += dll_suffix;
        const auto base = std::filesystem::path{library}.filename().string();
        if (base.empty() || base == "." || base == ".." ||
            std::ranges::any_of(base, [](unsigned char value) {
                return !(std::isalnum(value) || value == '.' || value == '_' || value == '-');
            }))
            return std::unexpected("An imported DLL name cannot be used as a safe generated file name.");
        exports_by_library[base].emplace(function.function_name);
    }

    std::vector<ImportDefinitionFile> result;
    result.reserve(exports_by_library.size());
    for (const auto& [library, exports] : exports_by_library) {
        std::string content = "LIBRARY \"" + library + "\"\n\nEXPORTS\n";
        for (const auto& name : exports)
            content += "    " + name + "\n";
        auto stem = library.substr(0U, library.size() - dll_suffix.size());
        result.push_back({std::filesystem::path{"libs"} / (stem + ".def"), std::move(content)});
    }
    return result;
}

} // namespace recode::services::source_materialization
