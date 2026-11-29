// Module purpose: This module pins the primary executable as a portable, immutable project input and records the
// loader mapping that gives its source bytes meaning. The manifest remains separate from event history so replay can
// resolve stable object content without trusting the informational path supplied when the project was imported.
module;

#include <openssl/evp.h>

export module recode.runtime.project.input_manifest;

import std;
import recode.core;
import recode.observability.telemetry;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.format_versions;
import pe_loader;

export namespace recode::runtime::project {

namespace core = recode::core;
namespace objects = recode::runtime::storage::objects;
namespace format_versions = recode::runtime::storage::format_versions;
namespace telemetry = recode::observability::telemetry;

/// Names the project-local format used to persist one portable primary input manifest.
inline constexpr std::string_view input_manifest_file_name{"input-manifest.v1"};
/// Separates captured executable bytes from other immutable project objects.
inline constexpr std::string_view primary_input_object_namespace{"binary-input"};
/// Identifies the first canonical primary-input object payload schema.
inline constexpr std::uint32_t primary_input_object_schema{format_versions::primary_input_object_schema};
/// Identifies the PE mapping contract recorded alongside the exact input bytes.
inline constexpr std::string_view primary_input_loader_version{"recode-pe-loader-mapping.v1"};

/// Describes the source-file and virtual-image relationship for one PE section.
struct InputSectionMapping final {
    /// Section label from the validated PE section table.
    std::string name;
    /// Relative virtual address at which the section is mapped.
    std::uint32_t virtual_address{};
    /// Total section bytes represented in the mapped image, including zero-filled tail bytes.
    std::uint32_t mapped_size{};
    /// File offset at which initialized section bytes begin.
    std::uint64_t source_file_offset{};
    /// Number of initialized section bytes backed by the original file.
    std::uint32_t source_file_size{};
    /// Number of mapped bytes supplied by PE zero-fill semantics instead of source bytes.
    std::uint32_t zero_fill_size{};
};

/// Captures content identity, PE mapping rules, and portable object location for a primary project input.
struct InputArtifactManifest final {
    /// Logical artifact identity retained independently from the object content address.
    core::ArtifactId artifact_id;
    /// Display name shown by project surfaces; it is metadata and never selects source bytes.
    std::string display_name;
    /// Original path retained for provenance and symbol-sidecar discovery only.
    std::string original_path;
    /// Format label validated by the loader.
    std::string format;
    /// Lowercase SHA-256 digest of the complete original source file.
    std::string sha256;
    /// Exact number of source-file bytes captured in the immutable object.
    std::uint64_t byte_size{};
    /// Content-addressed object reference that can restore the source without the original path.
    objects::ObjectReference object;
    /// Loader implementation contract used to derive the manifest mapping.
    std::string loader_version{primary_input_loader_version};
    /// Project address space in which mapped PE addresses are interpreted.
    std::string address_space{"ram"};
    /// Strictness option used while deriving the PE image.
    bool strict{true};
    /// Whether supported PE data directories were parsed.
    bool parse_directories{true};
    /// Upper bound applied to the image size by the PE parser.
    std::uint64_t maximum_image_size{1ULL << 30U};
    /// Preferred image base declared in the PE optional header; the parser does not apply process relocation.
    std::uint64_t preferred_image_base{};
    /// Relative virtual address of the declared PE entry point.
    std::uint32_t entry_point_rva{};
    /// Declared mapped image size in bytes.
    std::uint32_t image_size{};
    /// Number of validated base-relocation entries described by the image, not applied by this offline loader.
    std::uint64_t relocation_entry_count{};
    /// Header bytes represented in the mapped image before section mappings begin.
    std::uint32_t header_size{};
    /// Stable digest over the load options, image identity, sections, zero-fill, and patch state.
    std::string mapping_sha256;
    /// Section mappings that distinguish source bytes from PE zero-fill bytes.
    std::vector<InputSectionMapping> sections;
    /// Explicit count of project patch overlays applied after source mapping; current projects have none.
    std::uint64_t applied_patch_count{};
};

/// Holds the validated input manifest and a project-local file restored from its immutable source object.
struct PreparedInputArtifact final {
    /// Manifest fields used to bind loader output to exact input content and mapping rules.
    InputArtifactManifest manifest;
    /// Private project-local materialization passed to the existing PE file loader.
    std::filesystem::path resolved_path;
    /// Versioned manifest destination used after the PE parser supplies its mapping facts.
    std::filesystem::path manifest_path;
    /// Whether this project directory already contained a validated manifest before this load.
    bool manifest_preexisted{};
    /// Store handle used to verify and restore the immutable source object.
    std::shared_ptr<objects::ObjectStore> object_store;
};

/// Selects whether input preparation validates the optional original path or trusts only the pinned project copy.
enum class InputArtifactPreparationMode : std::uint8_t {
    /// Validate an existing source path against the pinned digest, or capture it when no manifest exists.
    verify_original_provenance,
    /// Ignore the informational source path and require the immutable object already captured in the project.
    pinned_project_copy,
    /// Ignore external provenance; if a migration has a project-local primary file, capture it once into the object store.
    capture_project_local_copy,
};

namespace detail {

/// Checks whether an existing canonical file is strictly contained by the project's canonical runtime directory.
/// @param parent Project runtime directory that is allowed to supply a migration-local primary binary.
/// @param candidate Candidate file whose canonical target must remain inside that runtime directory.
/// @return True for a strict descendant without parent traversal, false for errors or escaped targets.
[[nodiscard]] bool is_project_local_input(const std::filesystem::path& parent,
                                         const std::filesystem::path& candidate) {
    std::error_code error;
    const auto canonical_parent = std::filesystem::weakly_canonical(parent, error);
    if (error)
        return false;
    const auto canonical_candidate = std::filesystem::weakly_canonical(candidate, error);
    if (error)
        return false;
    const auto relative = canonical_candidate.lexically_relative(canonical_parent);
    if (relative.empty() || relative.is_absolute())
        return false;
    return std::ranges::none_of(relative, [](const auto& component) { return component == ".."; });
}

/// Holds the streamed identity of a file without retaining its full contents in application memory.
struct StreamedFileIdentity final {
    /// Lowercase SHA-256 computed over every byte read from the source file.
    std::string sha256;
    /// Number of bytes included in the digest.
    std::uint64_t byte_size{};
};

/// Computes SHA-256 in bounded chunks so a large source binary is never staged as one heap allocation.
/// @param path File whose exact content identity must be checked.
/// @return Streamed digest and byte length, or an actionable I/O/integrity diagnostic.
[[nodiscard]] core::Result<StreamedFileIdentity> fingerprint_file(const std::filesystem::path& path) {
    std::ifstream input{path, std::ios::binary};
    if (!input)
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "The primary input file could not be opened for verification",
                                                 "Restore the imported binary or use its captured project copy."));
    using DigestContext = std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)>;
    DigestContext digest{EVP_MD_CTX_new(), &EVP_MD_CTX_free};
    if (!digest || EVP_DigestInit_ex(digest.get(), EVP_sha256(), nullptr) != 1)
        return std::unexpected(core::Error::make(core::DiagnosticCode::unknown,
                                                 "OpenSSL could not initialize primary input verification"));
    std::array<unsigned char, 64U * 1024U> buffer{};
    std::uint64_t byte_size{};
    while (input) {
        input.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
        const auto read_size = input.gcount();
        if (read_size < 0 || static_cast<std::uint64_t>(read_size) >
                                 std::numeric_limits<std::uint64_t>::max() - byte_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "The primary input size exceeds the supported range"));
        const auto chunk_size = static_cast<std::size_t>(read_size);
        byte_size += static_cast<std::uint64_t>(chunk_size);
        if (chunk_size != 0U && EVP_DigestUpdate(digest.get(), buffer.data(), chunk_size) != 1)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unknown,
                                                     "OpenSSL could not update primary input verification"));
        if (input.bad())
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "The primary input could not be read completely",
                                                     "Check the source file and available disk space, then retry."));
    }
    if (!input.eof())
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "The primary input stopped before a complete end-of-file read"));
    std::array<unsigned char, EVP_MAX_MD_SIZE> raw_digest{};
    unsigned int digest_size{};
    if (EVP_DigestFinal_ex(digest.get(), raw_digest.data(), &digest_size) != 1 || digest_size != 32U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::unknown,
                                                 "OpenSSL could not finalize primary input verification"));
    constexpr std::string_view digits{"0123456789abcdef"};
    std::string sha256;
    sha256.reserve(64U);
    for (unsigned int index{}; index < digest_size; ++index) {
        sha256.push_back(digits[raw_digest[index] >> 4U]);
        sha256.push_back(digits[raw_digest[index] & 0x0fU]);
    }
    return StreamedFileIdentity{std::move(sha256), byte_size};
}

