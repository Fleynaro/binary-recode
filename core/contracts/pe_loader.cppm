// Module purpose: This module declares the executable-image loading boundary. It keeps shared callers independent of
// runtime infrastructure so implementations can be composed or replaced without changing the core interface.
export module recode.core.contracts.pe_loader;

import std;
import recode.core.architecture;
import recode.core.binary;
import recode.core.memory_region;
import recode.core.relocation;
import recode.core.symbol;
import recode.core.diagnostics;

export namespace recode::core::contracts {

/// Selects strictness and parsing breadth for a PE load.
struct LoadOptions {
    /// Whether malformed or unsupported PE structures cause loading to fail.
    bool strict{true};
    /// Whether PE data directories are parsed during loading.
    bool parse_directories{true};
    /// Largest image size accepted by the loader, in bytes.
    std::uint64_t maximum_image_size{1ULL << 30};
};

/// Contains serializable PE-specific diagnostics without exposing parser objects.
struct PeLoadDetails {
    /// PE machine architecture reported by the input image.
    std::string machine;
    /// Preferred virtual base address declared by the PE image.
    std::uint64_t image_base{};
    /// Relative virtual address of the PE entry point.
    std::uint32_t entry_point_rva{};
    /// Size of the mapped PE image, in bytes.
    std::uint32_t image_size{};
    /// Imported symbols declared by the binary image.
    std::vector<std::string> imports;
    /// Exported symbols declared by the binary image.
    std::vector<std::string> exports;
    /// Diagnostics collected while reading PE data directories.
    std::vector<std::string> directory_diagnostics;
};

/// Classifies whether a PE result contains all requested directories.
enum class PeParseStatus : std::uint8_t { complete, partial };

/// Carries generic image facts and the preserved PE directory summary.
struct PeLoadResult {
    /// Binary artifact carried by this request or result.
    BinaryArtifact artifact;
    /// Architecture selected for the loaded PE image.
    ArchitectureDescription architecture;
    /// Mapped memory regions in the target process.
    std::vector<MemoryRegion> memory_regions;
    /// Symbols imported by the binary image.
    std::vector<Symbol> imported_symbols;
    /// Symbols exported by the binary image.
    std::vector<Symbol> exported_symbols;
    /// Relocation records required to map the loaded image.
    std::vector<Relocation> relocations;
    /// Additional loader details that do not belong to the core result fields.
    PeLoadDetails details;
    /// Current lifecycle or completion state.
    PeParseStatus status{PeParseStatus::complete};
};

/// Parses and validates a primary binary artifact.
class IPELoader {
public:
    /// Releases a loader through its contract.
    virtual ~IPELoader() = default;

    /// Loads one artifact without mutating project persistence.
    /// @param artifact Binary artifact to load into the project.
    /// @param options Options that configure how this operation runs.
    [[nodiscard]] virtual Result<PeLoadResult> load(const BinaryArtifact& artifact, const LoadOptions& options) = 0;
};

} // namespace recode::core::contracts
