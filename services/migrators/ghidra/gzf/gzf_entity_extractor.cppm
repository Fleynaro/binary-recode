// Module purpose: This module ports the semantic extraction boundary from Ghidra's ProgramDB managers onto the
// native MasterTable reader. It normalizes manager rows into the provider-neutral migration envelope while retaining
// the original schema, key, and typed columns so source facts not yet mapped to ReCode entities remain recoverable.
module;

#include <nlohmann/json.hpp>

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

/// Associates an initialized address range with its decoded saved bytes for string extraction.
struct GzfMemoryByteSegment final {
    /// Inclusive starting default-space address for the byte vector.
    std::uint64_t start_address{};
    /// Exact initialized bytes mapped to that address range.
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
        std::map<std::string, std::vector<GzfDatabaseRecord>> rows_by_table;
        for (const auto& table : *catalog) {
            if (table.indexed_column != -1)
                continue;
            const auto rows = GzfDatabaseReader::read_table_records(database_path, table);
            if (!rows)
                return std::unexpected(rows.error());
            rows_by_table.emplace(table.name, std::move(*rows));
        }

        const auto empty_rows = std::vector<GzfDatabaseRecord>{};
        const auto& program_rows = table_rows(rows_by_table, "Program", empty_rows);
        const auto& metadata_rows = table_rows(rows_by_table, "Metadata", empty_rows);
        const auto& memory_block_rows = table_rows(rows_by_table, "Memory Blocks", empty_rows);
        const auto& memory_sub_block_rows = table_rows(rows_by_table, "Sub Memory Blocks", empty_rows);
        const auto& file_bytes_rows = table_rows(rows_by_table, "File Bytes", empty_rows);
        const auto& address_rows = table_rows(rows_by_table, "ADDRESS MAP", empty_rows);
        const auto& symbol_rows = table_rows(rows_by_table, "Symbols", empty_rows);
        const auto& function_rows = table_rows(rows_by_table, "Function Data", empty_rows);
        const auto address_decoder = GzfProgramAddressDecoder::create(program_rows, address_rows);
        if (!address_decoder)
            return std::unexpected(address_decoder.error());

        const auto string_type_widths = collect_string_type_widths(rows_by_table);
        std::set<std::string> string_type_ids;
        for (const auto& [type_id, width] : string_type_widths) {
            static_cast<void>(width);
            string_type_ids.insert(type_id);
        }
        ProgressTracker progress{report, progress_totals(*catalog, rows_by_table, string_type_ids)};
        const auto file_bytes = collect_file_bytes(database_path, file_bytes_rows);
        if (!file_bytes)
            return std::unexpected(file_bytes.error());
        const auto program = build_program_entity(inspection, program_rows, metadata_rows, *address_decoder);
        if (!program)
            return std::unexpected(program.error());
        const auto program_result = emit(*program, accept, progress);
        if (!program_result)
            return std::unexpected(program_result.error());
        const auto program_payload = Json::parse(program->payload_json);
        const auto instruction_decoder = create_instruction_decoder(
            program_payload.value("language_id", std::string{}));

        std::map<std::string, const GzfDatabaseRecord*> symbols_by_id;
        for (const auto& symbol : symbol_rows)
            symbols_by_id.emplace(symbol.key, &symbol);
        const auto namespace_paths = collect_namespace_paths(symbol_rows);
        const auto function_bodies = collect_function_bodies(rows_by_table, *address_decoder);
        if (!function_bodies)
            return std::unexpected(function_bodies.error());
        std::map<std::string, std::string> data_type_names = collect_data_type_names(rows_by_table);
        std::map<std::string, const GzfDatabaseRecord*> prototypes_by_id;
        if (const auto prototypes = rows_by_table.find("Prototypes"); prototypes != rows_by_table.end()) {
            for (const auto& prototype : prototypes->second)
                prototypes_by_id.emplace(prototype.key, &prototype);
        }

