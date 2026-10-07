// Module purpose: Provides reusable test-only translation from source-level PDB function and global names to PE RVAs.
// RPC integration tests use these RVAs to address the current fixture build without embedding compiler-dependent
// layout constants, while production analysis and symbol naming remain outside this helper's responsibility.
export module recode.runtime.rpc.tests.pdb_symbol_resolver;

import analyzer_pdb_universal;
import analyzer_demangler_microsoft;
import pe_loader;
import std;

export namespace recode::runtime::rpc::tests {

/// Resolves named procedure and data records from a fixture PDB into addresses in its paired PE image.
/// The resolver owns only the resulting name-to-RVA maps; callers can retain it for many lookups without keeping
/// either parser's temporary file representation alive.
class PdbSymbolResolver final {
public:
    /// Loads PDB symbols and PE section metadata for one fixture binary.
    /// @param binary_path PE fixture whose sections define the final RVA for each PDB section-relative address.
    /// @param pdb_path Matching PDB path, or an empty path to use the binary path with a `.pdb` extension.
    /// @throws std::runtime_error If either file cannot be parsed or a relevant PDB section is invalid.
    explicit PdbSymbolResolver(const std::filesystem::path& binary_path,
                               const std::filesystem::path& pdb_path = {});

    /// Returns the PE-relative address of a procedure selected by its exact PDB source name.
    /// @param source_name Case-sensitive source-level or qualified procedure name represented by the PDB.
    /// @return Image-relative address suitable for adding to the loaded image base.
    /// @throws std::runtime_error If the PDB does not contain exactly one RVA for this procedure name.
    [[nodiscard]] std::uint64_t function_rva(std::string_view source_name) const;

    /// Returns the PE-relative address of a data record selected by its exact PDB source name.
    /// @param source_name Case-sensitive source-level global data name represented by the PDB.
    /// @return Image-relative address suitable for module-global RPC or patch identities.
    /// @throws std::runtime_error If the PDB does not contain exactly one RVA for this global data name.
    [[nodiscard]] std::uint64_t global_rva(std::string_view source_name) const;

private:
    /// Converts a requested section-relative symbol into an RVA with checked section and arithmetic bounds.
    /// @param symbol Parsed PDB symbol whose one-based section and offset locate the requested item.
    /// @param sections PE section table paired with the PDB's section numbering.
    /// @return Image-relative address that remains independent of the preferred image base.
    /// @throws std::runtime_error If the PDB section index is invalid or its RVA calculation overflows.
    [[nodiscard]] static std::uint64_t symbol_rva(const recode::pdb::universal::PdbSymbol& symbol,
                                                  const std::vector<pe::Section>& sections);

    /// Looks up one exact name and preserves clear diagnostics for missing or ambiguous fixture records.
    /// @param symbols Category-specific map built from parsed PDB records.
    /// @param source_name Exact source-level PDB name requested by the caller.
    /// @param category Human-readable category used in the missing-symbol diagnostic.
    /// @return The image-relative address for the named symbol.
    /// @throws std::runtime_error If `source_name` is missing or maps to more than one distinct RVA.
    [[nodiscard]] static std::uint64_t require_rva(const std::map<std::string, std::set<std::uint64_t>>& symbols,
                                                   std::string_view source_name, std::string_view category);

    /// Maps each exact PDB procedure name to its distinct section-translated image-relative addresses.
    std::map<std::string, std::set<std::uint64_t>> functions_;
    /// Maps each exact PDB global data name to its distinct section-translated image-relative addresses.
    std::map<std::string, std::set<std::uint64_t>> globals_;
};

} // namespace recode::runtime::rpc::tests

namespace recode::runtime::rpc::tests {

PdbSymbolResolver::PdbSymbolResolver(const std::filesystem::path& binary_path, const std::filesystem::path& pdb_path) {
    auto parsed_image = pe::PeLoader::load_file(binary_path);
    if (!parsed_image)
        throw std::runtime_error("Unable to load PE fixture for PDB symbol lookup: " + parsed_image.error().message);

    auto resolved_pdb_path = pdb_path;
    if (resolved_pdb_path.empty()) {
        resolved_pdb_path = binary_path;
        resolved_pdb_path.replace_extension(".pdb");
    }
    const auto parsed_pdb = recode::pdb::universal::PdbReader::parse(resolved_pdb_path);
    if (!parsed_pdb)
        throw std::runtime_error("Unable to parse fixture PDB for symbol lookup: " + parsed_pdb.error().message);

    const MicrosoftDemangler demangler;
    for (const auto& symbol : parsed_pdb->symbols) {
        auto is_function = symbol.function;
        auto is_global = symbol.kind == "data" && symbol.global;
        if (symbol.kind == "public" && symbol.global) {
            if (symbol.section == 0U || symbol.section > parsed_image->sections().size())
                throw std::runtime_error("PDB public symbol refers to an invalid PE section: " + symbol.name);
            const auto& section = parsed_image->sections()[symbol.section - 1U];
            // Public records cover exported functions and data when the DBI stream omits a corresponding procedure
            // or global-data record. PE section permissions distinguish those public code entries from global data.
            is_function = (section.characteristics & pe::section_characteristics::memory_execute) != 0U;
            is_global = !is_function;
        }

        // Global records and public data have stable module identities; S_LDATA32 stays out of this index even when
        // a function-local variable happens to share a source spelling.
        auto* destination = is_function ? &functions_ : is_global ? &globals_ : nullptr;
        if (destination == nullptr)
            continue;

        const auto address = symbol_rva(symbol, parsed_image->sections());
        const auto decoded_name = demangler.demangle(symbol.name);
        const auto source_name = decoded_name.valid && decoded_name.function == is_function
                                     ? decoded_name.qualified_name
                                     : symbol.name;
        (*destination)[source_name].insert(address);
        // Preserve direct access to the actual record spelling for tests that intentionally inspect mangled names.
        (*destination)[symbol.name].insert(address);
    }
}

std::uint64_t PdbSymbolResolver::function_rva(std::string_view source_name) const {
    return require_rva(functions_, source_name, "function");
}

std::uint64_t PdbSymbolResolver::global_rva(std::string_view source_name) const {
    return require_rva(globals_, source_name, "global");
}

std::uint64_t PdbSymbolResolver::symbol_rva(const recode::pdb::universal::PdbSymbol& symbol,
                                            const std::vector<pe::Section>& sections) {
    if (symbol.section == 0U || symbol.section > sections.size())
        throw std::runtime_error("PDB symbol refers to an invalid PE section: " + symbol.name);
    const auto section_rva = sections[symbol.section - 1U].virtual_address;
    if (symbol.offset > (std::numeric_limits<pe::Rva>::max)() - section_rva)
        throw std::runtime_error("PDB symbol RVA overflows the PE address range: " + symbol.name);
    return static_cast<std::uint64_t>(section_rva) + symbol.offset;
}

std::uint64_t PdbSymbolResolver::require_rva(const std::map<std::string, std::set<std::uint64_t>>& symbols,
                                             std::string_view source_name, std::string_view category) {
    const auto found = symbols.find(std::string{source_name});
    if (found == symbols.end())
        throw std::runtime_error("Fixture PDB is missing " + std::string{category} + " symbol: " +
                                 std::string{source_name});
    if (found->second.size() != 1U)
        throw std::runtime_error("Fixture PDB has ambiguous " + std::string{category} + " symbol name: " +
                                 std::string{source_name});
    return *found->second.begin();
}

} // namespace recode::runtime::rpc::tests