/// Writes a quoted UTF-8 text value followed by a line ending in the canonical manifest representation.
/// @param output Buffer receiving the manifest text.
/// @param value Bounded human-readable value that must preserve spaces and path separators.
void write_quoted(std::ostringstream& output, std::string_view value) {
    output << std::quoted(std::string{value}) << '\n';
}

/// Builds the bounded checksummed manifest body without depending on compiler-specific structure layout.
/// @param manifest Fully populated active-version primary input record.
/// @return Canonical text body; the caller appends its checksum line before publication.
[[nodiscard]] std::string serialize_manifest_body(const InputArtifactManifest& manifest) {
    std::ostringstream output;
    output << "RECODE_INPUT_MANIFEST " << format_versions::primary_input_manifest_schema << '\n';
    output << "portable 1\n";
    write_quoted(output, manifest.artifact_id.value());
    write_quoted(output, manifest.display_name);
    write_quoted(output, manifest.original_path);
    write_quoted(output, manifest.format);
    write_quoted(output, manifest.sha256);
    output << manifest.byte_size << '\n';
    write_quoted(output, manifest.object.object_namespace);
    output << manifest.object.schema_version << '\n';
    write_quoted(output, manifest.object.object_id.value());
    output << manifest.object.byte_length << '\n';
    write_quoted(output, manifest.loader_version);
    write_quoted(output, manifest.address_space);
    output << static_cast<unsigned int>(manifest.strict) << ' '
           << static_cast<unsigned int>(manifest.parse_directories) << ' ' << manifest.maximum_image_size << '\n';
    output << manifest.preferred_image_base << ' ' << manifest.entry_point_rva << ' ' << manifest.image_size << ' '
           << manifest.relocation_entry_count << ' ' << manifest.header_size << '\n';
    write_quoted(output, manifest.mapping_sha256);
    output << manifest.applied_patch_count << '\n';
    output << manifest.sections.size() << '\n';
    for (const auto& section : manifest.sections) {
        write_quoted(output, section.name);
        output << section.virtual_address << ' ' << section.mapped_size << ' ' << section.source_file_offset << ' '
               << section.source_file_size << ' ' << section.zero_fill_size << '\n';
    }
    return output.str();
}

