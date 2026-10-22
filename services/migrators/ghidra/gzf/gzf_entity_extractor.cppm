// Module purpose: This module ports the semantic extraction boundary from Ghidra's ProgramDB managers onto the
// native MasterTable reader. It normalizes manager rows into the provider-neutral migration envelope while retaining
// the original schema, key, and typed columns so source facts not yet mapped to ReCode entities remain recoverable.
module;

#include <nlohmann/json.hpp>
#include <sqlite3.h>

export module recode.services.migrators.ghidra.gzf.entity_extractor;

import std;
import recode.core.contracts.migration;
import recode.core.diagnostics;
import recode.services.migrators.ghidra.gzf.chained_buffer_reader;
import recode.services.migrators.ghidra.gzf.database_reader;
import sleigh_runtime;

export namespace recode::services::migrators::ghidra::gzf {

namespace core = recode::core;
namespace contracts = recode::core::contracts;
using contracts::MigrationEntity;
using contracts::MigrationEntityHandler;
using contracts::MigrationEntityProgress;
using contracts::MigrationManifest;
using contracts::MigrationProgressHandler;
using contracts::MigrationProgressSnapshot;
using contracts::MigrationSourceInspection;
using Json = nlohmann::json;

/// Holds the optional local Sleigh decoder and the language context needed for saved prototype bytes.
///
/// Ghidra stores instruction bytes and prototype IDs rather than persisted assembly text. The decoder is optional
/// because a valid archive may target a language whose compiled SLA is not shipped in this ReCode build.
struct GzfInstructionDecoder final {
    /// Decoder for one supported source language, or null when no local SLA can represent the language.
    std::unique_ptr<sleigh_runtime::Decoder> decoder;
    /// Processor context required to interpret prefixes and default operand widths in the source language.
    sleigh_runtime::ProcessorContext context;
};

/// Holds original and layered bytes for one persisted Ghidra FileBytes object.
///
/// Memory blocks read the layered view because it includes Ghidra edits; retaining the original view in the entity
/// preserves the imported file as a separate source artifact.
struct GzfFileBytesContents final {
    /// Byte-for-byte source file contents before Ghidra memory edits.
    std::vector<std::uint8_t> original;
    /// Current FileBytes view with any Ghidra layered modifications applied.
    std::vector<std::uint8_t> modified;
};

/// Describes a persisted datatype that Ghidra can expose as string content.
///
/// ArrayStringable character arrays are null terminated inside their defined range, while Pascal layouts carry
/// their UTF-16 code-unit count in a two-byte prefix. Keeping this source layout avoids treating a prefix as text.
struct GzfStringType final {
    /// Encoded bytes per character unit (one for narrow text, two for UTF-16, or four for UTF-32).
    std::size_t code_unit_width{};
    /// Number of leading length-prefix bytes used by a Pascal string layout; zero means scan to a terminator.
    std::size_t length_prefix_bytes{};
};

/// Captures compiler-dependent widths omitted from Ghidra's Built-in datatypes table rows.
///
/// Ghidra resolves these widths through the Program language's DataOrganization at runtime, so the native importer
/// restores the common C scalar widths from the saved language and compiler identity before building type layouts.
struct GzfBuiltinTypeWidths final {
    /// Pointer and address-sized integer width inferred from the language's address bit count.
    std::uint32_t pointer_size{4U};
    /// C `int` width used by Ghidra's IntegerDataType implementation for the source language.
    std::uint32_t integer_size{4U};
    /// C `long` width, which differs between Windows and most 64-bit Unix compiler specifications.
    std::uint32_t long_size{4U};
    /// C `long long` width used to restore fields whose Built-in DB rows omit a serialized length.
    std::uint32_t long_long_size{8U};
    /// `wchar_t` width selected by the source compiler ABI for built-in wide-character types.
    std::uint32_t wide_character_size{2U};
};

/// Holds one initialized address range loaded from the disk-backed byte cache for string extraction.
struct GzfMemoryByteSegment final {
    /// Inclusive starting default-space address for this decoded range.
    std::uint64_t start_address{};
    /// Exact initialized bytes mapped to the range, owned only for the current string lookup.
    std::vector<std::uint8_t> bytes;
};

/// Reads one named Ghidra schema column from the native reader's typed field array.
/// @param fields_json JSON array emitted by GzfDatabaseReader for one primary record.
/// @param field_name Persisted column name from the owning MasterTable descriptor.
/// @return The scalar value, a binary value object, null for a sparse column, or null when absent.
[[nodiscard]] inline Json field_value(std::string_view fields_json, std::string_view field_name) {
    const auto fields = Json::parse(fields_json, nullptr, false);
    if (!fields.is_array())
        return nullptr;
    for (const auto& field : fields) {
        if (field.value("name", std::string{}) != field_name)
            continue;
        const auto value = field.value("value", Json{});
        return value.is_array() && value.size() == 1U ? value.front() : value;
    }
    return nullptr;
}

/// Converts a numeric Ghidra Field value while preserving signed legacy keys and unsigned address bit patterns.
/// @param value Parsed JSON scalar from a ByteField, ShortField, IntField, or LongField.
/// @return Lossless unsigned representation or no value for null, string, and compound fields.
[[nodiscard]] inline std::optional<std::uint64_t> unsigned_value(const Json& value) {
    if (value.is_number_unsigned())
        return value.get<std::uint64_t>();
    if (value.is_number_integer())
        return static_cast<std::uint64_t>(value.get<std::int64_t>());
    return std::nullopt;
}

/// Reads a nonnegative size or alignment field without reinterpreting Ghidra's negative default-size sentinel.
/// @param value Parsed JSON scalar from a persisted datatype width or alignment field.
/// @return Unsigned value for an explicit nonnegative field, or no value when it is absent or a negative sentinel.
[[nodiscard]] inline std::optional<std::uint64_t> nonnegative_value(const Json& value) {
    if (value.is_number_unsigned())
        return value.get<std::uint64_t>();
    if (value.is_number_integer()) {
        const auto signed_value = value.get<std::int64_t>();
        if (signed_value >= 0)
            return static_cast<std::uint64_t>(signed_value);
    }
    return std::nullopt;
}

/// Parses a base-sixteen image offset from the Program table without depending on the host locale.
/// @param value StringField value stored under Ghidra's `Image Offset` Program property.
/// @return Parsed image base or a format diagnostic when the persisted offset is malformed.
[[nodiscard]] inline core::Result<std::uint64_t> parse_hex_offset(std::string_view value) {
    std::uint64_t parsed{};
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), parsed, 16);
    if (error != std::errc{} || end != value.data() + value.size())
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::resource_mismatch,
            "The GZF Program table contains an invalid image offset",
            "Open and save the source Program in Ghidra before retrying the migration."));
    return parsed;
}

/// Formats an address value without introducing locale-sensitive separators or losing high address bits.
/// @param value Unsigned address offset reconstructed from the source address map.
/// @return Lowercase hexadecimal offset without a prefix.
[[nodiscard]] inline std::string hexadecimal(std::uint64_t value) {
    std::array<char, 16U> digits{};
    const auto [end, error] = std::to_chars(digits.data(), digits.data() + digits.size(), value, 16);
    if (error != std::errc{})
        return "0";
    return std::string{digits.data(), end};
}

/// Decodes Ghidra's relative and absolute address keys using the persisted Program image offset and ADDRESS MAP rows.
///
/// Ghidra stores a four-bit encoding tag, a 28-bit base index, and a 32-bit segment offset. Relative keys add the
/// Program image offset in the default RAM space; absolute keys deliberately omit it, matching AddressMapDB.
class GzfProgramAddressDecoder final {
public:
    /// Reconstructs the source address map from Program properties and the persisted ADDRESS MAP manager table.
    /// @param program_rows Rows from the Program table, including the `Image Offset` key.
    /// @param address_rows Rows from the primary ADDRESS MAP table in stable base-index order.
    /// @return Ready decoder or a source-layout diagnostic for missing or malformed address metadata.
    [[nodiscard]] static core::Result<GzfProgramAddressDecoder> create(
        const std::vector<GzfDatabaseRecord>& program_rows,
        const std::vector<GzfDatabaseRecord>& address_rows) {
        std::optional<std::uint64_t> image_offset;
        for (const auto& row : program_rows) {
            if (row.key != "Image Offset")
                continue;
            const auto value = field_value(row.fields_json, "Value");
            if (!value.is_string())
                return std::unexpected(address_error("The GZF Program image offset is not a string"));
            const auto parsed = parse_hex_offset(value.get<std::string>());
            if (!parsed)
                return std::unexpected(parsed.error());
            image_offset = *parsed;
            break;
        }
        if (!image_offset)
            return std::unexpected(address_error("The GZF Program table has no saved image offset"));

        GzfProgramAddressDecoder decoder;
        decoder.image_offset_ = *image_offset;
        for (const auto& row : address_rows) {
            const auto index = parse_integer_key(row.key);
            const auto segment_value = field_value(row.fields_json, "Segment");
            const auto space_value = field_value(row.fields_json, "Space Name");
            const auto deleted_value = field_value(row.fields_json, "Deleted");
            if (!index || !segment_value.is_number_integer() || !space_value.is_string() ||
                !deleted_value.is_boolean())
                return std::unexpected(address_error("A GZF ADDRESS MAP row has invalid typed fields"));
            const auto segment = segment_value.get<std::int32_t>();
            const auto segment_bits = static_cast<std::uint64_t>(static_cast<std::uint32_t>(segment));
            decoder.bases_.emplace(*index, BaseAddress{
                space_value.get<std::string>(), segment_bits << 32U, deleted_value.get<bool>()});
        }
        if (decoder.bases_.empty())
            return std::unexpected(address_error("The GZF ADDRESS MAP table contains no address-space bases"));
        return decoder;
    }

    /// Decodes a stored AddressMapDB long key or returns its explicit opaque form for non-memory address spaces.
    /// @param key Raw signed DB LongField bits stored by a ProgramDB manager.
    /// @return Human-readable address for RAM encodings or a tagged opaque Ghidra key for other address kinds.
    [[nodiscard]] std::string decode(std::uint64_t key) const {
        constexpr std::uint64_t address_type_mask{0x0fU};
        constexpr std::uint64_t base_index_mask{0x0fffffffU};
        constexpr std::uint64_t offset_mask{0xffffffffU};
        const auto type = (key >> 60U) & address_type_mask;
        if (type != 1U && type != 2U)
            return "ghidra-key:0x" + hexadecimal(key);

        const auto base_index = (key >> 32U) & base_index_mask;
        const auto base = bases_.find(static_cast<std::int64_t>(base_index));
        if (base == bases_.end())
            return "ghidra-key:0x" + hexadecimal(key);
        std::uint64_t address = base->second.offset + (key & offset_mask);
        if (type == 2U && base->second.space == "ram")
            address += image_offset_;
        const auto space = base->second.deleted ? "Deleted_" + base->second.space : base->second.space;
        return space == "ram" ? "0x" + hexadecimal(address) : space + ":0x" + hexadecimal(address);
    }

    /// Returns the saved Program image base used when decoding relocatable default-space keys.
    /// @return Image-base offset from the Program table's hexadecimal Image Offset property.
    [[nodiscard]] std::uint64_t image_offset() const noexcept {
        return image_offset_;
    }

private:
    /// Holds one Ghidra AddressMapDB base address and its source-space identity.
    struct BaseAddress final {
        /// Address-space name retained by the source address factory.
        std::string space;
        /// Segment base computed with Ghidra's 32-bit address-key segment width.
        std::uint64_t offset{};
        /// Whether Ghidra retained this base for a deleted address space.
        bool deleted{};
    };

    /// Parses a decimal MasterTable key used by the ADDRESS MAP adapter.
    /// @param key Primary key emitted by the native DB reader.
    /// @return Signed table index or no value when the key is not a decimal integer.
    [[nodiscard]] static std::optional<std::int64_t> parse_integer_key(std::string_view key) {
        std::int64_t value{};
        const auto [end, error] = std::from_chars(key.data(), key.data() + key.size(), value);
        if (error != std::errc{} || end != key.data() + key.size())
            return std::nullopt;
        return value;
    }

    /// Creates a focused error when ProgramDB address metadata cannot be safely interpreted.
    /// @param detail Specific malformed or missing source condition.
    /// @return Structured resource-mismatch error with remediation guidance.
    [[nodiscard]] static core::Error address_error(std::string detail) {
        return core::Error::make(
            core::DiagnosticCode::resource_mismatch,
            std::move(detail),
            "Verify that the archive contains a saved Program database with an ADDRESS MAP table.");
    }

    /// Image base applied by AddressMapDB when decoding relocatable RAM keys.
    std::uint64_t image_offset_{};
    /// Persisted base-index mappings used by both FunctionManagerDB and the other address-based managers.
    std::map<std::int64_t, BaseAddress> bases_;
};

/// Extracts native ProgramDB tables into common entity records and emits bounded per-family progress snapshots.
///
/// This boundary deliberately stores each source schema row inside the common envelope. That allows the current
/// projection to retain every supported primary record, including source-only manager state, without claiming that
/// opaque Ghidra records already satisfy ReCode's analysis-event invariants.
class GzfEntityExtractor final {
public:
    /// Reads a packed Program database and streams every primary manager record through the generic migration sink.
    /// @param database_path Validated LocalBufferFile image extracted from the GZF archive.
    /// @param inspection Canonical source identity and archive metadata from GzfProjectMigrator::validate.
    /// @param accept Caller-owned receiver that stages each versioned common entity record.
    /// @param report Optional progress receiver; its callback is invoked synchronously during table traversal.
    /// @return Migration manifest and exact family totals, or the first read, normalization, or sink error.
    [[nodiscard]] static core::Result<MigrationManifest> extract(
        const std::filesystem::path& database_path, const MigrationSourceInspection& inspection,
        const MigrationEntityHandler& accept, const MigrationProgressHandler& report = {}) {
        if (!accept)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "A GZF migration requires an entity receiver",
                "Provide a callback that accepts normalized entities before starting extraction."));

        const auto catalog = GzfDatabaseReader::read_table_catalog(database_path);
        if (!catalog)
            return std::unexpected(catalog.error());
        auto source_index_result = SourceRecordIndex::create();
        if (!source_index_result)
            return std::unexpected(source_index_result.error());
        auto source_index = std::move(*source_index_result);
        // Join rows are staged on disk once; subsequent entity passes scan or look up one row at a time.
        const std::set<std::string> dependency_tables{
            "Program", "Metadata", "Memory Blocks", "Sub Memory Blocks", "File Bytes", "ADDRESS MAP",
            "Symbols", "Function Data", "Built-in datatypes", "Typedefs", "Arrays", "Pointers", "Prototypes",
            "Range Map - SCOPE ADDRESSES", "Composite Data Types", "Function Definitions",
            "Enumeration Data Types", "Component Data Types", "Enumeration Values", "Function Parameters",
            "Calling Conventions", "Categories"};
        for (const auto& table : *catalog) {
            if (table.indexed_column != -1 || !dependency_tables.contains(table.name))
                continue;
            const auto staged = GzfDatabaseReader::for_each_table_record(
                database_path, table, [&](GzfDatabaseRecord row) -> core::Result<void> {
                    if (const auto inserted = source_index.insert_record(table.name, row); !inserted)
                        return inserted;
                    if (table.name != "Range Map - SCOPE ADDRESSES")
                        return {};
                    const auto owner = unsigned_value(field_value(row.fields_json, "Value"));
                    const auto end = unsigned_value(field_value(row.fields_json, "To"));
                    if (!parse_signed_key(row.key) || !owner || !end)
                        return std::unexpected(record_error(
                            "A GZF namespace body range has an invalid address or owner", table.name, row.key));
                    return source_index.insert_function_body_range(
                        std::to_string(*owner), row.key, std::to_string(*end));
                });
            if (!staged)
                return std::unexpected(staged.error());
        }
        if (const auto committed = source_index.finish_writes(); !committed)
            return std::unexpected(committed.error());

        auto program_rows_result = read_source_table(source_index, "Program");
        auto metadata_rows_result = read_source_table(source_index, "Metadata");
        auto address_rows_result = read_source_table(source_index, "ADDRESS MAP");
        if (!program_rows_result || !metadata_rows_result || !address_rows_result)
            return std::unexpected(!program_rows_result ? program_rows_result.error() :
                                   !metadata_rows_result ? metadata_rows_result.error() :
                                   address_rows_result.error());
        auto& program_rows = *program_rows_result;
        auto& metadata_rows = *metadata_rows_result;
        auto& address_rows = *address_rows_result;
        const auto address_decoder = GzfProgramAddressDecoder::create(program_rows, address_rows);
        if (!address_decoder)
            return std::unexpected(address_decoder.error());
        const auto program_entity_result = build_program_entity(
            inspection, program_rows, metadata_rows, *address_decoder);
        if (!program_entity_result)
            return std::unexpected(program_entity_result.error());
        auto program_entity = std::move(*program_entity_result);
        // The decoder owns the compact address-base map; release source metadata rows before entity-heavy passes.
        std::vector<GzfDatabaseRecord>{}.swap(program_rows);
        std::vector<GzfDatabaseRecord>{}.swap(metadata_rows);
        std::vector<GzfDatabaseRecord>{}.swap(address_rows);

        StringTypeResolver string_types{source_index};
        std::uint64_t string_record_count{};
        for (const auto& table : *catalog) {
            if (table.indexed_column != -1 || table.name != "Data")
                continue;
            const auto counted = GzfDatabaseReader::for_each_table_record(
                database_path, table, [&](GzfDatabaseRecord row) -> core::Result<void> {
                    const auto is_string = is_string_data(row, string_types);
                    if (!is_string)
                        return std::unexpected(is_string.error());
                    if (*is_string)
                        ++string_record_count;
                    return core::Result<void>{};
                });
            if (!counted)
                return std::unexpected(counted.error());
        }
        const auto saved_reference_count = count_saved_references(database_path, *catalog);
        if (!saved_reference_count)
            return std::unexpected(saved_reference_count.error());
        const auto initialized_memory_count = count_initialized_memory_entities(source_index);
        if (!initialized_memory_count)
            return std::unexpected(initialized_memory_count.error());
        const auto imported_type_file_count = count_unique_type_file_bindings(database_path, *catalog, source_index);
        if (!imported_type_file_count)
            return std::unexpected(imported_type_file_count.error());
        ProgressTracker progress{report, progress_totals(
            *catalog, *initialized_memory_count, string_record_count, *saved_reference_count,
            *imported_type_file_count)};
        const auto cached_file_bytes = stage_file_bytes(database_path, source_index);
        if (!cached_file_bytes)
            return std::unexpected(cached_file_bytes.error());
        const auto program_result = emit(program_entity, accept, progress);
        if (!program_result)
            return std::unexpected(program_result.error());
        const auto program_payload = Json::parse(program_entity.payload_json);
        const auto builtin_type_widths = source_builtin_type_widths(program_payload);
        const auto instruction_decoder = create_instruction_decoder(
            program_payload.value("language_id", std::string{}));

        const auto emitted_memory = stream_memory_byte_entities(
            database_path, source_index, *address_decoder, accept, progress);
        if (!emitted_memory)
            return std::unexpected(emitted_memory.error());

        // Per-type bindings mirror Ghidra's category/type hierarchy in the generated tree while the extractor still
        // streams descriptor payloads directly to the snapshot sink. Only compact identity/path metadata is retained.
        struct ImportedTypeFile final {
            /// Stable binding identity assigned to this canonical Ghidra datatype.
            std::string id;
            /// Safe project-relative header path under `types/ghidra/`.
            std::string relative_path;
            /// Canonical imported datatype identity owned by this one-type header.
            std::string type_id;
        };
        std::vector<ImportedTypeFile> imported_type_files;
        std::unordered_map<std::string, std::size_t> imported_type_file_index;
        std::set<std::string> occupied_type_file_paths;

        /// Produces an eight-digit stable suffix so shortening never merges distinct imported names.
        const auto stable_path_suffix = [](std::string_view value) {
            std::uint64_t hash{14695981039346656037ULL};
            for (const unsigned char character : value) {
                hash ^= character;
                hash *= 1099511628211ULL;
            }
            std::array<char, 16U> digits{};
            const auto [end, error] = std::to_chars(digits.data(), digits.data() + digits.size(), hash, 16);
            const auto hash_text = error == std::errc{} ? std::string{digits.data(), end} : std::string{"00000000"};
            return hash_text.substr(hash_text.size() > 8U ? hash_text.size() - 8U : 0U);
        };
        /// Converts one untrusted archive category or datatype name into a single safe Windows/POSIX path component.
        const auto safe_path_component = [&](std::string_view value) {
            std::string component;
            component.reserve(value.size());
            for (const unsigned char character : value) {
                if ((character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                    (character >= '0' && character <= '9') || character == '_' || character == '-' ||
                    character == '.')
                    component.push_back(static_cast<char>(character));
                else
                    component.push_back('_');
            }
            while (!component.empty() && (component.back() == '.' || component.back() == ' '))
                component.pop_back();
            if (component.empty() || component == "." || component == "..")
                component = "unnamed";
            if (component.size() > 48U) {
                // Keep names comfortably below Windows path limits while making truncation deterministic.
                component.resize(38U);
                component += "__" + stable_path_suffix(value);
            }
            // Windows reserves device names even when they have an extension, so keep imported names portable.
            std::string folded;
            folded.reserve(component.size());
            for (const unsigned char character : component)
                folded.push_back(static_cast<char>(character >= 'A' && character <= 'Z'
                                                       ? character - 'A' + 'a'
                                                       : character));
            static constexpr std::array<std::string_view, 22U> reserved_names{
                "con", "prn", "aux", "nul", "com1", "com2", "com3", "com4", "com5", "com6", "com7",
                "com8", "com9", "lpt1", "lpt2", "lpt3", "lpt4", "lpt5", "lpt6", "lpt7", "lpt8", "lpt9"};
            if (std::ranges::find(reserved_names, folded) != reserved_names.end())
                component.insert(component.begin(), '_');
            return component;
        };
        /// Makes a case-insensitive comparison key because generated projects are commonly opened on Windows.
        const auto type_path_key = [](std::string value) {
            for (auto& character : value)
                if (character >= 'A' && character <= 'Z')
                    character = static_cast<char>(character - 'A' + 'a');
            return value;
        };
        /// Builds a portable per-type header path, preserving Ghidra category components and avoiding path aliases.
        const auto make_type_file = [&](const Json& model) {
            const auto type_id = model.at("id").get<std::string>();
            const auto binding_id = "type-file.ghidra." + type_id;
            std::filesystem::path relative_path{"types/ghidra"};
            const auto namespace_name = model.value("namespace_name", std::string{});
            std::size_t begin{};
            while (begin < namespace_name.size()) {
                const auto separator = namespace_name.find("::", begin);
                const auto end = separator == std::string::npos ? namespace_name.size() : separator;
                relative_path /= safe_path_component(std::string_view{namespace_name}.substr(begin, end - begin));
                if (separator == std::string::npos)
                    break;
                begin = separator + 2U;
            }
            if (relative_path.generic_string().size() > 56U) {
                // Retain the source category in the type record, but hash unusually deep paths to bound file names.
                relative_path = std::filesystem::path{"types/ghidra"} /
                                ("_nested_" + stable_path_suffix(namespace_name));
            }
            const auto file_stem = safe_path_component(model.value("name", std::string{}));
            auto filename = file_stem + ".h";
            relative_path /= filename;
            if (!occupied_type_file_paths.emplace(type_path_key(relative_path.generic_string())).second) {
                // Distinct source categories may collapse to the same safe path on a case-insensitive filesystem.
                filename = file_stem.substr(0U, 38U) + "__" + stable_path_suffix(type_id) + ".h";
                relative_path.replace_filename(filename);
                auto candidate = relative_path.generic_string();
                for (std::uint32_t collision{};
                     !occupied_type_file_paths.emplace(type_path_key(candidate)).second; ++collision) {
                    relative_path.replace_filename(file_stem + "__" + safe_path_component(type_id) + "_" +
                                                   std::to_string(collision + 1U) + ".h");
                    candidate = relative_path.generic_string();
                }
            }
            return ImportedTypeFile{binding_id, relative_path.generic_string(), type_id};
        };

        for (const auto& table : *catalog) {
            if (table.indexed_column != -1 || table.name == "Program" || table.name == "Metadata")
                continue;

            if (table.name == "Function Data") {
                const auto functions = source_index.for_each_record(
                    table.name, [&](const GzfDatabaseRecord& function) -> core::Result<void> {
                    const auto symbol = source_index.find_record("Symbols", function.key);
                    if (!symbol)
                        return std::unexpected(symbol.error());
                    if (!*symbol)
                        return std::unexpected(record_error(
                            "A GZF Function Data row has no matching Symbols record", table.name, function.key));
                    const auto entity = build_function_entity(function, **symbol, *address_decoder, source_index);
                    if (!entity)
                        return std::unexpected(entity.error());
                    const auto result = emit(*entity, accept, progress);
                    if (!result)
                        return result;
                    return {};
                });
                if (!functions)
                    return std::unexpected(functions.error());
                continue;
            }

            const auto process_row = [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                const auto kind = entity_kind(table.name);
                const auto payload = build_record_payload(
                    table, row, *address_decoder, source_index, instruction_decoder, builtin_type_widths);
                if (!payload)
                    return std::unexpected(payload.error());
                auto record_payload = *payload;
                if (kind == "data_type") {
                    // One descriptor per generated file keeps Global Search navigation aligned with Ghidra's
                    // category tree and lets generated C++ include only the type headers it actually needs.
                    const auto model = record_payload.find("model");
                    if (model == record_payload.end() || !model->is_object() ||
                        !model->contains("id") || !model->at("id").is_string())
                        return std::unexpected(record_error(
                            "A normalized GZF datatype has no stable model identity", table.name, row.key));
                    auto& model_value = *model;
                    const auto type_id = model_value["id"].get<std::string>();
                    auto file = imported_type_file_index.find(type_id);
                    if (file == imported_type_file_index.end()) {
                        const auto index = imported_type_files.size();
                        imported_type_files.push_back(make_type_file(model_value));
                        file = imported_type_file_index.emplace(type_id, index).first;
                    }
                    model_value["file_id"] = imported_type_files[file->second].id;
                }
                if (table.name == "File Bytes") {
                    const auto bytes = source_index.file_bytes_contents(row.key);
                    if (!bytes)
                        return std::unexpected(bytes.error());
                    record_payload["original_bytes_hex"] = hexadecimal_bytes(bytes->original);
                    record_payload["modified_bytes_hex"] = hexadecimal_bytes(bytes->modified);
                }
                const auto result = emit(MigrationEntity{kind, source_id(table.name, row.key),
                                                         record_payload.dump()}, accept, progress);
                if (!result)
                    return std::unexpected(result.error());

                // FROM REFS is the source-oriented authority; TO REFS mirrors those rows for reverse lookup and must
                // not create duplicate relationships in ReCode's shared bidirectional reference projection.
                if (table.name == "FROM REFS") {
                    const auto source_key = parse_signed_key(row.key);
                    if (!source_key)
                        return std::unexpected(record_error(
                            "A GZF source-reference list has a nonnumeric address key", table.name, row.key));
                    const auto emitted = emit_inline_references(
                        row, address_decoder->decode(static_cast<std::uint64_t>(*source_key)),
                        *address_decoder, accept, progress);
                    if (!emitted)
                        return std::unexpected(emitted.error());
                } else if (table.name.starts_with("FromBigRefList_")) {
                    const auto suffix = std::string_view{table.name}.substr(
                        std::string_view{"FromBigRefList_"}.size());
                    std::uint64_t source_key{};
                    const auto [end, error] = std::from_chars(
                        suffix.data(), suffix.data() + suffix.size(), source_key, 16);
                    if (error != std::errc{} || end != suffix.data() + suffix.size())
                        return std::unexpected(record_error(
                            "A GZF large source-reference table has an invalid address suffix", table.name, row.key));
                    const auto emitted = emit_big_reference(
                        row, address_decoder->decode(source_key), row.key,
                        *address_decoder, accept, progress);
                    if (!emitted)
                        return std::unexpected(emitted.error());
                }

                const auto is_string = table.name == "Data"
                                           ? is_string_data(row, string_types)
                                           : core::Result<bool>{false};
                if (!is_string)
                    return std::unexpected(is_string.error());
                if (*is_string) {
                    auto string_payload = record_payload;
                    string_payload["source_table"] = "Data";
                    const auto literal = read_string_literal(
                        row, *address_decoder, source_index, string_types,
                        program_payload.value("language_id", std::string{}).find(":BE:") == std::string::npos);
                    if (!literal)
                        return std::unexpected(literal.error());
                    if (literal->has_value()) {
                        string_payload["string_value"] = **literal;
                        string_payload["string_value_status"] = "decoded_from_saved_memory";
                    } else {
                        string_payload["string_value_status"] = "memory_bytes_unavailable";
                    }
                    const auto string_result = emit(
                        MigrationEntity{"string", source_id("string", row.key), string_payload.dump()},
                        accept, progress);
                    if (!string_result)
                        return std::unexpected(string_result.error());
                }
                return {};
            };

            if (dependency_tables.contains(table.name)) {
                const auto streamed = source_index.for_each_record(table.name, process_row);
                if (!streamed)
                    return std::unexpected(streamed.error());
            } else {
                const auto streamed = GzfDatabaseReader::for_each_table_record(
                    database_path, table, [&](GzfDatabaseRecord row) { return process_row(row); });
                if (!streamed)
                    return std::unexpected(streamed.error());
            }
        }

        std::ranges::sort(imported_type_files, {}, &ImportedTypeFile::relative_path);
        for (const auto& type_file : imported_type_files) {
            Json binding{{"id", type_file.id}, {"relative_path", type_file.relative_path},
                         {"type_ids", Json::array({type_file.type_id})}, {"readonly", true}, {"revision", 0U}};
            const auto emitted = emit(MigrationEntity{
                "data_type_file", "ghidra-type-file." + type_file.id,
                Json{{"schema_version", 1}, {"model", std::move(binding)}}.dump()},
                accept, progress);
            if (!emitted)
                return std::unexpected(emitted.error());
        }

        const auto totals_match = progress.validate();
        if (!totals_match)
            return std::unexpected(totals_match.error());
        progress.finish();
        MigrationManifest manifest{
            .format_id = inspection.format.id,
            .source_path = inspection.path,
            .source_snapshot_id = source_snapshot_id(inspection),
            .metadata_json = inspection.metadata_json,
            .entities = progress.visible_entities(),
        };
        return manifest;
    }

