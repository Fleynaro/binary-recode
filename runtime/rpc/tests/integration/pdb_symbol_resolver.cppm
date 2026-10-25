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

    /// Returns the PE-relative address of any named PDB data record, including internal-linkage static storage.
    /// @param source_name Case-sensitive source-level data name represented by the PDB.
    /// @return Image-relative address suitable for adding to the loaded image base.
    /// @throws std::runtime_error If the PDB does not contain exactly one data record with this name.
    [[nodiscard]] std::uint64_t data_rva(std::string_view source_name) const;

    /// Adds a procedure RVA to the preferred image base with checked arithmetic.
    /// @param source_name Case-sensitive source-level or qualified procedure name represented by the PDB.
    /// @param preferred_image_base Preferred base read from the PE image or project workspace.
    /// @return Preferred virtual address of the named PDB procedure.
    /// @throws std::runtime_error If the symbol is missing, ambiguous, or the address overflows.
    [[nodiscard]] std::uint64_t function_address(std::string_view source_name,
                                                 std::uint64_t preferred_image_base) const;

    /// Adds a global data RVA to the preferred image base with checked arithmetic.
    /// @param source_name Case-sensitive source-level global data name represented by the PDB.
    /// @param preferred_image_base Preferred base read from the PE image or project workspace.
    /// @return Preferred virtual address of the named global data record.
    /// @throws std::runtime_error If the symbol is missing, ambiguous, or the address overflows.
    [[nodiscard]] std::uint64_t global_address(std::string_view source_name,
                                               std::uint64_t preferred_image_base) const;

    /// Adds any named PDB data RVA, including internal-linkage static storage, to the preferred image base.
    /// @param source_name Case-sensitive source-level data name represented by the PDB.
    /// @param preferred_image_base Preferred base read from the PE image or project workspace.
    /// @return Preferred virtual address of the named PDB data record.
    /// @throws std::runtime_error If the symbol is missing, ambiguous, or the address overflows.
    [[nodiscard]] std::uint64_t data_address(std::string_view source_name, std::uint64_t preferred_image_base) const;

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
    /// Maps every exact PDB data spelling, including S_LDATA32 records, for internal-linkage fixture variables.
    std::map<std::string, std::set<std::uint64_t>> data_;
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
    // PDB section-map dumps can contain one synthetic absolute-address segment after the PE's real sections.
    // Public, global-data, and guard symbols in that segment are linker constants rather than image RVAs.
    const auto absolute_address_section = parsed_image->sections().size() + 1U;
    for (const auto& symbol : parsed_pdb->symbols) {
        if (static_cast<std::size_t>(symbol.section) == absolute_address_section)
            continue;
        auto is_function = symbol.function;
        auto is_global = symbol.kind == "data" && symbol.global;
        auto is_data = symbol.kind == "data";
        if (symbol.kind == "public" && symbol.global) {
            if (symbol.section == 0U || symbol.section > parsed_image->sections().size())
                throw std::runtime_error("PDB public symbol refers to an invalid PE section: " + symbol.name);
            const auto& section = parsed_image->sections()[symbol.section - 1U];
            // Public records cover exported functions and data when the DBI stream omits a corresponding procedure
            // or global-data record. PE section permissions distinguish those public code entries from global data.
            is_function = (section.characteristics & pe::section_characteristics::memory_execute) != 0U;
            is_global = !is_function;
            is_data = is_global;
        }

        // The strict global map accepts only global records, while the broad data map also lets tests identify
        // internal-linkage storage such as a file-scope static; ambiguous local-static spellings are rejected later.
        if (!is_function && !is_global && !is_data)
            continue;

        const auto address = symbol_rva(symbol, parsed_image->sections());
        const auto decoded_name = demangler.demangle(symbol.name);
        const auto source_name = decoded_name.valid && decoded_name.function == is_function
                                     ? decoded_name.qualified_name
                                     : symbol.name;
        if (is_function) {
            functions_[source_name].insert(address);
            functions_[symbol.name].insert(address);
        }
        if (is_global) {
            globals_[source_name].insert(address);
            globals_[symbol.name].insert(address);
        }
        if (is_data) {
            data_[source_name].insert(address);
            data_[symbol.name].insert(address);
        }
    }
}

std::uint64_t PdbSymbolResolver::function_rva(std::string_view source_name) const {
    return require_rva(functions_, source_name, "function");
}

std::uint64_t PdbSymbolResolver::global_rva(std::string_view source_name) const {
    return require_rva(globals_, source_name, "global");
}

std::uint64_t PdbSymbolResolver::data_rva(std::string_view source_name) const {
    return require_rva(data_, source_name, "data");
}

std::uint64_t PdbSymbolResolver::function_address(std::string_view source_name,
                                                 std::uint64_t preferred_image_base) const {
    const auto rva = function_rva(source_name);
    if (rva > (std::numeric_limits<std::uint64_t>::max)() - preferred_image_base)
        throw std::runtime_error("Fixture PDB function address overflows the preferred image base: " +
                                 std::string{source_name});
    return preferred_image_base + rva;
}

std::uint64_t PdbSymbolResolver::global_address(std::string_view source_name,
                                               std::uint64_t preferred_image_base) const {
    const auto rva = global_rva(source_name);
    if (rva > (std::numeric_limits<std::uint64_t>::max)() - preferred_image_base)
        throw std::runtime_error("Fixture PDB global address overflows the preferred image base: " +
                                 std::string{source_name});
    return preferred_image_base + rva;
}

std::uint64_t PdbSymbolResolver::data_address(std::string_view source_name,
                                              std::uint64_t preferred_image_base) const {
    const auto rva = data_rva(source_name);
    if (rva > (std::numeric_limits<std::uint64_t>::max)() - preferred_image_base)
        throw std::runtime_error("Fixture PDB data address overflows the preferred image base: " +
                                 std::string{source_name});
    return preferred_image_base + rva;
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