/// Reads one quoted string and rejects missing tokens before they can become paths or identities.
/// @param input Manifest stream positioned at the next string field.
/// @param value Destination string receiving the decoded field.
/// @return True only when a complete quoted or whitespace-delimited string token was decoded.
[[nodiscard]] bool read_string(std::istream& input, std::string& value) {
    input >> std::quoted(value);
    return static_cast<bool>(input) && value.size() <= 1024U * 1024U;
}

/// Serializes a complete manifest beside its final path, then exposes it with one filesystem rename.
/// @param path Versioned manifest destination, which must not already exist.
/// @param manifest Validated content, object, and loader mapping.
/// @return Success after a complete flush and rename, or a storage diagnostic.
[[nodiscard]] core::Result<void> publish_manifest(const std::filesystem::path& path,
                                                  const InputArtifactManifest& manifest) {
    const auto body = serialize_manifest_body(manifest);
    const auto content = body + "checksum " + core::sha256_digest_hex(body) + "\n";
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error)
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to prepare the primary input manifest directory"));
    static std::atomic_uint64_t sequence{};
    const auto temporary = path.string() + ".tmp-" + std::to_string(sequence.fetch_add(1U));
    {
        std::ofstream output{temporary, std::ios::binary | std::ios::trunc};
        if (!output)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to create the primary input manifest staging file"));
        output.write(content.data(), static_cast<std::streamsize>(content.size()));
        output.flush();
        if (!output)
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to write the primary input manifest completely"));
    }
    std::filesystem::rename(temporary, path, error);
    if (error) {
        std::filesystem::remove(temporary, error);
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to atomically publish the primary input manifest"));
    }
    return {};
}