        const auto memory_block_addresses = collect_memory_block_addresses(memory_block_rows, *address_decoder);
        if (!memory_block_addresses)
            return std::unexpected(memory_block_addresses.error());
        std::vector<GzfMemoryByteSegment> memory_segments;
        const auto memory_entities = collect_memory_byte_entities(
            database_path, memory_sub_block_rows, *memory_block_addresses, *file_bytes);
        if (!memory_entities)
            return std::unexpected(memory_entities.error());
        for (const auto& entity : *memory_entities) {
            const auto payload = Json::parse(entity.payload_json);
            const auto start = parse_default_space_address(payload.value("address", std::string{}));
            const auto bytes = binary_field_bytes(
                Json{{"encoding", "hex"}, {"data", payload.value("bytes_hex", std::string{})}});
            if (start && bytes)
                memory_segments.push_back(GzfMemoryByteSegment{*start, *bytes});
        }

        for (const auto& table : *catalog) {
            if (table.indexed_column != -1 || table.name == "Program" || table.name == "Metadata")
                continue;
            const auto found_rows = rows_by_table.find(table.name);
            if (found_rows == rows_by_table.end())
                continue;

            if (table.name == "Function Data") {
                for (const auto& function : function_rows) {
                    const auto symbol = symbols_by_id.find(function.key);
                    if (symbol == symbols_by_id.end())
                        return std::unexpected(record_error(
                            "A GZF Function Data row has no matching Symbols record", table.name, function.key));
                    const auto entity = build_function_entity(function, *symbol->second, *address_decoder,
                                                              namespace_paths, *function_bodies);
                    if (!entity)
                        return std::unexpected(entity.error());
                    const auto result = emit(*entity, accept, progress);
                    if (!result)
                        return std::unexpected(result.error());
                }
                continue;
            }

            for (const auto& row : found_rows->second) {
                const auto kind = entity_kind(table.name);
                const auto payload = build_record_payload(table, row, *address_decoder, data_type_names,
                                                          prototypes_by_id, instruction_decoder, namespace_paths);
                if (!payload)
                    return std::unexpected(payload.error());
                auto record_payload = *payload;
                if (table.name == "File Bytes") {
                    const auto bytes = file_bytes->find(row.key);
                    if (bytes == file_bytes->end())
                        return std::unexpected(record_error(
                            "A GZF File Bytes row could not be reconstructed", table.name, row.key));
                    record_payload["original_bytes_hex"] = hexadecimal_bytes(bytes->second.original);
                    record_payload["modified_bytes_hex"] = hexadecimal_bytes(bytes->second.modified);
                }
                const auto result = emit(MigrationEntity{kind, source_id(table.name, row.key),
                                                         record_payload.dump()}, accept, progress);
                if (!result)
                    return std::unexpected(result.error());

                if (table.name == "Data" && is_string_data(row, string_type_ids)) {
                    auto string_payload = record_payload;
                    string_payload["source_table"] = "Data";
                    const auto literal = read_string_literal(
                        row, *address_decoder, memory_segments, string_type_widths,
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
            }
        }

        for (const auto& entity : *memory_entities) {
            const auto result = emit(entity, accept, progress);
            if (!result)
                return std::unexpected(result.error());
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
            publish("complete", "Ghidra database entities extracted", {});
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
                {"data_type_component", "Data type components"}, {"data_type_category", "Data type categories"},
                {"function_parameter", "Function type parameters"}, {"enum_value", "Enumeration values"},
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

    /// Looks up a named primary-table row vector, returning a shared empty list when a manager table is absent.
    /// @param tables All native primary table rows keyed by their persisted table name.
    /// @param name Ghidra table name to retrieve.
    /// @param empty Stable empty vector used for optional tables.
    /// @return Existing rows or the supplied empty vector.
    [[nodiscard]] static const std::vector<GzfDatabaseRecord>& table_rows(
        const std::map<std::string, std::vector<GzfDatabaseRecord>>& tables,
        std::string_view name, const std::vector<GzfDatabaseRecord>& empty) {
        const auto found = tables.find(std::string{name});
        return found == tables.end() ? empty : found->second;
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
        if (table_name == "SourceFiles")
            return "source_file";
        if (table_name == "SourceMap")
            return "source_location";
        if (table_name == "Relocations")
            return "relocation";
        return "database_record";
    }

    /// Computes progress denominators from primary tables, including one combined Program entity and typed strings.
    /// @param catalog Validated MasterTable descriptors from the native GZF database reader.
    /// @param rows Read primary records used to identify typed string data.
    /// @param string_type_ids Built-in string and Unicode datatype keys.
    /// @return Exact expected entity count for each visible common family.
    [[nodiscard]] static std::map<std::string, std::uint64_t> progress_totals(
        const std::vector<GzfTableDescriptor>& catalog,
        const std::map<std::string, std::vector<GzfDatabaseRecord>>& rows,
        const std::set<std::string>& string_type_ids) {
        std::map<std::string, std::uint64_t> totals{{"program", 1U}};
        for (const auto& table : catalog) {
            if (table.indexed_column != -1 || table.name == "Program" || table.name == "Metadata")
                continue;
            totals[entity_kind(table.name)] += table.record_count;
        }
        const auto data_rows = rows.find("Data");
        if (data_rows != rows.end()) {
            for (const auto& row : data_rows->second) {
                if (is_string_data(row, string_type_ids))
                    ++totals["string"];
            }
        }
        const auto memory_sub_blocks = rows.find("Sub Memory Blocks");
        if (memory_sub_blocks != rows.end()) {
            totals["memory_bytes"] = static_cast<std::uint64_t>(std::ranges::count_if(
                memory_sub_blocks->second, [](const auto& row) {
                    const auto type = field_value(row.fields_json, "Type");
                    return type.is_number_integer() && (type.get<std::int64_t>() == 2 ||
                                                        type.get<std::int64_t>() == 4);
                }));
        }
        return totals;
    }

    /// Builds a data-type ID-to-name index without changing the original typed table records.
    /// @param rows All source primary records keyed by their manager table names.
    /// @return Names keyed by decimal Ghidra datatype ID for records whose schema has a Name field.
    [[nodiscard]] static std::map<std::string, std::string> collect_data_type_names(
        const std::map<std::string, std::vector<GzfDatabaseRecord>>& rows) {
        std::map<std::string, std::string> result;
        for (const auto& table_name : {"Built-in datatypes", "Typedefs", "Composite Data Types",
                                       "Function Definitions", "Enumeration Data Types"}) {
            const auto found = rows.find(table_name);
            if (found == rows.end())
                continue;
            for (const auto& row : found->second) {
                const auto name = field_value(row.fields_json, "Name");
                if (name.is_string())
                    result.emplace(row.key, name.get<std::string>());
            }
        }
        return result;
    }

    /// Reconstructs the original and layered FileBytes chains named by Ghidra's coded integer arrays.
    /// @param database_path Expanded LocalBufferFile containing all ChainedBuffer nodes.
    /// @param rows Saved File Bytes primary records.
    /// @return FileBytes IDs mapped to their exact original and current byte vectors.
    [[nodiscard]] static core::Result<std::map<std::string, GzfFileBytesContents>> collect_file_bytes(
        const std::filesystem::path& database_path, const std::vector<GzfDatabaseRecord>& rows) {
        std::map<std::string, GzfFileBytesContents> result;
        for (const auto& row : rows) {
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
            result.emplace(row.key, std::move(contents));
        }
        return result;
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

    /// Resolves each saved memory-block ID to its decoded starting address.
    /// @param rows Persisted Memory Blocks table records.
    /// @param address_decoder AddressMapDB decoder created from the saved Program tables.
    /// @return Block primary IDs mapped to source-space address strings.
    [[nodiscard]] static core::Result<std::map<std::string, std::string>> collect_memory_block_addresses(
        const std::vector<GzfDatabaseRecord>& rows, const GzfProgramAddressDecoder& address_decoder) {
        std::map<std::string, std::string> result;
        for (const auto& row : rows) {
            const auto start = unsigned_value(field_value(row.fields_json, "Start Address"));
            if (!start)
                return std::unexpected(record_error(
                    "A GZF memory block has no encoded starting address", "Memory Blocks", row.key));
            result.emplace(row.key, address_decoder.decode(*start));
        }
        return result;
    }

    /// Projects initialized buffer-backed sub-blocks into self-contained common memory byte entities.
    /// @param database_path Expanded LocalBufferFile used by direct Buffer sub-blocks.
    /// @param rows Saved Sub Memory Blocks primary records.
    /// @param block_addresses Decoded starting addresses keyed by parent Memory Blocks IDs.
    /// @param file_bytes Reconstructed original and modified FileBytes content keyed by FileBytes ID.
    /// @param address_decoder AddressMapDB decoder for memory block base addresses.
    /// @return One address-bearing byte entity for every initialized Buffer or FileBytes sub-block.
    [[nodiscard]] static core::Result<std::vector<MigrationEntity>> collect_memory_byte_entities(
        const std::filesystem::path& database_path, const std::vector<GzfDatabaseRecord>& rows,
        const std::map<std::string, std::string>& block_addresses,
        const std::map<std::string, GzfFileBytesContents>& file_bytes) {
        std::vector<MigrationEntity> result;
        for (const auto& row : rows) {
            const auto type = unsigned_value(field_value(row.fields_json, "Type"));
            if (!type || (*type != 2U && *type != 4U))
                continue;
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
            const auto parent = block_addresses.find(std::to_string(*parent_id));
            if (parent == block_addresses.end())
                return std::unexpected(record_error(
                    "An initialized GZF memory sub-block has no parent block", "Sub Memory Blocks", row.key));
            const auto address = add_address_offset(parent->second, *block_offset);
            if (!address)
                return std::unexpected(record_error(
                    "An initialized GZF memory sub-block address cannot be represented", "Sub Memory Blocks", row.key));

            std::span<const std::uint8_t> source_bytes;
            std::vector<std::uint8_t> owned_buffer_bytes;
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
                owned_buffer_bytes = std::move(*buffer);
                source_bytes = owned_buffer_bytes;
            } else {
                const auto file = file_bytes.find(std::to_string(*source_id_value));
                if (file == file_bytes.end())
                    return std::unexpected(record_error(
                        "A GZF memory sub-block references a missing File Bytes row", "Sub Memory Blocks", row.key));
                source_bytes = file->second.modified;
            }
            if (*source_offset > source_bytes.size() || *length > source_bytes.size() - *source_offset)
                return std::unexpected(record_error(
                    "An initialized GZF memory sub-block exceeds its source byte buffer",
                    "Sub Memory Blocks", row.key));
            const auto bytes = source_bytes.subspan(static_cast<std::size_t>(*source_offset),
                                                    static_cast<std::size_t>(*length));
            Json payload{{"schema_version", 1}, {"address", *address}, {"length", *length},
                         {"bytes_hex", hexadecimal_bytes(bytes)},
                         {"parent_memory_block_id", std::to_string(*parent_id)},
                         {"source_sub_block_id", row.key},
                         {"source_file_bytes_id", *type == 4U ? std::to_string(*source_id_value) : std::string{}},
                         {"source_kind", *type == 4U ? "file_bytes" : "database_buffer"}};
            result.push_back(MigrationEntity{"memory_bytes", source_id("memory_bytes", row.key), payload.dump()});
        }
        return result;
    }

    /// Resolves string datatypes and character-array element types from Ghidra datatype manager tables.
    /// @param rows All primary manager records keyed by their source table name.
    /// @return Persisted datatype ID mapped to its string encoding width and optional Pascal prefix.
    [[nodiscard]] static std::map<std::string, GzfStringType> collect_string_type_widths(
        const std::map<std::string, std::vector<GzfDatabaseRecord>>& rows) {
        std::map<std::string, GzfStringType> result;
        std::map<std::string, std::size_t> array_element_widths;
        const auto found = rows.find("Built-in datatypes");
        if (found != rows.end()) {
            for (const auto& row : found->second) {
                const auto class_name = field_value(row.fields_json, "Class Name");
                if (!class_name.is_string())
                    continue;
                const auto signed_id = parse_signed_key(row.key);
                const auto type_id = signed_id ? std::to_string(static_cast<std::uint64_t>(*signed_id)) : row.key;
                const auto& name = class_name.get_ref<const std::string&>();
                if (name.find("PascalUnicode") != std::string::npos)
                    result.emplace(type_id, GzfStringType{2U, 2U});
                else if (name.find("Unicode") != std::string::npos)
                    result.emplace(type_id, GzfStringType{2U, 0U});
                else if (name.find("String") != std::string::npos)
                    result.emplace(type_id, GzfStringType{1U, 0U});

                // Ghidra's ArrayStringable recognizes the char-family element types, but does not treat
                // scalar character data as a complete string value.
                if (name.find("WideChar32") != std::string::npos)
                    array_element_widths.emplace(type_id, 4U);
                else if (name.find("WideChar16") != std::string::npos ||
                         name.find("WideCharDataType") != std::string::npos)
                    array_element_widths.emplace(type_id, 2U);
                else if (name.find("CharDataType") != std::string::npos)
                    array_element_widths.emplace(type_id, 1U);
            }
        }

        const auto typedefs = rows.find("Typedefs");
        if (typedefs != rows.end()) {
            // Typedef chains are normally shallow; the bounded pass also resolves aliases used as array elements.
            for (std::size_t pass{}; pass <= typedefs->second.size(); ++pass) {
                bool changed{};
                for (const auto& row : typedefs->second) {
                    const auto target = unsigned_value(field_value(row.fields_json, "Data Type ID"));
                    const auto signed_id = parse_signed_key(row.key);
                    if (!target || !signed_id)
                        continue;
                    const auto type_id = std::to_string(static_cast<std::uint64_t>(*signed_id));
                    const auto target_id = std::to_string(*target);
                    if (const auto width = array_element_widths.find(target_id);
                        width != array_element_widths.end() && !array_element_widths.contains(type_id)) {
                        array_element_widths.emplace(type_id, width->second);
                        changed = true;
                    }
                    if (const auto string_type = result.find(target_id);
                        string_type != result.end() && !result.contains(type_id)) {
                        result.emplace(type_id, string_type->second);
                        changed = true;
                    }
                }
                if (!changed)
                    break;
            }
        }

        const auto arrays = rows.find("Arrays");
        if (arrays != rows.end()) {
            for (const auto& row : arrays->second) {
                const auto element_id = unsigned_value(field_value(row.fields_json, "Data Type ID"));
                const auto signed_id = parse_signed_key(row.key);
                if (!element_id || !signed_id)
                    continue;
                const auto element = array_element_widths.find(std::to_string(*element_id));
                if (element != array_element_widths.end())
                    result.emplace(std::to_string(static_cast<std::uint64_t>(*signed_id)),
                                   GzfStringType{element->second, 0U});
            }
        }

        if (typedefs != rows.end()) {
            // A typedef that wraps an ArrayDataType becomes a string only after that array was resolved above.
            for (std::size_t pass{}; pass <= typedefs->second.size(); ++pass) {
                bool changed{};
                for (const auto& row : typedefs->second) {
                    const auto target = unsigned_value(field_value(row.fields_json, "Data Type ID"));
                    const auto signed_id = parse_signed_key(row.key);
                    if (!target || !signed_id)
                        continue;
                    const auto type_id = std::to_string(static_cast<std::uint64_t>(*signed_id));
                    const auto target_id = std::to_string(*target);
                    if (const auto string_type = result.find(target_id);
                        string_type != result.end() && !result.contains(type_id)) {
                        result.emplace(type_id, string_type->second);
                        changed = true;
                    }
                }
                if (!changed)
                    break;
            }
        }
        return result;
    }

    /// Decodes one saved String or Unicode Data item from the initialized memory ranges captured above.
    /// @param row Data table entry keyed by its Ghidra AddressMapDB key.
    /// @param address_decoder Decoder for source memory addresses.
    /// @param segments FileBytes or Buffer sub-blocks reconstructed as address-bearing byte ranges.
    /// @param string_types Ghidra string datatype widths and Pascal prefix metadata.
    /// @param little_endian Whether the source program decodes multibyte characters least-significant byte first.
    /// @return Decoded UTF-8 text when its complete memory range is available, or an empty optional otherwise.
    [[nodiscard]] static core::Result<std::optional<std::string>> read_string_literal(
        const GzfDatabaseRecord& row, const GzfProgramAddressDecoder& address_decoder,
        const std::vector<GzfMemoryByteSegment>& segments,
        const std::map<std::string, GzfStringType>& string_types, bool little_endian) {
        const auto type_id = unsigned_value(field_value(row.fields_json, "Data Type ID"));
        if (!type_id)
            return std::optional<std::string>{};
        const auto string_type = string_types.find(std::to_string(*type_id));
        const auto address_key = parse_signed_key(row.key);
        if (string_type == string_types.end() || !address_key)
            return std::optional<std::string>{};
        const auto address = parse_default_space_address(
            address_decoder.decode(static_cast<std::uint64_t>(*address_key)));
        if (!address)
            return std::optional<std::string>{};
        const auto segment = std::ranges::find_if(segments, [&](const auto& candidate) {
            return *address >= candidate.start_address &&
                   *address - candidate.start_address < candidate.bytes.size();
        });
        if (segment == segments.end())
            return std::optional<std::string>{};
        const auto begin = static_cast<std::size_t>(*address - segment->start_address);
        auto available = std::span{segment->bytes}.subspan(begin);
        std::size_t unit_count = std::numeric_limits<std::size_t>::max();
        if (string_type->second.length_prefix_bytes > 0U) {
            if (available.size() < string_type->second.length_prefix_bytes)
                return std::optional<std::string>{};
            std::uint32_t prefix_length{};
            for (std::size_t index{}; index < string_type->second.length_prefix_bytes; ++index) {
                const auto byte_index = little_endian ? index : string_type->second.length_prefix_bytes - index - 1U;
                prefix_length |= static_cast<std::uint32_t>(available[index]) << (byte_index * 8U);
            }
            available = available.subspan(string_type->second.length_prefix_bytes);
            unit_count = prefix_length;
            if (unit_count > available.size() / string_type->second.code_unit_width)
                return std::optional<std::string>{};
        }
        std::string text;
        std::vector<std::uint16_t> code_units;
        if (string_type->second.code_unit_width == 1U) {
            for (const auto byte : available) {
                if (byte == 0U)
                    break;
                append_utf8(text, byte);
            }
        } else if (string_type->second.code_unit_width == 2U) {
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
        } else if (string_type->second.code_unit_width == 4U) {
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

    /// Checks whether one Data row references a persisted built-in string or Unicode datatype.
    /// @param row Data table row with its address key and datatype reference.
    /// @param string_type_ids Decimal IDs collected from the Built-in datatypes manager table.
    /// @return True when the saved Data row is typed with a recognized string-family datatype.
    [[nodiscard]] static bool is_string_data(const GzfDatabaseRecord& row,
                                             const std::set<std::string>& string_type_ids) {
        const auto type_id = unsigned_value(field_value(row.fields_json, "Data Type ID"));
        return type_id && string_type_ids.contains(std::to_string(*type_id));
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

    /// Builds one common function by joining its Function Data, Symbol, namespace path, and saved body ranges.
    /// @param function Saved Function Data row keyed by the primary function symbol ID.
    /// @param symbol Matched Symbols row that supplies the function's source name and entry address.
    /// @param address_decoder Decoder for AddressMapDB relative and absolute encodings.
    /// @param namespace_paths Full namespace paths keyed by persisted Ghidra namespace Symbol ID.
    /// @param body_ranges Ranges painted for the function's namespace ID in SCOPE ADDRESSES.
    /// @return Versioned common function payload with the source records and workspace fields.
    [[nodiscard]] static core::Result<MigrationEntity> build_function_entity(
        const GzfDatabaseRecord& function, const GzfDatabaseRecord& symbol,
        const GzfProgramAddressDecoder& address_decoder,
        const std::map<std::string, std::string>& namespace_paths,
        const std::map<std::string, std::vector<Json>>& body_ranges) {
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
        const auto function_namespace = namespace_id ? namespace_paths.find(std::to_string(*namespace_id))
                                                      : namespace_paths.end();
        const auto ranges = body_ranges.find(function.key);
        const auto function_flags = unsigned_value(field_value(function.fields_json, "Flags")).value_or(0U);
        // Build the JSON array element by element so nlohmann does not wrap the vector in an extra singleton array.
        Json range_values = Json::array();
        if (ranges != body_ranges.end())
            for (const auto& range : ranges->second)
                range_values.push_back(range);
        Json payload{
            {"schema_version", 1},
            {"name", name},
            {"entry", entry},
            {"namespace", function_namespace == namespace_paths.end() ? std::string{} : function_namespace->second},
            {"body_ranges", std::move(range_values)},
            {"external", !entry.starts_with("0x")},
            {"no_return", (function_flags & 0x04U) != 0U},
            {"source_function_id", function.key},
            {"function_fields", *function_fields},
            {"symbol_fields", *symbol_fields},
        };
        return MigrationEntity{"function", "function:" + entry + ":" + function.key, payload.dump()};
    }

    /// Builds full namespace paths for persisted namespace and class Symbol IDs.
    /// @param symbols All Ghidra Symbols rows, including namespace and class Symbol records.
    /// @return Map from namespace Symbol IDs to the `::`-joined names used by FunctionSnapshot.
    [[nodiscard]] static std::map<std::string, std::string> collect_namespace_paths(
        const std::vector<GzfDatabaseRecord>& symbols) {
        std::map<std::string, const GzfDatabaseRecord*> by_id;
        for (const auto& symbol : symbols)
            by_id.emplace(symbol.key, &symbol);
        std::map<std::string, std::string> resolved;
        std::set<std::string> active;
        const auto resolve = [&](const auto& self, std::string_view id) -> std::string {
            if (id == "0")
                return {};
            if (const auto cached = resolved.find(std::string{id}); cached != resolved.end())
                return cached->second;
            if (!active.insert(std::string{id}).second)
                return {};
            const auto found = by_id.find(std::string{id});
            if (found == by_id.end()) {
                active.erase(std::string{id});
                return {};
            }
            const auto type = field_value(found->second->fields_json, "Symbol Type");
            if (!type.is_number_integer() || (type.get<std::int64_t>() != 3 && type.get<std::int64_t>() != 4)) {
                active.erase(std::string{id});
                return {};
            }
            const auto name = field_value(found->second->fields_json, "Name");
            const auto parent_id = unsigned_value(field_value(found->second->fields_json, "Namespace"));
            if (!name.is_string() || name.get<std::string>().empty() || !parent_id) {
                active.erase(std::string{id});
                return {};
            }
            const auto parent = self(self, std::to_string(*parent_id));
            auto path = parent.empty() ? name.get<std::string>() : parent + "::" + name.get<std::string>();
            active.erase(std::string{id});
            resolved.emplace(std::string{id}, path);
            return path;
        };
        for (const auto& symbol : symbols) {
            const auto type = field_value(symbol.fields_json, "Symbol Type");
            if (type.is_number_integer() &&
                (type.get<std::int64_t>() == 3 || type.get<std::int64_t>() == 4))
                static_cast<void>(resolve(resolve, symbol.key));
        }
        return resolved;
    }

    /// Reconstructs function bodies from Ghidra's address-range map, whose value column stores namespace IDs.
    /// @param rows All primary manager rows, including `Range Map - SCOPE ADDRESSES` when it exists.
    /// @param address_decoder AddressMapDB decoder for the range map's encoded start and end keys.
    /// @return Inclusive start/end ranges keyed by function Symbol ID, or a malformed range diagnostic.
    [[nodiscard]] static core::Result<std::map<std::string, std::vector<Json>>> collect_function_bodies(
        const std::map<std::string, std::vector<GzfDatabaseRecord>>& rows,
        const GzfProgramAddressDecoder& address_decoder) {
        std::map<std::string, std::vector<Json>> result;
        const auto found = rows.find("Range Map - SCOPE ADDRESSES");
        if (found == rows.end())
            return result;
        for (const auto& row : found->second) {
            const auto start = parse_signed_key(row.key);
            const auto end = unsigned_value(field_value(row.fields_json, "To"));
            const auto namespace_id = unsigned_value(field_value(row.fields_json, "Value"));
            if (!start || !end || !namespace_id)
                return std::unexpected(record_error(
                    "A GZF namespace body range has an invalid address or owner", "Range Map - SCOPE ADDRESSES",
                    row.key));
            result[std::to_string(*namespace_id)].push_back(Json{
                {"start", address_decoder.decode(static_cast<std::uint64_t>(*start))},
                {"end", address_decoder.decode(*end)},
            });
        }
        return result;
    }

    /// Builds a source-row payload with its versioned schema fields and a decoded manager address when applicable.
    /// @param table MasterTable schema descriptor for the row.
    /// @param row Serialized row from the native DB reader.
    /// @param address_decoder Saved Program address map decoder.
    /// @param data_type_names Type-name map used to annotate defined-data rows when possible.
    /// @param prototypes Instruction prototype rows keyed by their MasterTable IDs.
    /// @return Common payload object with lossless typed source columns, or a malformed-field diagnostic.
    [[nodiscard]] static core::Result<Json> build_record_payload(
        const GzfTableDescriptor& table, const GzfDatabaseRecord& row,
        const GzfProgramAddressDecoder& address_decoder,
        const std::map<std::string, std::string>& data_type_names,
        const std::map<std::string, const GzfDatabaseRecord*>& prototypes,
        const GzfInstructionDecoder& instruction_decoder,
        const std::map<std::string, std::string>& namespace_paths) {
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
                const auto type_name = data_type_names.find(std::to_string(*type_id));
                if (type_name != data_type_names.end())
                    payload["data_type_name"] = type_name->second;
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
            const auto namespace_path = namespace_paths.find(std::to_string(*namespace_id));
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
            payload["namespace"] = namespace_path == namespace_paths.end() ? std::string{} : namespace_path->second;
            payload["symbol_type"] = type_name;
            payload["source"] = ghidra_symbol_source_name(*flags);
            payload["primary"] = !primary.is_null();
            payload["external"] = address != payload.end() && address->is_string() &&
                                   !address->get_ref<const std::string&>().starts_with("0x");
        }
        if (table.name == "Instructions") {
            const auto prototype_id = field_value(row.fields_json, "Proto ID");
            if (!prototype_id.is_number_integer())
                return std::unexpected(record_error(
                    "A saved Ghidra instruction has no prototype ID", table.name, row.key));
            const auto prototype = prototypes.find(std::to_string(prototype_id.get<std::int64_t>()));
            if (prototype == prototypes.end())
                return std::unexpected(record_error(
                    "A saved Ghidra instruction references a missing prototype", table.name, row.key));
            const auto prototype_fields = parsed_fields(*prototype->second);
            if (!prototype_fields)
                return std::unexpected(prototype_fields.error());
            payload["prototype_fields"] = *prototype_fields;
            const auto prototype_bytes = binary_field_bytes(field_value(prototype->second->fields_json, "Bytes"));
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