private:
    /// Caps relationship chains whose depth would otherwise let malformed input grow call-local state without bound.
    static constexpr std::size_t maximum_relationship_depth{256U};

    /// Stages source rows and derived joins in a private disk-backed SQLite index so entity counts do not dictate RAM use.
    /// The index is scoped to one synchronous extraction and removes its unique temporary directory at teardown.
    class SourceRecordIndex final {
    public:
        /// Creates a unique temporary SQLite database and initializes bounded-cache staging tables.
        /// @return Owned row index or a diagnostic when temporary storage cannot be created.
        [[nodiscard]] static core::Result<SourceRecordIndex> create() {
            std::error_code filesystem_error;
            const auto temp_root = std::filesystem::temp_directory_path(filesystem_error);
            if (filesystem_error)
                return std::unexpected(storage_error("Unable to locate temporary storage for GZF extraction"));

            static std::atomic<std::uint64_t> sequence{};
            for (std::size_t attempt{}; attempt < 32U; ++attempt) {
                const auto token = static_cast<std::uint64_t>(
                    std::chrono::steady_clock::now().time_since_epoch().count());
                const auto directory = temp_root / ("recode-gzf-index-" + std::to_string(token) + "-" +
                                                     std::to_string(sequence.fetch_add(1U)));
                if (!std::filesystem::create_directory(directory, filesystem_error)) {
                    if (filesystem_error && filesystem_error != std::errc::file_exists)
                        return std::unexpected(storage_error("Unable to reserve temporary GZF extraction storage"));
                    filesystem_error.clear();
                    continue;
                }

                const auto database_path = directory / "source-rows.sqlite";
                sqlite3* database{};
                const auto open_result = sqlite3_open_v2(
                    database_path.string().c_str(), &database,
                    SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX, nullptr);
                if (open_result != SQLITE_OK) {
                    const auto error = storage_error("Unable to open temporary GZF extraction storage", database);
                    if (database != nullptr)
                        static_cast<void>(sqlite3_close_v2(database));
                    std::filesystem::remove_all(directory, filesystem_error);
                    return std::unexpected(error);
                }

                SourceRecordIndex index{directory, database};
                const auto initialized = index.initialize();
                if (!initialized)
                    return std::unexpected(initialized.error());
                return index;
            }
            return std::unexpected(storage_error("Unable to reserve a unique temporary GZF extraction directory"));
        }

        /// Closes and removes the private staging directory after extraction or failure.
        ~SourceRecordIndex() {
            finalize_statements();
            if (database_ != nullptr)
                static_cast<void>(sqlite3_close_v2(database_));
            if (!directory_.empty()) {
                std::error_code ignored;
                std::filesystem::remove_all(directory_, ignored);
            }
        }

        /// Transfers sole ownership of the SQLite handle and its cleanup directory.
        /// @param other Index whose resources are moved into this value.
        SourceRecordIndex(SourceRecordIndex&& other) noexcept
            : directory_(std::move(other.directory_)), database_(std::exchange(other.database_, nullptr)),
              write_transaction_open_(std::exchange(other.write_transaction_open_, false)),
              source_row_insert_(std::exchange(other.source_row_insert_, nullptr)),
              function_range_insert_(std::exchange(other.function_range_insert_, nullptr)),
              source_scan_(std::exchange(other.source_scan_, nullptr)),
              nested_source_scan_(std::exchange(other.nested_source_scan_, nullptr)),
              source_lookup_(std::exchange(other.source_lookup_, nullptr)),
              related_scan_(std::exchange(other.related_scan_, nullptr)),
              function_range_scan_(std::exchange(other.function_range_scan_, nullptr)),
              file_bytes_insert_(std::exchange(other.file_bytes_insert_, nullptr)),
              file_bytes_lookup_(std::exchange(other.file_bytes_lookup_, nullptr)),
              file_bytes_slice_(std::exchange(other.file_bytes_slice_, nullptr)),
              memory_range_insert_(std::exchange(other.memory_range_insert_, nullptr)),
              memory_range_lookup_(std::exchange(other.memory_range_lookup_, nullptr)) {
            other.directory_.clear();
        }

        /// Prevents copied owners from closing or deleting the same temporary index.
        SourceRecordIndex(const SourceRecordIndex&) = delete;

        /// Prevents copied owners from closing or deleting the same temporary index.
        SourceRecordIndex& operator=(const SourceRecordIndex&) = delete;

        /// Prevents assigning over an open index whose transaction and cleanup ownership must stay explicit.
        SourceRecordIndex& operator=(SourceRecordIndex&&) = delete;

        /// Inserts one decoded source row while preserving its table traversal order on disk.
        /// @param table_name Persisted primary-table name from the validated MasterTable catalog.
        /// @param row One callback-delivered source row; its fields are copied into the disk index.
        /// @return Success after the row is staged, or a validation, SQLite, or disk-space diagnostic.
        [[nodiscard]] core::Result<void> insert_record(
            std::string_view table_name, const GzfDatabaseRecord& row) {
            if (!write_transaction_open_)
                return std::unexpected(storage_error("The GZF source row index is no longer writable"));
            constexpr std::string_view sql{
                "INSERT INTO source_rows(table_name,source_key,fields_json,parent_id) VALUES(?,?,?,?);"};
            if (!prepare_cached(source_row_insert_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF source row write", database_));
            reset_statement(source_row_insert_);
            const std::string_view parent_field = table_name == "Component Data Types" ? "Parent" :
                                                  table_name == "Enumeration Values" ? "Enum ID" :
                                                  table_name == "Function Parameters" ? "Parent ID" :
                                                  table_name == "Symbols" ? "Namespace" : "";
            const auto parent_value = parent_field.empty() ? Json{} : field_value(row.fields_json, parent_field);
            std::string parent_id;
            if (parent_value.is_string())
                parent_id = parent_value.get<std::string>();
            else if (const auto numeric_parent = unsigned_value(parent_value); numeric_parent)
                parent_id = std::to_string(*numeric_parent);
            const auto bound = bind_text(source_row_insert_, 1, table_name) &&
                               bind_text(source_row_insert_, 2, row.key) &&
                               bind_text(source_row_insert_, 3, row.fields_json) &&
                               bind_text(source_row_insert_, 4, parent_id);
            const auto step = bound ? sqlite3_step(source_row_insert_) : SQLITE_TOOBIG;
            if (step != SQLITE_DONE) {
                const auto error = storage_error("Unable to stage a GZF source row", database_);
                reset_statement(source_row_insert_);
                return std::unexpected(error);
            }
            reset_statement(source_row_insert_);
            return {};
        }

        /// Adds one decoded function body interval to the owner-keyed scratch index.
        /// @param owner_id Namespace/function Symbol ID stored in the range map's Value field.
        /// @param start_key Original signed address key from the range map's primary key.
        /// @param end_key Original unsigned end address from the range map's To field.
        /// @return Success after insertion, or a SQLite or disk-space diagnostic.
        [[nodiscard]] core::Result<void> insert_function_body_range(
            std::string_view owner_id, std::string_view start_key, std::string_view end_key) {
            if (!write_transaction_open_)
                return std::unexpected(storage_error("The GZF function range index is no longer writable"));
            constexpr std::string_view sql{
                "INSERT INTO function_body_ranges(owner_id,start_key,end_key) VALUES(?,?,?);"};
            if (!prepare_cached(function_range_insert_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF function range write", database_));
            reset_statement(function_range_insert_);
            const auto bound = bind_text(function_range_insert_, 1, owner_id) &&
                               bind_text(function_range_insert_, 2, start_key) &&
                               bind_text(function_range_insert_, 3, end_key);
            const auto step = bound ? sqlite3_step(function_range_insert_) : SQLITE_TOOBIG;
            if (step != SQLITE_DONE) {
                const auto error = storage_error("Unable to stage a GZF function body range", database_);
                reset_statement(function_range_insert_);
                return std::unexpected(error);
            }
            reset_statement(function_range_insert_);
            return {};
        }

        /// Commits all staged source rows before lookup and ordered traversal begin.
        /// @return Success after the staging transaction commits, or a SQLite/disk diagnostic.
        [[nodiscard]] core::Result<void> finish_writes() {
            if (!write_transaction_open_)
                return {};
            const auto committed = execute("COMMIT;");
            if (!committed)
                return committed;
            write_transaction_open_ = false;
            return {};
        }

        /// Starts a bounded-cache transaction for reconstructed file and initialized-memory byte blobs.
        /// @return Success when SQLite begins the cache write transaction, or a disk/index diagnostic.
        [[nodiscard]] core::Result<void> begin_artifact_writes() {
            if (write_transaction_open_)
                return std::unexpected(storage_error("A GZF source index write transaction is already active"));
            const auto started = execute("BEGIN IMMEDIATE;");
            if (!started)
                return started;
            write_transaction_open_ = true;
            return {};
        }

        /// Stores one reconstructed FileBytes original/current view on disk instead of retaining all files in RAM.
        /// @param source_key Source FileBytes table primary key.
        /// @param original Original unmodified chain contents.
        /// @param modified Current layered contents used by initialized memory blocks.
        /// @return Success after SQLite stages both blobs, or a resource/storage diagnostic.
        [[nodiscard]] core::Result<void> insert_file_bytes(
            std::string_view source_key, std::span<const std::uint8_t> original,
            std::span<const std::uint8_t> modified) {
            if (!write_transaction_open_)
                return std::unexpected(storage_error("The GZF artifact cache is no longer writable"));
            constexpr std::string_view sql{
                "INSERT INTO file_bytes_content(source_key,original_bytes,modified_bytes) VALUES(?,?,?);"};
            if (!prepare_cached(file_bytes_insert_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF File Bytes cache write", database_));
            reset_statement(file_bytes_insert_);
            const auto bound = bind_text(file_bytes_insert_, 1, source_key) &&
                               bind_blob(file_bytes_insert_, 2, original) && bind_blob(file_bytes_insert_, 3, modified);
            const auto step = bound ? sqlite3_step(file_bytes_insert_) : SQLITE_TOOBIG;
            if (step != SQLITE_DONE) {
                const auto error = storage_error("Unable to cache reconstructed GZF File Bytes", database_);
                reset_statement(file_bytes_insert_);
                return std::unexpected(error);
            }
            reset_statement(file_bytes_insert_);
            return {};
        }

        /// Loads one FileBytes object for its single lossless migration entity.
        /// @param source_key Source FileBytes table primary key.
        /// @return Original and current byte vectors for that row, or a missing/corrupt-cache diagnostic.
        [[nodiscard]] core::Result<GzfFileBytesContents> file_bytes_contents(std::string_view source_key) {
            constexpr std::string_view sql{
                "SELECT original_bytes,modified_bytes FROM file_bytes_content WHERE source_key=?;"};
            if (!prepare_cached(file_bytes_lookup_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF File Bytes cache lookup", database_));
            reset_statement(file_bytes_lookup_);
            if (!bind_text(file_bytes_lookup_, 1, source_key)) {
                reset_statement(file_bytes_lookup_);
                return std::unexpected(storage_error("A GZF File Bytes ID exceeds SQLite's supported size"));
            }
            const auto step = sqlite3_step(file_bytes_lookup_);
            if (step == SQLITE_DONE) {
                reset_statement(file_bytes_lookup_);
                return std::unexpected(storage_error("A staged GZF File Bytes payload is missing"));
            }
            if (step != SQLITE_ROW) {
                const auto error = storage_error("Unable to read a staged GZF File Bytes payload", database_);
                reset_statement(file_bytes_lookup_);
                return std::unexpected(error);
            }
            const auto original = column_blob(file_bytes_lookup_, 0);
            const auto modified = column_blob(file_bytes_lookup_, 1);
            reset_statement(file_bytes_lookup_);
            if (!original || !modified)
                return std::unexpected(storage_error("A staged GZF File Bytes payload contains a null blob"));
            return GzfFileBytesContents{*original, *modified};
        }

        /// Reads only the requested portion of one current FileBytes view for an initialized sub-block.
        /// @param source_key Source FileBytes table primary key.
        /// @param offset Byte offset within the current layered FileBytes view.
        /// @param length Number of bytes needed by the sub-block and its emitted memory entity.
        /// @return A bounded slice, or a missing, out-of-range, or unsupported-size diagnostic.
        [[nodiscard]] core::Result<std::vector<std::uint8_t>> read_file_bytes_range(
            std::string_view source_key, std::uint64_t offset, std::uint64_t length) {
            if (offset >= static_cast<std::uint64_t>(std::numeric_limits<int>::max()) ||
                length > static_cast<std::uint64_t>(std::numeric_limits<int>::max()))
                return std::unexpected(storage_error("A GZF memory sub-block exceeds the supported File Bytes slice"));
            constexpr std::string_view sql{
                "SELECT substr(modified_bytes,?,?) FROM file_bytes_content WHERE source_key=?;"};
            if (!prepare_cached(file_bytes_slice_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF memory source slice", database_));
            reset_statement(file_bytes_slice_);
            const auto bound = sqlite3_bind_int(file_bytes_slice_, 1, static_cast<int>(offset + 1U)) == SQLITE_OK &&
                               sqlite3_bind_int(file_bytes_slice_, 2, static_cast<int>(length)) == SQLITE_OK &&
                               bind_text(file_bytes_slice_, 3, source_key);
            if (!bound) {
                reset_statement(file_bytes_slice_);
                return std::unexpected(storage_error("Unable to bind a GZF memory source slice", database_));
            }
            const auto step = sqlite3_step(file_bytes_slice_);
            if (step != SQLITE_ROW) {
                const auto error = storage_error("A GZF memory sub-block references missing File Bytes", database_);
                reset_statement(file_bytes_slice_);
                return std::unexpected(error);
            }
            const auto bytes = column_blob(file_bytes_slice_, 0);
            reset_statement(file_bytes_slice_);
            if (!bytes || bytes->size() != length)
                return std::unexpected(storage_error("A GZF memory sub-block exceeds its saved File Bytes range"));
            return *bytes;
        }

        /// Stores one initialized byte range for later string decoding without keeping every range in RAM.
        /// @param start_address Inclusive decoded default-space address.
        /// @param bytes Exact initialized source bytes for this sub-block.
        /// @return Success after the range is staged, or a resource/storage diagnostic.
        [[nodiscard]] core::Result<void> insert_memory_byte_range(
            std::uint64_t start_address, std::span<const std::uint8_t> bytes) {
            if (!write_transaction_open_ || bytes.empty() ||
                bytes.size() > static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))
                return std::unexpected(storage_error("An initialized GZF memory range cannot be cached"));
            constexpr std::string_view sql{
                "INSERT INTO memory_byte_ranges(start_address,byte_count,bytes) VALUES(?,?,?);"};
            if (!prepare_cached(memory_range_insert_, sql))
                return std::unexpected(storage_error("Unable to prepare an initialized GZF memory cache write", database_));
            reset_statement(memory_range_insert_);
            const auto encoded_address = encode_address(start_address);
            const auto bound = bind_blob(memory_range_insert_, 1, encoded_address) &&
                               sqlite3_bind_int64(memory_range_insert_, 2,
                                                 static_cast<sqlite3_int64>(bytes.size())) == SQLITE_OK &&
                               bind_blob(memory_range_insert_, 3, bytes);
            const auto step = bound ? sqlite3_step(memory_range_insert_) : SQLITE_TOOBIG;
            if (step != SQLITE_DONE) {
                const auto error = storage_error("Unable to cache an initialized GZF memory range", database_);
                reset_statement(memory_range_insert_);
                return std::unexpected(error);
            }
            reset_statement(memory_range_insert_);
            return {};
        }

        /// Looks up the initialized range containing one address and loads only that range for string decoding.
        /// Ghidra's MemoryDB forbids overlapping initialized blocks, so the nearest preceding start is sufficient.
        /// @param address Decoded default-space address referenced by a saved Data record.
        /// @return Matching range, no value when bytes are unavailable, or a disk-index diagnostic.
        [[nodiscard]] core::Result<std::optional<GzfMemoryByteSegment>> memory_byte_range_at(std::uint64_t address) {
            constexpr std::string_view sql{
                "SELECT start_address,byte_count,bytes FROM memory_byte_ranges "
                "WHERE start_address<=? ORDER BY start_address DESC,row_id DESC LIMIT 1;"};
            if (!prepare_cached(memory_range_lookup_, sql))
                return std::unexpected(storage_error("Unable to prepare an initialized GZF memory lookup", database_));
            reset_statement(memory_range_lookup_);
            const auto encoded_address = encode_address(address);
            if (!bind_blob(memory_range_lookup_, 1, encoded_address)) {
                reset_statement(memory_range_lookup_);
                return std::unexpected(storage_error("Unable to bind an initialized GZF memory lookup", database_));
            }
            const auto step = sqlite3_step(memory_range_lookup_);
            if (step == SQLITE_DONE) {
                reset_statement(memory_range_lookup_);
                return std::optional<GzfMemoryByteSegment>{};
            }
            if (step != SQLITE_ROW) {
                const auto error = storage_error("Unable to read initialized GZF memory ranges", database_);
                reset_statement(memory_range_lookup_);
                return std::unexpected(error);
            }
            const auto start = column_blob(memory_range_lookup_, 0);
            const auto byte_count = sqlite3_column_int64(memory_range_lookup_, 1);
            const auto bytes = column_blob(memory_range_lookup_, 2);
            reset_statement(memory_range_lookup_);
            if (!start || start->size() != 8U || byte_count <= 0 || !bytes ||
                static_cast<std::uint64_t>(byte_count) != bytes->size())
                return std::unexpected(storage_error("A staged GZF memory range is malformed"));
            const auto start_address = decode_address(*start);
            if (address < start_address || address - start_address >= static_cast<std::uint64_t>(byte_count))
                return std::optional<GzfMemoryByteSegment>{};
            return std::optional<GzfMemoryByteSegment>{
                GzfMemoryByteSegment{start_address, *bytes}};
        }

        /// Reads and owns one source row while a table scan is active; nested lookups use separate cached statements.
        /// @param table_name Persisted source table name to scan.
        /// @param accept Synchronous row receiver; returning an error stops this scan.
        /// @return Success after the selected table is exhausted, or the first SQLite/callback error.
        [[nodiscard]] core::Result<void> for_each_record(
            std::string_view table_name,
            const std::function<core::Result<void>(const GzfDatabaseRecord&)>& accept) {
            if (!accept)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument, "A GZF row index scan requires a record receiver"));
            constexpr std::string_view sql{
                "SELECT source_key,fields_json FROM source_rows WHERE table_name=? ORDER BY row_id;"};
            if (!prepare_cached(source_scan_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF source row scan", database_));
            reset_statement(source_scan_);
            if (!bind_text(source_scan_, 1, table_name)) {
                reset_statement(source_scan_);
                return std::unexpected(storage_error("A GZF source table name exceeds SQLite's supported size"));
            }
            int step{};
            while ((step = sqlite3_step(source_scan_)) == SQLITE_ROW) {
                const auto key = column_text(source_scan_, 0);
                const auto fields = column_text(source_scan_, 1);
                if (!key || !fields) {
                    reset_statement(source_scan_);
                    return std::unexpected(storage_error("A staged GZF source row contains a null column"));
                }
                const GzfDatabaseRecord row{*key, *fields};
                const auto accepted = accept(row);
                if (!accepted) {
                    reset_statement(source_scan_);
                    return accepted;
                }
            }
            if (step != SQLITE_DONE) {
                const auto error = storage_error("Unable to read staged GZF source rows", database_);
                reset_statement(source_scan_);
                return std::unexpected(error);
            }
            reset_statement(source_scan_);
            return {};
        }

        /// Scans a related table without resetting an outer source-row traversal that is building function entities.
        /// @param table_name Persisted source table name to scan synchronously.
        /// @param accept Receiver for each row; returning an error stops the nested scan.
        /// @return Success after the table is exhausted, or its first SQLite/callback diagnostic.
        [[nodiscard]] core::Result<void> for_each_nested_record(
            std::string_view table_name,
            const std::function<core::Result<void>(const GzfDatabaseRecord&)>& accept) {
            if (!accept)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument, "A nested GZF row scan requires a record receiver"));
            constexpr std::string_view sql{
                "SELECT source_key,fields_json FROM source_rows WHERE table_name=? ORDER BY row_id;"};
            if (!prepare_cached(nested_source_scan_, sql))
                return std::unexpected(storage_error("Unable to prepare a nested GZF source row scan", database_));
            reset_statement(nested_source_scan_);
            if (!bind_text(nested_source_scan_, 1, table_name)) {
                reset_statement(nested_source_scan_);
                return std::unexpected(storage_error("A nested GZF source table name exceeds SQLite's supported size"));
            }
            int step{};
            while ((step = sqlite3_step(nested_source_scan_)) == SQLITE_ROW) {
                const auto key = column_text(nested_source_scan_, 0);
                const auto fields = column_text(nested_source_scan_, 1);
                if (!key || !fields) {
                    reset_statement(nested_source_scan_);
                    return std::unexpected(storage_error("A nested GZF source row contains a null column"));
                }
                const auto accepted = accept(GzfDatabaseRecord{*key, *fields});
                if (!accepted) {
                    reset_statement(nested_source_scan_);
                    return accepted;
                }
            }
            if (step != SQLITE_DONE) {
                const auto error = storage_error("Unable to read a nested GZF source table", database_);
                reset_statement(nested_source_scan_);
                return std::unexpected(error);
            }
            reset_statement(nested_source_scan_);
            return {};
        }

        /// Looks up one source record by its table name and primary key without loading the table.
        /// @param table_name Persisted source table name.
        /// @param source_key Exact primary-key text produced by the B-tree reader.
        /// @return The matching row, an empty optional when absent, or a SQLite diagnostic.
        [[nodiscard]] core::Result<std::optional<GzfDatabaseRecord>> find_record(
            std::string_view table_name, std::string_view source_key) {
            constexpr std::string_view sql{
                "SELECT source_key,fields_json FROM source_rows WHERE table_name=? AND source_key=?;"};
            if (!prepare_cached(source_lookup_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF source row lookup", database_));
            reset_statement(source_lookup_);
            if (!bind_text(source_lookup_, 1, table_name) || !bind_text(source_lookup_, 2, source_key)) {
                reset_statement(source_lookup_);
                return std::unexpected(storage_error("A GZF source lookup key exceeds SQLite's supported size"));
            }
            const auto step = sqlite3_step(source_lookup_);
            if (step == SQLITE_DONE) {
                reset_statement(source_lookup_);
                return std::optional<GzfDatabaseRecord>{};
            }
            if (step != SQLITE_ROW) {
                const auto error = storage_error("Unable to read a staged GZF source row", database_);
                reset_statement(source_lookup_);
                return std::unexpected(error);
            }
            const auto key = column_text(source_lookup_, 0);
            const auto fields = column_text(source_lookup_, 1);
            reset_statement(source_lookup_);
            if (!key || !fields)
                return std::unexpected(storage_error("A staged GZF source row contains a null column"));
            return std::optional<GzfDatabaseRecord>{GzfDatabaseRecord{*key, *fields}};
        }

        /// Visits child records using the parent-key index so a single composite never requires a table-sized RAM join.
        /// @param table_name Persisted child table, such as components, enum members, or function parameters.
        /// @param parent_id Decimal source ID of the owning type definition.
        /// @param accept Synchronous receiver for one related row at a time.
        /// @return Success after matching children are consumed, or the first index or receiver diagnostic.
        [[nodiscard]] core::Result<void> for_each_related_record(
            std::string_view table_name, std::string_view parent_id,
            const std::function<core::Result<void>(const GzfDatabaseRecord&)>& accept) {
            constexpr std::string_view sql{
                "SELECT source_key,fields_json FROM source_rows WHERE table_name=? AND parent_id=? ORDER BY row_id;"};
            if (!prepare_cached(related_scan_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF child-row scan", database_));
            reset_statement(related_scan_);
            if (!bind_text(related_scan_, 1, table_name) || !bind_text(related_scan_, 2, parent_id)) {
                reset_statement(related_scan_);
                return std::unexpected(storage_error("A GZF child-row lookup key exceeds SQLite's supported size"));
            }
            int step{};
            while ((step = sqlite3_step(related_scan_)) == SQLITE_ROW) {
                const auto key = column_text(related_scan_, 0);
                const auto fields = column_text(related_scan_, 1);
                if (!key || !fields) {
                    reset_statement(related_scan_);
                    return std::unexpected(storage_error("A staged GZF child row contains a null column"));
                }
                const GzfDatabaseRecord row{*key, *fields};
                const auto accepted = accept(row);
                if (!accepted) {
                    reset_statement(related_scan_);
                    return accepted;
                }
            }
            if (step != SQLITE_DONE) {
                const auto error = storage_error("Unable to read staged GZF child rows", database_);
                reset_statement(related_scan_);
                return std::unexpected(error);
            }
            reset_statement(related_scan_);
            return {};
        }

        /// Visits all body ranges owned by one function in their original source order.
        /// @param owner_id Decimal Symbol ID identifying the owning function namespace.
        /// @param accept Receiver for source start/end keys; string views remain valid only during the callback.
        /// @return Success after all ranges are consumed, or the first SQLite/callback error.
        [[nodiscard]] core::Result<void> for_each_function_body_range(
            std::string_view owner_id,
            const std::function<core::Result<void>(std::string_view, std::string_view)>& accept) {
            constexpr std::string_view sql{
                "SELECT start_key,end_key FROM function_body_ranges WHERE owner_id=? ORDER BY row_id;"};
            if (!prepare_cached(function_range_scan_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF function range scan", database_));
            reset_statement(function_range_scan_);
            if (!bind_text(function_range_scan_, 1, owner_id)) {
                reset_statement(function_range_scan_);
                return std::unexpected(storage_error("A GZF function ID exceeds SQLite's supported size"));
            }
            int step{};
            while ((step = sqlite3_step(function_range_scan_)) == SQLITE_ROW) {
                const auto start = column_text(function_range_scan_, 0);
                const auto end = column_text(function_range_scan_, 1);
                if (!start || !end) {
                    reset_statement(function_range_scan_);
                    return std::unexpected(storage_error("A staged GZF function range contains a null column"));
                }
                const auto accepted = accept(*start, *end);
                if (!accepted) {
                    reset_statement(function_range_scan_);
                    return accepted;
                }
            }
            if (step != SQLITE_DONE) {
                const auto error = storage_error("Unable to read staged GZF function ranges", database_);
                reset_statement(function_range_scan_);
                return std::unexpected(error);
            }
            reset_statement(function_range_scan_);
            return {};
        }

    private:
        /// Opens the bounded write transaction and creates the source row and function-range lookup tables.
        /// @return Success after schema creation, or a SQLite/disk-space diagnostic.
        [[nodiscard]] core::Result<void> initialize() {
            constexpr std::string_view setup{
                "PRAGMA journal_mode=OFF; PRAGMA synchronous=OFF; PRAGMA cache_size=-2048; "
                "PRAGMA mmap_size=0; PRAGMA temp_store=FILE; "
                "CREATE TABLE source_rows(row_id INTEGER PRIMARY KEY,table_name TEXT NOT NULL,source_key TEXT NOT NULL,"
                "fields_json TEXT NOT NULL,parent_id TEXT NOT NULL DEFAULT '',UNIQUE(table_name,source_key)); "
                "CREATE INDEX source_rows_by_table ON source_rows(table_name,row_id); "
                "CREATE INDEX source_rows_by_parent ON source_rows(table_name,parent_id,row_id); "
                "CREATE TABLE function_body_ranges(row_id INTEGER PRIMARY KEY,owner_id TEXT NOT NULL,"
                "start_key TEXT NOT NULL,end_key TEXT NOT NULL); "
                "CREATE INDEX function_body_ranges_by_owner ON function_body_ranges(owner_id,row_id); "
                "CREATE TABLE file_bytes_content(row_id INTEGER PRIMARY KEY,source_key TEXT NOT NULL UNIQUE,"
                "original_bytes BLOB NOT NULL,modified_bytes BLOB NOT NULL); "
                "CREATE TABLE memory_byte_ranges(row_id INTEGER PRIMARY KEY,start_address BLOB NOT NULL,"
                "byte_count INTEGER NOT NULL,bytes BLOB NOT NULL); "
                "CREATE INDEX memory_byte_ranges_by_start ON memory_byte_ranges(start_address,row_id); "
                "BEGIN IMMEDIATE;"};
            auto result = execute(setup);
            if (!result)
                return result;
            write_transaction_open_ = true;
            return {};
        }

        /// Prepares a reusable SQLite statement once and leaves it owned until this index is destroyed.
        /// @param statement Statement cache slot for the operation.
        /// @param sql Fixed internal SQL for that operation.
        /// @return True when a cached or newly prepared statement is available.
        [[nodiscard]] bool prepare_cached(sqlite3_stmt*& statement, std::string_view sql) {
            if (statement != nullptr)
                return true;
            return sqlite3_prepare_v2(database_, sql.data(), static_cast<int>(sql.size()), &statement, nullptr) ==
                   SQLITE_OK;
        }

        /// Resets one reusable statement and clears transient bindings between rows.
        /// @param statement Cached SQLite statement, if the operation has already been prepared.
        static void reset_statement(sqlite3_stmt* statement) {
            if (statement == nullptr)
                return;
            static_cast<void>(sqlite3_reset(statement));
            static_cast<void>(sqlite3_clear_bindings(statement));
        }

        /// Finalizes all prepared statements before the connection is closed.
        void finalize_statements() {
            for (auto* statement : {source_row_insert_, function_range_insert_, source_scan_, nested_source_scan_,
                                     source_lookup_,
                                     related_scan_, function_range_scan_, file_bytes_insert_, file_bytes_lookup_, file_bytes_slice_,
                                     memory_range_insert_, memory_range_lookup_}) {
                if (statement != nullptr)
                    static_cast<void>(sqlite3_finalize(statement));
            }
        }

        /// Executes fixed internal SQL and converts SQLite failures to a storage diagnostic.
        /// @param sql Trusted schema or transaction statement owned by this class.
        /// @return Success when SQLite completed the statement.
        [[nodiscard]] core::Result<void> execute(std::string_view sql) {
            char* message{};
            const auto status = sqlite3_exec(database_, std::string{sql}.c_str(), nullptr, nullptr, &message);
            if (status == SQLITE_OK)
                return {};
            const auto error = storage_error(
                message == nullptr ? "Unable to initialize temporary GZF source indexing" : message, database_);
            sqlite3_free(message);
            return std::unexpected(error);
        }

        /// Binds a transient text value after checking SQLite's signed length boundary.
        /// @param statement Prepared statement receiving the parameter.
        /// @param position One-based parameter index.
        /// @param value UTF-8 table, key, or JSON text copied by SQLite for this step.
        /// @return True when SQLite accepted the parameter.
        [[nodiscard]] static bool bind_text(sqlite3_stmt* statement, int position, std::string_view value) {
            if (value.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
                return false;
            return sqlite3_bind_text(statement, position, value.data(), static_cast<int>(value.size()), SQLITE_TRANSIENT) ==
                   SQLITE_OK;
        }

        /// Copies one non-null SQLite text column while the current row remains active.
        /// @param statement Stepped query statement owning the column storage.
        /// @param column Zero-based text column index.
        /// @return Exact UTF-8 column contents, or no value for a null/invalid column.
        [[nodiscard]] static std::optional<std::string> column_text(sqlite3_stmt* statement, int column) {
            const auto* value = sqlite3_column_text(statement, column);
            const auto size = sqlite3_column_bytes(statement, column);
            if (value == nullptr || size < 0)
                return std::nullopt;
            return std::string{reinterpret_cast<const char*>(value), static_cast<std::size_t>(size)};
        }

        /// Copies one non-null SQLite blob column while the current row remains active.
        /// @param statement Stepped query statement owning the blob storage.
        /// @param column Zero-based blob column index.
        /// @return Exact blob contents, including a valid empty blob, or no value for SQL NULL.
        [[nodiscard]] static std::optional<std::vector<std::uint8_t>> column_blob(sqlite3_stmt* statement, int column) {
            const auto* value = static_cast<const std::uint8_t*>(sqlite3_column_blob(statement, column));
            const auto size = sqlite3_column_bytes(statement, column);
            if (size < 0 || (size > 0 && value == nullptr))
                return std::nullopt;
            if (size == 0 && sqlite3_column_type(statement, column) == SQLITE_NULL)
                return std::nullopt;
            if (size == 0)
                return std::vector<std::uint8_t>{};
            return std::vector<std::uint8_t>{value, value + size};
        }

        /// Binds one transient binary range, preserving empty blobs as non-null SQL values.
        /// @param statement Prepared statement receiving the value.
        /// @param position One-based parameter index.
        /// @param value Source bytes copied by SQLite for the current statement step.
        /// @return True when SQLite accepted the binary value.
        [[nodiscard]] static bool bind_blob(
            sqlite3_stmt* statement, int position, std::span<const std::uint8_t> value) {
            if (value.empty())
                return sqlite3_bind_zeroblob64(statement, position, 0U) == SQLITE_OK;
            return sqlite3_bind_blob64(statement, position, value.data(),
                                       static_cast<sqlite3_uint64>(value.size()), SQLITE_TRANSIENT) == SQLITE_OK;
        }

        /// Encodes unsigned addresses as big-endian eight-byte blobs so SQLite's byte order stays unsigned.
        /// @param address Full-width default-space address.
        /// @return Lexicographically sortable fixed-width key.
        [[nodiscard]] static std::array<std::uint8_t, 8> encode_address(std::uint64_t address) {
            std::array<std::uint8_t, 8> encoded{};
            for (std::size_t index{}; index < encoded.size(); ++index)
                encoded[index] = static_cast<std::uint8_t>(address >> ((encoded.size() - index - 1U) * 8U));
            return encoded;
        }

        /// Decodes a validated fixed-width big-endian address key from the range index.
        /// @param encoded Eight-byte SQLite BLOB previously produced by encode_address.
        /// @return Original unsigned default-space address.
        [[nodiscard]] static std::uint64_t decode_address(std::span<const std::uint8_t> encoded) {
            std::uint64_t address{};
            for (const auto byte : encoded)
                address = (address << 8U) | byte;
            return address;
        }

        /// Creates a user-facing diagnostic without exposing temporary paths or source payload contents.
        /// @param detail Bounded operation or SQLite error text.
        /// @param database SQLite handle supplying a more specific error when available.
        /// @return Storage failure with temporary-disk remediation guidance.
        [[nodiscard]] static core::Error storage_error(std::string detail, sqlite3* database = nullptr) {
            if (database != nullptr && sqlite3_errmsg(database) != nullptr)
                detail += ": " + std::string{sqlite3_errmsg(database)};
            return core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to stage GZF source data: " + detail,
                "Check that the system temporary directory has enough free disk space, then retry the migration.");
        }

        /// Unique private temporary directory removed when this extraction-scoped index is destroyed.
        std::filesystem::path directory_;
        /// SQLite connection with a small page cache and memory mapping disabled.
        sqlite3* database_{};
        /// Whether a bulk-load or artifact-cache transaction is open.
        bool write_transaction_open_{};
        /// Reused insert statement for staged source rows; avoids preparing once per entity.
        sqlite3_stmt* source_row_insert_{};
        /// Reused insert statement for function body intervals.
        sqlite3_stmt* function_range_insert_{};
        /// Reused ordered scan statement for one source table at a time.
        sqlite3_stmt* source_scan_{};
        /// Independent ordered scan cursor for bounded nested lookups made while the primary row scan stays active.
        sqlite3_stmt* nested_source_scan_{};
        /// Reused indexed source-table primary-key lookup for entity joins.
        sqlite3_stmt* source_lookup_{};
        /// Reused indexed child scan for components, enum values, and function-type parameters.
        sqlite3_stmt* related_scan_{};
        /// Reused ordered scan statement for one function's ranges.
        sqlite3_stmt* function_range_scan_{};
        /// Reused insert statement for reconstructed original/current FileBytes blobs.
        sqlite3_stmt* file_bytes_insert_{};
        /// Reused lookup statement for one FileBytes entity.
        sqlite3_stmt* file_bytes_lookup_{};
        /// Reused lookup statement for one initialized FileBytes slice.
        sqlite3_stmt* file_bytes_slice_{};
        /// Reused insert statement for one initialized memory range.
        sqlite3_stmt* memory_range_insert_{};
        /// Reused indexed lookup statement for the range containing one string address.
        sqlite3_stmt* memory_range_lookup_{};

        /// Adopts the unique staging directory and its already-open SQLite connection.
        /// @param directory Newly created extraction-owned temporary directory.
        /// @param database Open connection whose lifetime is owned by this index.
        SourceRecordIndex(std::filesystem::path directory, sqlite3* database)
            : directory_(std::move(directory)), database_(database) {}
    };    /// Resolves only datatype IDs encountered in Data rows, keeping string metadata proportional to actual use.
    class StringTypeResolver final {
    public:
        /// Borrows the extraction's disk-backed source index for on-demand datatype lookups.
        /// @param source_index Index containing Built-in datatypes, Arrays, and Typedefs rows.
        explicit StringTypeResolver(SourceRecordIndex& source_index) : source_index_(source_index) {}

        /// Resolves the saved text encoding for one referenced datatype ID.
        /// @param type_id Unsigned Ghidra datatype ID stored by the Data manager.
        /// @return String layout when the type is a supported string, or an empty optional for other types.
        [[nodiscard]] core::Result<std::optional<GzfStringType>> resolve(std::uint64_t type_id) {
            std::set<std::string> active;
            return resolve_string(std::to_string(type_id), active);
        }

    private:
        /// Finds a datatype row while preserving Ghidra's signed-key/unsigned-reference ID encoding.
        /// @param table_name Datatype manager table to query.
        /// @param type_id Unsigned ID extracted from a Data or datatype field.
        /// @return Matching row, no row when absent, or a disk-index diagnostic.
        [[nodiscard]] core::Result<std::optional<GzfDatabaseRecord>> find_type_record(
            std::string_view table_name, std::uint64_t type_id) {
            auto row = source_index_.find_record(table_name, std::to_string(type_id));
            if (!row || *row)
                return row;
            const auto signed_id = std::bit_cast<std::int64_t>(type_id);
            if (signed_id >= 0)
                return row;
            return source_index_.find_record(table_name, std::to_string(signed_id));
        }

        /// Resolves direct string types, character arrays, and typedef aliases through indexed lookups.
        /// @param type_key Canonical decimal datatype ID used for cycle detection and positive caching.
        /// @param active IDs on the current alias-resolution path; this set is bounded by type nesting depth.
        /// @return String encoding when supported, an empty optional for other/cyclic types, or a lookup error.
        [[nodiscard]] core::Result<std::optional<GzfStringType>> resolve_string(
            const std::string& type_key, std::set<std::string>& active) {
            if (const auto cached = string_cache_.find(type_key); cached != string_cache_.end())
                return cached->second;
            if (active.size() >= maximum_relationship_depth && !active.contains(type_key))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A GZF string datatype alias chain exceeds the supported depth",
                    "Simplify the source datatype aliases in Ghidra and retry the migration."));
            if (!active.insert(type_key).second)
                return std::optional<GzfStringType>{};

            auto resolved = [&]() -> core::Result<std::optional<GzfStringType>> {
                std::uint64_t type_id{};
                const auto [end, parse_error] =
                    std::from_chars(type_key.data(), type_key.data() + type_key.size(), type_id);
                if (parse_error != std::errc{} || end != type_key.data() + type_key.size())
                    return std::optional<GzfStringType>{};

                const auto builtin = find_type_record("Built-in datatypes", type_id);
                if (!builtin)
                    return std::unexpected(builtin.error());
                if (*builtin) {
                    const auto class_name = field_value((**builtin).fields_json, "Class Name");
                    if (class_name.is_string()) {
                        const auto& name = class_name.get_ref<const std::string&>();
                        if (name.find("PascalUnicode") != std::string::npos)
                            return std::optional<GzfStringType>{GzfStringType{2U, 2U}};
                        if (name.find("Unicode") != std::string::npos)
                            return std::optional<GzfStringType>{GzfStringType{2U, 0U}};
                        if (name.find("String") != std::string::npos)
                            return std::optional<GzfStringType>{GzfStringType{1U, 0U}};
                    }
                }

                const auto array = find_type_record("Arrays", type_id);
                if (!array)
                    return std::unexpected(array.error());
                if (*array) {
                    const auto element_id = unsigned_value(field_value((**array).fields_json, "Data Type ID"));
                    if (element_id) {
                        std::set<std::string> active_elements;
                        const auto width = resolve_character_width(std::to_string(*element_id), active_elements);
                        if (!width)
                            return std::unexpected(width.error());
                        if (*width)
                            return std::optional<GzfStringType>{GzfStringType{**width, 0U}};
                    }
                }

                const auto alias = find_type_record("Typedefs", type_id);
                if (!alias)
                    return std::unexpected(alias.error());
                if (*alias) {
                    const auto target_id = unsigned_value(field_value((**alias).fields_json, "Data Type ID"));
                    if (target_id)
                        return resolve_string(std::to_string(*target_id), active);
                }
                return std::optional<GzfStringType>{};
            }();

            active.erase(type_key);
            if (!resolved)
                return std::unexpected(resolved.error());
            if (*resolved && string_cache_.size() < maximum_relationship_depth)
                string_cache_.emplace(type_key, **resolved);
            return resolved;
        }

        /// Resolves one character primitive or typedef used as a string array's element type.
        /// @param type_key Canonical decimal datatype ID.
        /// @param active IDs on the current recursive typedef path.
        /// @return Character width in bytes, empty for non-character types, or an index diagnostic.
        [[nodiscard]] core::Result<std::optional<std::size_t>> resolve_character_width(
            const std::string& type_key, std::set<std::string>& active) {
            if (const auto cached = character_cache_.find(type_key); cached != character_cache_.end())
                return cached->second;
            if (active.size() >= maximum_relationship_depth && !active.contains(type_key))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A GZF character datatype alias chain exceeds the supported depth",
                    "Simplify the source datatype aliases in Ghidra and retry the migration."));
            if (!active.insert(type_key).second)
                return std::optional<std::size_t>{};

            auto resolved = [&]() -> core::Result<std::optional<std::size_t>> {
                std::uint64_t type_id{};
                const auto [end, parse_error] =
                    std::from_chars(type_key.data(), type_key.data() + type_key.size(), type_id);
                if (parse_error != std::errc{} || end != type_key.data() + type_key.size())
                    return std::optional<std::size_t>{};
                const auto builtin = find_type_record("Built-in datatypes", type_id);
                if (!builtin)
                    return std::unexpected(builtin.error());
                if (*builtin) {
                    const auto class_name = field_value((**builtin).fields_json, "Class Name");
                    if (class_name.is_string()) {
                        const auto& name = class_name.get_ref<const std::string&>();
                        if (name.find("WideChar32") != std::string::npos)
                            return std::optional<std::size_t>{4U};
                        if (name.find("WideChar16") != std::string::npos ||
                            name.find("WideCharDataType") != std::string::npos)
                            return std::optional<std::size_t>{2U};
                        if (name.find("CharDataType") != std::string::npos)
                            return std::optional<std::size_t>{1U};
                    }
                }
                const auto alias = find_type_record("Typedefs", type_id);
                if (!alias)
                    return std::unexpected(alias.error());
                if (*alias) {
                    const auto target_id = unsigned_value(field_value((**alias).fields_json, "Data Type ID"));
                    if (target_id)
                        return resolve_character_width(std::to_string(*target_id), active);
                }
                return std::optional<std::size_t>{};
            }();

            active.erase(type_key);
            if (!resolved)
                return std::unexpected(resolved.error());
            if (*resolved && character_cache_.size() < maximum_relationship_depth)
                character_cache_.emplace(type_key, **resolved);
            return resolved;
        }

        /// Source table index borrowed for this extractor pass; it outlives the resolver.
        SourceRecordIndex& source_index_;
        /// Positive string-type resolutions reused by later Data rows.
        std::map<std::string, GzfStringType> string_cache_;
        /// Positive character-width resolutions reused by later array/typedef lookups.
        std::map<std::string, std::size_t> character_cache_;
    };

    /// Tracks exact per-family totals and throttles progress notifications to avoid per-record RPC overhead.
    class ProgressTracker final {
    public:
        /// Initializes family denominators before traversal so the UI can render stable mini progress bars.
        /// @param handler Optional caller-owned progress callback.
        /// @param totals Entity counts computed from the MasterTable catalog and source table rows.
        ProgressTracker(const MigrationProgressHandler& handler, std::map<std::string, std::uint64_t> totals)
            : handler_(handler), totals_(std::move(totals)) {
            if (handler_)
                handler_(MigrationProgressSnapshot{"extraction", "Reading saved Ghidra Program tables", {}, 0U,
                                                   total_work(), {}});
        }

        /// Records one staged entity and publishes only first, periodic, and final-family transitions.
        /// @param kind Stable common entity family already accepted by the destination sink.
        void accepted(std::string_view kind) {
            auto& family = ensure(kind);
            ++family.completed;
            family.complete = family.total > 0U && family.completed >= family.total;
            if (std::ranges::find(order_, kind) == order_.end())
                order_.emplace_back(kind);
            ++completed_work_;
            if (family.completed == 1U || family.complete || family.completed % 128U == 0U)
                publish("extraction", family.display_name + " extracted", kind);
        }

        /// Marks every family complete after its declared record count was matched by actual emitted entities.
        void finish() {
            for (auto& [kind, family] : families_) {
                const auto expected = totals_.find(kind);
                if (expected != totals_.end())
                    family.complete = family.completed == expected->second;
            }
            completed_work_ = total_work();
            // Extraction can reach its own denominator while the destination still needs to commit and project it.
            publish("extraction", "Ghidra database entities extracted", {});
        }

        /// Verifies the number of accepted entities matches every denominator announced from the MasterTable.
        /// @return Success when no source record was skipped or emitted more than once.
        [[nodiscard]] core::Result<void> validate() const {
            for (const auto& [kind, expected] : totals_) {
                const auto found = families_.find(kind);
                const auto actual = found == families_.end() ? 0U : found->second.completed;
                if (actual != expected)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        "The GZF entity count disagrees with its saved manager table count",
                        "Retry the import with a compatible Ghidra database version."));
            }
            return {};
        }

        /// Returns visible family counts in first-seen order for a stable progress ledger and final manifest.
        /// @return Entity progress records for all families accepted by the caller.
        [[nodiscard]] std::vector<MigrationEntityProgress> visible_entities() const {
            std::vector<MigrationEntityProgress> result;
            result.reserve(order_.size());
            for (const auto& kind : order_)
                result.push_back(families_.at(kind));
            return result;
        }

    private:
        /// Creates one progress family using its precomputed table-derived denominator.
        /// @param kind Stable family identifier emitted by entity_kind.
        /// @return Mutable progress record owned by this tracker.
        MigrationEntityProgress& ensure(std::string_view kind) {
            auto found = families_.find(std::string{kind});
            if (found != families_.end())
                return found->second;
            const auto total = totals_.find(std::string{kind});
            const auto count = total == totals_.end() ? 0U : total->second;
            return families_.emplace(std::string{kind}, MigrationEntityProgress{
                std::string{kind}, display_name(kind), 0U, count, false}).first->second;
        }

        /// Sums family denominators with saturation to protect the overall percentage from corrupt counts.
        /// @return Total entity work units announced by the source MasterTable.
        [[nodiscard]] std::uint64_t total_work() const noexcept {
            std::uint64_t total{};
            for (const auto& [kind, count] : totals_) {
                static_cast<void>(kind);
                total = count > std::numeric_limits<std::uint64_t>::max() - total
                            ? std::numeric_limits<std::uint64_t>::max()
                            : total + count;
            }
            return total;
        }

        /// Publishes a progress snapshot from aggregate family counters, never from source payload fields.
        /// @param phase Stable migration phase consumed by the RPC progress notification.
        /// @param message Short English lifecycle status.
        /// @param active_kind Family currently receiving records, if any.
        void publish(std::string_view phase, std::string_view message, std::string_view active_kind) const {
            if (handler_)
                handler_(MigrationProgressSnapshot{std::string{phase}, std::string{message},
                                                   std::string{active_kind}, completed_work_, total_work(),
                                                   visible_entities()});
        }

        /// Maps a stable entity family to the English label used in the migration progress list.
        /// @param kind Stable family identifier.
        /// @return Human-readable label shown to the user.
        [[nodiscard]] static std::string display_name(std::string_view kind) {
            static const std::map<std::string, std::string> labels{
                {"program", "Program"}, {"address_segment", "Address segments"},
                {"memory_block", "Memory blocks"}, {"memory_sub_block", "Memory sub-blocks"},
                {"memory_file_bytes", "Saved file bytes"}, {"memory_bytes", "Initialized memory bytes"},
                {"function", "Functions"},
                {"symbol", "Symbols"}, {"data_type", "Data types"},
                {"data_type_file", "Type headers"},
                {"data_type_component", "Data type components"}, {"data_type_category", "Data type categories"},
                {"function_parameter", "Function type parameters"}, {"enum_value", "Enumeration values"},
                {"reference", "References"},
                {"instruction", "Instructions"}, {"instruction_prototype", "Instruction prototypes"},
                {"defined_data", "Defined data"}, {"string", "String data"}, {"bookmark", "Bookmarks"},
                {"comment", "Comments"}, {"comment_history", "Comment history"},
                {"reference_storage", "Reference tables"},
                {"source_file", "Source files"}, {"source_location", "Source locations"},
                {"relocation", "Relocations"}, {"database_record", "Other Ghidra records"},
            };
            const auto found = labels.find(std::string{kind});
            return found == labels.end() ? std::string{kind} : found->second;
        }

        /// Optional progress callback borrowed for this synchronous extraction operation.
        const MigrationProgressHandler& handler_;
        /// Exact denominators grouped by common entity family.
        std::map<std::string, std::uint64_t> totals_;
        /// Counts for families that have emitted at least one entity.
        std::map<std::string, MigrationEntityProgress> families_;
        /// Stable first-seen family order used by the frontend progress ledger.
        std::vector<std::string> order_;
        /// Aggregate completed entities across all families.
        std::uint64_t completed_work_{};
    };

    /// Materializes a deliberately small metadata table from the disk-backed source index.
    /// @param index Extraction-scoped SQLite index containing callback-staged source rows.
    /// @param table_name Ghidra table whose complete contents are required for compact structural metadata.
    /// @return Ordered rows or the first SQLite read diagnostic.
    [[nodiscard]] static core::Result<std::vector<GzfDatabaseRecord>> read_source_table(
        SourceRecordIndex& index, std::string_view table_name) {
        std::vector<GzfDatabaseRecord> rows;
        const auto read = index.for_each_record(table_name, [&](const GzfDatabaseRecord& row) {
            rows.push_back(row);
            return core::Result<void>{};
        });
        if (!read)
            return std::unexpected(read.error());
        return rows;
    }

    /// Classifies source manager tables into stable migration families while retaining unknown tables losslessly.
    /// @param table_name Persisted Ghidra DB table name from the MasterTable.
    /// @return Provider-neutral family identifier used in entities, progress, and manifests.
    [[nodiscard]] static std::string entity_kind(std::string_view table_name) {
        if (table_name == "ADDRESS MAP")
            return "address_segment";
        if (table_name == "Memory Blocks")
            return "memory_block";
        if (table_name == "Sub Memory Blocks")
            return "memory_sub_block";
        if (table_name == "File Bytes")
            return "memory_file_bytes";
        if (table_name == "Function Data")
            return "function";
        if (table_name == "Symbols")
            return "symbol";
        if (table_name == "Instructions")
            return "instruction";
        if (table_name == "Prototypes")
            return "instruction_prototype";
        if (table_name == "Data")
            return "defined_data";
        if (table_name == "Comments")
            return "comment";
        if (table_name == "Comment History")
            return "comment_history";
        if (table_name.starts_with("Bookmarks"))
            return "bookmark";
        if (table_name == "Categories")
            return "data_type_category";
        if (table_name == "Component Data Types")
            return "data_type_component";
        if (table_name == "Function Parameters")
            return "function_parameter";
        if (table_name == "Enumeration Values")
            return "enum_value";
        if (table_name == "Built-in datatypes" || table_name == "Arrays" || table_name == "Typedefs" ||
            table_name == "Composite Data Types" || table_name == "Function Definitions" ||
            table_name == "Pointers" || table_name == "Enumeration Data Types")
            return "data_type";
        if (table_name == "FROM REFS" || table_name == "TO REFS")
            return "reference_storage";
        if (table_name.starts_with("FromBigRefList_") || table_name.starts_with("BigRefList_"))
            return "reference_storage";
        if (table_name == "SourceFiles")
            return "source_file";
        if (table_name == "SourceMap")
            return "source_location";
        if (table_name == "Relocations")
            return "relocation";
        return "database_record";
    }

    /// Scans only datatype primary rows to compute the exact number of one-type generated headers before progress starts.
    /// @param database_path Expanded, disk-backed LocalBufferFile image.
    /// @param catalog Validated MasterTable descriptors for the source Program database.
    /// @param source_index Disk-backed manager index used to canonicalize saved Ghidra datatype identities.
    /// @return Unique canonical datatype count, or the first malformed key/index diagnostic.
    [[nodiscard]] static core::Result<std::uint64_t> count_unique_type_file_bindings(
        const std::filesystem::path& database_path, const std::vector<GzfTableDescriptor>& catalog,
        SourceRecordIndex& source_index) {
        static constexpr std::array<std::string_view, 7U> type_tables{
            "Built-in datatypes", "Arrays", "Typedefs", "Composite Data Types", "Function Definitions",
            "Pointers", "Enumeration Data Types"};
        std::set<std::string> unique_type_ids;
        for (const auto& table : catalog) {
            if (table.indexed_column != -1 || std::ranges::find(type_tables, table.name) == type_tables.end())
                continue;
            const auto scanned = GzfDatabaseReader::for_each_table_record(
                database_path, table, [&](GzfDatabaseRecord row) -> core::Result<void> {
                    std::uint64_t source_type_id{};
                    const auto [end, error] = std::from_chars(
                        row.key.data(), row.key.data() + row.key.size(), source_type_id);
                    if (error != std::errc{} || end != row.key.data() + row.key.size()) {
                        const auto signed_key = parse_signed_key(row.key);
                        if (!signed_key)
                            return std::unexpected(record_error(
                                "A GZF datatype has a nonnumeric primary key", table.name, row.key));
                        source_type_id = static_cast<std::uint64_t>(*signed_key);
                    }
                    const auto canonical = canonical_type_identity(source_index, source_type_id);
                    if (!canonical)
                        return std::unexpected(canonical.error());
                    unique_type_ids.emplace(*canonical);
                    return {};
                });
            if (!scanned)
                return std::unexpected(scanned.error());
        }
        return static_cast<std::uint64_t>(unique_type_ids.size());
    }

    /// Computes progress denominators from primary tables, including exact per-type headers and typed strings.
    /// @param catalog Validated MasterTable descriptors from the native GZF database reader.
    /// @param initialized_memory_count Exact count from a streaming Sub Memory Blocks pass.
    /// @param string_record_count Number of string-family rows discovered by a streaming Data-table pass.
    /// @param saved_reference_count Number of logical rows decoded from the Ghidra source-reference index.
    /// @param imported_type_file_count Unique canonical data-type headers counted by a streaming manager-table pass.
    /// @return Exact expected entity count for each visible common family.
    [[nodiscard]] static std::map<std::string, std::uint64_t> progress_totals(
        const std::vector<GzfTableDescriptor>& catalog,
        std::uint64_t initialized_memory_count,
        std::uint64_t string_record_count,
        std::uint64_t saved_reference_count,
        std::uint64_t imported_type_file_count) {
        std::map<std::string, std::uint64_t> totals{{"program", 1U}};
        for (const auto& table : catalog) {
            if (table.indexed_column != -1 || table.name == "Program" || table.name == "Metadata")
                continue;
            totals[entity_kind(table.name)] += table.record_count;
        }
        totals["data_type_file"] = imported_type_file_count;
        totals["string"] = string_record_count;
        totals["reference"] = saved_reference_count;
        totals["memory_bytes"] = initialized_memory_count;
        return totals;
    }

    /// Decodes one big-endian 64-bit address or optional field from Ghidra's RefListV0 packed record.
    /// @param bytes Exact source span containing the field.
    /// @return Unsigned bit pattern, with the caller responsible for checking the eight-byte bound.
    [[nodiscard]] static std::uint64_t reference_long(std::span<const std::uint8_t> bytes) {
        std::uint64_t value{};
        for (const auto byte : bytes.first(8U))
            value = (value << 8U) | byte;
        return value;
    }

    /// Maps persisted Ghidra reference type IDs to the closest common semantic relationship.
    /// @param type_id Byte value stored by RefType.getValue in the saved FROM REFS record.
    /// @return Common reference kind retained by navigation and filtering APIs.
    [[nodiscard]] static core::ReferenceKind reference_kind(std::uint8_t type_id) {
        using Kind = core::ReferenceKind;
        switch (type_id) {
        case 0U: return Kind::fallthrough;
        case 1U: return Kind::unconditional_jump;
        case 2U: return Kind::conditional_jump;
        case 3U: return Kind::unconditional_call;
        case 4U: return Kind::conditional_call;
        case 6U: return Kind::computed_jump;
        case 8U: return Kind::computed_call;
        case 9U: return Kind::indirection;
        case 12U: return Kind::conditional_computed_jump;
        case 13U: return Kind::conditional_computed_call;
        case 16U: return Kind::call_override_unconditional;
        case 17U: return Kind::jump_override_unconditional;
        case 18U: return Kind::callother_override_call;
        case 19U: return Kind::callother_override_jump;
        case 101U: return Kind::read;
        case 102U: return Kind::write;
        case 103U: return Kind::read_write;
        case 104U: return Kind::read_indirect;
        case 105U: return Kind::write_indirect;
        case 106U: return Kind::read_write_indirect;
        case 107U: return Kind::parameter;
        case 113U: return Kind::external_reference;
        case 114U: return Kind::data_indirect;
        case 5U:
        case 7U:
        case 10U:
        case 11U:
        case 14U:
        case 15U:
        case 100U:
        case 110U:
        case 111U:
        case 127U:
            // Terminal flow labels and legacy stack/dynamic data IDs still carry useful address navigation.
            return type_id == 110U ? Kind::read : type_id == 111U ? Kind::write : Kind::data;
        default:
            return Kind::data;
        }
    }

    /// Maps RefListFlagsV0 source bits to the common reference producer origin.
    /// @param flags Packed source, primary, and optional-field bits from the GZF row.
    /// @return Common origin while preserving Ghidra's special stored IDs for default and analysis.
    [[nodiscard]] static core::ReferenceOrigin reference_origin(std::uint8_t flags) {
        const auto source_id = static_cast<std::uint8_t>(((flags & 0x60U) >> 4U) | (flags & 0x01U));
        switch (source_id) {
        case 0U: return core::ReferenceOrigin::default_origin;
        case 2U: return core::ReferenceOrigin::analysis;
        case 3U: return core::ReferenceOrigin::imported;
        case 4U: return core::ReferenceOrigin::ai;
        case 1U: return core::ReferenceOrigin::user_defined;
        default: return core::ReferenceOrigin::imported;
        }
    }

    /// Emits one provider-neutral directed reference from its checked Ghidra row facts.
    /// @param source_address Decoded source address owning the FROM REFS list.
    /// @param target_key Raw AddressMapDB key stored as the opposite endpoint.
    /// @param flags Source, primary, symbol, offset, and shift bits from the packed row.
    /// @param type_id Ghidra RefType ID stored in the packed row.
    /// @param operand_index Signed byte operand index; negative sentinels mean no specific operand.
    /// @param ordinal Stable index within this endpoint's source list or side table.
    /// @param symbol_id Optional Ghidra symbol identity retained by the relationship.
    /// @param offset_or_shift Optional big-endian offset or shift payload when the corresponding flag is set.
    /// @param address_decoder Source address map used for the saved target key.
    /// @param accept Destination callback that writes one migration entity to the streaming snapshot.
    /// @param progress Aggregate entity-family progress tracker.
    /// @return Success after the reference is accepted, or the first address/sink error.
    [[nodiscard]] static core::Result<void> emit_reference(
        std::string_view source_address, std::uint64_t target_key, std::uint8_t flags,
        std::uint8_t type_id, std::int8_t operand_index, std::uint64_t ordinal,
        std::optional<std::uint64_t> symbol_id, std::optional<std::uint64_t> offset_or_shift,
        const GzfProgramAddressDecoder& address_decoder, const MigrationEntityHandler& accept,
        ProgressTracker& progress) {
        if (((flags & 0x04U) != 0U) && ((flags & 0x10U) != 0U))
            return std::unexpected(record_error(
                "A GZF reference cannot carry both an offset and a shift", "FROM REFS", std::to_string(ordinal)));
        const auto target_address = address_decoder.decode(target_key);
        const auto kind = reference_kind(type_id);
        const auto origin = reference_origin(flags);
        const bool offset_reference = (flags & 0x04U) != 0U;
        const bool shift_reference = (flags & 0x10U) != 0U;
        const bool external = target_address.starts_with("ghidra-key:");
        std::string location_kind = external ? "external" : offset_reference ? "offset_memory"
                                                   : shift_reference ? "shifted_memory"
                                                   : type_id == 110U || type_id == 111U ? "stack" : "memory";
        Json payload{{"schema_version", 1},
                     {"source_address", source_address},
                     {"target_address", target_address},
                     {"kind", core::reference_kind_name(kind)},
                     {"origin", core::reference_origin_name(origin)},
                     {"location_kind", location_kind},
                     {"primary", (flags & 0x02U) != 0U},
                     {"source_reference", false},
                     {"external", external},
                     {"entry_point", false},
                     {"provenance", "ghidra_gzf"}};
        if (operand_index >= 0)
            payload["operand_index"] = static_cast<std::uint8_t>(operand_index);
        if (symbol_id)
            payload["target_entity"] = source_id("Symbols", std::to_string(*symbol_id));
        if (offset_reference) {
            if (!offset_or_shift)
                return std::unexpected(record_error(
                    "A GZF offset reference has no saved offset value", "FROM REFS", std::to_string(ordinal)));
            payload["offset"] = std::bit_cast<std::int64_t>(*offset_or_shift);
        }
        if (shift_reference) {
            if (!offset_or_shift || *offset_or_shift > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(record_error(
                    "A GZF shifted reference has no valid shift value", "FROM REFS", std::to_string(ordinal)));
            payload["shift"] = *offset_or_shift;
        }
        switch (kind) {
        case core::ReferenceKind::read:
        case core::ReferenceKind::read_indirect:
            payload["access"] = "read";
            break;
        case core::ReferenceKind::write:
        case core::ReferenceKind::write_indirect:
            payload["access"] = "write";
            break;
        case core::ReferenceKind::read_write:
        case core::ReferenceKind::read_write_indirect:
            payload["access"] = "read_write";
            break;
        default:
            payload["access"] = "unspecified";
            break;
        }
        const auto id = "ghidra-reference:" + std::string{source_address} + ":" + target_address + ":" +
                        std::to_string(ordinal);
        const auto emitted = emit(MigrationEntity{"reference", id, payload.dump()}, accept, progress);
        if (!emitted)
            return emitted;
        return {};
    }

    /// Emits every compact reference record in one Ghidra RefListV0 BinaryField.
    /// @param row One primary FROM REFS record, including its count and encoded Ref Data.
    /// @param source_address Decoded endpoint whose saved references are listed.
    /// @param address_decoder Source address map used for each opposite endpoint.
    /// @param source_index Disk-backed symbols used by source data managers; not retained after each row.
    /// @param accept Destination callback that writes one migration entity to the streaming snapshot.
    /// @param progress Aggregate entity-family progress tracker.
    /// @return Success after all rows are emitted, or a malformed encoding/sink diagnostic.
    [[nodiscard]] static core::Result<void> emit_inline_references(
        const GzfDatabaseRecord& row, std::string_view source_address,
        const GzfProgramAddressDecoder& address_decoder,
        const MigrationEntityHandler& accept, ProgressTracker& progress) {
        const auto count = unsigned_value(field_value(row.fields_json, "Number of Refs"));
        const auto bytes = binary_field_bytes(field_value(row.fields_json, "Ref Data"));
        if (!count)
            return std::unexpected(record_error("A GZF reference list has no numeric count", "FROM REFS", row.key));
        // Ghidra stores high fan-out endpoints in a separate BigRefList_<address-key> table with null Ref Data.
        if (!bytes)
            return {};
        std::size_t cursor{};
        for (std::uint64_t ordinal{}; ordinal < *count; ++ordinal) {
            if (bytes->size() - cursor < 11U)
                return std::unexpected(record_error("A GZF packed reference is truncated", "FROM REFS", row.key));
            const auto target_key = reference_long(std::span{*bytes}.subspan(cursor, 8U));
            cursor += 8U;
            const auto flags = (*bytes)[cursor++];
            const auto type_id = (*bytes)[cursor++];
            const auto operand_index = std::bit_cast<std::int8_t>((*bytes)[cursor++]);
            std::optional<std::uint64_t> symbol_id;
            std::optional<std::uint64_t> offset_or_shift;
            if ((flags & 0x08U) != 0U) {
                if (bytes->size() - cursor < 8U)
                    return std::unexpected(record_error(
                        "A GZF packed reference symbol ID is truncated", "FROM REFS", row.key));
                symbol_id = reference_long(std::span{*bytes}.subspan(cursor, 8U));
                cursor += 8U;
            }
            if ((flags & 0x14U) != 0U) {
                if (bytes->size() - cursor < 8U)
                    return std::unexpected(record_error(
                        "A GZF packed reference offset or shift is truncated", "FROM REFS", row.key));
                offset_or_shift = reference_long(std::span{*bytes}.subspan(cursor, 8U));
                cursor += 8U;
            }
            const auto emitted = emit_reference(source_address, target_key, flags, type_id, operand_index,
                                                ordinal, symbol_id, offset_or_shift,
                                                address_decoder, accept, progress);
            if (!emitted)
                return emitted;
        }
        if (cursor != bytes->size())
            return std::unexpected(record_error("A GZF packed reference list has trailing bytes", "FROM REFS", row.key));
        return {};
    }

    /// Emits one high-fan-out reference stored in Ghidra's per-endpoint BigRefList side table.
    /// @param row One BigRefList record with address, flag, type, operand, and optional metadata fields.
    /// @param source_address Decoded endpoint encoded in the side-table name.
    /// @param ordinal Source reference row key used to give the relation a stable within-list order.
    /// @param address_decoder Source address map used for the opposite endpoint.
    /// @param source_index Disk-backed source rows retained during extraction.
    /// @param accept Destination callback that writes one migration entity to the streaming snapshot.
    /// @param progress Aggregate entity-family progress tracker.
    /// @return Success after the relation is emitted, or a source-row/sink diagnostic.
    [[nodiscard]] static core::Result<void> emit_big_reference(
        const GzfDatabaseRecord& row, std::string_view source_address, std::string_view ordinal,
        const GzfProgramAddressDecoder& address_decoder,
        const MigrationEntityHandler& accept, ProgressTracker& progress) {
        const auto target_key = unsigned_value(field_value(row.fields_json, "Address"));
        const auto flags = unsigned_value(field_value(row.fields_json, "Flags"));
        const auto type_id = unsigned_value(field_value(row.fields_json, "Type"));
        const auto raw_operand = field_value(row.fields_json, "OpIndex");
        const auto operand = raw_operand.is_number_integer()
                                 ? std::optional<std::int64_t>{raw_operand.get<std::int64_t>()}
                                 : std::nullopt;
        const auto source_ordinal = parse_signed_key(ordinal);
        if (!target_key || !flags || *flags > 0xffU || !type_id || *type_id > 0xffU || !operand ||
            !source_ordinal || *source_ordinal < 0)
            return std::unexpected(record_error("A GZF large-reference record is missing required fields",
                                               "FromBigRefList", ordinal));
        std::optional<std::uint64_t> symbol_id;
        std::optional<std::uint64_t> offset_or_shift;
        if ((*flags & 0x08U) != 0U) {
            symbol_id = unsigned_value(field_value(row.fields_json, "SymbolID"));
            if (!symbol_id)
                return std::unexpected(record_error(
                    "A GZF large reference has a missing symbol ID", "FromBigRefList", ordinal));
        }
        if ((*flags & 0x14U) != 0U) {
            const auto value = field_value(row.fields_json, "Offset");
            if (!value.is_number_integer())
                return std::unexpected(record_error(
                    "A GZF large reference has a missing offset or shift", "FromBigRefList", ordinal));
            offset_or_shift = std::bit_cast<std::uint64_t>(value.get<std::int64_t>());
        }
        return emit_reference(source_address, *target_key, static_cast<std::uint8_t>(*flags),
                              static_cast<std::uint8_t>(*type_id), static_cast<std::int8_t>(*operand),
                              static_cast<std::uint64_t>(*source_ordinal), symbol_id, offset_or_shift,
                              address_decoder, accept, progress);
    }

    /// Counts logical references from the source-oriented index so progress denominators include every imported edge.
    /// @param database_path Validated LocalBufferFile consumed by the native streaming table reader.
    /// @param catalog Primary table descriptors discovered in the saved Program database.
    /// @return Exact declared reference total, or a read, malformed-row, or overflow diagnostic.
    [[nodiscard]] static core::Result<std::uint64_t> count_saved_references(
        const std::filesystem::path& database_path, const std::vector<GzfTableDescriptor>& catalog) {
        std::uint64_t total{};
        for (const auto& table : catalog) {
            if (table.indexed_column != -1 || table.name != "FROM REFS")
                continue;
            const auto counted = GzfDatabaseReader::for_each_table_record(
                database_path, table, [&](GzfDatabaseRecord row) -> core::Result<void> {
                    const auto count = unsigned_value(field_value(row.fields_json, "Number of Refs"));
                    if (!count || *count > std::numeric_limits<std::uint64_t>::max() - total)
                        return std::unexpected(record_error(
                            "A GZF source-reference list has an invalid or overflowing count", table.name, row.key));
                    total += *count;
                    return {};
                });
            if (!counted)
                return std::unexpected(counted.error());
        }
        return total;
    }

    /// Reconstructs FileBytes one row at a time and writes each result to temporary disk-backed storage.
    /// @param database_path Expanded LocalBufferFile containing ChainedBuffer nodes.
    /// @param source_index Disk-backed primary rows and byte cache owned by this extraction.
    /// @return Success after all FileBytes rows are cached, or the first source/storage diagnostic.
    [[nodiscard]] static core::Result<void> stage_file_bytes(
        const std::filesystem::path& database_path, SourceRecordIndex& source_index) {
        const auto started = source_index.begin_artifact_writes();
        if (!started)
            return started;
        const auto scanned = source_index.for_each_record(
            "File Bytes", [&](const GzfDatabaseRecord& row) -> core::Result<void> {
            const auto size = unsigned_value(field_value(row.fields_json, "Size"));
            const auto original_ids = coded_int_array(field_value(row.fields_json, "Chain Buffer IDs"));
            const auto layered_ids = coded_int_array(field_value(row.fields_json, "Layered Chain Buffer IDs"));
            if (!size || *size > std::numeric_limits<std::size_t>::max() || !original_ids || !layered_ids ||
                original_ids->empty() || original_ids->size() != layered_ids->size())
                return std::unexpected(record_error(
                    "A GZF File Bytes row has invalid size or chain-ID arrays", "File Bytes", row.key));

            GzfFileBytesContents contents;
            contents.original.reserve(static_cast<std::size_t>(*size));
            contents.modified.reserve(static_cast<std::size_t>(*size));
            for (std::size_t index{}; index < original_ids->size(); ++index) {
                const auto original = GzfChainedBufferReader::read(database_path, (*original_ids)[index]);
                if (!original)
                    return std::unexpected(original.error());
                const auto modified = GzfChainedBufferReader::read(
                    database_path, (*layered_ids)[index], std::span<const std::uint8_t>{*original});
                if (!modified)
                    return std::unexpected(modified.error());
                if (original->size() != modified->size() || original->size() > *size - contents.original.size())
                    return std::unexpected(record_error(
                        "A GZF File Bytes chain length exceeds the owning record size", "File Bytes", row.key));
                contents.original.insert(contents.original.end(), original->begin(), original->end());
                contents.modified.insert(contents.modified.end(), modified->begin(), modified->end());
            }
            if (contents.original.size() != *size || contents.modified.size() != *size)
                return std::unexpected(record_error(
                    "The reconstructed GZF File Bytes length disagrees with its saved size", "File Bytes", row.key));
            return source_index.insert_file_bytes(row.key, contents.original, contents.modified);
        });
        if (!scanned)
            return std::unexpected(scanned.error());
        return source_index.finish_writes();
    }

    /// Decodes BinaryCodedField INT_ARRAY values used by FileBytesAdapterV0 for ChainedBuffer IDs.
    /// @param value The BinaryField object produced by GzfDatabaseReader.
    /// @return Signed IDs including only the valid `-1` sparse sentinel, or a source-format error.
    [[nodiscard]] static core::Result<std::vector<std::int32_t>> coded_int_array(const Json& value) {
        const auto bytes = binary_field_bytes(value);
        if (!bytes || bytes->size() < 2U || (*bytes)[0] != 4U || (*bytes)[1] != 0U ||
            (bytes->size() - 2U) % 4U != 0U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "A GZF File Bytes chain list is not a supported BinaryCodedField INT_ARRAY",
                "Open and save the source Program in a compatible Ghidra release, then retry migration."));
        std::vector<std::int32_t> result;
        result.reserve((bytes->size() - 2U) / 4U);
        for (std::size_t offset = 2U; offset < bytes->size(); offset += 4U) {
            const auto value = (static_cast<std::uint32_t>((*bytes)[offset]) << 24U) |
                               (static_cast<std::uint32_t>((*bytes)[offset + 1U]) << 16U) |
                               (static_cast<std::uint32_t>((*bytes)[offset + 2U]) << 8U) |
                               static_cast<std::uint32_t>((*bytes)[offset + 3U]);
            const auto id = std::bit_cast<std::int32_t>(value);
            if (id < -1)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A GZF File Bytes chain list contains an invalid negative buffer ID"));
            result.push_back(id);
        }
        return result;
    }

    /// Counts initialized sub-blocks without constructing a resident list of memory entities.
    /// @param source_index Disk-backed GZF source row index containing Sub Memory Blocks.
    /// @return Exact byte-entity count announced to progress, or an index diagnostic.
    [[nodiscard]] static core::Result<std::uint64_t> count_initialized_memory_entities(
        SourceRecordIndex& source_index) {
        std::uint64_t count{};
        const auto scanned = source_index.for_each_record(
            "Sub Memory Blocks", [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                const auto type = unsigned_value(field_value(row.fields_json, "Type"));
                if (type && (*type == 2U || *type == 4U))
                    ++count;
                return {};
            });
        if (!scanned)
            return std::unexpected(scanned.error());
        return count;
    }

    /// Projects initialized sub-blocks one at a time and sends each entity directly to the migration sink.
    /// @param database_path Expanded LocalBufferFile used by direct Buffer sub-blocks.
    /// @param source_index Disk-backed source rows, FileBytes cache, and temporary string-byte ranges.
    /// @param address_decoder AddressMapDB decoder for parent block and sub-block addresses.
    /// @param accept Caller-owned sink that writes one normalized memory entity at a time.
    /// @param progress Aggregate counters used to publish entity-family progress.
    /// @return Success after all initialized byte ranges are emitted and indexed, or the first source/sink error.
    [[nodiscard]] static core::Result<void> stream_memory_byte_entities(
        const std::filesystem::path& database_path, SourceRecordIndex& source_index,
        const GzfProgramAddressDecoder& address_decoder, const MigrationEntityHandler& accept,
        ProgressTracker& progress) {
        const auto started = source_index.begin_artifact_writes();
        if (!started)
            return started;
        const auto streamed = source_index.for_each_record(
            "Sub Memory Blocks", [&](const GzfDatabaseRecord& row) -> core::Result<void> {
            const auto type = unsigned_value(field_value(row.fields_json, "Type"));
            if (!type || (*type != 2U && *type != 4U))
                return {};
            const auto parent_id = unsigned_value(field_value(row.fields_json, "Parent ID"));
            const auto length = unsigned_value(field_value(row.fields_json, "Length"));
            const auto block_offset = unsigned_value(field_value(row.fields_json, "Starting Offset"));
            const auto source_id_value = unsigned_value(field_value(row.fields_json, "Source ID"));
            const auto source_offset = unsigned_value(field_value(row.fields_json, "Source Address/Offset"));
            if (!parent_id || !length || *length == 0U || *length > std::numeric_limits<std::size_t>::max() ||
                !block_offset || !source_id_value || !source_offset || *source_id_value > 0x7fffffffU)
                return std::unexpected(record_error(
                    "An initialized GZF memory sub-block has invalid source or range metadata",
                    "Sub Memory Blocks", row.key));
            const auto parent = source_index.find_record("Memory Blocks", std::to_string(*parent_id));
            if (!parent)
                return std::unexpected(parent.error());
            if (!*parent)
                return std::unexpected(record_error(
                    "An initialized GZF memory sub-block has no parent block", "Sub Memory Blocks", row.key));
            const auto parent_start = unsigned_value(field_value((**parent).fields_json, "Start Address"));
            if (!parent_start)
                return std::unexpected(record_error(
                    "A GZF parent memory block has no encoded starting address", "Memory Blocks",
                    std::to_string(*parent_id)));
            const auto address = add_address_offset(address_decoder.decode(*parent_start), *block_offset);
            if (!address)
                return std::unexpected(record_error(
                    "An initialized GZF memory sub-block address cannot be represented", "Sub Memory Blocks", row.key));

            std::vector<std::uint8_t> owned_source_bytes;
            if (*type == 2U) {
                if (*source_offset != 0U)
                    return std::unexpected(record_error(
                        "A GZF Buffer sub-block has a nonzero source offset", "Sub Memory Blocks", row.key));
                if (*source_id_value > static_cast<std::uint64_t>(std::numeric_limits<std::int32_t>::max()))
                    return std::unexpected(record_error(
                        "A GZF memory Buffer source ID exceeds the supported range", "Sub Memory Blocks", row.key));
                // Ghidra's BufferSubMemoryBlock stores a raw DBBuffer, while FileBytes uses ChainedBuffer nodes.
                const auto buffer = GzfChainedBufferReader::read_database_buffer(
                    database_path, static_cast<std::int32_t>(*source_id_value), static_cast<std::size_t>(*length));
                if (!buffer)
                    return std::unexpected(buffer.error());
                owned_source_bytes = std::move(*buffer);
            } else {
                const auto file_slice = source_index.read_file_bytes_range(
                    std::to_string(*source_id_value), *source_offset, *length);
                if (!file_slice)
                    return std::unexpected(file_slice.error());
                owned_source_bytes = std::move(*file_slice);
            }
            if (*type == 2U && (*source_offset > owned_source_bytes.size() ||
                                *length > owned_source_bytes.size() - *source_offset))
                return std::unexpected(record_error(
                    "An initialized GZF memory sub-block exceeds its source byte buffer",
                    "Sub Memory Blocks", row.key));
            if (owned_source_bytes.size() != *length)
                return std::unexpected(record_error(
                    "An initialized GZF memory sub-block did not reconstruct its full byte range",
                    "Sub Memory Blocks", row.key));
            const auto bytes = std::span<const std::uint8_t>{owned_source_bytes};
            Json payload{{"schema_version", 1}, {"address", *address}, {"length", *length},
                         {"bytes_hex", hexadecimal_bytes(bytes)},
                         {"parent_memory_block_id", std::to_string(*parent_id)},
                         {"source_sub_block_id", row.key},
                         {"source_file_bytes_id", *type == 4U ? std::to_string(*source_id_value) : std::string{}},
                         {"source_kind", *type == 4U ? "file_bytes" : "database_buffer"}};
            if (const auto numeric_address = parse_default_space_address(*address)) {
                const auto cached = source_index.insert_memory_byte_range(*numeric_address, bytes);
                if (!cached)
                    return cached;
            }
            return emit(MigrationEntity{"memory_bytes", source_id("memory_bytes", row.key), payload.dump()},
                        accept, progress);
        });
        if (!streamed)
            return std::unexpected(streamed.error());
        return source_index.finish_writes();
    }

    /// Decodes one saved String or Unicode Data item from an indexed initialized memory range.
    /// @param row Data table entry keyed by its Ghidra AddressMapDB key.
    /// @param address_decoder Decoder for source memory addresses.
    /// @param source_index Disk-backed cache that loads only the range containing this string.
    /// @param string_types On-demand resolver for referenced Ghidra string datatypes.
    /// @param little_endian Whether the source program decodes multibyte characters least-significant byte first.
    /// @return Decoded UTF-8 text when its complete memory range is available, or an empty optional otherwise.
    [[nodiscard]] static core::Result<std::optional<std::string>> read_string_literal(
        const GzfDatabaseRecord& row, const GzfProgramAddressDecoder& address_decoder,
        SourceRecordIndex& source_index, StringTypeResolver& string_types, bool little_endian) {
        const auto type_id = unsigned_value(field_value(row.fields_json, "Data Type ID"));
        if (!type_id)
            return std::optional<std::string>{};
        const auto string_type = string_types.resolve(*type_id);
        if (!string_type)
            return std::unexpected(string_type.error());
        const auto address_key = parse_signed_key(row.key);
        if (!*string_type || !address_key)
            return std::optional<std::string>{};
        const auto& layout = **string_type;
        const auto address = parse_default_space_address(
            address_decoder.decode(static_cast<std::uint64_t>(*address_key)));
        if (!address)
            return std::optional<std::string>{};
        const auto segment_result = source_index.memory_byte_range_at(*address);
        if (!segment_result)
            return std::unexpected(segment_result.error());
        if (!*segment_result)
            return std::optional<std::string>{};
        auto segment = std::move(**segment_result);
        const auto begin = static_cast<std::size_t>(*address - segment.start_address);
        auto available = std::span{segment.bytes}.subspan(begin);
        std::size_t unit_count = std::numeric_limits<std::size_t>::max();
        if (layout.length_prefix_bytes > 0U) {
            if (available.size() < layout.length_prefix_bytes)
                return std::optional<std::string>{};
            std::uint32_t prefix_length{};
            for (std::size_t index{}; index < layout.length_prefix_bytes; ++index) {
                const auto byte_index = little_endian ? index : layout.length_prefix_bytes - index - 1U;
                prefix_length |= static_cast<std::uint32_t>(available[index]) << (byte_index * 8U);
            }
            available = available.subspan(layout.length_prefix_bytes);
            unit_count = prefix_length;
            if (unit_count > available.size() / layout.code_unit_width)
                return std::optional<std::string>{};
        }
        std::string text;
        std::vector<std::uint16_t> code_units;
        if (layout.code_unit_width == 1U) {
            for (const auto byte : available) {
                if (byte == 0U)
                    break;
                append_utf8(text, byte);
            }
        } else if (layout.code_unit_width == 2U) {
            for (std::size_t offset{}; offset + 1U < available.size() && code_units.size() < unit_count;
                 offset += 2U) {
                const auto unit = little_endian
                                      ? static_cast<std::uint16_t>(available[offset]) |
                                            static_cast<std::uint16_t>(available[offset + 1U] << 8U)
                                      : static_cast<std::uint16_t>(available[offset + 1U]) |
                                            static_cast<std::uint16_t>(available[offset] << 8U);
                if (unit == 0U)
                    break;
                code_units.push_back(unit);
            }
            for (std::size_t index{}; index < code_units.size(); ++index) {
                std::uint32_t code_point = code_units[index];
                if (code_point >= 0xd800U && code_point <= 0xdbffU && index + 1U < code_units.size() &&
                    code_units[index + 1U] >= 0xdc00U && code_units[index + 1U] <= 0xdfffU) {
                    code_point = 0x10000U + ((code_point - 0xd800U) << 10U) +
                                 (code_units[++index] - 0xdc00U);
                } else if (code_point >= 0xd800U && code_point <= 0xdfffU) {
                    // Replace lone UTF-16 surrogates so malformed source text cannot create invalid JSON UTF-8.
                    code_point = 0xfffdU;
                }
                append_utf8(text, code_point);
            }
        } else if (layout.code_unit_width == 4U) {
            std::size_t decoded_units{};
            for (std::size_t offset{}; offset + 3U < available.size(); offset += 4U) {
                if (decoded_units >= unit_count)
                    break;
                std::uint32_t code_point{};
                for (std::size_t index{}; index < 4U; ++index) {
                    const auto byte_index = little_endian ? index : 3U - index;
                    code_point |= static_cast<std::uint32_t>(available[offset + index]) << (byte_index * 8U);
                }
                if (code_point == 0U)
                    break;
                if (code_point > 0x10ffffU || (code_point >= 0xd800U && code_point <= 0xdfffU))
                    code_point = 0xfffdU;
                append_utf8(text, code_point);
                ++decoded_units;
            }
        } else {
            return std::unexpected(record_error(
                "A GZF string datatype has an unsupported character width", "Data", row.key));
        }
        return std::optional<std::string>{std::move(text)};
    }

    /// Appends one Unicode scalar value in UTF-8 without locale-dependent conversions.
    /// @param output Destination UTF-8 string.
    /// @param code_point Unicode scalar value recovered from a saved byte string or UTF-16 code unit.
    static void append_utf8(std::string& output, std::uint32_t code_point) {
        if (code_point <= 0x7fU)
            output.push_back(static_cast<char>(code_point));
        else if (code_point <= 0x7ffU) {
            output.push_back(static_cast<char>(0xc0U | (code_point >> 6U)));
            output.push_back(static_cast<char>(0x80U | (code_point & 0x3fU)));
        } else if (code_point <= 0xffffU) {
            output.push_back(static_cast<char>(0xe0U | (code_point >> 12U)));
            output.push_back(static_cast<char>(0x80U | ((code_point >> 6U) & 0x3fU)));
            output.push_back(static_cast<char>(0x80U | (code_point & 0x3fU)));
        } else {
            output.push_back(static_cast<char>(0xf0U | (code_point >> 18U)));
            output.push_back(static_cast<char>(0x80U | ((code_point >> 12U) & 0x3fU)));
            output.push_back(static_cast<char>(0x80U | ((code_point >> 6U) & 0x3fU)));
            output.push_back(static_cast<char>(0x80U | (code_point & 0x3fU)));
        }
    }

    /// Checks whether one Data row references a persisted string type using indexed on-demand lookup.
    /// @param row Data table row with its address key and datatype reference.
    /// @param string_types Resolver that follows only the referenced datatype and alias chain.
    /// @return True when the row uses a recognized string-family datatype, or a lookup diagnostic.
    [[nodiscard]] static core::Result<bool> is_string_data(
        const GzfDatabaseRecord& row, StringTypeResolver& string_types) {
        const auto type_id = unsigned_value(field_value(row.fields_json, "Data Type ID"));
        if (!type_id)
            return false;
        const auto resolved = string_types.resolve(*type_id);
        if (!resolved)
            return std::unexpected(resolved.error());
        return resolved->has_value();
    }

    /// Builds the single common Program entity from Program properties and Ghidra's user-visible Metadata table.
    /// @param inspection Validated archive identity used as a fallback for missing source Program names.
    /// @param program_rows Source Program table rows containing language, compiler, and image offset properties.
    /// @param metadata_rows Program metadata rows containing architecture and manager counts.
    /// @param address_decoder Native decoder that validates the saved image base before the entity is emitted.
    /// @return Versioned Program payload or a malformed metadata diagnostic.
    [[nodiscard]] static core::Result<MigrationEntity> build_program_entity(
        const MigrationSourceInspection& inspection, const std::vector<GzfDatabaseRecord>& program_rows,
        const std::vector<GzfDatabaseRecord>& metadata_rows, const GzfProgramAddressDecoder& address_decoder) {
        Json properties = Json::object();
        for (const auto& row : program_rows) {
            const auto value = field_value(row.fields_json, "Value");
            if (!value.is_null())
                properties[row.key] = value;
        }
        Json metadata = Json::object();
        for (const auto& row : metadata_rows) {
            const auto key = field_value(row.fields_json, "Key");
            const auto value = field_value(row.fields_json, "Value");
            if (key.is_string() && !value.is_null())
                metadata[key.get<std::string>()] = value;
        }
        const auto source_name = properties.value("Program Name", inspection.source_name);
        Json payload{
            {"schema_version", 1},
            {"name", source_name},
            {"language_id", properties.value("Language ID", std::string{})},
            {"language_version", properties.value("Language Version", std::string{})},
            {"compiler_spec_id", properties.value("Compiler Spec ID", std::string{})},
            {"image_base", "0x" + hexadecimal(address_decoder.image_offset())},
            {"program_properties", std::move(properties)},
            {"program_metadata", std::move(metadata)},
            {"saved_manager_counts", Json::object()},
        };
        return MigrationEntity{"program", "program:" + source_name, payload.dump()};
    }

    /// Resolves one persisted datatype ID to its stable cross-table migration identity.
    /// @param source_index Disk-backed Ghidra datatype tables used for ID validation and builtin recognition.
    /// @param type_id Unsigned ID stored in a Data, Symbol, function, or datatype relationship.
    /// @return Stable shared identity, using ReCode's canonical void ID when the source type is void.
    [[nodiscard]] static core::Result<std::string> canonical_type_identity(
        SourceRecordIndex& source_index, std::uint64_t type_id) {
        static constexpr std::array<std::string_view, 7U> type_tables{
            "Built-in datatypes", "Typedefs", "Arrays", "Pointers", "Composite Data Types",
            "Function Definitions", "Enumeration Data Types"};
        for (const auto table_name : type_tables) {
            auto row = source_index.find_record(table_name, std::to_string(type_id));
            if (!row)
                return std::unexpected(row.error());
            if (!*row) {
                const auto signed_id = std::bit_cast<std::int64_t>(type_id);
                if (signed_id < 0) {
                    row = source_index.find_record(table_name, std::to_string(signed_id));
                    if (!row)
                        return std::unexpected(row.error());
                }
            }
            if (!*row)
                continue;
            if (table_name == "Built-in datatypes") {
                const auto name = field_value((**row).fields_json, "Name");
                const auto class_name = field_value((**row).fields_json, "Class Name");
                if ((name.is_string() && name.get<std::string>() == "void") ||
                    (class_name.is_string() && class_name.get<std::string>().find("VoidDataType") !=
                                                     std::string::npos))
                    return std::string{"type.void"};
            }
            return "ghidra.type." + std::to_string(type_id);
        }
        // Unknown references still receive a deterministic identity so incomplete source schemas remain inspectable.
        return "ghidra.type." + std::to_string(type_id);
    }

    /// Resolves one category parent chain to ReCode's namespace spelling while bounding malformed cycles.
    /// @param source_index Disk-backed Categories rows available during typed datatype normalization.
    /// @param category_id Ghidra category ID from a datatype row, with zero naming the global category.
    /// @return Category path joined by `::`, empty for the global category, or a corrupt parent-chain diagnostic.
    [[nodiscard]] static core::Result<std::string> resolve_category_path(
        SourceRecordIndex& source_index, std::uint64_t category_id) {
        std::vector<std::string> components;
        std::set<std::uint64_t> visited;
        auto current = category_id;
        while (current != 0U) {
            if (visited.size() >= maximum_relationship_depth)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch, "A GZF datatype category chain exceeds the supported depth",
                    "Flatten unusually deep source datatype categories in Ghidra and retry the migration."));
            if (!visited.insert(current).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch, "A GZF datatype category chain contains a cycle"));
            auto row = source_index.find_record("Categories", std::to_string(current));
            if (!row)
                return std::unexpected(row.error());
            if (!*row)
                return std::string{};
            const auto name = field_value((**row).fields_json, "Name");
            const auto parent = unsigned_value(field_value((**row).fields_json, "Parent ID"));
            if (!name.is_string() || name.get<std::string>().empty() || !parent)
                return std::string{};
            components.push_back(name.get<std::string>());
            current = *parent;
        }
        std::string path;
        // Ghidra imports PDB types below a synthetic archive root, and its !_anon_* categories group compiler
        // generated signatures rather than declaring C++ namespaces. Neither component belongs in the source model.
        std::vector<std::string> source_components;
        for (auto component = components.rbegin(); component != components.rend(); ++component) {
            const auto is_archive_root = component == components.rbegin() && component->ends_with(".pdb");
            const auto is_anonymous_manager_category = component->starts_with("!_anon_");
            if (is_archive_root || is_anonymous_manager_category)
                continue;
            source_components.push_back(*component);
        }
        for (const auto& component : source_components) {
            if (!path.empty())
                path += "::";
            path += component;
        }
        return path;
    }

    /// Reconstructs the source ABI widths omitted from Ghidra's built-in datatype manager rows.
    /// @param program Normalized Program entity containing the saved language and compiler-specification IDs.
    /// @return Widths needed for C scalar descriptors and any structure fields that reference them.
    [[nodiscard]] static GzfBuiltinTypeWidths source_builtin_type_widths(const Json& program) {
        GzfBuiltinTypeWidths widths;
        const auto language_id = program.value("language_id", std::string{});
        const auto compiler_spec_id = program.value("compiler_spec_id", std::string{});
        std::uint32_t address_bits{};
        std::size_t token_begin{};
        while (token_begin <= language_id.size()) {
            const auto token_end = language_id.find(':', token_begin);
            const auto token = std::string_view{language_id}.substr(
                token_begin, (token_end == std::string::npos ? language_id.size() : token_end) - token_begin);
            std::uint32_t candidate{};
            const auto [parsed_end, parse_error] =
                std::from_chars(token.data(), token.data() + token.size(), candidate);
            if (parse_error == std::errc{} && parsed_end == token.data() + token.size() &&
                candidate >= 8U && candidate <= 128U && candidate % 8U == 0U) {
                address_bits = candidate;
                break;
            }
            if (token_end == std::string::npos)
                break;
            token_begin = token_end + 1U;
        }

        if (address_bits != 0U)
            widths.pointer_size = address_bits / 8U;
        // Ghidra's default integer organization uses two-byte int for sub-32-bit CPUs and four-byte int otherwise.
        widths.integer_size = address_bits != 0U && address_bits < 32U ? 2U : 4U;
        const bool windows_abi = compiler_spec_id == "windows" || compiler_spec_id == "windows64";
        widths.long_size = windows_abi ? 4U : widths.pointer_size;
        widths.wide_character_size = windows_abi ? 2U : 4U;
        return widths;
    }

    /// Resolves fixed-width built-ins from the Ghidra implementation class rather than a missing database column.
    /// @param class_name Persisted Java implementation class from the Built-in datatypes table.
    /// @param name Persisted user-visible built-in name used when old schemas omit the implementation class.
    /// @param widths ABI widths recovered from the source Program's language and compiler specification.
    /// @return Known byte width, including zero for `void`, or no value for dynamic and context-sized built-ins.
    [[nodiscard]] static std::optional<std::uint32_t> builtin_type_size(
        std::string_view class_name, std::string_view name, const GzfBuiltinTypeWidths& widths) {
        if (class_name.find("VoidDataType") != std::string_view::npos || name == "void")
            return 0U;
        if (class_name.find("Undefined1DataType") != std::string_view::npos || name == "undefined1" ||
            class_name.find("BooleanDataType") != std::string_view::npos || name == "bool" || name == "byte" ||
            name == "char" || name == "schar" || name == "uchar")
            return 1U;
        if (class_name.find("Undefined2DataType") != std::string_view::npos ||
            class_name.find("WideChar16DataType") != std::string_view::npos || name == "undefined2" ||
            name == "short" || name == "ushort" || name == "word")
            return 2U;
        if (class_name.find("Undefined4DataType") != std::string_view::npos ||
            class_name.find("WideChar32DataType") != std::string_view::npos ||
            class_name.find("DWordDataType") != std::string_view::npos ||
            class_name.find("IBO32DataType") != std::string_view::npos || name == "undefined4" ||
            name == "dword" || name == "ImageBaseOffset32")
            return 4U;
        if (class_name.find("Undefined8DataType") != std::string_view::npos ||
            class_name.find("QWordDataType") != std::string_view::npos || name == "undefined8" || name == "qword")
            return 8U;
        if (class_name.find("LongLongDataType") != std::string_view::npos ||
            class_name.find("UnsignedLongLongDataType") != std::string_view::npos ||
            name == "longlong" || name == "ulonglong")
            return widths.long_long_size;
        if (class_name.find("LongDataType") != std::string_view::npos ||
            class_name.find("UnsignedLongDataType") != std::string_view::npos || name == "long" || name == "ulong")
            return widths.long_size;
        if (class_name.find("IntegerDataType") != std::string_view::npos ||
            class_name.find("UnsignedIntegerDataType") != std::string_view::npos || name == "int" || name == "uint")
            return widths.integer_size;
        if (class_name.find("ShortDataType") != std::string_view::npos ||
            class_name.find("UnsignedShortDataType") != std::string_view::npos)
            return 2U;
        if (class_name.find("ByteDataType") != std::string_view::npos ||
            class_name.find("CharDataType") != std::string_view::npos ||
            class_name.find("SignedCharDataType") != std::string_view::npos ||
            class_name.find("UnsignedCharDataType") != std::string_view::npos)
            return 1U;
        if (class_name.find("FloatDataType") != std::string_view::npos || name == "float")
            return 4U;
        if (class_name.find("DoubleDataType") != std::string_view::npos || name == "double")
            return 8U;
        if (class_name.find("WideCharDataType") != std::string_view::npos || name == "wchar_t")
            return widths.wide_character_size;
        if (class_name.find("GuidDataType") != std::string_view::npos || name == "GUID")
            return 16U;
        return std::nullopt;
    }

    /// Builds one common descriptor nested in a raw datatype migration record, including disk-indexed children.
    /// @param table_name Ghidra primary datatype table that owns the current source row.
    /// @param row Persisted source datatype record whose children are joined without retaining whole tables.
    /// @param source_index Disk-backed datatype, category, component, enum, and parameter indexes.
    /// @param builtin_type_widths Source ABI widths used when built-in manager rows omit their resolved size.
    /// @return JSON representation of `core::DataTypeDescriptor`, or the first malformed-relationship diagnostic.
    [[nodiscard]] static core::Result<Json> build_data_type_model(
        std::string_view table_name, const GzfDatabaseRecord& row, SourceRecordIndex& source_index,
        const GzfBuiltinTypeWidths& builtin_type_widths) {
        std::uint64_t source_type_id{};
        const auto [key_end, key_error] = std::from_chars(
            row.key.data(), row.key.data() + row.key.size(), source_type_id);
        if (key_error != std::errc{} || key_end != row.key.data() + row.key.size()) {
            const auto signed_key = parse_signed_key(row.key);
            if (!signed_key)
                return std::unexpected(record_error("A GZF datatype has a nonnumeric primary key", table_name, row.key));
            source_type_id = static_cast<std::uint64_t>(*signed_key);
        }
        const auto name_value = field_value(row.fields_json, "Name");
        const auto comment_value = field_value(row.fields_json, "Comment");
        auto name = name_value.is_string() ? name_value.get<std::string>() : std::string{};
        const auto category = unsigned_value(field_value(row.fields_json, "Category ID"))
                                  .value_or(unsigned_value(field_value(row.fields_json, "Cat ID")).value_or(0U));
        const auto namespace_path = resolve_category_path(source_index, category);
        if (!namespace_path)
            return std::unexpected(namespace_path.error());
        auto type_id = canonical_type_identity(source_index, source_type_id);
        if (!type_id)
            return std::unexpected(type_id.error());

        std::string kind{"unknown"};
        if (table_name == "Built-in datatypes") {
            const auto class_name = field_value(row.fields_json, "Class Name");
            const auto source_class = class_name.is_string() ? class_name.get<std::string>() : std::string{};
            if (source_class.find("VoidDataType") != std::string::npos || name == "void") {
                kind = "void";
                name = "void_t";
                type_id = std::string{"type.void"};
            } else if (source_class.find("Boolean") != std::string::npos) {
                kind = "boolean";
            } else if (source_class.find("Float") != std::string::npos || source_class.find("Double") != std::string::npos) {
                kind = "floating_point";
            } else if (source_class.find("Unsigned") != std::string::npos ||
                       source_class.find("DWordDataType") != std::string::npos ||
                       source_class.find("QWordDataType") != std::string::npos ||
                       source_class.find("WordDataType") != std::string::npos || name == "byte" || name == "word" ||
                       name == "dword" || name == "qword" || name == "uchar" || name == "ushort" ||
                       name == "uint" || name == "ulong" || name == "ulonglong") {
                kind = "unsigned_integer";
            } else if (source_class.find("Integer") != std::string::npos ||
                       source_class.find("LongLongDataType") != std::string::npos ||
                       source_class.find("LongDataType") != std::string::npos ||
                       source_class.find("ShortDataType") != std::string::npos ||
                       source_class.find("ByteDataType") != std::string::npos ||
                       source_class.find("CharDataType") != std::string::npos || name == "int" || name == "long" ||
                       name == "longlong" || name == "short" || name == "char" || name == "schar") {
                kind = "signed_integer";
            }
        } else if (table_name == "Typedefs") {
            kind = "typedef";
        } else if (table_name == "Arrays") {
            kind = "array";
        } else if (table_name == "Pointers") {
            kind = "pointer";
        } else if (table_name == "Composite Data Types") {
            kind = field_value(row.fields_json, "Is Union").is_boolean() &&
                           field_value(row.fields_json, "Is Union").get<bool>()
                       ? "union"
                       : "structure";
        } else if (table_name == "Enumeration Data Types") {
            kind = "enumeration";
        } else if (table_name == "Function Definitions") {
            kind = "function_definition";
        }
        if (name.empty())
            name = "ghidra_type_" + std::to_string(source_type_id);
        auto size = nonnegative_value(field_value(row.fields_json, "Length"))
                        .value_or(nonnegative_value(field_value(row.fields_json, "Size")).value_or(0U));
        if (table_name == "Built-in datatypes" && size == 0U) {
            const auto source_class = field_value(row.fields_json, "Class Name");
            const auto class_name = source_class.is_string() ? source_class.get<std::string>() : std::string{};
            const auto builtin_name = name;
            if (const auto resolved = builtin_type_size(class_name, builtin_name, builtin_type_widths))
                size = *resolved;
        }
        const auto alignment = nonnegative_value(field_value(row.fields_json, "Alignment")).value_or(0U);
        auto size_u32 = static_cast<std::uint32_t>(std::min<std::uint64_t>(size, 0xffffffffU));
        auto alignment_u32 = static_cast<std::uint32_t>(std::min<std::uint64_t>(alignment, 0xffffffffU));
        if (kind == "pointer" && size_u32 > 16U) {
            // Ghidra stores -1 for dynamically sized pointers; preserve zero so the active target architecture can
            // supply its pointer width instead of treating the sentinel's unsigned bits as a gigantic byte count.
            size_u32 = 0U;
        }
        if (kind == "pointer" && alignment_u32 > 16U)
            alignment_u32 = 0U;
        const auto referenced_type = [&](std::string_view field_name) -> core::Result<std::string> {
            const auto referenced_id = unsigned_value(field_value(row.fields_json, field_name));
            if (!referenced_id)
                return std::string{};
            return canonical_type_identity(source_index, *referenced_id);
        };
        Json model{
            {"id", *type_id}, {"path", ""}, {"name", name}, {"namespace_name", *namespace_path},
            {"kind", kind}, {"size", size_u32}, {"alignment", alignment_u32},
            {"signed_value", kind == "signed_integer"}, {"element_type", ""}, {"element_count", 0U},
            {"fields", Json::array()}, {"enum_values", Json::array()}, {"function_signature", nullptr},
            {"source_archive", "ghidra.gzf"}, {"declaration", ""},
            {"comment", comment_value.is_string() ? comment_value.get<std::string>() : ""},
            {"file_id", ""},
        };

        if (kind == "typedef" || kind == "pointer" || kind == "array") {
            const auto element = referenced_type("Data Type ID");
            if (!element)
                return std::unexpected(element.error());
            model["element_type"] = *element;
            if (kind == "array") {
                model["element_count"] = static_cast<std::uint32_t>(std::min<std::uint64_t>(
                    unsigned_value(field_value(row.fields_json, "Dimension")).value_or(0U), 0xffffffffU));
                const auto element_size = nonnegative_value(field_value(row.fields_json, "Length"));
                if (element_size && *element_size != 0U && model["element_count"].get<std::uint32_t>() != 0U)
                    model["size"] = static_cast<std::uint32_t>(std::min<std::uint64_t>(
                        *element_size * model["element_count"].get<std::uint32_t>(), 0xffffffffU));
            }
        } else if (kind == "structure" || kind == "union") {
            const auto components = source_index.for_each_related_record(
                "Component Data Types", std::to_string(source_type_id), [&](const GzfDatabaseRecord& component) {
                    const auto field_type = unsigned_value(field_value(component.fields_json, "Data Type ID"));
                    if (!field_type)
                        return core::Result<void>{};
                    const auto canonical = canonical_type_identity(source_index, *field_type);
                    if (!canonical)
                        return core::Result<void>{std::unexpected(canonical.error())};
                    const auto ordinal = unsigned_value(field_value(component.fields_json, "Ordinal")).value_or(0U);
                    const auto raw_name = field_value(component.fields_json, "Field Name");
                    auto field_name = raw_name.is_string() ? raw_name.get<std::string>() : std::string{};
                    if (field_name.empty())
                        field_name = "field_" + std::to_string(ordinal);
                    model["fields"].push_back(Json{
                        {"id", "ghidra.field." + component.key}, {"name", field_name}, {"type_id", *canonical},
                        {"offset", unsigned_value(field_value(component.fields_json, "Offset")).value_or(0U)},
                        {"length", unsigned_value(field_value(component.fields_json, "Component Size")).value_or(0U)},
                        {"bit_offset", 0U}, {"bit_size", 0U}, {"ordinal", ordinal},
                        {"comment", field_value(component.fields_json, "Comment").is_string()
                                        ? field_value(component.fields_json, "Comment").get<std::string>()
                                        : ""},
                    });
                    return core::Result<void>{};
                });
            if (!components)
                return std::unexpected(components.error());
        } else if (kind == "enumeration") {
            std::uint32_t ordinal{};
            const auto values = source_index.for_each_related_record(
                "Enumeration Values", std::to_string(source_type_id), [&](const GzfDatabaseRecord& value) {
                    const auto value_name = field_value(value.fields_json, "Name");
                    const auto numeric = field_value(value.fields_json, "Value");
                    if (!value_name.is_string() || value_name.get<std::string>().empty() ||
                        !numeric.is_number_integer())
                        return core::Result<void>{};
                    const auto encoded = unsigned_value(numeric).value_or(0U);
                    const auto signed_value = numeric.is_number_unsigned() && encoded >
                                                      static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())
                                                  ? std::bit_cast<std::int64_t>(encoded)
                                                  : numeric.get<std::int64_t>();
                    const auto comment = field_value(value.fields_json, "Comment");
                    model["enum_values"].push_back(Json{
                        {"id", "ghidra.enum." + value.key}, {"name", value_name}, {"value", signed_value},
                        {"ordinal", ordinal++}, {"comment", comment.is_string() ? comment.get<std::string>() : ""},
                    });
                    return core::Result<void>{};
                });
            if (!values)
                return std::unexpected(values.error());
        } else if (kind == "function_definition") {
            const auto return_type = referenced_type("Return Type ID");
            if (!return_type)
                return std::unexpected(return_type.error());
            auto flags = unsigned_value(field_value(row.fields_json, "Flags")).value_or(0U);
            const auto convention_id = unsigned_value(field_value(row.fields_json, "Call Conv ID"));
            std::string convention;
            if (convention_id) {
                const auto convention_row = source_index.find_record("Calling Conventions", std::to_string(*convention_id));
                if (!convention_row)
                    return std::unexpected(convention_row.error());
                if (*convention_row) {
                    const auto convention_name = field_value((**convention_row).fields_json, "Name");
                    if (convention_name.is_string())
                        convention = convention_name.get<std::string>();
                }
            }
            Json signature{{"return_type", *return_type}, {"parameters", Json::array()},
                           {"calling_convention", convention}, {"variadic", (flags & 1U) != 0U},
                           {"no_return", (flags & 4U) != 0U}, {"inline_hint", (flags & 2U) != 0U},
                           {"this_call", false}, {"return_storage", ""}};
            const auto parameters = source_index.for_each_related_record(
                "Function Parameters", std::to_string(source_type_id), [&](const GzfDatabaseRecord& parameter) {
                    const auto parameter_type = unsigned_value(field_value(parameter.fields_json, "Data Type ID"));
                    if (!parameter_type)
                        return core::Result<void>{};
                    const auto canonical = canonical_type_identity(source_index, *parameter_type);
                    if (!canonical)
                        return core::Result<void>{std::unexpected(canonical.error())};
                    const auto raw_name = field_value(parameter.fields_json, "Name");
                    const auto ordinal = unsigned_value(field_value(parameter.fields_json, "Ordinal")).value_or(0U);
                    const auto comment = field_value(parameter.fields_json, "Comment");
                    signature["parameters"].push_back(Json{
                        {"id", "ghidra.parameter." + parameter.key},
                        {"name", raw_name.is_string() && !raw_name.get<std::string>().empty()
                                     ? raw_name.get<std::string>()
                                     : "param_" + std::to_string(ordinal)},
                        {"type_id", *canonical}, {"ordinal", ordinal}, {"storage", ""},
                        {"comment", comment.is_string() ? comment.get<std::string>() : ""},
                    });
                    return core::Result<void>{};
                });
            if (!parameters)
                return std::unexpected(parameters.error());
            model["function_signature"] = std::move(signature);
        }
        return model;
    }

    /// Reads only a source datatype name for defined-data metadata without expanding its full descriptor graph.
    /// @param source_index Disk-backed Ghidra datatype tables.
    /// @param type_id Unsigned datatype ID carried by one saved Data row.
    /// @return Saved display name, no name when the source ID is unresolved, or a disk-index diagnostic.
    [[nodiscard]] static core::Result<std::optional<std::string>> source_type_name(
        SourceRecordIndex& source_index, std::uint64_t type_id) {
        static constexpr std::array<std::string_view, 7U> type_tables{
            "Built-in datatypes", "Typedefs", "Arrays", "Pointers", "Composite Data Types",
            "Function Definitions", "Enumeration Data Types"};
        for (const auto table_name : type_tables) {
            auto row = source_index.find_record(table_name, std::to_string(type_id));
            if (!row)
                return std::unexpected(row.error());
            if (!*row) {
                const auto signed_id = std::bit_cast<std::int64_t>(type_id);
                if (signed_id < 0) {
                    row = source_index.find_record(table_name, std::to_string(signed_id));
                    if (!row)
                        return std::unexpected(row.error());
                }
            }
            if (!*row)
                continue;
            const auto name = field_value((**row).fields_json, "Name");
            if (name.is_string() && !name.get<std::string>().empty())
                return std::optional<std::string>{name.get<std::string>()};
            return std::optional<std::string>{};
        }
        return std::optional<std::string>{};
    }

    /// Finds the saved pointer descriptor for a qualified member's implicit `this` parameter.
    /// @param source_index Disk-backed datatype and category rows from the archive being streamed.
    /// @param function_namespace Qualified namespace of the function, whose final component names its class.
    /// @return Canonical pointer datatype ID when the class and pointer are uniquely represented, otherwise empty.
    /// @throws core::Error if a required source-table scan or category lookup fails.
    [[nodiscard]] static core::Result<std::optional<std::string>> member_receiver_pointer_type(
        SourceRecordIndex& source_index, std::string_view function_namespace) {
        const auto separator = function_namespace.rfind("::");
        if (separator == std::string_view::npos || separator + 2U >= function_namespace.size())
            return std::optional<std::string>{};
        const auto class_namespace = function_namespace.substr(0U, separator);
        const auto class_name = function_namespace.substr(separator + 2U);
        std::optional<std::uint64_t> class_type_id;
        std::optional<std::uint64_t> class_category_id;
        bool ambiguous_class{};
        const auto class_scan = source_index.for_each_nested_record(
            "Composite Data Types", [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                const auto name = field_value(row.fields_json, "Name");
                if (!name.is_string() || name.get<std::string>() != class_name)
                    return {};
                const auto category_id = unsigned_value(field_value(row.fields_json, "Category ID"))
                                             .value_or(unsigned_value(field_value(row.fields_json, "Cat ID"))
                                                           .value_or(0U));
                const auto category_path = resolve_category_path(source_index, category_id);
                if (!category_path)
                    return std::unexpected(category_path.error());
                if (*category_path != class_namespace)
                    return {};
                std::uint64_t type_id{};
                const auto [end, error] = std::from_chars(row.key.data(), row.key.data() + row.key.size(), type_id);
                if (error != std::errc{} || end != row.key.data() + row.key.size())
                    return {};
                if (class_type_id)
                    ambiguous_class = true;
                else {
                    class_type_id = type_id;
                    class_category_id = category_id;
                }
                return {};
            });
        if (!class_scan)
            return std::unexpected(class_scan.error());
        if (!class_type_id || !class_category_id || ambiguous_class)
            return std::optional<std::string>{};

        std::optional<std::uint64_t> pointer_type_id;
        bool ambiguous_pointer{};
        const auto pointer_scan = source_index.for_each_nested_record(
            "Pointers", [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                const auto referenced_id = unsigned_value(field_value(row.fields_json, "Data Type ID"));
                const auto category_id = unsigned_value(field_value(row.fields_json, "Category ID"))
                                             .value_or(unsigned_value(field_value(row.fields_json, "Cat ID"))
                                                           .value_or(0U));
                if (!referenced_id || *referenced_id != *class_type_id || category_id != *class_category_id)
                    return {};
                std::uint64_t type_id{};
                const auto [end, error] = std::from_chars(row.key.data(), row.key.data() + row.key.size(), type_id);
                if (error != std::errc{} || end != row.key.data() + row.key.size())
                    return {};
                if (pointer_type_id)
                    ambiguous_pointer = true;
                else
                    pointer_type_id = type_id;
                return {};
            });
        if (!pointer_scan)
            return std::unexpected(pointer_scan.error());
        if (!pointer_type_id || ambiguous_pointer)
            return std::optional<std::string>{};
        return std::optional<std::string>{"ghidra.type." + std::to_string(*pointer_type_id)};
    }

    /// Builds one common function from one streamed Function Data row and bounded indexed lookups.
    /// @param function Saved Function Data row keyed by the primary function symbol ID.
    /// @param symbol Matched Symbols row that supplies the function's source name and entry address.
    /// @param address_decoder Decoder for AddressMapDB relative and absolute encodings.
    /// @param source_index Disk-backed source and function-range index used to resolve only this function's joins.
    /// @return Versioned common function payload with the source records and workspace fields.
    [[nodiscard]] static core::Result<MigrationEntity> build_function_entity(
        const GzfDatabaseRecord& function, const GzfDatabaseRecord& symbol,
        const GzfProgramAddressDecoder& address_decoder,
        SourceRecordIndex& source_index) {
        const auto name = field_value(symbol.fields_json, "Name");
        const auto address = unsigned_value(field_value(symbol.fields_json, "Address"));
        if (!name.is_string() || name.get<std::string>().empty() || !address)
            return std::unexpected(record_error(
                "A GZF function has no usable Symbol name or entry address", "Function Data", function.key));
        const auto function_fields = parsed_fields(function);
        if (!function_fields)
            return std::unexpected(function_fields.error());
        const auto symbol_fields = parsed_fields(symbol);
        if (!symbol_fields)
            return std::unexpected(symbol_fields.error());
        const auto entry = address_decoder.decode(*address);
        const auto namespace_id = unsigned_value(field_value(symbol.fields_json, "Namespace"));
        const auto function_namespace = namespace_id
                                            ? resolve_namespace_path(source_index, std::to_string(*namespace_id))
                                            : core::Result<std::string>{std::string{}};
        if (!function_namespace)
            return std::unexpected(function_namespace.error());
        const auto function_flags = unsigned_value(field_value(function.fields_json, "Flags")).value_or(0U);
        struct ImportedParameter final {
            /// Zero-based source ordinal used to restore the signature's declared argument order.
            std::uint32_t ordinal{};
            /// Common parameter model decoded from one child PARAMETER symbol.
            Json model;
            /// Source symbol key breaks malformed duplicate-ordinal ties deterministically.
            std::string source_key;
        };
        std::vector<ImportedParameter> parameters;
        const auto read_parameters = source_index.for_each_related_record(
            "Symbols", function.key, [&](const GzfDatabaseRecord& parameter) -> core::Result<void> {
                const auto symbol_type = unsigned_value(field_value(parameter.fields_json, "Symbol Type"));
                // Locals share the same parent namespace table; only PARAMETER symbols belong to the prototype.
                if (!symbol_type || *symbol_type != 6U)
                    return {};

                const auto source_type_id = unsigned_value(field_value(parameter.fields_json, "Datatype"))
                                                .value_or(unsigned_value(
                                                    field_value(parameter.fields_json, "Data Type ID")).value_or(0U));
                if (source_type_id == 0U)
                    return std::unexpected(record_error(
                        "A GZF function parameter has no saved datatype identity", "Symbols", parameter.key));
                const auto canonical_type = canonical_type_identity(source_index, source_type_id);
                if (!canonical_type)
                    return std::unexpected(canonical_type.error());

                const auto ordinal_value = unsigned_value(field_value(parameter.fields_json, "Variable Offset"));
                const auto ordinal = static_cast<std::uint32_t>(std::min<std::uint64_t>(
                    ordinal_value.value_or(static_cast<std::uint64_t>(parameters.size())), 0xffffffffU));
                const auto raw_name = field_value(parameter.fields_json, "Name");
                const auto comment = field_value(parameter.fields_json, "Comment");
                auto parameter_name = raw_name.is_string() ? raw_name.get<std::string>() : std::string{};
                if (parameter_name.empty())
                    parameter_name = "param_" + std::to_string(ordinal + 1U);
                parameters.push_back(ImportedParameter{
                    ordinal,
                    Json{{"id", "ghidra.parameter." + parameter.key}, {"name", std::move(parameter_name)},
                         {"type_id", *canonical_type}, {"ordinal", ordinal}, {"storage", ""},
                         {"indirect", false},
                         {"comment", comment.is_string() ? comment.get<std::string>() : ""}},
                    parameter.key});
                return {};
            });
        if (!read_parameters)
            return std::unexpected(read_parameters.error());

        // Ghidra stores method receiver typing outside the ordinary parameter rows. Rebuild it only when the saved
        // convention, namespace, class descriptor, and a matching pointer datatype all agree.
        const auto calling_convention_id = unsigned_value(field_value(function.fields_json, "Calling Convention ID"));
        std::string calling_convention;
        if (calling_convention_id) {
            const auto convention = source_index.find_record("Calling Conventions", std::to_string(*calling_convention_id));
            if (!convention)
                return std::unexpected(convention.error());
            if (*convention) {
                const auto convention_name = field_value((**convention).fields_json, "Name");
                if (convention_name.is_string())
                    calling_convention = convention_name.get<std::string>();
            }
        }
        bool this_call{};
        if (calling_convention == "__thiscall" && !function_namespace->empty()) {
            const auto receiver_type = member_receiver_pointer_type(source_index, *function_namespace);
            if (!receiver_type)
                return std::unexpected(receiver_type.error());
            const bool has_receiver = std::ranges::any_of(parameters, [](const ImportedParameter& parameter) {
                const auto name = parameter.model.find("name");
                return name != parameter.model.end() && name->is_string() && name->get<std::string>() == "this";
            });
            if (*receiver_type && !has_receiver) {
                // Thiscall's receiver occupies the first Windows x64 argument slot; shift saved explicit ordinals so
                // the decompiler binds source parameter 1 to RDX and parameter 2 to R8 as the original method does.
                for (auto& parameter : parameters) {
                    if (parameter.ordinal != std::numeric_limits<std::uint32_t>::max()) {
                        ++parameter.ordinal;
                        parameter.model["ordinal"] = parameter.ordinal;
                    }
                }
                parameters.push_back(ImportedParameter{
                    0U,
                    Json{{"id", "ghidra.parameter.this." + function.key}, {"name", "this"},
                         {"type_id", **receiver_type}, {"ordinal", 0U}, {"storage", ""},
                         {"indirect", false}, {"comment", ""}},
                    function.key + ":this"});
                this_call = true;
            }
        }
        std::ranges::sort(parameters, [](const ImportedParameter& left, const ImportedParameter& right) {
            return std::tie(left.ordinal, left.source_key) < std::tie(right.ordinal, right.source_key);
        });
        Json parameter_models = Json::array();
        for (auto& parameter : parameters)
            parameter_models.push_back(std::move(parameter.model));

        // Keep only this function's ranges resident; all other ranges remain in the scratch index.
        Json range_values = Json::array();
        const auto read_ranges = source_index.for_each_function_body_range(
            function.key, [&](std::string_view start_key, std::string_view end_key) -> core::Result<void> {
                const auto start = parse_signed_key(start_key);
                std::uint64_t end{};
                const auto [end_position, end_error] =
                    std::from_chars(end_key.data(), end_key.data() + end_key.size(), end);
                if (!start || end_error != std::errc{} || end_position != end_key.data() + end_key.size())
                    return std::unexpected(record_error(
                        "A staged GZF function body range contains an invalid address", "Range Map - SCOPE ADDRESSES",
                        std::string{start_key}));
                range_values.push_back(Json{
                    {"start", address_decoder.decode(static_cast<std::uint64_t>(*start))},
                    {"end", address_decoder.decode(end)},
                });
                return {};
            });
        if (!read_ranges)
            return std::unexpected(read_ranges.error());
        Json payload{
            {"schema_version", 1},
            {"name", name},
            {"entry", entry},
            {"namespace", *function_namespace},
            {"body_ranges", std::move(range_values)},
            {"external", !entry.starts_with("0x")},
            {"no_return", (function_flags & 0x04U) != 0U},
            {"this_call", this_call},
            {"variadic", (function_flags & 0x01U) != 0U},
            {"inline_hint", (function_flags & 0x02U) != 0U},
            {"parameters", std::move(parameter_models)},
            {"source_function_id", function.key},
            {"function_fields", *function_fields},
            {"symbol_fields", *symbol_fields},
        };
        const auto return_type_id = unsigned_value(field_value(function.fields_json, "Return DataType ID"));
        if (return_type_id) {
            const auto canonical_return_type = canonical_type_identity(source_index, *return_type_id);
            if (!canonical_return_type)
                return std::unexpected(canonical_return_type.error());
            payload["return_type_id"] = *canonical_return_type;
        }
        if (!calling_convention.empty())
            payload["calling_convention"] = calling_convention;
        return MigrationEntity{"function", "function:" + entry + ":" + function.key, payload.dump()};
    }

    /// Resolves one namespace chain through primary-key lookups instead of an in-memory symbol-to-path map.
    /// @param source_index Disk-backed row index containing the Symbols manager table.
    /// @param namespace_id Decimal Ghidra Symbol ID naming the parent namespace, or zero for the global namespace.
    /// @return `::`-joined namespace path, empty for global/missing/non-namespace parents, or an index diagnostic.
    [[nodiscard]] static core::Result<std::string> resolve_namespace_path(
        SourceRecordIndex& source_index, std::string_view namespace_id) {
        std::vector<std::string> components;
        std::set<std::string> visited;
        std::string current{namespace_id};
        while (current != "0") {
            if (visited.size() >= maximum_relationship_depth)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A GZF namespace parent chain exceeds the supported depth",
                    "Flatten unusually deep source namespaces in Ghidra and retry the migration."));
            if (!visited.insert(current).second)
                return std::string{};
            const auto row = source_index.find_record("Symbols", current);
            if (!row)
                return std::unexpected(row.error());
            if (!*row)
                return std::string{};
            const auto type = field_value((**row).fields_json, "Symbol Type");
            const auto name = field_value((**row).fields_json, "Name");
            const auto parent_id = unsigned_value(field_value((**row).fields_json, "Namespace"));
            if (!type.is_number_integer() || (type.get<std::int64_t>() != 3 && type.get<std::int64_t>() != 4) ||
                !name.is_string() || name.get<std::string>().empty() || !parent_id)
                return std::string{};
            components.push_back(name.get<std::string>());
            current = std::to_string(*parent_id);
        }
        std::string path;
        for (auto component = components.rbegin(); component != components.rend(); ++component) {
            if (!path.empty())
                path += "::";
            path += *component;
        }
        return path;
    }

    /// Builds a source-row payload with its versioned schema fields and a decoded manager address when applicable.
    /// @param table MasterTable schema descriptor for the row.
    /// @param row Serialized row from the native DB reader.
    /// @param address_decoder Saved Program address map decoder.
    /// @param source_index Disk-backed primary-key index for datatype, prototype, and namespace joins.
    /// @param instruction_decoder Optional native decoder for persisted prototype bytes and language context.
    /// @param builtin_type_widths ABI widths from the source Program, used when built-in rows omit their lengths.
    /// @return Common payload object with lossless typed source columns, or a malformed-field diagnostic.
    [[nodiscard]] static core::Result<Json> build_record_payload(
        const GzfTableDescriptor& table, const GzfDatabaseRecord& row,
        const GzfProgramAddressDecoder& address_decoder,
        SourceRecordIndex& source_index, const GzfInstructionDecoder& instruction_decoder,
        const GzfBuiltinTypeWidths& builtin_type_widths) {
        const auto fields = parsed_fields(row);
        if (!fields)
            return std::unexpected(fields.error());
        Json payload{
            {"schema_version", 1},
            {"source_table", table.name},
            {"source_schema_version", table.schema_version},
            {"source_key", row.key},
            {"fields", *fields},
        };

        std::optional<std::uint64_t> address_key;
        std::string address_field;
        if (table.name == "Instructions" || table.name == "Data" || table.name == "Comments") {
            const auto parsed = parse_signed_key(row.key);
            if (parsed)
                address_key = static_cast<std::uint64_t>(*parsed);
        } else if (table.name == "Memory Blocks" || table.name.starts_with("Bookmarks") ||
                   table.name == "Symbols" || table.name == "Relocations" || table.name == "SourceMap") {
            address_field = table.name == "Memory Blocks" ? "Start Address" :
                            table.name.starts_with("Bookmarks") ? "Address" :
                            table.name == "Symbols" ? "Address" :
                            table.name == "Relocations" ? "Address" : "baseAddress";
            address_key = unsigned_value(field_value(row.fields_json, address_field));
        }
        if (address_key)
            payload["address"] = address_decoder.decode(*address_key);

        if (table.name == "Data") {
            const auto type_id = unsigned_value(field_value(row.fields_json, "Data Type ID"));
            if (type_id) {
                const auto canonical = canonical_type_identity(source_index, *type_id);
                if (!canonical)
                    return std::unexpected(canonical.error());
                payload["data_type_id"] = *canonical;
                const auto type_name = source_type_name(source_index, *type_id);
                if (!type_name)
                    return std::unexpected(type_name.error());
                if (*type_name)
                    payload["data_type_name"] = **type_name;
            }
        }
        if (table.name == "Symbols") {
            const auto name = field_value(row.fields_json, "Name");
            const auto symbol_type_id = unsigned_value(field_value(row.fields_json, "Symbol Type"));
            const auto namespace_id = unsigned_value(field_value(row.fields_json, "Namespace"));
            const auto flags = unsigned_value(field_value(row.fields_json, "Flags"));
            if (!symbol_type_id || !namespace_id || !flags)
                return std::unexpected(record_error(
                    "A GZF symbol is missing its type, namespace, or source flags", table.name, row.key));
            const auto namespace_path = resolve_namespace_path(source_index, std::to_string(*namespace_id));
            if (!namespace_path)
                return std::unexpected(namespace_path.error());
            const auto primary = field_value(row.fields_json, "Primary");
            const auto address = payload.find("address");
            const auto type_name = ghidra_symbol_type_name(*symbol_type_id);
            // Some historical source rows carry a null StringField; retain their row identity with a visible fallback.
            const auto has_source_name = name.is_string() && !name.get<std::string>().empty();
            if (has_source_name)
                payload["name"] = name;
            else
                payload["name"] = "<unnamed symbol " + row.key + ">";
            payload["name_status"] = has_source_name ? "source_name" : "source_name_missing";
            payload["namespace"] = *namespace_path;
            payload["symbol_type"] = type_name;
            payload["source"] = ghidra_symbol_source_name(*flags);
            payload["primary"] = !primary.is_null();
            payload["external"] = address != payload.end() && address->is_string() &&
                                   !address->get_ref<const std::string&>().starts_with("0x");
            if (const auto address_id = unsigned_value(field_value(row.fields_json, "Address")); address_id) {
                const auto signed_address = std::bit_cast<std::int64_t>(*address_id);
                const auto defined_data = source_index.find_record("Data", std::to_string(signed_address));
                if (!defined_data)
                    return std::unexpected(defined_data.error());
                if (*defined_data) {
                    const auto data_type_id = unsigned_value(field_value((**defined_data).fields_json, "Data Type ID"));
                    if (data_type_id) {
                        const auto canonical = canonical_type_identity(source_index, *data_type_id);
                        if (!canonical)
                            return std::unexpected(canonical.error());
                        payload["data_type_id"] = *canonical;
                    }
                }
            }
        }
        if (entity_kind(table.name) == "data_type") {
            const auto model = build_data_type_model(table.name, row, source_index, builtin_type_widths);
            if (!model)
                return std::unexpected(model.error());
            payload["model"] = *model;
        }
        if (table.name == "Instructions") {
            const auto prototype_id = field_value(row.fields_json, "Proto ID");
            if (!prototype_id.is_number_integer())
                return std::unexpected(record_error(
                    "A saved Ghidra instruction has no prototype ID", table.name, row.key));
            const auto prototype = source_index.find_record(
                "Prototypes", std::to_string(prototype_id.get<std::int64_t>()));
            if (!prototype)
                return std::unexpected(prototype.error());
            if (!*prototype)
                return std::unexpected(record_error(
                    "A saved Ghidra instruction references a missing prototype", table.name, row.key));
            const auto prototype_fields = parsed_fields(**prototype);
            if (!prototype_fields)
                return std::unexpected(prototype_fields.error());
            payload["prototype_fields"] = *prototype_fields;
            const auto prototype_bytes = binary_field_bytes(field_value((**prototype).fields_json, "Bytes"));
            if (!prototype_bytes || prototype_bytes->empty() || prototype_bytes->size() > 16U)
                return std::unexpected(record_error(
                    "A saved Ghidra instruction prototype has invalid instruction bytes", table.name, row.key));

            const auto encoded_address = parse_signed_key(row.key);
            if (!encoded_address)
                return std::unexpected(record_error(
                    "A saved Ghidra instruction has a nonnumeric address key", table.name, row.key));
            const auto decoded_address = address_decoder.decode(static_cast<std::uint64_t>(*encoded_address));
            payload["length"] = prototype_bytes->size();
            payload["bytes_hex"] = hexadecimal_bytes(*prototype_bytes);
            payload["mnemonic"] = "UNKNOWN";
            payload["operands"] = Json::array();
            payload["flow_type"] = "FALL_THROUGH";
            payload["decode_status"] = "saved_bytes_only";

            const auto address_offset = parse_default_space_address(decoded_address);
            if (instruction_decoder.decoder && address_offset) {
                const auto decoded = instruction_decoder.decoder->decode(
                    *address_offset, *prototype_bytes, instruction_decoder.context);
                if (decoded) {
                    payload["length"] = decoded->length;
                    payload["bytes_hex"] = hexadecimal_bytes(decoded->bytes);
                    payload["mnemonic"] = decoded->mnemonic;
                    payload["operands"] = Json::array();
                    for (const auto& operand : decoded->operands)
                        payload["operands"].push_back(operand.text);
                    payload["flow_type"] = flow_type_name(decoded->flow.kind);
                    // Only RAM varnodes are concrete project addresses; register and constant varnodes describe
                    // computed flow and must not be misreported as direct references.
                    if (decoded->flow.target && decoded->flow.target->space == "ram")
                        payload["flow_target"] = "0x" + hexadecimal(decoded->flow.target->offset);
                    payload["decode_status"] = "decoded";
                } else {
                    payload["decode_status"] = "saved_bytes_only";
                }
            }
        }
        return payload;
    }

    /// Maps persisted Ghidra SymbolType IDs to stable uppercase common labels.
    /// @param type_id Numeric ID written by Ghidra SymbolType.getID; the global sentinel is retained explicitly.
    /// @return Canonical entity label or a readable fallback for an unrecognized source release value.
    [[nodiscard]] static std::string ghidra_symbol_type_name(std::uint64_t type_id) {
        switch (type_id) {
        case 0U:
            return "LABEL";
        case 1U:
            return "LIBRARY";
        case 2U:
            return "UNKNOWN_2";
        case 3U:
            return "NAMESPACE";
        case 4U:
            return "CLASS";
        case 5U:
            return "FUNCTION";
        case 6U:
            return "PARAMETER";
        case 7U:
            return "LOCAL_VAR";
        case 8U:
            return "GLOBAL_VAR";
        default:
            return "UNKNOWN_" + std::to_string(type_id);
        }
    }

    /// Decodes the split SourceType bits stored in Ghidra's V5 Symbol flags byte.
    /// @param flags Persisted SymbolDatabaseAdapter flags value, including unrelated pin bits.
    /// @return Stable source label preserved in common symbol payloads.
    [[nodiscard]] static std::string ghidra_symbol_source_name(std::uint64_t flags) {
        const auto storage_id = static_cast<std::uint8_t>((flags & 0x03U) | ((flags & 0x08U) >> 1U));
        switch (storage_id) {
        case 0U:
            return "ANALYSIS";
        case 1U:
            return "USER_DEFINED";
        case 2U:
            return "DEFAULT";
        case 3U:
            return "IMPORTED";
        case 4U:
            return "AI";
        default:
            return "UNKNOWN_" + std::to_string(storage_id);
        }
    }

    /// Selects a compiled SLA for languages represented by this build and prepares their architectural context.
    /// @param language_id Persisted Ghidra language ID from the Program properties.
    /// @return Optional decoder setup; unsupported languages retain their saved bytes and manager fields.
    [[nodiscard]] static GzfInstructionDecoder create_instruction_decoder(std::string_view language_id) {
        GzfInstructionDecoder result;
        try {
            if (language_id == "x86:LE:64:default") {
                result.decoder = std::make_unique<sleigh_runtime::Decoder>("x86-64.sla");
                result.context = sleigh_runtime::ProcessorContext{{{"addrsize", 2}, {"opsize", 1},
                                                                    {"rexprefix", 0}, {"longMode", 1}}};
            } else if (language_id.starts_with("ARM:LE:32:")) {
                result.decoder = std::make_unique<sleigh_runtime::Decoder>("ARM8_le.sla");
            }
        } catch (const std::exception&) {
            // A missing local SLA must not make a valid source database unreadable; raw prototype bytes remain intact.
            result.decoder.reset();
        }
        return result;
    }

    /// Decodes Ghidra's typed binary Field value into instruction bytes.
    /// @param value BinaryField JSON object emitted by GzfDatabaseReader.
    /// @return Raw bytes or no value when the source column is not a valid hex binary Field.
    [[nodiscard]] static std::optional<std::vector<std::uint8_t>> binary_field_bytes(const Json& value) {
        if (!value.is_object() || value.value("encoding", std::string{}) != "hex" ||
            !value.contains("data") || !value.at("data").is_string())
            return std::nullopt;
        const auto& hex = value.at("data").get_ref<const std::string&>();
        if (hex.size() % 2U != 0U)
            return std::nullopt;
        std::vector<std::uint8_t> bytes;
        bytes.reserve(hex.size() / 2U);
        for (std::size_t index{}; index < hex.size(); index += 2U) {
            unsigned int byte{};
            const auto [end, error] = std::from_chars(hex.data() + index, hex.data() + index + 2U, byte, 16);
            if (error != std::errc{} || end != hex.data() + index + 2U || byte > 0xffU)
                return std::nullopt;
            bytes.push_back(static_cast<std::uint8_t>(byte));
        }
        return bytes;
    }

    /// Formats instruction bytes as lowercase hexadecimal without separators.
    /// @param bytes Exact saved or successfully decoded instruction bytes.
    /// @return Two lowercase hex digits per byte for the common listing payload.
    [[nodiscard]] static std::string hexadecimal_bytes(std::span<const std::uint8_t> bytes) {
        constexpr std::string_view digits{"0123456789abcdef"};
        std::string text;
        text.reserve(bytes.size() * 2U);
        for (const auto byte : bytes) {
            text.push_back(digits[byte >> 4U]);
            text.push_back(digits[byte & 0x0fU]);
        }
        return text;
    }

    /// Advances a saved hexadecimal memory address while preserving any named address-space prefix.
    /// @param address Base address such as `0x140000000` or `tdb:0xff00000000`.
    /// @param offset Byte offset within a Ghidra memory block.
    /// @return Address with the same address-space name, or no value on malformed text or overflow.
    [[nodiscard]] static std::optional<std::string> add_address_offset(
        std::string_view address, std::uint64_t offset) {
        const auto marker = address.rfind("0x");
        if (marker == std::string_view::npos)
            return std::nullopt;
        const auto digits = address.substr(marker + 2U);
        std::uint64_t base{};
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), base, 16);
        if (error != std::errc{} || end != digits.data() + digits.size() ||
            offset > std::numeric_limits<std::uint64_t>::max() - base)
            return std::nullopt;
        return std::string{address.substr(0U, marker + 2U)} + hexadecimal(base + offset);
    }

    /// Parses a decoder-usable numeric offset from a saved default-space address.
    /// @param address Address text emitted by GzfProgramAddressDecoder.
    /// @return Numeric offset for RAM/default-space addresses, or no value for named external spaces.
    [[nodiscard]] static std::optional<std::uint64_t> parse_default_space_address(std::string_view address) {
        if (!address.starts_with("0x"))
            return std::nullopt;
        address.remove_prefix(2U);
        std::uint64_t value{};
        const auto [end, error] = std::from_chars(address.data(), address.data() + address.size(), value, 16);
        if (error != std::errc{} || end != address.data() + address.size())
            return std::nullopt;
        return value;
    }

    /// Maps the low-level Sleigh flow kind to the stable textual listing field consumed by the RPC projection.
    /// @param kind Canonical core flow kind returned by the local Sleigh decoder.
    /// @return Uppercase flow label compatible with migrated_instruction_snapshots.
    [[nodiscard]] static std::string flow_type_name(sleigh_runtime::FlowKind kind) {
        switch (kind) {
        case sleigh_runtime::FlowKind::none:
            return "FALL_THROUGH";
        case sleigh_runtime::FlowKind::branch:
            return "UNCONDITIONAL_JUMP";
        case sleigh_runtime::FlowKind::conditional_branch:
            return "CONDITIONAL_JUMP";
        case sleigh_runtime::FlowKind::conditional_call:
        case sleigh_runtime::FlowKind::call:
            return "CALL";
        case sleigh_runtime::FlowKind::indirect_branch:
            return "COMPUTED_JUMP";
        case sleigh_runtime::FlowKind::indirect_call:
            return "COMPUTED_CALL";
        case sleigh_runtime::FlowKind::return_op:
            return "RETURN";
        }
        return "UNKNOWN";
    }

    /// Validates and parses the native record's JSON field array once at the normalization boundary.
    /// @param record Native DB row whose decoded field array is being checked.
    /// @return JSON array or a structural source-record diagnostic.
    [[nodiscard]] static core::Result<Json> parsed_fields(const GzfDatabaseRecord& record) {
        auto fields = Json::parse(record.fields_json, nullptr, false);
        if (!fields.is_array())
            return std::unexpected(record_error("A GZF record's decoded fields are not an array", {}, record.key));
        return fields;
    }

    /// Emits one entity and advances the same progress family only after the destination sink accepts it.
    /// @param entity Common entity record to persist.
    /// @param accept Caller-owned project snapshot sink.
    /// @param progress Counter that publishes aggregate-only progress updates.
    /// @return Success or the exact error returned by the entity sink.
    [[nodiscard]] static core::Result<void> emit(
        const MigrationEntity& entity, const MigrationEntityHandler& accept, ProgressTracker& progress) {
        const auto result = accept(entity);
        if (!result)
            return std::unexpected(result.error());
        progress.accepted(entity.kind);
        return {};
    }

    /// Parses a signed decimal LongField primary key without treating a negative sentinel as an address.
    /// @param key Source record key in the native reader's lossless string representation.
    /// @return Signed key or no value for StringField and malformed keys.
    [[nodiscard]] static std::optional<std::int64_t> parse_signed_key(std::string_view key) {
        std::int64_t value{};
        const auto [end, error] = std::from_chars(key.data(), key.data() + key.size(), value);
        if (error != std::errc{} || end != key.data() + key.size())
            return std::nullopt;
        return value;
    }

    /// Creates a stable source identity for a table row without exposing its database buffer location.
    /// @param table_name Persisted Ghidra table name or normalized family name.
    /// @param key Primary record key encoded by the source schema.
    /// @return Deterministic source ID unique within this source Program snapshot.
    [[nodiscard]] static std::string source_id(std::string_view table_name, std::string_view key) {
        return std::string{table_name} + ":" + std::string{key};
    }

    /// Builds a source-file identity from immutable file size and last-write metadata for event deduplication.
    /// @param inspection Canonical selected GZF source and its validated byte size.
    /// @return Stable file-size/timestamp identity for the exact archive observed by extraction.
    [[nodiscard]] static std::string source_snapshot_id(const MigrationSourceInspection& inspection) {
        std::error_code error;
        const auto modified = std::filesystem::last_write_time(inspection.path, error);
        const auto timestamp = error ? 0LL : static_cast<long long>(modified.time_since_epoch().count());
        return "file:" + std::to_string(inspection.source_size_bytes) + ":" + std::to_string(timestamp);
    }

    /// Creates a bounded error that identifies one malformed manager record without echoing its full payload.
    /// @param detail Short source-independent explanation of the broken invariant.
    /// @param table_name Ghidra manager table name, or empty when not applicable.
    /// @param key Record key retained for actionable diagnostics.
    /// @return Structured invalid-source error suitable for the RPC response.
    [[nodiscard]] static core::Error record_error(
        std::string detail, std::string_view table_name, std::string_view key) {
        const auto table = table_name.empty() ? std::string{} : " in table '" + std::string{table_name} + "'";
        return core::Error::make(
            core::DiagnosticCode::resource_mismatch,
            std::move(detail) + table + " at key " + std::string{key},
            "Verify that the selected GZF archive was saved by a compatible Ghidra release.");
    }
};

} // namespace recode::services::migrators::ghidra::gzf