/// Parses and checksum-validates the active manifest before trusting any object location.
/// @param path Existing manifest path beneath the project runtime directory.
/// @return Validated manifest data or a corruption, unsupported-version, or I/O diagnostic.
[[nodiscard]] core::Result<InputArtifactManifest> read_manifest(const std::filesystem::path& path) {
    std::error_code error;
    const auto size = std::filesystem::file_size(path, error);
    constexpr std::uint64_t maximum_manifest_bytes{16U * 1024U * 1024U};
    if (error || size == 0U || size > maximum_manifest_bytes)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "The primary input manifest is missing or exceeds its format limit"));
    std::ifstream file{path, std::ios::binary};
    std::string content(static_cast<std::size_t>(size), '\0');
    file.read(content.data(), static_cast<std::streamsize>(content.size()));
    if (!file || file.gcount() != static_cast<std::streamsize>(content.size()))
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "The primary input manifest could not be read completely"));
    const auto checksum_line = content.rfind("\nchecksum ");
    if (checksum_line == std::string::npos || checksum_line + 10U + 65U != content.size())
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "The primary input manifest checksum record is malformed"));
    const auto body = std::string_view{content}.substr(0U, checksum_line + 1U);
    const auto declared_checksum = std::string_view{content}.substr(checksum_line + 10U, 64U);
    if (core::sha256_digest_hex(body) != declared_checksum)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "The primary input manifest checksum does not match its contents"));

    std::istringstream input{std::string{body}};
    InputArtifactManifest manifest;
    std::string magic;
    unsigned int version{};
    unsigned int portable{};
    std::string artifact_id;
    std::string object_id;
    if (!(input >> magic >> version) || magic != "RECODE_INPUT_MANIFEST")
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "The primary input manifest header is malformed"));
    if (version != format_versions::primary_input_manifest_schema)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported,
            "The primary input manifest version is unsupported: " + std::to_string(version),
            "Recreate the project from its primary inputs with the current runtime."));
    if (!(input >> magic >> portable) || magic != "portable" || portable != 1U ||
        !read_string(input, artifact_id) || !read_string(input, manifest.display_name) ||
        !read_string(input, manifest.original_path) || !read_string(input, manifest.format) ||
        !read_string(input, manifest.sha256) || !(input >> manifest.byte_size) ||
        !read_string(input, manifest.object.object_namespace) || !(input >> manifest.object.schema_version) ||
        !read_string(input, object_id) || !(input >> manifest.object.byte_length) ||
        !read_string(input, manifest.loader_version) || !read_string(input, manifest.address_space))
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "The primary input manifest has incomplete identity fields"));
    manifest.artifact_id = core::ArtifactId{std::move(artifact_id)};
    manifest.object.object_id = objects::ObjectId{std::move(object_id)};
    unsigned int strict{};
    unsigned int parse_directories{};
    if (!(input >> strict >> parse_directories >> manifest.maximum_image_size >> manifest.preferred_image_base >>
          manifest.entry_point_rva >> manifest.image_size >> manifest.relocation_entry_count >> manifest.header_size) ||
        strict > 1U || parse_directories > 1U || !read_string(input, manifest.mapping_sha256) ||
        !(input >> manifest.applied_patch_count))
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "The primary input manifest has invalid loader rules"));
    manifest.strict = strict != 0U;
    manifest.parse_directories = parse_directories != 0U;
    std::size_t section_count{};
    if (!(input >> section_count) || section_count > 4096U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "The primary input manifest has an invalid section count"));
    manifest.sections.reserve(section_count);
    for (std::size_t index{}; index < section_count; ++index) {
        InputSectionMapping section;
        if (!read_string(input, section.name) ||
            !(input >> section.virtual_address >> section.mapped_size >> section.source_file_offset >>
              section.source_file_size >> section.zero_fill_size) ||
            section.source_file_size > section.mapped_size || section.zero_fill_size !=
                                                                    section.mapped_size - section.source_file_size)
            return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                     "The primary input manifest section mapping is invalid"));
        manifest.sections.push_back(std::move(section));
    }
    std::string trailing;
    if (input >> trailing)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "The primary input manifest contains unsupported trailing data"));
    if (manifest.object.schema_version != primary_input_object_schema)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::unsupported, "The primary input object schema is unsupported",
            "Recreate the project from its primary inputs with the current runtime."));
    if (manifest.sha256.size() != 64U || manifest.object.object_id.value() != manifest.sha256 ||
        manifest.object.object_namespace != primary_input_object_namespace ||
        manifest.object.byte_length != manifest.byte_size || manifest.loader_version != primary_input_loader_version ||
        manifest.address_space != "ram" || manifest.mapping_sha256.size() != 64U ||
        manifest.applied_patch_count != 0U)
        return std::unexpected(core::Error::make(core::DiagnosticCode::event_corrupt,
                                                 "The primary input manifest violates its portable PE invariants"));
    return manifest;
}

/// Materializes one verified object into a bounded temporary file beside its digest-derived cache path.
/// @param store Verified immutable object reader.
/// @param reference Exact source object identity and expected byte length.
/// @param path Stable cache path selected from the content digest.
/// @return Path to a complete file matching the object digest, or a read/write/integrity diagnostic.
[[nodiscard]] core::Result<void> materialize_object(objects::ObjectStore& store,
                                                    const objects::ObjectReference& reference,
                                                    const std::filesystem::path& path) {
    constexpr std::uint64_t chunk_size{8U * 1024U * 1024U};
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error)
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to prepare the primary input cache directory"));
    static std::atomic_uint64_t sequence{};
    const auto temporary = path.string() + ".tmp-" + std::to_string(sequence.fetch_add(1U));
    std::ofstream output{temporary, std::ios::binary | std::ios::trunc};
    if (!output)
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to create the primary input cache file"));
    for (std::uint64_t offset{}; offset < reference.byte_length;) {
        const auto length = std::min(chunk_size, reference.byte_length - offset);
        auto range = store.read_range(reference, offset, length);
        if (!range) {
            output.close();
            std::filesystem::remove(temporary, error);
            return std::unexpected(range.error());
        }
        output.write(range->data(), static_cast<std::streamsize>(range->size()));
        if (!output) {
            output.close();
            std::filesystem::remove(temporary, error);
            return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                     "Unable to restore the captured primary input completely"));
        }
        offset += length;
    }
    output.flush();
    output.close();
    if (!output) {
        std::filesystem::remove(temporary, error);
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to flush the restored primary input"));
    }
    const auto verified = fingerprint_file(temporary);
    if (!verified || verified->sha256 != reference.object_id.value() || verified->byte_size != reference.byte_length) {
        std::filesystem::remove(temporary, error);
        return std::unexpected(verified ? core::Error::make(core::DiagnosticCode::event_corrupt,
                                                            "Restored primary input does not match its object digest")
                                        : verified.error());
    }
    std::filesystem::remove(path, error);
    error.clear();
    std::filesystem::rename(temporary, path, error);
    if (error) {
        std::filesystem::remove(temporary, error);
        return std::unexpected(core::Error::make(core::DiagnosticCode::io_failure,
                                                 "Unable to publish the restored primary input cache file"));
    }
    return {};
}

/// Builds the canonical mapping digest from loader rules and the validated section/file relationships.
/// @param manifest Source identity and populated PE mapping facts.
/// @return Stable SHA-256 over every replay-relevant mapping field.
[[nodiscard]] std::string calculate_mapping_digest(const InputArtifactManifest& manifest) {
    std::ostringstream canonical;
    canonical << "primary-input-mapping.v1\n" << manifest.loader_version << '\n' << manifest.sha256 << '\n'
              << manifest.byte_size << '\n' << manifest.address_space << '\n' << manifest.strict << '\n'
              << manifest.parse_directories << '\n' << manifest.maximum_image_size << '\n'
              << manifest.preferred_image_base << '\n' << manifest.entry_point_rva << '\n' << manifest.image_size
              << '\n' << manifest.relocation_entry_count << '\n' << manifest.header_size << "\npatches 0\n";
    for (const auto& section : manifest.sections)
        canonical << std::quoted(section.name) << ' ' << section.virtual_address << ' ' << section.mapped_size << ' '
                  << section.source_file_offset << ' ' << section.source_file_size << ' ' << section.zero_fill_size
                  << '\n';
    return core::sha256_digest_hex(canonical.str());
}

} // namespace detail

/// Captures, verifies, restores, and records the immutable primary binary selected by one project.
class InputArtifactManifestStore final {
public:
    /// Opens the portable source object or captures a legacy path on first project load.
    /// @param project_runtime_directory Directory containing the project's events, objects, and manifest.
    /// @param artifact Logical artifact metadata; its locator is the original path and any supplied digest is an assertion.
    /// @param mode Whether to verify original-path provenance or resolve only the captured project object.
    /// @return A verified bounded local materialization and manifest state, or a source/object integrity diagnostic.
    [[nodiscard]] static core::Result<PreparedInputArtifact>
    prepare(const std::filesystem::path& project_runtime_directory, const core::BinaryArtifact& artifact,
            InputArtifactPreparationMode mode = InputArtifactPreparationMode::verify_original_provenance) {
        telemetry::Span span{"project.input.prepare", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "project"};
        span.attribute("recode.project.input.portable", true);
        auto store = objects::ObjectStore::open(project_runtime_directory / "objects");
        if (!store) {
            span.fail(store.error(), "open_object_store");
            return std::unexpected(store.error());
        }
        const auto manifest_path = project_runtime_directory / input_manifest_file_name;
        std::error_code error;
        const bool manifest_exists = std::filesystem::exists(manifest_path, error);
        if (error) {
            auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                "Unable to inspect the primary input manifest");
            span.fail(diagnostic, "inspect_manifest");
            return std::unexpected(diagnostic);
        }
        InputArtifactManifest manifest;
        objects::ObjectReference reference;
        if (manifest_exists) {
            auto loaded = detail::read_manifest(manifest_path);
            if (!loaded) {
                span.fail(loaded.error(), "read_manifest");
                return std::unexpected(loaded.error());
            }
            manifest = std::move(*loaded);
            if (manifest.artifact_id != artifact.id ||
                (!artifact.sha256.empty() && artifact.sha256 != manifest.sha256) ||
                (artifact.byte_size != 0U && artifact.byte_size != manifest.byte_size)) {
                auto diagnostic = core::Error::make(core::DiagnosticCode::conflict,
                                                    "The project descriptor does not match its pinned primary input",
                                                    "Restore the descriptor identity recorded when the project was imported.");
                span.fail(diagnostic, "descriptor_identity_mismatch");
                return std::unexpected(diagnostic);
            }
            reference = manifest.object;
            if (mode == InputArtifactPreparationMode::verify_original_provenance) {
                const auto original_path = std::filesystem::path{manifest.original_path};
                // The saved locator is provenance; check it for mutation when available, but restore only from the pinned object.
                const bool original_exists = std::filesystem::is_regular_file(original_path, error);
                if (original_exists) {
                    const auto source_identity = detail::fingerprint_file(original_path);
                    if (!source_identity) {
                        // The immutable object remains authoritative when the optional provenance path is inaccessible.
                        span.attribute("recode.project.input.original_unreadable", true);
                    } else if (source_identity->sha256 != manifest.sha256 ||
                               source_identity->byte_size != manifest.byte_size) {
                        auto diagnostic = core::Error::make(
                            core::DiagnosticCode::conflict,
                            "The primary binary at its original path changed after project import",
                            "Restore the pinned source file or move it aside and reopen the portable project copy.");
                        span.fail(diagnostic, "original_content_changed");
                        return std::unexpected(diagnostic);
                    }
                } else {
                    span.attribute("recode.project.input.original_missing", true);
                }
            } else {
                span.attribute("recode.project.input.original_verification", "skipped_pinned_project_copy");
            }
        } else {
            if (mode == InputArtifactPreparationMode::pinned_project_copy) {
                auto diagnostic = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "The project has no captured primary input object for compatibility analysis",
                    "Recreate or reload the project from its primary input before running PE-specific analyzers.");
                span.fail(diagnostic, "pinned_input_manifest_missing");
                return std::unexpected(diagnostic);
            }
            const std::filesystem::path original_path{artifact.locator};
            if (original_path.empty() || !std::filesystem::is_regular_file(original_path, error) || error) {
                auto diagnostic = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                    "A legacy project has no captured input and its binary path is unavailable",
                                                    "Restore the known binary path once to capture it into the project.");
                span.fail(diagnostic, "legacy_source_missing");
                return std::unexpected(diagnostic);
            }
            if (mode == InputArtifactPreparationMode::capture_project_local_copy &&
                !detail::is_project_local_input(project_runtime_directory, original_path)) {
                auto diagnostic = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "The migrated project has no captured primary input and its candidate file is outside the project",
                    "Restore the PE file under the project runtime once or migrate one with embedded primary file bytes.");
                span.fail(diagnostic, "project_local_source_required");
                return std::unexpected(diagnostic);
            }
            std::ifstream source{original_path, std::ios::binary};
            if (!source) {
                auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                    "Unable to open the legacy primary input for capture");
                span.fail(diagnostic, "open_legacy_source");
                return std::unexpected(diagnostic);
            }
            auto captured = (*store)->write_stream(primary_input_object_namespace, primary_input_object_schema, source);
            if (!captured) {
                span.fail(captured.error(), "capture_legacy_source");
                return std::unexpected(captured.error());
            }
            reference = captured->reference;
            if ((!artifact.sha256.empty() && artifact.sha256 != reference.object_id.value()) ||
                (artifact.byte_size != 0U && artifact.byte_size != reference.byte_length)) {
                auto diagnostic = core::Error::make(core::DiagnosticCode::conflict,
                                                    "Captured primary input does not match the supplied digest or size",
                                                    "Restore the expected binary before migrating this project.");
                span.fail(diagnostic, "legacy_identity_mismatch");
                return std::unexpected(diagnostic);
            }
            manifest.artifact_id = artifact.id;
            manifest.display_name = artifact.display_name;
            manifest.original_path = original_path.string();
            manifest.format = artifact.format.empty() ? "PE" : artifact.format;
            manifest.sha256 = reference.object_id.value();
            manifest.byte_size = reference.byte_length;
            manifest.object = reference;
            span.attribute("recode.project.input.captured_legacy", true);
            if (mode == InputArtifactPreparationMode::capture_project_local_copy)
                span.attribute("recode.project.input.capture_source", "project_local_migration_binary");
        }
        const auto verified = (*store)->verify(reference);
        if (!verified) {
            span.fail(verified.error(), "verify_source_object");
            return std::unexpected(verified.error());
        }
        const auto resolved_path = project_runtime_directory / "inputs" / (reference.object_id.value() + ".bin");
        bool restore_cache = true;
        const bool cache_is_regular_file = std::filesystem::is_regular_file(resolved_path, error);
        // A cache miss is expected after copying a project or deleting local derived bytes; only restore from the verified object.
        if (error == std::errc::no_such_file_or_directory || error == std::errc::not_a_directory)
            error.clear();
        if (cache_is_regular_file && !error) {
            const auto cached_identity = detail::fingerprint_file(resolved_path);
            restore_cache = !cached_identity || cached_identity->sha256 != reference.object_id.value() ||
                            cached_identity->byte_size != reference.byte_length;
        }
        if (error) {
            auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                "Unable to inspect the cached primary input");
            span.fail(diagnostic, "inspect_cache");
            return std::unexpected(diagnostic);
        }
        if (restore_cache) {
            const auto restored = detail::materialize_object(**store, reference, resolved_path);
            if (!restored) {
                span.fail(restored.error(), "restore_cache");
                return std::unexpected(restored.error());
            }
        }
        span.attribute("recode.project.input.byte_size", static_cast<std::int64_t>(reference.byte_length));
        span.attribute("recode.project.input.cache_restored", restore_cache);
        span.attribute("recode.project.input.manifest_preexisting", manifest_exists);
        span.result(manifest_exists ? "opened_portable" : "captured_portable");
        return PreparedInputArtifact{std::move(manifest), resolved_path, manifest_path, manifest_exists,
                                     std::move(*store)};
    }

    /// Validates or publishes the immutable PE mapping after parser facts exist.
    /// @param prepared Verified source object and current manifest state returned by `prepare`.
    /// @param options Load rules used for the current parse.
    /// @param image Exact parsed image that supplied the current loader facts.
    /// @return Success when the existing mapping matches or its first manifest is atomically published.
    [[nodiscard]] static core::Result<void> record_loaded_image(PreparedInputArtifact& prepared,
                                                               const core::contracts::LoadOptions& options,
                                                               const pe::LoadedPeImage& image) {
        telemetry::Span span{"project.input.record_mapping", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        auto& manifest = prepared.manifest;
        manifest.loader_version = primary_input_loader_version;
        manifest.address_space = "ram";
        manifest.strict = options.strict;
        manifest.parse_directories = options.parse_directories;
        manifest.maximum_image_size = options.maximum_image_size;
        manifest.preferred_image_base = image.optional_header().image_base;
        manifest.entry_point_rva = image.optional_header().address_of_entry_point;
        manifest.image_size = image.optional_header().size_of_image;
        manifest.header_size = image.optional_header().size_of_headers;
        manifest.relocation_entry_count = 0U;
        for (const auto& block : image.relocations())
            manifest.relocation_entry_count += block.entries.size();
        manifest.sections.clear();
        manifest.sections.reserve(image.sections().size());
        for (const auto& section : image.sections()) {
            const auto mapped_size = section.loaded_size;
            const auto source_size = std::min(section.file_backed_size, mapped_size);
            manifest.sections.push_back(InputSectionMapping{section.name, section.aligned_virtual_address, mapped_size,
                                                            section.raw_offset, source_size, mapped_size - source_size});
        }
        manifest.applied_patch_count = 0U;
        const auto expected_mapping_digest = detail::calculate_mapping_digest(manifest);
        if (prepared.manifest_preexisted) {
            if (manifest.mapping_sha256 != expected_mapping_digest) {
                auto diagnostic = core::Error::make(
                    core::DiagnosticCode::conflict,
                    "The current PE loader mapping differs from the project input manifest",
                    "Recreate the project from its primary input using the current loader version and settings.");
                span.fail(diagnostic, "mapping_identity_changed");
                return std::unexpected(diagnostic);
            }
            span.result("mapping_verified");
            return {};
        }
        manifest.mapping_sha256 = expected_mapping_digest;
        const auto published = detail::publish_manifest(prepared.manifest_path, manifest);
        if (!published) {
            span.fail(published.error(), "publish_manifest");
            return std::unexpected(published.error());
        }
        span.attribute("recode.project.input.section_count", static_cast<std::int64_t>(manifest.sections.size()));
        span.attribute("recode.project.input.relocation_entry_count",
                       static_cast<std::int64_t>(manifest.relocation_entry_count));
        span.result("mapping_published");
        return {};
    }
};

} // namespace recode::runtime::project
